#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh patches/prepare-egc.sh
cc -DULTIMATE2C_PROFILES -std=gnu11 -include stddef.h '-D__packed=__attribute__((packed))' \
   -Iinclude -Ibuild-2c/egc/cios-lib -Ibuild-2c/egc/embedded-game-controller \
   -ffunction-sections -fdata-sections -Wl,--gc-sections -fsanitize=address,undefined -no-pie \
   tests/profiles.c source/profiles.c source/input_device.c source/button_map.c source/fake_wiimote.c -o tests/profiles.out
ASAN_OPTIONS=detect_leaks=0 ./tests/profiles.out
