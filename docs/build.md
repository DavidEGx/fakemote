# Build from FAKEMOTE root

Initialize the pinned EGC dependency once. CMake stages the patched
sources in its build tree. Native tests and diagnostic apps use build-2c/egc.

```sh
git submodule update --init --recursive
sh patches/prepare-egc.sh
```

Run native tests with GCC and build the standalone app with devkitPro.

```sh
ASAN_OPTIONS=detect_leaks=0 make -C ultimate2c-usbtest test
docker run --rm --network none --user "$(id -u):$(id -g)" -v "$PWD:/src:ro" -v "$PWD/build-2c:/src/build-2c" -v "$PWD/ultimate2c-usbtest:/src/ultimate2c-usbtest" -w /src/ultimate2c-usbtest devkitpro/devkitppc@sha256:04bab308c032848c1ca5a09c02b4aaa4d505efd7996aab05b9a4eb15231b2868 make -B
(cd ultimate2c-usbtest && zip -j ../ultimate2c-usbtest.zip README.md && zip ../ultimate2c-usbtest.zip apps/ultimate2c-usbtest/{boot.dol,meta.xml})
sha256sum ultimate2c-usbtest/apps/*/boot.dol
```

Alternatively run make -C ultimate2c-usbtest with DEVKITPRO and DEVKITPPC set, devkitPPC GCC 16.2.0, libogc 3.2.1, libfat-ogc 2.1.0 and elf2dol. No ARM SDK needed for this app.

For the experimental FAKEMOTE module use devkitpro/devkitarm (GCC 16.1.0), CMake and stripios from Leseratte10/d2xl-cios 4aa0fa21ac2108eee422b8294128ea7cbe858c8e (GPLv2 or later). Compile stripios/main.cpp with g++ into a directory on PATH. With the pinned submodule initialized run

```sh
cmake -S . -B /tmp/fm-build -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/cmake/devkitARM.cmake"
cmake --build /tmp/fm-build --target app
```

## Experimental original Wii installer

Obtain the pinned upstream installer. The packager verifies its SHA-256 digest.
Older 252, 253 and 251 package names in the test log refer to historical
binaries. Use the 2CB instructions below for current source.

```sh
curl -fSL https://github.com/wiidev/d2x-cios/releases/download/d2x-v11-beta3/d2x-v11-beta3.zip -o /tmp/d2x-v11-beta3.zip
```

## Automatic profiles

The generated include is checked in with the source. Refresh only when
updating GameTDB. Run the Python commands on the host.

```sh
curl -fSL 'https://www.gametdb.com/wiitdb.zip?LANG=EN' -o /tmp/fm-games.zip
python3 packaging/profiles.py /tmp/fm-games.zip
sh tests/profiles.sh
sh tests/sideways.sh
sh tests/pointer.sh
```

With the same devkitARM and stripios setup as above run

```sh
cmake -S . -B build-2c/profiles-ab -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/cmake/devkitARM.cmake" -DULTIMATE2C_PROFILES=ON -DCMAKE_C_FLAGS=-fstack-usage
cmake --build build-2c/profiles-ab --target app
python3 packaging/make_wii.py /tmp/d2x-v11-beta3.zip --profiles-ab
```

If stripios was compiled for a newer host libc than the devkitARM container,
build target fakemote instead and run stripios on the host with
build-2c/profiles-ab/fakemote.elf and build-2c/profiles-ab/FAKEMOTE.app as arguments.
See packaging/profiles-ab.md for controls, storage, hardware tests and rollback.
