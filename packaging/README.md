# FAKEMOTE Ultimate 2C • original Wii test

Experimental build for the PAL 4.3E Wii whose SysCheck showed 247, 249 and 250 occupied and 252 absent. Never use on vWii or Wii mini. The dual-controller Homebrew Channel test passed. The cIOS and game path have not been tested on hardware. Installation writes NAND. A power loss or incorrect installation can damage the console.

## Before installation

1. Finish BootMii backup and verification. Keep nand.bin and keys.bin together on another device, private and outside the project. Verify your recovery route, access to the Homebrew Channel and a working real Wii Remote. BootMii as IOS alone does not guarantee recovery if the Wii stops booting.
2. Copy only apps/fakemote-2c-wii into the existing apps directory on a FAT32 SD card. Use a fresh folder. Keep the existing installer separate. Leave both 8BitDo receivers unplugged for installation.
3. The installer needs the original Wii IOS58 v6175 source. With working Wii internet it can attempt the download. For offline use follow the original Wii section of the [Wii Hacks Guide](https://wii.hacks.guide/cios.html) for that base only and place your own IOS58-64-v6175.wad at the root of the same SD card. No Nintendo IOS files are bundled. Do not separately install this WAD or replace the console's IOS58 v6176.

## Manual installation

Launch **FAKEMOTE 2C - Wii test** in the Homebrew Channel. Use the real Wii Remote. Pass the introduction and set all four options manually using the D-pad.

| Field | Required value |
|---|---|
| cIOS | d2x-v11-2C |
| Base | 58 |
| Slot | 252 |
| Revision | 65535 |

This profile uses d2x-v11-beta3. It may take several left or right presses to select the external profile. Built-in choices are still present. The installer is **not locked to slot 252**. Never accept defaults blindly. Use single installation only. If the profile is missing, any setting differs, batch mode is active, or slot 252 appears occupied, back out with B before confirming. Do not overwrite any slot.

Press A to inspect the slot map. Check that only free slot 252 is targeted. The next A confirms installation. Keep power connected and do not interrupt a write. Wait for the result. A green 252 indicates installer success. If red or an error appears, record the exact message and stop. Do not try another slot. After the installer has finished, exit with B. Run SysCheck again to verify IOS252[58] and compare slots 247, 249, 250 and 254 with the original report. The internal d2x version can appear as v11 beta3. SysCheck alone cannot confirm controller input.

## First game and fallback

Keep System Menu, Priiloader, global loader IOS and existing cIOS settings unchanged. Use one owned Classic Controller-compatible Wii game such as Mario Kart Wii. Note its previous per-game IOS setting and set only that game's IOS to 252. Start with one paired receiver in 2.4G mode and the real Wii Remote available. Leave the USB storage port in place if loading from USB. Test the second receiver only when both ports are available, such as with a compatible SD game loader.

The driver targets 2DC8:301C gamepad report 1. Classic mode is the default. Face buttons follow physical positions, so 8BitDo A/B/X/Y become Classic B/A/Y/X. LB/RB give L/R and digital LT/RT give ZL/ZR. Minus, Plus and Home are separate. LB + left stick click switches to or from Nunchuk mode. RB + right stick click changes pointer mode. L4/R4 have no Classic assignment. Square and Star are omitted.

If the game fails or input is unstable, return to the loader and restore the previous per-game IOS. Leave 252 unused. This disables the test for the game and leaves the installed module in NAND. Removing the SD folder does not uninstall it. Do not delete IOS titles or restore a NAND backup for a game compatibility issue.

## Provenance

[wiidev d2x-v11-beta3 original Wii release](https://github.com/wiidev/d2x-cios/releases/tag/d2x-v11-beta3) with unchanged installer 3.1-mod and six base-58 modules. [FAKEMOTE](https://github.com/xerpi/fakemote) ad985238dc0716c1f28826eef9b9366689914011 with local Ultimate 2C changes and patched EGC bf675c8df5b2bdde5a8b10acd3dda61f3b1191e2. Modified app metadata, profile and local FAKEMOTE module. The local project contains the corresponding edits, packaging script and build notes. SHA256SUMS covers the extracted files.
