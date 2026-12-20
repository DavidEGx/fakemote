#pragma once
#include "driver_api.h"
#include "ultimate2c.h"

/* One queued EGC read per port. libogc owns the actual DMA buffers. */
typedef struct {
    egc_input_device_t device;
    egc_usb_transfer_t read;
    egc_transfer_cb callback;
    unsigned updates;
} Feed;

bool feed_open(Feed *feed);
bool feed_input(Feed *feed, u8 *bytes, u16 length);
