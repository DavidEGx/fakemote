#include "button_map.h"
#include "fake_wiimote.h"
#include "egc.h"
#include "profiles.h"
#include "syscalls.h"
#include <string.h>
#define KEY(name) BIT(EGC_GAMEPAD_BUTTON_##name)
#define BOTH (KEY(LEFT_STICK)|KEY(RIGHT_STICK))

static u8 disk[1024];
static int length=-1,pos,writes,on,off;
static const char *title;
static bool short_write;
void __os_sync_before_read(void *ptr,s32 n) { assert(!ptr && n==32); }
void Swi_Memcpy(void *dst,void *src,s32 n)
{
    assert(!src && n==32);
    memset(dst,0,n);
    if (title) {
        memcpy(dst,title,6);
        memcpy((u8 *)dst+24,"\x5d\x1c\x9e\xa3",4);
    }
}
s32 Swi_MLoad(u32 cmd,u32 a,u32 b,u32 c)
{
    assert(!a && !b && !c);
    if (cmd==128) assert(++on==off+1);
    else assert(cmd==129 && ++off==on);
    return 0;
}
s32 os_open(const char *file,s32 mode)
{
    if (!strcmp(file,"/dev/fs")) return 5;
    assert(!strcmp(file,"/shared2/fm2c.dat"));
    return length<0 ? -106 : 6;
}
s32 os_close(s32 fd) {return 0;}
s32 os_ioctl(s32 fd,s32 req,void *buf,s32 n,void *out,s32 size)
{
    assert(fd==5 && req==9 && n==76 && !strcmp((char *)buf+6,"/shared2/fm2c.dat"));
    length=0;
    return 0;
}
s32 os_read(s32 fd,void *buf,s32 n)
{
    assert(fd==6 && n==1024);
    memcpy(buf,disk,length);
    return length;
}
s32 os_seek(s32 fd,s32 offset,s32 mode)
{
    pos=mode==2 ? length : offset;
    return pos;
}
s32 os_write(s32 fd,void *buf,s32 n)
{
    assert(fd==6 && pos+n<=1024 && n==512);
    writes++;
    if (short_write) n=32;
    memcpy(disk+pos,buf,n);
    if (length<pos+n) length=pos+n;
    return n;
}
static void expect_light(int n)
{
    for (int i=0;i<1200;i++) input_devices_tick();
    assert(on==n && off==n);
    on=off=0;
}
static void send(egc_input_device_t *dev,input_device_t *pad,u32 keys)
{
    dev->state.gamepad.buttons=keys;
    input_device_report_input(pad);
}
static int boot(const char *id)
{
    title=id;
    input_devices_init();
    return profiles_default();
}
int main(void)
{
    assert(boot(NULL)==WIIMOTE_EXT_CLASSIC);
    profiles_save(0);
    expect_light(5);
    assert(!writes);
    assert(boot("RMCP01")==WIIMOTE_EXT_CLASSIC);
    assert(boot("RMGE01")==WIIMOTE_EXT_NUNCHUK);
    assert(boot("SMNP01")==WIIMOTE_EXT_NONE);
    assert(boot("RWLP01")==WIIMOTE_EXT_NONE);
    const egc_device_description_t desc={.vendor_id=0x2dc8,.product_id=0x301c};
    egc_input_device_t dev[2]={{.desc=&desc},{.desc=&desc}};
    fake_wiimote_t wm[2]={0};
    input_device_t *pad[2];
    for (int i=0;i<2;i++) {
        input_device_handle_added(&dev[i],NULL);
        pad[i]=input_device_get_unassigned();
        input_device_assign_wiimote(pad[i],&wm[i]);
        send(&dev[i],pad[i],0);
        expect_light(1);
    }
#define PRESS(k) send(dev,pad[0],k)
    PRESS(KEY(SOUTH)|KEY(EAST));
    assert(wm[0].buttons==(WIIMOTE_BUTTON_ONE|WIIMOTE_BUTTON_TWO));
    PRESS(0);
    PRESS(BOTH);
    assert(wm[0].new_extension==WIIMOTE_EXT_NONE);
    PRESS(KEY(LEFT_STICK));
    PRESS(BOTH);
    PRESS(0);
    assert(wm[0].new_extension==WIIMOTE_EXT_CLASSIC);
    expect_light(2);
    u32 dirs[]={KEY(DPAD_LEFT),KEY(DPAD_UP),KEY(DPAD_RIGHT)};
    u8 ext[]={WIIMOTE_EXT_NONE,WIIMOTE_EXT_CLASSIC,WIIMOTE_EXT_NUNCHUK};
    for (int i=0;i<3;i++) {
        PRESS(BOTH);
        PRESS(BOTH|dirs[i]);
        PRESS(dirs[i]);
        PRESS(0);
        assert(wm[0].new_extension==ext[i] && !wm[0].buttons);
        assert(wm[1].new_extension==WIIMOTE_EXT_NONE);
        expect_light(i+1);
    }
    PRESS(KEY(SOUTH)|KEY(EAST));
    assert(wm[0].buttons==(WIIMOTE_BUTTON_A|WIIMOTE_BUTTON_B));
    PRESS(0);
    for (int i=0;i<399;i++) PRESS(BOTH|KEY(DPAD_DOWN));
    PRESS(0);
    assert(!writes && wm[0].new_extension==WIIMOTE_EXT_NUNCHUK);
    for (int i=0;i<900;i++) PRESS(BOTH|KEY(DPAD_DOWN));
    PRESS(0);
    expect_light(4);
    assert(writes==1 && boot("RWLP01")==WIIMOTE_EXT_NUNCHUK);
    profiles_save(WIIMOTE_EXT_NUNCHUK);
    expect_light(4);
    assert(writes==1 && boot("RWLE01")==WIIMOTE_EXT_NONE);
    profiles_save(WIIMOTE_EXT_CLASSIC);
    expect_light(4);
    assert(boot("RWLE01")==WIIMOTE_EXT_CLASSIC);
    short_write=true;
    profiles_save(WIIMOTE_EXT_NONE);
    expect_light(5);
    assert(boot("RWLE01")==WIIMOTE_EXT_CLASSIC);
    assert(boot("RWLP01")==WIIMOTE_EXT_NUNCHUK);
    short_write=false;
    profiles_save(WIIMOTE_EXT_NONE);
    expect_light(4);
    assert(boot("RWLP01")==WIIMOTE_EXT_NONE);
    assert(boot("RWLE01")==WIIMOTE_EXT_CLASSIC);
    const egc_device_description_t sony={
        .vendor_id=0x054c,.product_id=0x05c4,
        .available_buttons=BOTH|KEY(LEFT_SHOULDER)|KEY(RIGHT_SHOULDER)
    };
    egc_input_device_t ds={.desc=&sony};
    input_device_handle_added(&ds,NULL);
    input_device_t *original=input_device_get_unassigned();
    assert(original);
    input_device_assign_wiimote(original,&wm[0]);
    send(&ds,original,KEY(LEFT_SHOULDER)|KEY(LEFT_STICK));
    assert(wm[0].new_extension==WIIMOTE_EXT_CLASSIC);
    send(&ds,original,0);
    send(&ds,original,KEY(LEFT_SHOULDER)|KEY(LEFT_STICK));
    assert(wm[0].new_extension==WIIMOTE_EXT_NUNCHUK);
    send(&ds,original,BOTH|KEY(DPAD_UP));
    assert(wm[0].new_extension==WIIMOTE_EXT_NUNCHUK);
    expect_light(0);
    puts("PASS original DualShock extension shortcut");
    puts("PASS game defaults, direct select, cycle, two pads, LED counts, save, reload and short write");
}
