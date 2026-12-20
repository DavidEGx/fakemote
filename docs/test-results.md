# Ultimate 2C test results

Stock FAKEMOTE.app and EGC library including existing drivers cross-built. Optional EGC example failed with undeclared usleep at example/main.c line 172 on Starlet and native GCC 15.2. Native direct build linked with libusb and compiler option -include unistd.h. No upstream edits.

Standalone PPC app cross-built with warnings as errors. SHA-256 of boot.dol is 8146e07e9bb637abc1c2e50e760788e970184462fb5ad29c2aace2aaca0ed94c.

GCC 15.2 ASan and UBSan output (LeakSanitizer disabled because of ptrace)

    PASS synthetic reports, 10000 random packets and endpoint filters
    PASS simulated idle, enumeration, late callback, short read, timeout and retry

No hardware captures yet. The provisional decoder accepts 00 14 frames of 20–64 bytes. One read is serviced per video frame at most, so counts cannot measure the full USB polling rate. Display resets after one second without valid data, which may hide held buttons on change-only devices. Pending reads time out after ten seconds. Four buffers are available and a retired buffer remains unavailable until its callback runs. Actual IOS cancellation, SD logging, descriptor format, input and reconnect behavior remain unverified. No game integration or cIOS changes pending real results.

## 0.2 HID investigation

User's original Wii log from 0.1 shows IOS58 rev 6176, 2dc8:301c ID 2031649 at 14817 ms, gone at 21837 ms, 301c ID 2031651 at 22357 ms and no observed 310a through 83057 ms. No reads were attempted by 0.1 on that PID. Pairing status is unknown.

0.2 adds standard HID report descriptor requests on positive 301c handles and raw capture for non-boot interfaces whose first application uses the common one-byte Generic Desktop gamepad or joystick encoding. No arbitrary vendor reports decoded. Simulated keyboard rejection, re-enumeration with the observed IDs and raw reads passed alongside previous host tests. PPC build passed. Awaiting Wii log.
1171b9bb1f6f777f8ff79f537d7877121008058c505097198996ca7cf02df196  apps/ultimate2c-usbtest/boot.dol

## 0.3 HID mapping

On IOS58 rev 6176 the user's 0.2 log shows 301C changing from vendor usage to a Generic Desktop gamepad under a new ID at 16117 ms. Interrupt IN 84, max 64, interval 4. One zero-length read then successful retry. Snapshot reports 2724 transfers. The old valid counter excluded HID. All 113 saved 10-byte samples passed the new decoder in host replay. Sticks center at 127, hat neutral 15, observed values 6 and 2. Trigger bytes were zero throughout saved samples. Button labels, trigger order and reconnect still need verification. Host sanitizer tests including simulated guide release passed and PPC build succeeded. No game integration yet.

c33ddf78c212f8ac8f4d4b49172778128db92fc7cc4987191928593cfc30c554  apps/ultimate2c-usbtest/boot.dol

## 0.4

Simplified button guide. PPC build and host tests passed. Display unverified on hardware.

f7c799222a749282a2d6e4b15a8dadc90bc2c408d8004933634d7e70131364f1  apps/ultimate2c-usbtest/boot.dol

## 0.4 real Wii results and 0.5 follow-up

