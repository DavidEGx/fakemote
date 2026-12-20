#include "egc_feed.h"
#include "platform.h"
#include <string.h>

static const egc_usb_transfer_t *arm_read(egc_input_device_t *device, u8 ep, void *data,
                                          u16 length, egc_transfer_cb cb)
{
    (void)data;
    Feed *feed=(Feed *)device;
    if (feed->callback || ep!=0x84 || length!=64) return NULL;
    feed->read=(egc_usb_transfer_t){.device=device, .endpoint=ep, .bufsize=length,
                                    .transfer_type=EGC_USB_TRANSFER_INTERRUPT};
    feed->callback=cb;
    return &feed->read;
}

static int publish(egc_input_device_t *device, const egc_input_state_t *state)
{
    device->state=*state;
    ((Feed *)device)->updates++;
    return 0;
}

const egc_platform_backend_t _egc_platform_backend={
    .usb.intr_transfer_async=arm_read, .report_input=publish
};

bool feed_open(Feed *feed)
{
    memset(feed,0,sizeof(*feed));
    feed->device.connection=EGC_CONNECTION_USB;
    feed->device.driver=&ultimate2c_usb_device_driver;
    return feed->device.driver->init(&feed->device,0x2dc8,0x301c)==0;
}

bool feed_input(Feed *feed, u8 *bytes, u16 length)
{
    if (!feed->callback || length>feed->read.bufsize) return false;
    egc_transfer_cb cb=feed->callback;
    feed->callback=NULL;
    feed->read.data=bytes;
    feed->read.length=length;
    feed->read.status=EGC_USB_TRANSFER_STATUS_COMPLETED;
    cb(&feed->read);
    return feed->callback!=NULL;
}
