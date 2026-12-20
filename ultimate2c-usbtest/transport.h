// Included by the Wii app and the host simulation with their respective USB APIs.
#define LOG_PATH "sd:/apps/ultimate2c-usbtest/usbtest.log"
static char trace[262144];
static size_t used;
static unsigned now;

// Keep retired buffers separate until IOS returns ownership via the callback.
typedef struct {
    u8 data[64] ATTRIBUTE_ALIGN(32);
    int result;
    int busy;
} Transfer;
typedef struct {
    int fd, ep, size, last_result;
    unsigned submitted, opened, retry, last, reports, valid, errors, sampled;
    char summary[128], hex[64];
    Pad pad, prev;
    Transfer pool[4], *pending;
    const char *status;
    bool activity;
    bool led_descriptor, led_port;
    void (*observe)(int slot, u8 *data, u16 length);
} Receiver;

static Receiver ports[2] = {
    {.fd=-1, .status="Waiting"}, {.fd=-1, .status="Waiting"}
};

static void log_event(Receiver *r, const char *fmt, ...)
{
    if (sizeof(trace)-used < 256) return;
    int n = snprintf(trace+used, 32, "%8u USB%d ", now, r ? (int)(r-ports)+1 : 0);
    va_list ap;
    va_start(ap,fmt);
    n += vsnprintf(trace+used+n, 220, fmt, ap);
    va_end(ap);
    used += n < 220 ? n : 220;
    trace[used++] = '\n';
}

static s32 complete(s32 result, void *ctx)
{
    Transfer *t = ctx;
    t->result = result;
    __atomic_store_n(&t->busy, 0, __ATOMIC_RELEASE);
    return 0;
}

static void detach(Receiver *r)
{
    if (r->fd != -1) {
        log_event(r,"close %d reports=%u valid=%u errors=%u",r->fd,r->reports,r->valid,r->errors);
        if (r->pending) log_event(r,"cancel rc=%d",USB_ClearHalt(r->fd,r->ep));
        USB_CloseDevice(&r->fd);
    }
    if (r->observe) r->observe(r-ports,NULL,0);
    r->fd = -1;
    r->pending = NULL;
    r->pad = (Pad){0};
    r->valid = 0;
    r->led_descriptor=r->led_port=false;
    r->status = "Disconnected";
    r->hex[0] = 0;
    r->summary[0] = 0;
}

// Only accept a Generic Desktop joystick/gamepad application collection.
// Skip unrelated short items without matching byte patterns inside payloads.
static bool hid_pad(Receiver *r, int handle, int iface)
{
    static u8 desc[512] ATTRIBUTE_ALIGN(32);
    memset(desc,0,sizeof desc);
    int rc=USB_ReadCtrlMsg(handle,0x81,6,0x2200,iface,sizeof desc,desc);
    log_event(r,"HID report descriptor rc=%d",rc);
    if (rc<0) return false;
    int end=sizeof desc;
    while (end && !desc[end-1]) end--;
    for (int i=0;i<end;i+=24) {
        char line[73]={0};
        for (int j=0;j<24 && i+j<end;j++)
            sprintf(line+3*j,"%02x ",desc[i+j]);
        log_event(r,"HID %03x %s",i,line);
    }
#ifdef LED_DESCRIPTOR
    r->led_descriptor=!iface &&
        (end==sizeof LED_DESCRIPTOR || (end==sizeof LED_DESCRIPTOR+1 && desc[end-1]==0xc0)) &&
        !memcmp(desc,LED_DESCRIPTOR,sizeof LED_DESCRIPTOR);
#endif
    int page=0, usage=0;
    for (int i=0;i<end;) {
        int tag=desc[i++];
        int len=tag&3;
        if (len==3) len=4;
        if (tag==0xfe || i+len>end) return false;
        int value=len==1 ? desc[i] : -1;
        if ((tag&0xfc)==4) page=value;
        if ((tag&0xfc)==8) usage=value;
        if ((tag&0xfc)==0xa0)
            return value==1 && page==1 && (usage==4 || usage==5);
        i+=len;
    }
    return false;
}

