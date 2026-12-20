#include "button_map.h"
#include "fake_wiimote.h"
#include "egc.h"

int main(void)
{
    const egc_device_description_t desc = {
        .vendor_id = 0x2dc8, .product_id = 0x301c,
        .available_buttons = BIT(EGC_GAMEPAD_BUTTON_RIGHT_STICK) |
            BIT(EGC_GAMEPAD_BUTTON_RIGHT_SHOULDER) | BIT(EGC_GAMEPAD_BUTTON_LEFT_STICK) |
            BIT(EGC_GAMEPAD_BUTTON_LEFT_SHOULDER)
    };
    egc_input_device_t dev = {.desc=&desc};
    fake_wiimote_t wm = {.reporting_mode=INPUT_REPORT_ID_BTN_IR_EXP};
    wm.ir_regs.mode = IR_MODE_BASIC;
    input_devices_init();
    input_device_handle_added(&dev, NULL);
    input_device_t *input = input_device_get_unassigned();
    assert(input);
    input_device_assign_wiimote(input, &wm);
    assert(input_device_report_input(input));
    struct ir_dot_t center = wm.ir_dots[0];
    assert(center.x == IR_DOT_CENTER_MAX_X + IR_DOT_CENTER_MIN_X - IR_CENTER_X - IR_HORIZONTAL_OFFSET);
    dev.state.gamepad.axes[EGC_GAMEPAD_AXIS_RIGHTX] = 32767;
    for (int i=0; i<10; i++) {
        wm.input_dirty=false;
        assert(input_device_report_input(input) && wm.input_dirty);
    }
    struct ir_dot_t moved = wm.ir_dots[0];
    assert(moved.x < center.x && center.x-moved.x <= 80 && moved.y == center.y);
    for (int i=0; i<500; i++) {
        dev.state.gamepad.axes[EGC_GAMEPAD_AXIS_RIGHTX] = i%2 ? -3500 : 0;
        dev.state.gamepad.axes[EGC_GAMEPAD_AXIS_RIGHTY] = i%2 ? 4096 : 0;
        assert(input_device_report_input(input));
        assert(wm.ir_dots[0].x==moved.x && wm.ir_dots[0].y==moved.y);
    }
    dev.state.gamepad.buttons=BIT(EGC_GAMEPAD_BUTTON_RIGHT_PADDLE2);
    assert(input_device_report_input(input) && wm.buttons==WIIMOTE_BUTTON_A);
    dev.state.gamepad.buttons=BIT(EGC_GAMEPAD_BUTTON_LEFT_PADDLE2);
    assert(input_device_report_input(input) && wm.buttons==WIIMOTE_BUTTON_B);
    dev.state.gamepad.buttons=0;
    for (int direction=-1; direction<=1; direction+=2) {
        dev.state.gamepad.axes[EGC_GAMEPAD_AXIS_RIGHTX]=direction==-1 ? -32768 : 32767;
        for (int i=0;i<200;i++) assert(input_device_report_input(input));
        assert(wm.ir_dots[0].x==(direction==-1 ? IR_DOT_CENTER_MAX_X : IR_DOT_CENTER_MIN_X)-IR_HORIZONTAL_OFFSET);
    }
    dev.state.gamepad.axes[EGC_GAMEPAD_AXIS_RIGHTX]=0;
    for (int i=0; i<4; i++) {
        dev.state.gamepad.buttons=BIT(EGC_GAMEPAD_BUTTON_RIGHT_STICK)|BIT(EGC_GAMEPAD_BUTTON_RIGHT_SHOULDER);
        assert(input_device_report_input(input));
        dev.state.gamepad.buttons=0;
        assert(input_device_report_input(input));
        assert(wm.ir_dots[0].x==center.x && wm.ir_dots[0].y==center.y);
    }
    puts("PASS centered start, bounded movement, neutral hold, edge clamp, clicks and mode cycling");
}