IOS58 rev 6176, 301C report 1, all 1661 received reports valid. Guided results below. Start and Home produced the same bit, confirmed in sampled data. Do not bind Home to this bit without clarification. LT and RT were digital with bytes 8 and 9 zero. Several idle gaps ended with input. Ten seconds after the last transfer the tester cancelled the read and reopened the same handle. The last snapshot did not confirm resumed input.

       20577 map A buttons=0001 hat=15 trigger8=0 trigger9=0
       22897 map B buttons=0002 hat=15 trigger8=0 trigger9=0
       24477 map X buttons=0008 hat=15 trigger8=0 trigger9=0
       25517 map Y buttons=0010 hat=15 trigger8=0 trigger9=0
       31997 map LB buttons=0040 hat=15 trigger8=0 trigger9=0
       35417 map RB buttons=0080 hat=15 trigger8=0 trigger9=0
       38377 map LT fully buttons=0100 hat=15 trigger8=0 trigger9=0
       40557 map RT fully buttons=0200 hat=15 trigger8=0 trigger9=0
       47797 map Back (-) buttons=0400 hat=15 trigger8=0 trigger9=0
       49117 map Start (+) buttons=1000 hat=15 trigger8=0 trigger9=0
       54537 map Left stick click buttons=2000 hat=15 trigger8=0 trigger9=0
       56317 map Right stick click buttons=4000 hat=15 trigger8=0 trigger9=0
       61077 map D-pad Up buttons=0000 hat=0 trigger8=0 trigger9=0
       62297 map D-pad Right buttons=0000 hat=2 trigger8=0 trigger9=0
       63357 map D-pad Down buttons=0000 hat=4 trigger8=0 trigger9=0
       64197 map D-pad Left buttons=0000 hat=6 trigger8=0 trigger9=0
       66897 map Home (tap) buttons=1000 hat=15 trigger8=0 trigger9=0

0.5 leaves an established HID read pending during silence while scanning for removal. Five-step test covers ambiguous controls and physical replug. Host tests including simulated idle and replug passed. PPC cross-build passed. Hardware verification pending.

2463640130bf24932a15461ccaeb41d8c1d1e43001d73ad0c258df9786918f52  apps/ultimate2c-usbtest/boot.dol

## 0.6

Extended guide records all four raw axes at maximum displacement and return for each requested direction. Physical direction is supplied by the tester. Added individual L4, R4, Square and Star prompts. Host tests passed for eight simulated movements, skip behavior and reconnect. Wii build passed, hardware results pending.

e6e8e5d864a07d27c064b6f64765ac39bf700891f8b478dd663a5aca3f7f3d8c  apps/ultimate2c-usbtest/boot.dol

## 0.7 dual receiver diagnostic

Both devices use separate read pools, callbacks, counters and input state. USB1/USB2 are logical slots. P1 begins and P2 begins associate them with the guide. P1 selection assumes the A bit from the captured HID mapping or standard XInput A. Reconnect one receiver at a time. If both go away together the tester cannot infer their identities.

Host ASan/UBSan tests passed for concurrent mock receivers, reversed enumeration order, selecting the second USB slot first, ignoring other-pad input, replug with another read pending, player handoff, and two 30-step guides with optional replug skipped. PPC cross-build and ZIP integrity check passed. Awaiting original Wii dual receiver run.
f3b9ddce66ffdd7eaacaff22f81019f1406e805ee9dfcd7145de1af016db783c  apps/ultimate2c-usbtest/boot.dol

## 0.7 hardware and 0.8 driver

The two original Wii receivers reported the same 15 button bits in order from bit zero through 14. These are A, B, L4, X, Y, R4, LB, RB, LT, RT, Back, Start, Home, L3, R3. Both Start presses were 0800 and Home 1000, resolving the earlier ambiguous capture. Both devices used hat 0/2/4/6 for up/right/down/left, neutral 15. Both sticks reached 0 and 255 with up at zero. LT/RT produced digital bits only. Square and Star were skipped.

The first two sessions closed with 2841/2841 and 2182/2182 valid reports. Both reported -7022 during removal. Player one skipped the reconnect prompt. Both active handles were lost during the second test, then two new active handles each received 99 valid packets. This confirms renewed input, not player identity after simultaneous removal.

0.8 uses the same EGC driver in the standalone app via a libogc transfer adapter and in Starlet via the HID backend. Standalone replay of all saved 10-byte samples passed (51 USB1, 40 USB2). The live dashboard shows EGC output with Classic position labels. It does not run the virtual Bluetooth stack. Start, Back and Guide are distinct. L3 is reserved for LB+L3 mode switching. L4/R4 reach EGC as secondary paddles without Classic assignments. No rumble, independent Square/Star or 310A Starlet path.

