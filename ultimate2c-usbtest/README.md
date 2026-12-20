# Ultimate 2C Dual Test 0.8

Original Wii Homebrew Channel diagnostic for IOS58. No cIOS installation or game integration.

1. Copy apps/ultimate2c-usbtest to the SD card's apps directory, replacing the old tester files. Keep the player 1 Wii Remote available. Free both USB ports by disconnecting the USB sensor bar for this test. The app uses buttons only.
2. Launch Ultimate 2C Dual Test 0.8. Plug in one paired receiver per controller and turn both controllers on in 2.4G mode. The live view also works with just one controller.
3. Check that each slot says EGC active. Hold A on one controller and B on the other at the same time. The display uses Classic positions, so physical A shows B and physical B shows A. Test the sticks, D-pad, Home, Start, L4 and R4. The dashboard shows EGC inputs including stick clicks and extra bumpers even where Classic has no corresponding button.
4. Save with Wii Remote A and wait for confirmation. Exit with HOME. Copy sd:/apps/ultimate2c-usbtest/usbtest.log back to tmp/usbtest.log. The log contains both receivers. Each save overwrites the previous file.

## Optional guided test

Press Wii Remote B to toggle the guide. For a single controller session press Wii Remote + before selecting a player.
3. When prompted, tap A on your chosen player 1 controller. This counts as its first step. Follow the prompts on that pad alone. The USB labels identify receiver slots in the log, independent of player order.
4. Press and release each button once. Squeeze triggers fully. Move each stick all the way in the requested direction and return to center. Tap L4, R4, Square and Star individually. If nothing happens press Wii Remote 1 to skip. Wii Remote 2 restarts the entire session.
5. The last step for each player checks reconnection. Unplug only that player's receiver, wait for the screen to change, then reconnect and tap A. Skip with Wii Remote 1 if you cannot identify the receiver. Losing both receivers during a dual test resets player selection.
6. When PLAYER 2 appears, repeat on the other controller. After TEST COMPLETE press Wii Remote A and wait for confirmation before HOME. You can also save a partial log if stuck. Each save overwrites sd:/apps/ultimate2c-usbtest/usbtest.log with the current combined session (256 KiB maximum). Copy it back as tmp/usbtest.log.

Both receivers are polled concurrently. Input on the other controller is logged but does not advance the current guide. A sampled movement records the most displaced report without assuming axis order. The guide relies on you pressing the requested physical control. Two-receiver operation still needs real Wii verification.