static void inspect(Receiver *r, usb_device_entry entry)
{
    int handle;
    r->led_descriptor=r->led_port=false;
    int rc = USB_OpenDevice(entry.device_id,entry.vid,entry.pid,&handle);
    log_event(r,"open %d rc=%d",entry.device_id,rc);
    if (rc < 0) return;
    usb_devdesc d;
    rc = USB_GetDescriptors(handle,&d);
    log_event(r,"descriptors rc=%d",rc);
    if (rc >= 0) {
        for (int c=0; d.configurations && c<d.bNumConfigurations; c++) {
            usb_configurationdesc cfg = d.configurations[c];
            for (int i=0; cfg.interfaces && i<cfg.bNumInterfaces; i++) {
                usb_interfacedesc f = cfg.interfaces[i];
                snprintf(r->summary,sizeof r->summary,"cfg %u if %u alt %u %02x/%02x/%02x",
                         cfg.bConfigurationValue,f.bInterfaceNumber,f.bAlternateSetting,
                         f.bInterfaceClass,f.bInterfaceSubClass,f.bInterfaceProtocol);
                log_event(r,"%04x:%04x %s",d.idVendor,d.idProduct,r->summary);
                bool hid=handle>=32 && d.idVendor==0x2dc8 && d.idProduct==0x301c &&
                    f.bInterfaceClass==3 && !f.bInterfaceSubClass && !f.bInterfaceProtocol &&
                    !f.bAlternateSetting && hid_pad(r,handle,f.bInterfaceNumber);
                if (hid && r->led_descriptor && f.endpoints && f.bNumEndpoints==2 &&
                    cfg.bNumInterfaces==1 && d.bNumConfigurations==1) {
                    usb_endpointdesc out=f.endpoints[1];
                    r->led_port=out.bEndpointAddress==5 && out.bmAttributes==3 && out.wMaxPacketSize==64;
                }
                for (int j=0; f.endpoints && j<f.bNumEndpoints; j++) {
                    usb_endpointdesc e = f.endpoints[j];
                    log_event(r,"ep %02x attr %02x max %u interval %u",e.bEndpointAddress,
                           e.bmAttributes,e.wMaxPacketSize,e.bInterval);
                    if (r->fd == -1 && ((hid && e.bEndpointAddress>=0x81 &&
                            e.bEndpointAddress<=0x8f && (e.bmAttributes&3)==3 &&
                            e.wMaxPacketSize && e.wMaxPacketSize<=64) || candidate(d.idVendor,d.idProduct,f.bInterfaceClass,
                            f.bInterfaceSubClass,f.bInterfaceProtocol,f.bAlternateSetting,
                            e.bEndpointAddress,e.bmAttributes,e.wMaxPacketSize))) {
                        r->fd = handle;
                        r->ep = e.bEndpointAddress;
                        r->size = e.wMaxPacketSize;
                        r->opened = r->last = now;
                        r->reports = r->valid = r->errors = r->last_result = 0;
                        r->sampled = now;
                        log_event(r,"selected %d ep %02x",r->fd,r->ep);
                    }
                }
            }
        }
        USB_FreeDescriptors(&d);
    }
    if (r->fd == -1) USB_CloseDevice(&handle);
}

