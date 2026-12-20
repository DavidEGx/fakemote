#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "ultimate2c.h"

typedef struct {
    uint16_t buttons;
    uint8_t hat;
    uint8_t lt, rt;
    int16_t axis[4];
} Pad;

static inline bool candidate(unsigned vid, unsigned pid, unsigned cls, unsigned sub,
                             unsigned protocol, unsigned alt, unsigned ep,
                             unsigned attributes, unsigned size)
{
    return vid == 0x2dc8 && pid == 0x310a && cls == 255 && sub == 0x5d &&
           protocol == 1 && !alt && ep >= 0x81 && ep <= 0x8f &&
           (attributes & 3) == 3 && size >= 20 && size <= 64;
}

// Only the standard 20-byte state frame, possibly padded by the transport.
static inline bool decode(Pad *out, const uint8_t *p, size_t n)
{
    if (!out || !p || n < 20 || n > 64 || p[0] || p[1] != 20)
        return false;
    out->buttons = p[2] | ((p[3] & 0xf7) << 8);
    out->lt = p[4];
    out->rt = p[5];
    for (int i = 0; i < 4; i++) {
        int raw = p[6 + 2*i] | (p[7 + 2*i] << 8);
        out->axis[i] = raw >= 32768 ? raw - 65536 : raw;
    }
    return true;
}

// 301C active gamepad, report 1. Preserve HID numbering until calibrated.
// Sticks are raw unsigned values. Trigger slots follow descriptor order.
static inline bool decode_301c(Pad *out, const uint8_t *p, size_t n)
{
    ultimate2c_report report;
    if (!out || !ultimate2c_decode(&report,p,n)) return false;
    *out = (Pad){
        .buttons=report.buttons, .hat=report.hat,
        .axis={report.axis[0],report.axis[1],report.axis[2],report.axis[3]},
        .lt=report.triggers[0], .rt=report.triggers[1]
    };
    return true;
}
