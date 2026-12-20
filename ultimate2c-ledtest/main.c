#include <gccore.h>
#include <ogc/usb.h>
#include <ogc/lwp_watchdog.h>
#include <wiiuse/wpad.h>
#include <fat.h>
#include <sdcard/wiisd_io.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "../ultimate2c-usbtest/probe.h"
static const u8 active[] = {
    0x05, 0x01, 0x09, 0x05, 0xa1, 0x01, 0x85, 0x01, 0x15, 0x00, 0x25, 0x01, 0x35, 0x00, 0x45, 0x01, 0x75, 0x01, 0x95, 0x0f, 0x05, 0x09, 0x19, 0x01,
    0x29, 0x0f, 0x81, 0x02, 0x95, 0x01, 0x81, 0x01, 0x05, 0x01, 0x25, 0x07, 0x46, 0x3b, 0x01, 0x75, 0x04, 0x95, 0x01, 0x65, 0x14, 0x09, 0x39, 0x81,
    0x42, 0x65, 0x00, 0x95, 0x01, 0x81, 0x01, 0x26, 0xff, 0x00, 0x46, 0xff, 0x00, 0x09, 0x30, 0x09, 0x31, 0x09, 0x32, 0x09, 0x35, 0x75, 0x08, 0x95,
    0x04, 0x81, 0x02, 0x05, 0x02, 0x15, 0x00, 0x26, 0xff, 0x00, 0x09, 0xc4, 0x09, 0xc5, 0x95, 0x02, 0x75, 0x08, 0x81, 0x02, 0x05, 0x08, 0x09, 0x43,
    0x15, 0x00, 0x26, 0xff, 0x00, 0x35, 0x00, 0x46, 0xff, 0x00, 0x75, 0x08, 0x95, 0x02, 0x91, 0x82, 0x09, 0x44, 0x91, 0x82, 0x09, 0x45, 0x91, 0x82,
    0x09, 0x46, 0x91, 0x82, 0x85, 0x02, 0x09, 0x02, 0x75, 0x08, 0x95, 0x3f, 0x81, 0x03, 0x85, 0x81, 0x09, 0x03, 0x75, 0x08, 0x95, 0x3f, 0x91, 0x83,
};
#define LED_DESCRIPTOR active
#include "../ultimate2c-usbtest/transport.h"

static Transfer io;
static u8 baseline[9];
static const u8 timing[9]={1,200,200,200,200,160,160,160,160};
enum Phase { IDLE, READ_BACK, WRITE, WATCH, RESTORE, FAILED };
static enum Phase phase;
static unsigned since;
static bool control, write_ok;
static const char *status="Ready";
static const char *seen[2]={"-","-"};
static Receiver *target;
static int handle;
static unsigned opened;

static bool eligible(Receiver *r)
{
    return r->fd>=32 && r->valid && r->led_port && r->ep==0x84 && r->size==64;
}

static void submit(enum Phase next)
{
    phase=next;
    since=now;
    io.busy=1;
    int rc;
    if (next==READ_BACK) {
        memset(io.data,0,sizeof io.data);
        rc=USB_ReadCtrlMsgAsync(handle,0xa1,1,0x0201,0,9,io.data,complete,&io);
    } else {
        memcpy(io.data,next==WRITE ? timing : baseline,9);
        rc=control ? USB_WriteCtrlMsgAsync(handle,0x21,9,0x0201,0,9,io.data,complete,&io)
                   : USB_WriteIntrMsgAsync(handle,5,9,io.data,complete,&io);
    }
    log_event(target,"phase %d submit=%d",next,rc);
    if (rc<0) complete(rc,&io);
}

static void advance(bool exiting)
{
    if (phase==IDLE || phase==FAILED) return;
    if (!eligible(target) || target->fd!=handle || target->opened!=opened) {
        phase=FAILED;
        status="Connection lost. Restart test.";
    } else if (phase==WATCH) {
        if (exiting || now-since>=3000) submit(RESTORE);
        return;
    } else if (__atomic_load_n(&io.busy,__ATOMIC_ACQUIRE)) {
        if (now-since<2000) return;
        log_event(target,"timeout phase=%d",phase);
        if (phase!=READ_BACK && !control) USB_ClearHalt(handle,5);
        phase=FAILED;
        status="USB timeout. Restart test.";
    } else {
        int n=io.result;
        log_event(target,"phase %d result=%d",phase,n);
        if (phase==READ_BACK) {
            memset(baseline,0,9);
            baseline[0]=1;
            if ((n==17 || n==9) && io.data[0]==1) memcpy(baseline,io.data,9);
            else log_event(target,"no baseline, will zero timing fields");
            if (exiting) phase=IDLE;
            else submit(WRITE);
            return;
        }
        if (phase==WRITE) {
            write_ok=n>=0;
            status=!write_ok ? "Write failed" : "Watch controller and receiver now";
            phase=WATCH;
            since=now;
            if (n<0) submit(RESTORE);
        } else {
            phase=IDLE;
            if (n<0) status="Reset failed. Reconnect receiver.";
            else if (write_ok)
                status="Did the controller LED change?";
        }
    }
    log_event(target,"%s",status);
}

