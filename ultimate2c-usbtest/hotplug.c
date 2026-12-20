#include <assert.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "probe.h"

typedef int32_t s32;
typedef uint8_t u8;
typedef struct { int device_id,vid,pid; } usb_device_entry;
typedef struct { int bEndpointAddress,bmAttributes,wMaxPacketSize,bInterval; } usb_endpointdesc;
typedef struct {
    int bInterfaceNumber,bAlternateSetting,bInterfaceClass,bInterfaceSubClass;
    int bInterfaceProtocol,bNumEndpoints;
    usb_endpointdesc *endpoints;
} usb_interfacedesc;
typedef struct { int bConfigurationValue,bNumInterfaces; usb_interfacedesc *interfaces; } usb_configurationdesc;
typedef struct { int idVendor,idProduct,bNumConfigurations; usb_configurationdesc *configurations; } usb_devdesc;

static usb_device_entry device={-10,0x2dc8,0x301c};
static usb_device_entry second;
static bool reverse;
static int opens, submit_error;
static int USB_GetDeviceList(usb_device_entry *list,int cap,int filter,u8 *n)
{
    assert(cap && !filter);
    *n=0;
    if (device.pid) list[(*n)++]=device;
    if (second.pid) list[(*n)++]=second;
    if (*n==2 && reverse) {
        list[0]=second;
        list[1]=device;
    }
    return 0;
}
static int USB_OpenDevice(int id,int vid,int pid,int *handle)
{
    assert(vid==0x2dc8 && (pid==0x310a || pid==0x301c));
    opens++;
    *handle=id;
    return 0;
}
static int USB_GetDescriptors(int id,usb_devdesc *d)
{
    static usb_endpointdesc endpoints[]={{2,3,32,1},{0x83,3,32,1}};
    static usb_interfacedesc iface={2,0,255,93,1,2,endpoints};
    static usb_configurationdesc cfg={1,1,&iface};
    assert(id==device.device_id || id==second.device_id);
    if (id>=32) iface=(usb_interfacedesc){2,0,3,0,0,2,endpoints};
    *d=(usb_devdesc){0x2dc8,id>=32 ? 0x301c : 0x310a,1,&cfg};
    return 0;
}
#define USB_FreeDescriptors(d) ((void)(d))
#define USB_CloseDevice(h) (*(h)=-1)
#define USB_ClearHalt(h,e) 0
static int USB_ReadIntrMsgAsync(int id,int endpoint,int len,u8 *data,
                                s32 (*cb)(s32,void *),void *ctx)
{
    assert((id==device.device_id || id==second.device_id) && endpoint==0x83 && len==32);
    assert(!((uintptr_t)data%32) && cb && ctx);
    return submit_error;
}
static u8 usage=6;
static int USB_ReadCtrlMsg(int id,int type,int req,int value,int iface,int len,u8 *data)
{
    assert(id>=32 && type==129 && req==6 && value==0x2200 && iface==2 && len>=6);
    memcpy(data,(u8[]){5,1,9,usage,161,1},6);
    return 6;
}
#include "transport.h"
#include "guide.h"

static void tick(int buttons0, int buttons1)
{
    int buttons[]={buttons0,buttons1};
    for (int i=0;i<2;i++) {
        Receiver *r=&ports[i];
        assert(r->pending);
        u8 data[]={1,buttons[i],buttons[i]>>8,15,127,127,127,127,0,0};
        memcpy(r->pending->data,data,10);
        complete(10,r->pending);
        poll_input(r);
    }
    session(false,false,false);
}