// Preserve live handles across enumeration order changes. A replacement
// takes the vacant slot, so reconnect one receiver at a time.
static void scan(void)
{
    static usb_device_entry previous[64];
    static int count;
    usb_device_entry list[64] ATTRIBUTE_ALIGN(32);
    u8 n=0;
    int rc=USB_GetDeviceList(list,64,0,&n);
    if (rc<0) {
        log_event(NULL,"list error %d",rc);
        return;
    }
    int found=0;
    for (int i=0;i<n;i++) {
        usb_device_entry e=list[i];
        if (e.vid==0x2dc8 && ((e.pid==0x301c && e.device_id>=32) ||
                              (e.pid==0x310a && e.device_id < -1)))
            list[found++]=e;
    }
    bool changed=count!=found || memcmp(previous,list,found*sizeof(*list));
    if (changed) {
        count=found;
        memcpy(previous,list,count*sizeof(*list));
        log_event(NULL,"matching interfaces %d",count);
        for (int i=0;i<count;i++)
            log_event(NULL,"2dc8:%04x id=%d",list[i].pid,list[i].device_id);
    }
    for (int k=0;k<2;k++) {
        Receiver *r=&ports[k];
        bool alive=false;
        for (int i=0;i<found;i++) if (list[i].device_id==r->fd) alive=true;
        if (r->fd!=-1 && !alive) detach(r);
        if (changed) r->retry=now;
        if (r->fd==-1) r->status="No receiver";
    }
    for (int i=0;i<found;i++) {
        int id=list[i].device_id;
        if (ports[0].fd==id || ports[1].fd==id) continue;
        Receiver *r=ports[0].fd==-1 ? &ports[0] : &ports[1];
        if (r->fd!=-1 || now<r->retry) continue;
        inspect(r,list[i]);
        if (r->fd!=-1) r->status=r->fd>=32 ? "301C HID" : "310A XInput";
        else r->status="Waiting for gamepad";
    }
    for (int k=0;k<2;k++)
        if (ports[k].fd==-1 && now>=ports[k].retry) ports[k].retry=now+3000;
}

static void poll_input(Receiver *r)
{
    r->activity=false;
    if (r->fd==-1) return;
    if (r->pending) {
        Transfer *t=r->pending;
        if (__atomic_load_n(&t->busy,__ATOMIC_ACQUIRE)) {
            if ((r->fd>=32 && r->valid) || now-r->submitted < 10000) return;
            log_event(r,"read pending for 10s");
            r->last_result=-1;
            goto failed;
        }
        r->pending=NULL;
        int n=r->last_result=t->result;
        if (n==0 && now-r->last<1000) return;
        if (n<=0 || n>r->size) goto failed;
        r->reports++;
        if (r->fd>=32 && r->observe) r->observe(r-ports,t->data,n);
        r->hex[0]=0;
        for (int j=0; j<n && j<20; j++) sprintf(r->hex+3*j,"%02x ",t->data[j]);
        bool decoded=r->fd>=32 ? decode_301c(&r->pad,t->data,n) : decode(&r->pad,t->data,n);
        if (decoded) {

            if (!r->valid || r->prev.buttons!=r->pad.buttons || r->prev.hat!=r->pad.hat || !!r->prev.lt!=!!r->pad.lt || !!r->prev.rt!=!!r->pad.rt)
                log_event(r,"change %s",r->hex);
            r->activity = r->pad.buttons || r->pad.lt || r->pad.rt ||
                          (r->fd>=32 && r->pad.hat!=15);
            for (int i=0;i<4;i++) {
                int delta=r->pad.axis[i] - (r->fd>=32 ? 127 : 0);
                int threshold=r->fd>=32 ? 60 : 16000;
                if (delta>threshold || delta < -threshold) r->activity=true;
            }
            r->prev=r->pad;
        }
        if (decoded) {
            r->valid++;
            r->last=now;
        }
        if (r->reports<=4 || now-r->sampled>=1500 || (r->valid==1 && decoded)) {
            char raw[193]={0};
            for (int j=0;j<n;j++) sprintf(raw+3*j,"%02x ",t->data[j]);
            log_event(r,"#%u len=%d %s",r->reports,n,raw);
            r->sampled=now;
        }
    }
    for (int i=0; i<4; i++) {
        Transfer *t=&r->pool[i];
        if (__atomic_load_n(&t->busy,__ATOMIC_ACQUIRE)) continue;
        t->busy=1;
        r->pending=t;
        r->submitted=now;
        int rc=USB_ReadIntrMsgAsync(r->fd,r->ep,r->size,t->data,complete,t);
        if (rc>=0) return;
        r->pending=NULL;
        t->busy=0;
        r->last_result=rc;
        goto failed;
    }
    r->status="Waiting for retired reads";
    return;
failed:
    r->errors++;
    log_event(r,"read error %d",r->last_result);
    detach(r);
    r->status="Read failed / retrying";
    r->retry=now+1000;
}
