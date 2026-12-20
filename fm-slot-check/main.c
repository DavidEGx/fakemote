#include <gccore.h>
#include <ogc/es.h>
#include <ogc/ios.h>
#include <wiiuse/wpad.h>
#include <fat.h>
#include <sdcard/wiisd_io.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

static char logbuf[32768];
static size_t used;
static volatile bool quit;
static void reset(u32 irq, void *ctx)
{
    (void)irq;
    (void)ctx;
    quit=true;
}

static void note(const char *fmt,...)
{
    if (sizeof logbuf-used<200) return;
    va_list ap;
    va_start(ap,fmt);
    int n=vsnprintf(logbuf+used,190,fmt,ap);
    va_end(ap);
    if (n>0 && n<190) {
        used+=n;
        logbuf[used++]='\n';
        logbuf[used]=0;
    }
}

static bool inspect(unsigned slot)
{
    static signed_blob blob[(MAX_SIGNED_TMD_SIZE+31)/4] ATTRIBUTE_ALIGN(32);
    static u32 size ATTRIBUTE_ALIGN(32);
    const u64 title=0x100000000ULL | slot;
    int rc=ES_GetStoredTMDSize(title,&size);
    if (rc<0) note("IOS%u unavailable (%d)",slot,rc);
    if (rc<0 || size<sizeof(tmd)+sizeof(sig_rsa2048) || size>sizeof blob) return false;
    rc=ES_GetStoredTMD(title,blob,size);
    if (rc<0 || SIGNATURE_SIZE(blob)!=sizeof(sig_rsa2048)) {
        note("Unable to read expected TMD format, rc=%d",rc);
        return false;
    }
    const tmd *info=SIGNATURE_PAYLOAD(blob);
    if (info->title_id!=title || info->num_contents>MAX_NUM_TMD_CONTENTS ||
        SIGNED_TMD_SIZE(blob)>size) return false;

    static const struct { const char *label; unsigned size; u8 hash[20]; } builds[]={
#include "builds.h"
    };
    for (int i=0;i<info->num_contents;i++) {
        const tmd_content *c=&info->contents[i];
        for (unsigned j=0;j<sizeof builds/sizeof *builds;j++) {
            if (c->size==builds[j].size && !memcmp(c->hash,builds[j].hash,20)) {
                note("IOS%u   %s",slot,builds[j].label);
                return true;
            }
        }
    }
    note("IOS%u   No known build (rev %u)",slot,info->title_version);
    return false;
}

static void save(void)
{
    if (!fatMountSimple("sd",&__io_wiisd)) {
        puts("SD mount failed. Photograph the screen.");
        return;
    }
    FILE *f=fopen("sd:/apps/fm-slot-check/result.log","w");
    bool ok=f && fwrite(logbuf,1,used,f)==used;
    if (f && fclose(f)) ok=false;
    fatUnmount("sd:");
    puts(ok ? "Saved apps/fm-slot-check/result.log" : "SD write failed");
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
    SYS_SetResetCallback(reset);
    int original=IOS_GetVersion();
    note("FAKEMOTE check, starting IOS%d",original);
    for (unsigned slot=251;slot<=253;slot++) {
        size_t before=used;
        inspect(slot);
        if (used==before) note("IOS%u   Cannot identify metadata",slot);
    }
    printf("\n%s\n",logbuf);
    save();
    puts("HOME or RESET to exit");
    fflush(stdout);
    WPAD_Init();
    while (!quit) {
        WPAD_ScanPads();
        if (WPAD_ButtonsDown(0)&WPAD_BUTTON_HOME) break;
        VIDEO_WaitVSync();
    }
    return 0;
}