int main(void)
{
    scan();
    assert(!opens);
    device.pid=0x310a;
    scan();
    scan();
    assert(opens==1);
    poll_input(&ports[0]);
    ports[0].pending->data[1]=20;
    ports[0].pending->data[3]=16;
    complete(20,ports[0].pending);
    poll_input(&ports[0]);
    assert(ports[0].pad.buttons==4096);
    Transfer *old=ports[0].pending;
    device.pid=0;
    scan();
    assert(!ports[0].pad.buttons && !ports[0].pending);
    device.pid=0x310a;
    device.device_id=-12;
    scan();
    poll_input(&ports[0]);
    assert(ports[0].pending && ports[0].pending!=old);
    complete(20,old);
    poll_input(&ports[0]);
    assert(!ports[0].reports && !ports[0].pad.buttons);
    complete(3,ports[0].pending);
    poll_input(&ports[0]);
    assert(ports[0].reports==1 && !ports[0].valid);
    now+=10001;
    scan();
    poll_input(&ports[0]);
    assert(ports[0].fd==-1 && !ports[0].pending);
    now+=1001;
    submit_error=-8;
    scan();
    poll_input(&ports[0]);
    assert(ports[0].fd==-1 && ports[0].last_result==-8);
    now+=1001;
    submit_error=0;
    scan();
    poll_input(&ports[0]);
    assert(ports[0].fd==-12 && ports[0].pending);
    device=(usb_device_entry){2031649,0x2dc8,0x301c};
    scan();
    assert(ports[0].fd==-1);
    usage=5;
    device.device_id=2031651;
    scan();
    poll_input(&ports[0]);
    assert(ports[0].fd==2031651 && ports[0].pending);
    complete(8,ports[0].pending);
    poll_input(&ports[0]);
    assert(ports[0].reports==1 && !ports[0].valid);
    // Wii capture at 39157 ms followed by neutral and left.
    u8 frame[]={1,1,0,15,127,127,127,127,0,0};
    memcpy(ports[0].pending->data,frame,10);
    complete(10,ports[0].pending);
    poll_input(&ports[0]);
    guide(&ports[0],false,false);
    assert(ports[0].valid==1 && held && ports[0].pad.buttons==1 && ports[0].pad.axis[0]==127);
    frame[1]=0;
    memcpy(ports[0].pending->data,frame,10);
    complete(10,ports[0].pending);
    poll_input(&ports[0]);
    guide(&ports[0],false,false);
    assert(step==1 && !held && strstr(trace,"map A buttons=0001"));
    frame[3]=6;
    assert(decode_301c(&ports[0].pad,frame,10) && ports[0].pad.hat==6);
    for (int i=0;i<10;i++) assert(!decode_301c(&ports[0].pad,frame,i));
    frame[0]=2;
    assert(!decode_301c(&ports[0].pad,frame,10) && ports[0].pad.hat==6);
    frame[0]=1;
    frame[8]=255;
    assert(decode_301c(&ports[0].pad,frame,10) && ports[0].pad.lt==255 && !ports[0].pad.rt);
    step=FIRST_AXIS;
    ports[0].pad=(Pad){.hat=15,.axis={127,127,127,127}};
    for (unsigned i=0;i<8;i++) {
        unsigned axis=i/2;
        ports[0].pad.axis[axis]=150;
        ports[0].valid++;
        guide(&ports[0],false,false);
        assert(!held);
        ports[0].pad.axis[axis]=(i%2) ? 255 : 0;
        ports[0].valid++;
        guide(&ports[0],false,false);
        assert(held && step==FIRST_AXIS+i);
        ports[0].pad.axis[axis]=127;
        ports[0].valid++;
        guide(&ports[0],false,false);
        assert(!held && step==FIRST_AXIS+i+1);
    }
    assert(strstr(trace,"move Left stick LEFT peak=0,127,127,127"));
    for (int i=0;i<4;i++) guide(&ports[0],false,true);
    assert(step==RECONNECT && strstr(trace,"skip Star"));
    puts("PASS eight stick directions and optional button skips");
    now+=11000;
    poll_input(&ports[0]);
    assert(ports[0].fd==2031651 && ports[0].pending);
    device.pid=0;
    scan();
    guide(&ports[0],false,false);
    assert(removed && step==RECONNECT);
    device.pid=0x301c;
    device.device_id=2031653;
    scan();
    poll_input(&ports[0]);
    assert(ports[0].pending && ports[0].fd==2031653);
    for (int down=1;down>=0;down--) {
        frame[1]=down;
        frame[3]=15;
        frame[8]=0;
        memcpy(ports[0].pending->data,frame,10);
        complete(10,ports[0].pending);
        poll_input(&ports[0]);
        guide(&ports[0],false,false);
    }
    assert(step==STEP_COUNT);
    puts("PASS idle and guided reconnect");
    puts("PASS captured HID frames and simulated guide release");
    puts("PASS HID keyboard rejection and 301C gamepad re-enumeration");
    puts("PASS simulated idle, enumeration, late callback, short read, timeout and retry");

    second=(usb_device_entry){2031655,0x2dc8,0x301c};
    scan();
    poll_input(&ports[1]);
    assert(ports[1].fd==second.device_id && ports[0].pending!=ports[1].pending);
    reverse=true;
    scan();
    assert(ports[0].fd==device.device_id && ports[1].fd==second.device_id);
    session(true,false,false);
    tick(0,1);
    tick(0,0);
    assert(first==1 && step==1);
    tick(2,0);
    tick(0,0);
    assert(step==1 && warning_until>now);
    tick(0,2);
    tick(0,0);
    assert(step==2);
    step=RECONNECT;
    Transfer *survivor=ports[0].pending;
    second.pid=0;
    scan();
    session(false,false,false);
    assert(removed && ports[0].pending==survivor);
    second.pid=0x301c;
    second.device_id+=2;
    scan();
    poll_input(&ports[1]);
    tick(0,1);
    tick(0,0);
    assert(player==1 && step==0 && active_slot()==0);
    tick(0,1);
    tick(0,0);
    assert(step==0);
    tick(1,0);
    tick(0,0);
    assert(step==1 && strstr(trace,"P2 begins"));
    puts("PASS dual receiver selection, order change, isolation, replug and handoff");

    session(true,false,false);
    for (int p=0;p<2;p++) {
        for (unsigned j=0;j<STEP_COUNT;j++) {
            assert(player==p && step==j);
            if (j==RECONNECT) {
                session(false,true,false);
            } else if (stick_step(j)) {
                unsigned axis=4+(j-FIRST_AXIS)/2;
                for (int down=1;down>=0;down--) {
                    Receiver *r=&ports[p];
                    u8 report[]={1,0,0,15,127,127,127,127,0,0};
                    if (down) report[axis]=(j-FIRST_AXIS)%2 ? 255 : 0;
                    memcpy(r->pending->data,report,10);
                    complete(10,r->pending);
                    poll_input(r);
                    session(false,false,false);
                }
            } else {
                tick(p==0,p==1);
                tick(0,0);
            }
        }
    }
    assert(step==STEP_COUNT && strstr(trace,"P2 complete"));
    puts("PASS two complete 30-step guides with optional replug skipped");
}
