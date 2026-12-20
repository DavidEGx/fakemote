#include <gccore.h>
#include <ogc/usb.h>
#include <ogc/lwp_watchdog.h>
#include <wiiuse/wpad.h>
#include <fat.h>
#include <sdcard/wiisd_io.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "probe.h"

#include "transport.h"
#include "guide.h"

#include "egc_feed.h"

static Feed feeds[2];

static void observe(int slot, u8 *data, u16 length)
{
    Feed *f=&feeds[slot];
    if (!data) {
        memset(f,0,sizeof(*f));
        return;
    }
    if (!f->callback && !feed_open(f)) return;
    u32 before=f->device.state.gamepad.buttons;
    if (!feed_input(f,data,length))
        log_event(&ports[slot],"EGC stopped after %u updates",f->updates);
    egc_input_state_t *state=&f->device.state;
    if (f->updates==1 || before!=state->gamepad.buttons)
        log_event(&ports[slot],"EGC #%u buttons=%08x axes=%d,%d,%d,%d",f->updates,
                  (unsigned)state->gamepad.buttons,state->gamepad.axes[0],state->gamepad.axes[1],
                  state->gamepad.axes[2],state->gamepad.axes[3]);
}

static void display_port(int slot, char *out, size_t capacity)
{
    static const char *names[]={"B","A","Y","X","-","HOME","+","L3","R3","L","R",
        "Up","Down","Left","Right","","ZR","ZL","R4","L4"};
    const egc_input_state_t *state=&feeds[slot].device.state;
    char keys[128]="";
    for (unsigned i=0;i<sizeof(names)/sizeof(names[0]);i++) {
        if (state->gamepad.buttons & (1u<<i)) {
            strcat(keys,names[i]);
            strcat(keys," ");
        }
    }
    snprintf(out,capacity,"    USB %d   %s   %s\n    %s\n    L %4d %4d     R %4d %4d\n",
             slot+1,ports[slot].status,feeds[slot].updates ? "EGC active" : "",
             keys[0] ? keys : "-",
             state->gamepad.axes[0]/256,state->gamepad.axes[1]/256,
             state->gamepad.axes[2]/256,state->gamepad.axes[3]/256);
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
    bool dashboard=true;
    for (int i=0;i<2;i++) ports[i].observe=observe;
    int usb=USB_Initialize();
    log_event(NULL,"v0.8 start IOS%u rev %u USB=%d",IOS_GetVersion(),IOS_GetRevision(),usb);
    unsigned next_scan=0, draw=0;
    u64 start=gettime();
    const char *saved="A = save log to SD     HOME = exit";
    for (;;) {
        now=ticks_to_millisecs(gettime()-start);
        WPAD_ScanPads();
        PAD_ScanPads();
        u32 keys=WPAD_ButtonsDown(0);
        if ((keys&WPAD_BUTTON_HOME) || (PAD_ButtonsDown(0)&PAD_BUTTON_START)) break;
        if (keys&WPAD_BUTTON_B) dashboard=!dashboard;
        if (keys&WPAD_BUTTON_A) {
            for (int i=0;i<2;i++) {
                Receiver *r=&ports[i];
                log_event(r,"EGC updates=%u",feeds[i].updates);
                log_event(r,"snapshot id=%d status=%s reports=%u valid=%u rc=%d %s",
                          r->fd,r->status,r->reports,r->valid,r->last_result,r->hex);
            }
            static bool mounted;
            mounted=mounted || fatMountSimple("sd",&__io_wiisd);
            FILE *file=mounted ? fopen(LOG_PATH,"w") : NULL;
            bool ok=file && fwrite(trace,1,used,file)==used;
            if (file && fclose(file)) ok=false;
            saved=ok ? "Saved usbtest.log   HOME exits" : "SD save failed   HOME exits";
        }
        if (usb>=0 && now>=next_scan) {
            scan();
            next_scan=now+250;
        }
        for (int i=0;i<2;i++) poll_input(&ports[i]);
        unsigned previous_step=step;
        if (!dashboard) session(keys&WPAD_BUTTON_2,keys&WPAD_BUTTON_1,keys&WPAD_BUTTON_PLUS);
        if (previous_step!=step) saved="A = save log to SD     HOME = exit";
        Receiver *r=&ports[active_slot()];
        if (now>=draw) {
            draw=now+100;
            char prompt[100], hint[100];
            if (first<0 && !single && (ports[0].fd==-1 || ports[1].fd==-1)) {
                snprintf(prompt,sizeof prompt,"Connect BOTH receivers. Turn both pads on.");
                snprintf(hint,sizeof hint,"2.4G mode. For one pad only, press Wii Remote +.");
            } else if (first<0) {
                snprintf(prompt,sizeof prompt,"Tap A on the 8BitDo you want as player 1.");
                snprintf(hint,sizeof hint,"Leave the other controller untouched.");
            } else if (step==STEP_COUNT) {
                snprintf(prompt,sizeof prompt,"TEST COMPLETE");
                snprintf(hint,sizeof hint,"Press A on the WII REMOTE to save the log.");
            } else if (step==RECONNECT && !removed) {
                snprintf(prompt,sizeof prompt,"Unplug ONLY player %d's receiver.",player+1);
                snprintf(hint,sizeof hint,"Wait for next prompt. Unsure? Press 1 to skip.");
            } else if (step==RECONNECT && (r->fd==-1 || !r->valid)) {
                snprintf(prompt,sizeof prompt,"Plug it back in. Tap A on the 8BitDo.");
                snprintf(hint,sizeof hint,"Turn the controller back on if needed.");
            } else if (r->fd==-1) {
                snprintf(prompt,sizeof prompt,"Reconnect player %d's receiver.",player+1);
                snprintf(hint,sizeof hint,"Keep the other receiver connected.");
            } else {
                snprintf(prompt,sizeof prompt,"%u / %u     %s  [ %s ]",step+1,
                         (unsigned)STEP_COUNT,held ? "RELEASE" : stick_step(step) ? "MOVE" : "PRESS",steps[step]);
                const char *help="Use the 8BitDo. Press once, then let go.";
                if (step==6 || step==7) help="Squeeze the trigger fully, then let go.";
                if (step==9) help="Tap the small + button, not the logo.";
                if (step==10) help="Tap the 8BitDo logo/power button briefly.";
                if (step==11 || step==12) help="Click the stick straight down.";
                if (held) help="Let go of all buttons and both triggers.";
                if (stick_step(step)) help=held ? "Let the stick spring back to center." :
                    "Move fully in that direction. Do not click.";
                if (step>=FIRST_EXTRA && step<RECONNECT && !held)
                    help="Tap alone. No response? Wii Remote 1 skips.";
                snprintf(hint,sizeof hint,"%s",help);
            }
            static char previous[1024];
            char screen[1024];
            snprintf(screen,sizeof screen,
                     "\n    Ultimate 2C   /   Dual test 0.8\n\n"
                     "    PLAYER %d     %s\n"
                     "    ================================================\n"
                     "       %s\n"
                     "    ================================================\n"
                     "    %s\n\n"
                     "    Wii Remote controls\n"
                     "    1 = skip this step     2 = start over\n"
                     "    %s\n\n"
                     "    USB 1   %-20s USB 2   %s\n    IOS%u   USB init %d\n",
                     player+1, now<warning_until ? "Other pad ignored" : "",
                     prompt,hint,saved,ports[0].status,ports[1].status,IOS_GetVersion(),usb);
            if (dashboard) {
                char left[256],right[256];
                display_port(0,left,sizeof left);
                display_port(1,right,sizeof right);
                snprintf(screen,sizeof screen,
                    "\n    Ultimate 2C 0.8   Classic button positions\n\n%s\n%s\n"
                    "    Test both controllers at once.\n    Wii Remote B = optional guide\n"
                    "    %s\n    IOS%u   USB init %d\n",
                    left,right,saved,IOS_GetVersion(),usb);
            }
            if (strcmp(previous,screen)) {
                strcpy(previous,screen);
                printf("\033[2J\033[H%s",screen);
                fflush(stdout);
            }
        }
        VIDEO_WaitVSync();
    }
    for (int i=0;i<2;i++) detach(&ports[i]);
    for (int j=0; j<60; j++) {
        bool waiting=false;
        for (int k=0;k<2;k++)
            for (int i=0;i<4;i++)
                waiting |= __atomic_load_n(&ports[k].pool[i].busy,__ATOMIC_ACQUIRE)!=0;
        if (!waiting) break;
        VIDEO_WaitVSync();
    }
    if (usb>=0) USB_Deinitialize();
    return 0;
}
