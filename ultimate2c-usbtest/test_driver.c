#include "egc_feed.h"
#include <stdio.h>
#include <string.h>
#define BUTTON(x) (1u << EGC_GAMEPAD_BUTTON_##x)

int main(int argc, char **argv)
{
    Feed feed[2];
    assert(feed_open(&feed[0]) && feed_open(&feed[1]));
    assert(!ultimate2c_id(0x2dc8,0x310a) && !ultimate2c_id(0x054c,0x301c));
    assert(!ultimate2c_gamepad((u8[]){6,0xa0,255,9,1,161,1,133},8));
    assert(ultimate2c_gamepad((u8[]){5,1,9,5,161,1,133,1},8));
    const u32 expected[]={BUTTON(SOUTH),BUTTON(EAST),BUTTON(LEFT_PADDLE2),BUTTON(WEST),
        BUTTON(NORTH),BUTTON(RIGHT_PADDLE2),BUTTON(LEFT_SHOULDER),BUTTON(RIGHT_SHOULDER),
        BUTTON(LEFT_PADDLE1),BUTTON(RIGHT_PADDLE1),BUTTON(BACK),BUTTON(START),
        BUTTON(GUIDE),BUTTON(LEFT_STICK),BUTTON(RIGHT_STICK)};
    u8 p[]={1,0,0,15,127,127,127,127,0,0};
    for (unsigned i=0;i<15;i++) {
        p[1]=(1u<<i)&255;
        p[2]=(1u<<i)>>8;
        assert(feed_input(feed,p,10));
        assert(feed->device.state.gamepad.buttons==expected[i]);
        assert(!feed[1].updates);
    }
    p[1]=p[2]=0;
    p[3]=7;
    p[4]=p[5]=0;
    p[6]=p[7]=255;
    assert(feed_input(feed,p,10));
    assert(feed->device.state.gamepad.buttons==(BUTTON(DPAD_UP)|BUTTON(DPAD_LEFT)));
    assert(feed->device.state.gamepad.axes[0]==-32768 && feed->device.state.gamepad.axes[1]==32767);
    assert(feed->device.state.gamepad.axes[2]==32767 && feed->device.state.gamepad.axes[3]==-32768);
    assert(feed_input(feed,p,9) && !feed->device.state.gamepad.buttons);
    assert(!feed->device.state.gamepad.axes[0]);
    assert(feed->device.driver->init(&feed->device,0x2dc8,0x301c)==0);
    puts("PASS EGC mapping, endpoints, resume, neutral on short frame, two devices");
    if (argc==2) {
        FILE *f=fopen(argv[1],"r");
        assert(f);
        char line[512];
        unsigned count[2]={0};
        while (fgets(line,sizeof line,f)) {
            int slot;
            char *s=strstr(line,"len=10 ");
            if (!s || sscanf(line,"%*u USB%d",&slot)!=1) continue;
            assert(slot==1 || slot==2);
            for (int i=0;i<10;i++) assert(sscanf(s+7+3*i,"%hhx",&p[i])==1);
            ultimate2c_report report;
            assert(ultimate2c_decode(&report,p,10));
            assert(feed_input(&feed[slot-1],p,10));
            count[slot-1]++;
        }
        fclose(f);
        assert(count[0] && count[1]);
        printf("PASS dual log replay USB1=%u USB2=%u\n",count[0],count[1]);
    }
}
