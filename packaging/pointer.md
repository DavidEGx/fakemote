# Ultimate 2C pointer test • original Wii only

Optional separate test for the PAL Wii with the working Mario Kart build in slot 252. Keep 252 intact. This is a new NAND installation. The controller and game worked with the original build. The pointer changes have passed host tests only. Never use on Wii mini or vWii.

## Controls

In USB Loader GX set only Mario Kart Wii's Game IOS to the test slot after installation. Keep System Menu, Priiloader and global loader settings unchanged. A normal disc launch doesn't select the experimental module.

- Right stick moves the pointer. Relative mode starts centered and holds the last position on release. RB + right stick click alternates between relative and absolute positioning. Absolute mode centers on release.
- R4 sends Wii Remote A for pointing and selecting. L4 sends Wii Remote B for backing out where supported. These buttons are between the bumpers and triggers.
- Classic face buttons keep their physical positions. Press the right-hand 8BitDo B button for Classic A. Try this if a menu only accepts Classic input.
- LB + left stick click switches to Wii Remote + Nunchuk mode and back. In this mode physical A also sends Wii Remote A.

## Optional test installation

1. Verify recovery options, the backup and a working Wii Remote. Installation writes NAND. Interrupting a write or choosing an incorrect slot can damage the console.
2. Copy the new apps/fakemote-2c-pointer folder to the SD card's apps directory. Leave the USB controllers unplugged during installation. Use the same internet setup as before or your own IOS58-64-v6175.wad at the SD root. No Nintendo IOS is included.
3. In the Homebrew Channel select **FAKEMOTE 2C - Pointer**. Select **d2x-v11-2CP**, base **58**, slot **253**, revision **65535**. The final P distinguishes this profile. Use single installation only. The installer lets you choose other slots.
4. Inspect the slot map before confirming. If 253 is occupied, the profile is missing or any setting differs, cancel with B. Do not overwrite any slot. Confirm only a free 253 with the intended profile. Wait for completion. If red, stop and record the error. After success exit with B.
5. In USB Loader GX choose Mario Kart Wii, Settings, Game Load, Game IOS, 253. Save. Test one pad first in the HOME menu. Move, release, wait, then tap R4. Check for normal racing and two-player behavior.
6. To switch back, set this game's Game IOS to **252**. Leave 253 unused. Deleting the SD folder does not uninstall a cIOS.

Based on the [original Wii d2x-v11-beta3 release](https://github.com/wiidev/d2x-cios/releases/tag/d2x-v11-beta3) with original installer DOL, base 58 modules, modified metadata and a separate FAKEMOTE profile. See the [loader guide](https://wii.hacks.guide/loaders) and [FAKEMOTE](https://github.com/xerpi/fakemote).
