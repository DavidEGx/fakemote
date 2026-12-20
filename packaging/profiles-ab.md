# Ultimate 2C • Auto Profiles AB • original Wii only

Experimental build for USB Loader GX. Keep your working IOS252 as a fallback.
This package has been built and host-tested. Actual game detection, flash
timing and preference storage still need confirmation on hardware.

## Sideways controls

A (bottom) sends Wii 1 for running. B (right) sends Wii 2 for jumping.
X (left) sends Remote A for bubble in New Super Mario Bros. Wii.
Y (top) sends Remote B. Right-stick horizontal tilt is reversed from 2CA.
LT temporarily flips it back. Classic and Nunchuk mappings are unchanged.
If upgrading in place, restore 2CA by reinstalling the previous package in
the same slot. Saved game preferences use the same format.

## Controls

Click both sticks together (L3 + R3). Keep them pressed and tap one
D-pad direction, then release everything. Each controller switches independently.

| While holding both clicks | Mode | Blue slot flashes |
|---|---|---|
| Left | Sideways Wii Remote | 1 |
| Up | Classic Controller | 2 |
| Right | Wii Remote + Nunchuk | 3 |
| No direction | Cycle on release | New mode's count |
| Hold Down for about 2 seconds | Save current mode for this game | 4 on success, 5 on failure |

Cycling goes Sideways → Classic → Nunchuk → Sideways. Release both clicks
before a new command. Re-selecting a mode repeats its signal. The Wii disc
slot light is shared. Wait for a pattern to finish before another command.
Each pad announces its initial mode on first input processing.

## Remember a choice

Select the mode, release everything, then hold both clicks and Down together
until the light starts. Four flashes mean the preference is set. Saving the
built-in mode clears any override. Ordinary mode changes do not save.
The last saved preference applies to both pads on the next launch. It won't
change the other player's mode mid-game. Some games only check accessories
at startup, so relaunch after saving.

The save shortcut can create or update /shared2/fm2c.dat on internal Wii NAND.
It stores up to 71 six-character disc IDs in two alternating checksummed
snapshots (1 KiB total). A save may briefly interrupt input. Don't power off
while saving. Five flashes mean no valid disc ID, no space, or a storage error.
If unsure, skip saving. Automatic and manual selection work without this file.

## Installation

Installation writes NAND. Original Wii only, never vWii or Wii mini.
Check backup, recovery access, reliable power and a working real Wii Remote.
Disconnect the receivers and copy apps/fakemote-2c-profiles-ab to SD apps.
Use the same network setup as before or your own IOS58-64-v6175.wad at SD root.

1. In Homebrew Channel launch FAKEMOTE 2C - Auto Profiles AB.
2. Select d2x-v11-2CB, base 58, slot 253, revision 65535.
3. Confirm 253 is the previous Auto Profiles (2CA) you intend to replace.
   Otherwise use a confirmed free custom slot. Avoid batch mode.
   Wait for green before exiting with B.
4. In USB Loader GX change only the test game's Settings → Game Load → Game IOS
   to the installed slot. Note the previous setting for rollback. To revert,
   restore that setting. Do not delete system titles.
5. Start with one paired controller. Wario Land should announce one flash.
   B is Wii 2, A is 1, RT shakes, right stick tilts and LT reverses tilt.
   Check the left stick and D-pad. Mario Kart should announce two flashes.
   Physical B confirms. In Classic and Nunchuk, right stick aims and R4/L4
   click A/B. RB + R3 changes pointer behavior.
6. Optional persistence check in Mario Kart. Select Nunchuk, release, save
   with both clicks + Down. Relaunch and check for three flashes. Select
   Classic and save again to clear the override. Verify Wario still starts
   in Sideways. Try two pads after the single-pad checks.

## Coverage

GameTDB Wii EN provides accessory listings (https://www.gametdb.com/).
The generated table uses the first three ID characters, groups regions,
prefers Classic, then available Nunchuk for pointing, then Sideways for
Remote-only listings. Selected platformers and other titles have manual
defaults. Unknown games fall back to Classic. Accessory listings do not
establish orientation, motion compatibility or playability. The driver
doesn't add MotionPlus or emulate special accessories.

Uses the original wiidev d2x-v11-beta3 installer and six original IOS58
modules plus the local FAKEMOTE module. No Nintendo IOS files included.