int main(void)
{
    VIDEO_Init();
    GXRModeObj *mode=VIDEO_GetPreferredMode(NULL);
    void *xfb=MEM_K0_TO_K1(SYS_AllocateFramebuffer(mode));
    console_init(xfb,20,20,mode->fbWidth,mode->xfbHeight,mode->fbWidth*2);
    VIDEO_Configure(mode);
    VIDEO_SetNextFramebuffer(xfb);
    VIDEO_SetBlack(false);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    PAD_Init();
    WPAD_Init();
    int usb=USB_Initialize();
    log_event(NULL,"LED 0.1 IOS%u init=%d",IOS_GetVersion(),usb);
    u64 start=gettime();
    unsigned scan_at=0;
    bool exiting=false;
    char previous[768]="";
    for (;;) {
        now=ticks_to_millisecs(gettime()-start);
        WPAD_ScanPads();
        PAD_ScanPads();
        u32 keys=WPAD_ButtonsDown(0);
        if ((keys&WPAD_BUTTON_HOME) || (PAD_ButtonsDown(0)&PAD_BUTTON_START)) exiting=true;
        if (usb>=0 && now>=scan_at) {
            scan();
            scan_at=now+250;
        }
        for (int i=0;i<2;i++) poll_input(&ports[i]);
        Receiver *r=ports[0].fd==-1 ? ports+1 : ports;
        bool two=ports[0].fd!=-1 && ports[1].fd!=-1;
        if (!exiting && phase==IDLE && !two && eligible(r) && (keys&(WPAD_BUTTON_A|WPAD_BUTTON_B))) {
            target=r;
            handle=r->fd;
            opened=r->opened;
            control=!!(keys&WPAD_BUTTON_B);
            seen[control]="pending";
            log_event(r,"test %s",control?"control":"interrupt");
            submit(READ_BACK);
        }
        advance(exiting);
        if (exiting && (phase==IDLE || phase==FAILED)) break;
        if (target && phase==IDLE && (keys&(WPAD_BUTTON_1|WPAD_BUTTON_2))) {
            seen[control]=(keys&WPAD_BUTTON_1)?"changed":"no change";
            log_event(target,"observed %s %s",control?"control":"interrupt",seen[control]);
            status="Recorded";
        }
        const char *message=phase==FAILED ? status :
            phase==RESTORE ? "Resetting timing..." :
            phase==WATCH ? status : phase!=IDLE ? "Starting..." :
            two ? "Use only one receiver" : eligible(r) ? status :
            r->valid ? "Unsupported receiver descriptor" : "Pair one pad and tap a button on it";
        char screen[768];
        snprintf(screen,sizeof screen,
            "\n    Ultimate 2C    /    LED test    /    IOS%u\n\n"
            "    ============================================\n"
            "    %s\n"
            "    ============================================\n\n"
            "    Wii Remote controls\n\n"
            "    A   Test interrupt OUT     %s\n"
            "    B   Test HID control       %s\n\n"
            "    Watch the Home light for 3 seconds.\n"
            "    After each test, record what you saw.\n\n"
            "    1   Light changed      2   No change\n\n"
            "    HOME   Save ledtest.log and exit\n",
            IOS_GetVersion(),message,seen[0],seen[1]);
        if (strcmp(previous,screen)) {
            strcpy(previous,screen);
            printf("\033[2J\033[H%s",screen);
            fflush(stdout);
        }
        VIDEO_WaitVSync();
    }
    for (int i=0;i<2;i++) detach(&ports[i]);
    for (int j=0; j<60; j++) {
        bool waiting=__atomic_load_n(&io.busy,__ATOMIC_ACQUIRE);
        for (int k=0;k<2;k++)
            for (int i=0;i<4;i++)
                waiting |= __atomic_load_n(&ports[k].pool[i].busy,__ATOMIC_ACQUIRE)!=0;
        if (!waiting) break;
        VIDEO_WaitVSync();
    }
    if (usb>=0) USB_Deinitialize();
    FILE *f=fatMountSimple("sd",&__io_wiisd) ? fopen("sd:/apps/ultimate2c-ledtest/ledtest.log","w") : NULL;
    bool saved=f && fwrite(trace,1,used,f)==used;
    if (f && fclose(f)) saved=false;
    printf("\033[2J\033[H\n    %s\n",saved?"Saved ledtest.log":"SD save failed");
    fflush(stdout);
    for (int i=0;i<90;i++) VIDEO_WaitVSync();
    return 0;
}
