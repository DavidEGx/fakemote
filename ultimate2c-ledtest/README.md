# Ultimate 2C LED Test 0.1

Extract apps to the SD root. Launch from Homebrew Channel on IOS58 with one
2.4 GHz receiver. Tap a controller button to wake it. Use Wii Remote A, watch
the controller and dongle for three seconds, then press 1 for a controller
light change or 2 for none. Repeat with B. HOME saves ledtest.log next to
boot.dol and exits. Note any dongle-only change or vibration separately.

A uses interrupt OUT 05 and B uses HID SET_REPORT. Both send report 1 with
slow and fast timing fields from the captured active 2dc8:301c descriptor.
USB acceptance cannot establish that the light actually changed. The app
tries GET_REPORT first and restores the returned timing bytes after the test,
or sends zero timings if unavailable. If interrupted or a light stays changed,
power cycle the pad and reconnect the receiver. No cIOS installer included.
