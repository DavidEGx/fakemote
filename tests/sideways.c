#include "button_map.h"
#include "fake_wiimote.h"
#include "egc.h"

#define KEY(name) BIT(EGC_GAMEPAD_BUTTON_##name)

int main(void)
{
    const egc_device_description_t desc = {
        .vendor_id=0x2dc8, .product_id=0x301c,
        .available_buttons=KEY(LEFT_STICK)|KEY(LEFT_SHOULDER)|KEY(RIGHT_STICK)|KEY(RIGHT_SHOULDER)
    };
    egc_input_device_t dev = {.desc=&desc};
    fake_wiimote_t wm = {.reporting_mode=INPUT_REPORT_ID_BTN_ACC};
    input_devices_init();
    input_device_handle_added(&dev,NULL);
    input_device_t *pad=input_device_get_unassigned();
    assert(pad);
    input_device_assign_wiimote(pad,&wm);
    const u32 face[]={KEY(SOUTH),KEY(EAST),KEY(WEST),KEY(NORTH)};
    const u16 remote[]={WIIMOTE_BUTTON_ONE,WIIMOTE_BUTTON_TWO,WIIMOTE_BUTTON_A,WIIMOTE_BUTTON_B};
    for (unsigned mask=0;mask<16;mask++) {
        u16 target=0;
        dev.state.gamepad.buttons=0;
        for (int j=0;j<4;j++) if (mask & (1u<<j)) {
            dev.state.gamepad.buttons |= face[j];
            target |= remote[j];
        }
        assert(input_device_report_input(pad) && wm.buttons==target);
    }
    const u32 inputs[]={KEY(DPAD_UP),KEY(DPAD_DOWN),KEY(DPAD_LEFT),KEY(DPAD_RIGHT)};
    const u16 expected[]={WIIMOTE_BUTTON_RIGHT,WIIMOTE_BUTTON_LEFT,WIIMOTE_BUTTON_UP,WIIMOTE_BUTTON_DOWN};
    for (int i=0;i<4;i++) {
        dev.state.gamepad.buttons=inputs[i]|KEY(EAST);
        assert(input_device_report_input(pad));
        assert(wm.buttons==(expected[i]|WIIMOTE_BUTTON_TWO));
        dev.state.gamepad.buttons=KEY(SOUTH);
        int axis=i<2 ? EGC_GAMEPAD_AXIS_LEFTY : EGC_GAMEPAD_AXIS_LEFTX;
        dev.state.gamepad.axes[axis]=(i==0 || i==3) ? 32767 : -32768;
        assert(input_device_report_input(pad));
        assert(wm.buttons==(expected[i]|WIIMOTE_BUTTON_ONE));
        dev.state.gamepad.axes[axis]=0;
    }
    dev.state.gamepad.buttons=0;
    assert(input_device_report_input(pad) && !wm.buttons);
    assert(wm.acc_x==ACCEL_ZERO_G && wm.acc_y==ACCEL_ZERO_G && wm.acc_z==ACCEL_ONE_G);
    for (int x=-32768;x<=32767;x+=257) {
        for (int y=-32768;y<=32767;y+=257) {
            dev.state.gamepad.axes[EGC_GAMEPAD_AXIS_RIGHTX]=x;
            dev.state.gamepad.axes[EGC_GAMEPAD_AXIS_RIGHTY]=y;
            assert(input_device_report_input(pad));
            int a=wm.acc_x-ACCEL_ZERO_G, b=wm.acc_y-ACCEL_ZERO_G, c=wm.acc_z-ACCEL_ZERO_G;
            assert(a*a+b*b+c*c >= 101*101 && a*a+b*b+c*c <= 104*104);
            assert(a*y>=0 && b*x<=0);
        }
    }
    dev.state.gamepad.axes[EGC_GAMEPAD_AXIS_RIGHTY]=0;
    assert(wm.acc_y<ACCEL_ZERO_G);
    dev.state.gamepad.buttons=KEY(LEFT_PADDLE1);
    assert(input_device_report_input(pad) && wm.acc_y>ACCEL_ZERO_G);
    dev.state.gamepad.axes[EGC_GAMEPAD_AXIS_RIGHTX]=0;
    int high=0, low=0;
    for (int t=0;t<=48;t++) {
        dev.state.gamepad.buttons=t==0 ? KEY(RIGHT_PADDLE1) : 0;
        wm.input_dirty=false;
        assert(input_device_report_input(pad));
        if (t==1) assert(wm.input_dirty);
        high+=wm.acc_z>ACCEL_ONE_G+208;
        low+=wm.acc_z<ACCEL_ZERO_G-104;
    }
    assert(high && low && wm.acc_z==ACCEL_ONE_G);
    dev.state.gamepad.buttons=KEY(LEFT_STICK)|KEY(LEFT_SHOULDER);
    assert(input_device_report_input(pad) && !wm.buttons);
    dev.state.gamepad.buttons=KEY(RIGHT_STICK);
    assert(input_device_report_input(pad) && !wm.buttons);
    dev.state.gamepad.buttons=0;
    assert(input_device_report_input(pad));
    const int modes[]={WIIMOTE_EXT_CLASSIC,WIIMOTE_EXT_NUNCHUK,WIIMOTE_EXT_NONE};
    for (int i=0;i<3;i++) {
        dev.state.gamepad.buttons=KEY(LEFT_STICK)|KEY(RIGHT_STICK);
        assert(!input_device_report_input(pad) && wm.new_extension==modes[i]);
        for (int tick=0;tick<200;tick++)
            assert(input_device_report_input(pad) && wm.new_extension==modes[i] && !wm.buttons);
        dev.state.gamepad.buttons=i%2 ? KEY(LEFT_STICK) : KEY(RIGHT_STICK);
        assert(input_device_report_input(pad));
        dev.state.gamepad.buttons=KEY(LEFT_STICK)|KEY(RIGHT_STICK);
        assert(input_device_report_input(pad) && wm.new_extension==modes[i]);
        dev.state.gamepad.buttons=0;
        assert(input_device_report_input(pad));
    }
    puts("PASS sideways controls, 65536 tilt combinations, inversion, shake burst and latched L3+R3 cycle");
}