The Starlet build linked at 0x796c of 0x9000 executable bytes and 0xd7c0 of 0xe000 data bytes including BSS. Static GCC stack frames include 304 bytes for usb_hid_worker, 136 for received and 152 for interrupt submission in a 1024-byte worker stack. These are individual frames, not a measured high water mark. Existing unused-variable warnings remain in hci_state.c, fake_wiimote.c and fake_wiimote_mgr.c. No real cIOS installation, DS3/DS4 hardware regression, game test or Starlet descriptor verification yet. Replug after four consecutive transport errors. The hardware log shows idle pauses, so a silent receiver that never disconnects cannot reliably be distinguished from a held input.

778bb9caf4f0aaf6379aa63b67435dfbe9606d768f5c86aedc1fb2b470dd8aad  build-2c/FAKEMOTE.app
7c121644ab0997b959305fb9874d3cb473218fbe6993424397ef9a897ed610da  ultimate2c-usbtest/apps/ultimate2c-usbtest/boot.dol

## 0.8 real Wii dual EGC run

IOS58 rev 6176. USB1 received 2945 valid reports and USB2 received 1853. Each count equals its EGC update count. Both ended neutral. No read failures or driver stops recorded. The active handles stayed connected after selection, so this run does not verify active replug.

Run `python3 ultimate2c-usbtest/check_log.py tmp/usbtest.log` on this capture. All 308 USB1 and 370 USB2 logged EGC transitions matched the same-port raw buttons, D-pad and four axes. Both had nonzero button masks for a cumulative 9840 ms between events. Peak simultaneous button counts including D-pad were 4 and 7. Host driver replay passed for the 44 and 28 periodic raw samples. The standalone EGC test passed. Starlet USB, virtual Classic reports and game behavior still need hardware validation. No installer prepared.

## Experimental installer prepared, no on-console installation

The original Wii release and Open Shop Channel archives had identical file payloads. Verified installer slot array at byte offset 905680 against sources/main.c in larsenv/d2x-cios-installer 67b77efdfa1d859ad968b09281642361181ad569. It includes 252. SysCheck omitted 252. The separate external profile d2x-v11-2C retains base 58 v6175 and adds content 0x1e, taking counts to 26 contents and 7 modules. Rechecked all 25 original entries and patches, six original modules and boot.dol against the OSC copy. ZIP verification and embedded hashes passed. Hardware launch, profile visibility, slot status at install time and game tests remain unverified.

c0bdbe6ad2dbaabc8f0b244d40a5bdb79dd3e4f672acb9e568ae7230580f2519  fakemote-2c-wii-252.zip

## Mario Kart Wii on the original Wii, slot 252

User confirmed gameplay in USB Loader GX with Game IOS 252, both Ultimate 2C controllers and physical B for Classic A. Normal launch did not detect the receivers. Pointer movement in game or HOME returned to the upper left and no click was evident. No further IOS252 diagnostic is necessary for that initial issue.

## Optional pointer build for slot 253

Right stick starts centered, relative motion is limited to 7 IR coordinates per tick and ignores the central 4096 of each signed axis. Absolute mode maps the entire signed range. Fixed mode index comparisons to skip touchpad mode on pads without touchpads. IR changes mark non-continuous reports dirty. R4/L4 send Wii Remote A/B alongside either extension for 2DC8:301C. Other pads share the motion scaling and mode cycling fixes. Their button mappings are unchanged.

Host test via sh tests/pointer.sh passed with ASan and UBSan, including 500 neutral and small deflection updates, signed edge clamping, R4/L4 clicks and mode cycling. ARM cross-build linked within limits at 0x7a0c executable and 0xd7c0 data. The old 252 archive hash is unchanged. The new installer executable and six d2x modules match 252. Hardware verification of the new module, including menu acceptance of clicks, remains pending. Earlier SysCheck showed 253 absent. Recheck in installer before any test.
1e09725f875d9918c8af5e45f596124958584427c1685b9be4869a02302c04b4  build-2c/pointer/FAKEMOTE.app
90b5eec8aca18226209c1b69de9031d8ec01ac821695954abc41f0e568c33ee6  fakemote-2c-wii-253.zip

