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
static unsigned frame;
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

static bool inspect(void)
{
    static signed_blob blob[(MAX_SIGNED_TMD_SIZE+31)/4] ATTRIBUTE_ALIGN(32);
    static u32 size ATTRIBUTE_ALIGN(32);
    const u64 title=0x1000000fcULL;
    int rc=ES_GetStoredTMDSize(title,&size);
    note("IOS252 metadata size rc=%d bytes=%u",rc,(unsigned)size);
    if (rc<0 || size<sizeof(tmd)+sizeof(sig_rsa2048) || size>sizeof blob) return false;
    rc=ES_GetStoredTMD(title,blob,size);
    if (rc<0 || SIGNATURE_SIZE(blob)!=sizeof(sig_rsa2048)) {
        note("Unable to read expected TMD format, rc=%d",rc);
        return false;
    }
    const tmd *info=SIGNATURE_PAYLOAD(blob);
    if (info->title_id!=title || info->num_contents>MAX_NUM_TMD_CONTENTS ||
        SIGNED_TMD_SIZE(blob)>size) return false;
    note("IOS252 rev %u, %u contents",info->title_version,info->num_contents);
    // Compare the installed content record to the exact packaged module.
    const u8 expected[]={0x2e,0x19,0x46,0xec,0xb8,0xb9,0x65,0x4f,0x7e,0x7a,
                         0xf0,0x21,0x9b,0x49,0x16,0x0e,0xa6,0x0f,0xfa,0x2d};
    // d2x addModule zero-pads to a 32-byte boundary before recording it.
    const u8 padded[]={0x1b,0x70,0xa1,0xb3,0x46,0x26,0x56,0xbc,0x31,0xc0,
                       0x2a,0x23,0xc0,0x09,0x23,0x20,0x17,0xf0,0x65,0xa9};
    bool found=false;
    for (int i=0;i<info->num_contents;i++) {
        const tmd_content *c=&info->contents[i];
        if ((c->size==31484 && !memcmp(c->hash,expected,sizeof expected)) ||
            (c->size==31488 && !memcmp(c->hash,padded,sizeof padded))) {
            note("FAKEMOTE 2C metadata matched at index %u",c->index);
            found=true;
        } else if (c->cid==0x1e || c->size==31484 || i==info->num_contents-1) {
            note("Other content index %u id %x bytes %u",c->index,(unsigned)c->cid,(unsigned)c->size);
        }
    }
    return found;
}

static void save(void)
{
    if (!fatMountSimple("sd",&__io_wiisd)) {
        puts("SD mount failed. Photograph the screen.");
        return;
    }
    FILE *f=fopen("sd:/apps/ios252-check/result.log","w");
    bool ok=f && fwrite(logbuf,1,used,f)==used;
    if (f && fclose(f)) ok=false;
    fatUnmount("sd:");
    puts(ok ? "Saved apps/ios252-check/result.log" : "SD write failed");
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
    bool matched=inspect();
    if (!matched) note("No exact metadata match. IOS252 will not be loaded.");
    printf("\033[2J\033[H%s",logbuf);
    if (matched) puts("Wii Remote A: test IOS252 for this session");
    puts("HOME or console RESET: save and exit");
    WPAD_Init();
    bool run=false;
    while (!quit) {
        WPAD_ScanPads();
        u32 keys=WPAD_ButtonsDown(0);
        if (keys&WPAD_BUTTON_HOME) break;
        if (matched && (keys&WPAD_BUTTON_A)) { run=true; break; }
        VIDEO_WaitVSync();
    }
    if (run) {
        note("Requested IOS252 test. If this is the last line, the final log was not saved.");
        save();
        puts("Loading IOS252. Reconnect Wii Remote if needed.");
        fflush(stdout);
        WPAD_Shutdown();
        int rc=IOS_ReloadIOS(252);
        int actual=IOS_GetVersion();
        note("Reload rc=%d active IOS%d rev %d",rc,actual,IOS_GetRevision());
        printf("Reload rc=%d active IOS%d\n",rc,actual);
        fflush(stdout);
        SYS_SetResetCallback(reset);
        int init=WPAD_Init();
        note("WPAD_Init %d",init);
        int prev[4]={-100,-100,-100,-100};
        u32 masks[4]={0};
        unsigned changes[4]={0};
        bool classic[4]={false};
        for (frame=0;!quit && frame<3600;frame++) {
            WPAD_ScanPads();
            bool draw=frame%15==0;
            if (draw) printf("\033[2J\033[HFAKEMOTE matched   IOS%d   WPAD %d\n"
                             "Turn on one 8BitDo. Press buttons and move sticks.\n"
                             "HOME or console RESET saves and exits.\n\n",actual,init);
            for (int i=0;i<4;i++) {
                u32 ext=0;
                int probe=WPAD_Probe(i,&ext);
                int type=probe<0 ? probe : (int)ext;
                u32 mask=probe<0 ? 0 : WPAD_ButtonsHeld(i);
                if (type!=prev[i] || mask!=masks[i]) {
                    note("frame %u P%d type=%d held=%08x",frame,i+1,type,(unsigned)mask);
                    if (mask!=masks[i]) changes[i]++;
                    prev[i]=type;
                    masks[i]=mask;
                }
                if (type==WPAD_EXP_CLASSIC) classic[i]=true;
                if (draw) printf("P%d %-12s %08x  changes %u\n",i+1,
                    type<0 ? "disconnected" : type==WPAD_EXP_CLASSIC ? "CLASSIC" :
                    type==WPAD_EXP_NUNCHUK ? "Nunchuk" : type==0 ? "Remote" : "Other",
                    (unsigned)mask,changes[i]);
                if (mask&WPAD_BUTTON_HOME) quit=true;
            }
            VIDEO_WaitVSync();
        }
        for (int i=0;i<4;i++) note("P%d Classic seen=%d changes=%u",i+1,classic[i],changes[i]);
        WPAD_Shutdown();
        if (original>0 && original!=252) {
            int restored=IOS_ReloadIOS(original);
            note("Restore rc=%d active IOS%d",restored,IOS_GetVersion());
        }
    } else WPAD_Shutdown();
    save();
    for (int i=0;i<100;i++) VIDEO_WaitVSync();
    return 0;
}
