#include "probe.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    Pad s = {.buttons = 42};
    uint8_t packet[64] = {0,20,0xff,0xff,0,255,0,0,0,128,255,127,255,255};
    assert(!decode(NULL,packet,20) && !decode(&s,NULL,20));
    for (int i=0; i<20; i++) {
        uint8_t *short_buf = malloc(i+1);
        memcpy(short_buf,packet,i);
        assert(!decode(&s,short_buf,i));
        free(short_buf);
    }
    packet[0]=1;
    assert(!decode(&s,packet,20));
    packet[0]=0;
    packet[1]=14;
    assert(!decode(&s,packet,20) && s.buttons==42);
    packet[1]=20;
    assert(decode(&s,packet,32) && s.buttons==0xf7ff);
    assert(!s.axis[0] && s.axis[1]==-32768 && s.axis[2]==32767 && s.axis[3]==-1);
    for (unsigned i=0; i<256; i++) {
        unsigned bit = i<16 ? 1u<<i : 0;
        packet[2]=bit;
        packet[3]=bit>>8;
        packet[4]=i;
        packet[5]=255-i;
        assert(decode(&s,packet,20) && s.buttons==(bit&0xf7ff));
        assert(s.lt==i && s.rt==255-i);
    }
    for (unsigned i=0; i<10000; i++) {
        size_t n=rand()%65;
        for (size_t j=0; j<n; j++) packet[j]=rand();
        assert(decode(&s,packet,n)==(n>=20 && packet[0]==0 && packet[1]==20));
    }
    assert(candidate(0x2dc8,0x310a,255,93,1,0,0x84,3,32));
    assert(!candidate(0x2dc8,0x301c,255,93,1,0,0x84,3,32));
    assert(!candidate(0x2dc8,0x310a,255,93,129,0,0x84,3,32));
    assert(!candidate(0x2dc8,0x310a,255,93,1,0,4,3,32));
    assert(!candidate(0x2dc8,0x310a,255,93,1,0,0x81,2,32));
    puts("PASS synthetic reports, 10000 random packets and endpoint filters");
}