## Slot 253 on hardware and experimental sideways build

User confirmed the Mario Kart Wii pointer works. In Wario Land, the Nunchuk profile allowed X as 2 but the game ignored the left stick, interpreted Up as Left, Down as Right, Left as Down and Right as Up, and lacked motion. The sideways profile applies the inverse rotation, uses the stick as digital movement, starts with no extension and generates gravity and shake samples per controller. R4/L4 remain Wii Remote A/B. RT tap produces 48 samples, nominally 240 ms at 200 Hz, with repeating pulses while held. LT mirrors horizontal tilt. Real game recognition and timing pending.

sh tests/sideways.sh and sh tests/pointer.sh passed under ASan and UBSan. Directional mapping, all 65536 stick byte pairs, shake return to level, tilt inversion, extension changes and pointer regressions covered. ARM build used 0x7cc4 executable and 0xd7c0 data. Verified package contents against 253, leaving the two working archives unchanged.
1fb71a3cbd724502c16b67b612156b698a653cfb48e8279b9c6c6007709b90b4  build-2c/sideways/FAKEMOTE.app
e962431967fda485d1eb2aa1e6fd06281bbe7026fd5b5b4a2817ae10d40e99c9  fakemote-2c-wii-251.zip

## Sideways L3+R3 revision

The 251-sticks archive replaces LB+L3 with L3+R3 on the Ultimate 2C only. Sideways → Classic → Nunchuk → sideways. Tests verify a held shortcut for 200 ticks, partial release and re-press, full release, and no Home event. Pointer regression tests also passed. Rebuilt ARM code size 0x7cf4. Compared archive with the previous sideways package. Only module, app metadata, instructions and hashes differ. Original slot 252 and 253 builds are unchanged. No rumble output implemented for HID 301C.
6b287bdb20756b09bbacb455b4447c0410be673e8953c941c817f5a2368f6c09  fakemote-2c-wii-251-sticks.zip

## Automatic game profiles

GameTDB Wii EN 20261220090904 generated 1,672 three-character families
(94 Sideways, 233 Classic, 1,345 Nunchuk). These are suggestions. Regional
variants share a recommendation. Saved preferences use the full six bytes.

Host ASan/UBSan tests cover direct and deferred switching, two controllers,
the original DualShock extension combo, mock d2x flash commands, no disc ID,
explicit saves, redundant write suppression, separate regional overrides,
reloading, simulated short write recovery and clearing an override.
Sideways, pointer and USB regression suites passed. devkitARM linked with
0x8764 executable and 0xdc60 writable memory. Host stripios converted the
ELF. Verified archive SHA256SUMS and compared boot.dol and all six original
modules byte-for-byte with the pinned upstream ZIP.

Hardware validation pending for disc header visibility, game defaults,
slot light, ISFS access and persistence in USB Loader GX. No console changes made.

d4b92f1972d49397d89c9c79a18edace90fe8c5b46400841e8d0b4edbe47e6eb  fakemote-2c-wii-251-profiles.zip

## 2CA hardware and 2CB Sideways revision

With Mario Kart explicitly set to Game IOS 253, the user confirmed L3+R3
cycling, Wii blue light feedback and gameplay on 2CA. New Super Mario Bros.
Wii and Wario Land used X for 2, Y for 1. Wario horizontal tilt was reversed.

2CB moves Sideways 1/2 to A/B and Remote A/B to X/Y, inverts the horizontal
roll and retains LT inversion. Tested all 16 face combinations, tilt sweep,
profile switching, Nunchuk A+B, persistence simulation and pointer tests.
Initial Wii feedback on 2CB was positive. More testing is needed. Build with the profiles workflow using
build-2c/profiles-ab and packaging/make_wii.py --profiles-ab (after ZIP path).
The updated slot checker recognizes both versions.

c7b0d78582d12aa45f17dcc6c6eccb5fa3622e48270f1bfdb8764daf581c7176  fakemote-2c-wii-253-profiles-ab.zip
