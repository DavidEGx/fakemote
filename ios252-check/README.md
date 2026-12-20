# FAKEMOTE 252 Check

For the original Wii with the experimental 2C build installed. No installer or IOS files are included. Run from the Homebrew Channel on IOS58. Copy only apps/ios252-check to the SD card's existing apps folder.

Start with a working Wii Remote and no USB receivers. The first screen compares the stored IOS252 content metadata against the packaged 2C module. A match does not prove the module started. HOME exits and writes the result. If no match is found the test will not load IOS252.

If matched, A on Wii Remote 1 loads IOS252 for this session. This can hang if the installed IOS has problems. The app attempts to save a preliminary log first. Wait for the four player rows. Connect one receiver, switch on its 2.4G controller, and tap the physical B button (Classic A), then other buttons. Watch for CLASSIC and a changing button count on any row. This app reads Wii Remote channels only, so the standalone USB decoder cannot supply a false positive. Leave any physical Classic Controllers unplugged.

Press HOME on the real Wii Remote or tap the console RESET button to finish. The test also ends automatically after about one minute. It attempts to reload the starting IOS and save apps/ios252-check/result.log on SD. If the screen freezes, record the last line shown. The app never installs or removes a title.
