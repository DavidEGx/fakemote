#include "profiles.h"
#include "wiimote.h"
#include "syscalls.h"
#include "swi_mload.h"
#include <string.h>

#define PREF_PATH "/shared2/fm2c.dat"
#define MAGIC 0x32435031u
typedef struct {
    u32 magic, serial;
    struct { u8 id[6], mode; } game[71];
    u8 reserved[3];
    u32 check;
} Page;
_Static_assert(sizeof(Page)==512, "preference page size");
static Page pages[2] ATTRIBUTE_ALIGN(32);
static int current;
static u8 disc[32] ATTRIBUTE_ALIGN(32);
static bool identified;
static unsigned flashes, queued, ticks;
static bool lit;

static u32 checksum(const Page *p)
{
    u32 hash=2166136261u;
    for (unsigned i=0;i<sizeof(*p)-4;i++)
        hash=(hash^((const u8 *)p)[i])*16777619u;
    return hash;
}

static int digit(u8 c)
{
    if (c>='0' && c<='9') return c-'0';
    if (c>='A' && c<='Z') return c-'A'+10;
    return -1;
}

static u8 builtin(void)
{
    static const u8 table[]={
#include "game_defaults.inc"
    };
    if (disc[0]!='R' && disc[0]!='S') return WIIMOTE_EXT_CLASSIC;
    unsigned index=((disc[0]-'R')*36+digit(disc[1]))*36+digit(disc[2]);
    unsigned mode=(table[index/4] >> (2*(index%4)))&3;
    return mode==3 ? WIIMOTE_EXT_CLASSIC : mode;
}

static int entry(void)
{
    int free_slot=-1;
    for (int i=0;i<71;i++) {
        if (!pages[current].game[i].id[0]) free_slot=i;
        else if (!memcmp(pages[current].game[i].id,disc,6)) return i;
    }
    return free_slot;
}

static void read_game(void)
{
    // Only invalidate the header cache line. The mload uncached copy
    // helper can invalidate more than the requested byte count.
    os_sync_before_read((void *)0,sizeof disc);
    Swi_Memcpy(disc,(void *)0,sizeof disc);
    if (memcmp(disc+24,"\x5d\x1c\x9e\xa3",4)) return;
    for (int i=0;i<6;i++) if (digit(disc[i])<0) return;
    identified=true;
}

void profiles_init(void)
{
    if (lit) Swi_LedOff();
    flashes=queued=ticks=0;
    lit=identified=false;
    current=0;
    memset(pages,0,sizeof pages);
    memset(disc,0,sizeof disc);
    int fd=os_open(PREF_PATH,IOS_OPEN_READ);
    if (fd<0) return;
    int n=os_read(fd,pages,sizeof pages);
    os_close(fd);
    for (int i=0;i<2;i++) {
        if (n<(i+1)*512 || pages[i].magic!=MAGIC || pages[i].check!=checksum(&pages[i]))
            memset(&pages[i],0,sizeof(Page));
    }
    if (pages[1].serial>pages[0].serial) current=1;
}

u8 profiles_default(void)
{
    if (!identified) read_game();
    if (!identified) return WIIMOTE_EXT_CLASSIC;
    int i=entry();
    if (i>=0 && pages[current].game[i].id[0] && pages[current].game[i].mode<=2)
        return pages[current].game[i].mode;
    return builtin();
}

// d2x owns the GPIO operation. The 200 Hz input timer only schedules edges.
static void flash(unsigned count)
{
    if (flashes || ticks) queued=count;
    else flashes=count;
}

void profiles_show(u8 mode)
{
    flash(mode==WIIMOTE_EXT_NONE ? 1 : mode==WIIMOTE_EXT_CLASSIC ? 2 : 3);
}

void profiles_tick(void)
{
    if (ticks && --ticks) return;
    if (lit) {
        Swi_LedOff();
        lit=false;
        ticks=--flashes ? 34 : 110;
    } else {
        if (!flashes) {
            flashes=queued;
            queued=0;
        }
        if (!flashes) return;
        Swi_LedOn();
        lit=true;
        ticks=42;
    }
}

static int open_prefs(void)
{
    int fd=os_open(PREF_PATH,IOS_OPEN_RW);
    if (fd>=0 || (fd!=-106 && fd!=IOS_ENOENT)) return fd;
    static struct {
        u32 owner;
        u16 group;
        char path[64];
        u8 user_perm, group_perm, other_perm, attributes;
    } attr ATTRIBUTE_ALIGN(32)={.path=PREF_PATH,.user_perm=3};
    int fs=os_open("/dev/fs",0);
    if (fs<0) return fs;
    int rc=os_ioctl(fs,9,&attr,sizeof attr,NULL,0); // ISFS_CreateFile
    os_close(fs);
    return rc<0 ? rc : os_open(PREF_PATH,IOS_OPEN_RW);
}

void profiles_save(u8 mode)
{
    if (!identified) read_game();
    int i=entry();
    if (!identified || mode>2) goto failed;
    bool reset=mode==builtin();
    if (reset && (i<0 || !pages[current].game[i].id[0])) {
        flash(4);
        return;
    }
    if (i<0) goto failed;
    Page *old=&pages[current];
    if (old->game[i].id[0] && old->game[i].mode==mode) {
        flash(4);
        return;
    }
    // Alternate snapshots so a short write leaves the previous copy intact.
    int next=old->serial ? 1-current : 0;
    Page *p=&pages[next];
    Page *scratch=old->serial ? p : &pages[1];
    memcpy(scratch,old,sizeof(Page));
    scratch->magic=MAGIC;
    scratch->serial++;
    if (reset) memset(&scratch->game[i],0,sizeof scratch->game[i]);
    else {
        memcpy(scratch->game[i].id,disc,6);
        scratch->game[i].mode=mode;
    }
    scratch->check=checksum(scratch);
    int fd=open_prefs();
    if (fd<0) goto failed;
    int length=os_seek(fd,0,2);
    bool ok=length>=0 && length<=1024 && (old->serial ? length>=(current+1)*512 : !length) &&
            os_seek(fd,next*512,0)==next*512 && os_write(fd,scratch,512)==512;
    if (os_close(fd)<0 || !ok) goto failed;
    if (p!=scratch) memcpy(p,scratch,sizeof(Page));
    current=next;
    flash(4);
    return;
failed:
    flash(5);
}
