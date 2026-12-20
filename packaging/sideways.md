# Ultimate 2C • sideways Remote test for original Wii

For Wario Land and games played with a sideways Wii Remote. Uses the 2DC8:301C gamepad profile. No Nunchuk or Classic Controller is attached at startup. The physical controller stays upright in your hands. Simulated acceleration is experimental and may need tuning.

## Controls

| 8BitDo | Sideways Wii Remote |
|---|---|
| D-pad or left stick | Directional movement, including diagonals |
| X / Y | 2 / 1 |
| A / B | Wii Remote A / B |
| RT | Tap for a short shake or hold to repeat |
| Right stick | Tilt. Release to return to level |
| LT held | Reverse horizontal tilt while held |
| Minus, Plus, Home | Minus, Plus, Home |
| L3 + R3 (click both sticks together) | Cycle sideways, Classic, Nunchuk, then sideways |

Release both sticks before switching again. Each controller cycles independently. No vibration feedback in 301C mode. No pointer in sideways mode. The right stick controls tilt. Switch to Classic or Nunchuk for right-stick pointing and R4/L4 clicks. The D-pad overrides left-stick motion on each axis. Shake and tilt are available only in sideways mode.

## Optional manual installation

This writes NAND. Use only on the original Wii, never Wii mini or vWii. Confirm your backup, recovery access, reliable power and a working real Wii Remote. The previous report did not list 251. Check the current slot map because 251 is also a common d2x slot. Leave 252 and 253 alone.

1. Copy only apps/fakemote-2c-sideways into the existing SD apps directory. Use a fresh folder. Disconnect the receivers during installation. Use the same internet setup as before or your own IOS58-64-v6175.wad at the SD root. No Nintendo IOS files are included.
2. Launch **FAKEMOTE 2C - Sideways L3+R3** from the Homebrew Channel. Choose **d2x-v11-2CS**, base **58**, slot **251**, revision **65535**. The S identifies this build. The installer does not enforce the slot.
3. Before confirming, check the map. Only a free 251 should be targeted. If occupied, in batch mode, or the profile is missing, cancel with B. Do not overwrite any slot. Wait for the installation to finish without interruption. If red, stop and record the error. After green exit with B.
4. In USB Loader GX select Wario Land, Settings, Game Load, Game IOS. Note the previous setting and select 251 for that game only. Keep the loader defaults and Mario Kart on their previous settings. Start with one paired receiver. Press physical X on the title screen.
5. Check walking, jumping, shaking while holding an object and tilt aiming. If needed, restore the previous per-game IOS and leave 251 unused. Do not delete system titles or change the System Menu.

Based on the [original Wii d2x-v11-beta3 release](https://github.com/wiidev/d2x-cios/releases/tag/d2x-v11-beta3) with unchanged installer DOL and six original IOS58 modules, modified metadata, custom profile and local FAKEMOTE module.
