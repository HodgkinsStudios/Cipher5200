# Cipher5200 — Developer Building Guide

**Target:** Ubuntu Linux, C++17, Code::Blocks-compatible project. **Interface:** SDL2 desktop (X11/XWayland), separate `libCipher5200.so` core. No BIOS or game files are distributed.

## Prerequisites

```bash
sudo apt update
sudo apt install build-essential cmake make zlib1g-dev python3 libsdl2-2.0-0 libgtk-3-0
```

Install `xvfb` for virtual-display smoke checks. SDL2 and GTK3 are loaded at runtime; no SDL2 or GTK3 development headers are needed. GTK3 may be called `libgtk-3-0t64` on newer Ubuntu. Missing GTK3 disables native file/folder dialogs, but command-line and drag/drop media loading remain available.

## Recommended scripts

The scripts are independent and deliberately use **different CMake build directories**, so test executables never contaminate an emulator-only build:

```bash
./scripts/build_emulator_only.sh      # executable + libCipher5200.so only
./build/emulator-only/Cipher5200

./scripts/build.sh                    # emulator, core and 37 CTest groups
./scripts/build.sh --test             # rebuild and run all 37 CTest groups
./build/full/Cipher5200
```

Both scripts accept `CIPHER5200_JOBS` (default `2`), `CIPHER5200_BUILD_TYPE` (default `Release`) and `CIPHER5200_BUILD_DIR` overrides. Do **not** point both scripts at the same build directory: CMake option values are cached. Build output stays under `build/` and is excluded from source ZIPs.

## Makefile alternative

```bash
make -j2                       # SDL2 desktop executable and standalone shared core
make test                      # builds and runs all legacy and v0.3 regression tests
make clean                     # removes only the Makefile's build/ tree
./build/Cipher5200
```

`make clean` deletes `build/` including CMake-generated builds. Use a separate out-of-tree directory if preserving other build results matters.

## Direct CMake alternative

```bash
cmake -S . -B out -DCMAKE_BUILD_TYPE=Release \
  -DCIPHER5200_BUILD_UI=ON -DCIPHER5200_BUILD_TESTS=OFF -DBUILD_TESTING=OFF
cmake --build out --parallel 2
./out/Cipher5200
```

To build tests, set `-DCIPHER5200_BUILD_TESTS=ON -DBUILD_TESTING=ON` in a fresh directory and run `ctest --test-dir out --output-on-failure`. The portable C ABI is checked with a C11 test; see [Core ABI](CORE_ABI.md).

## Code::Blocks

Open `Cipher5200.workspace` in Code::Blocks. The existing custom-make `.cbp` projects and Makefile integration are preserved. The default Makefile target builds the SDL2 desktop. For the original X11 frontend, configure CMake with `-DCIPHER5200_BUILD_LEGACY_X11=ON` (requires `pkg-config libx11-dev`); run `Cipher5200_Legacy`.

## Smoke check

```bash
sudo apt install xvfb
./tests/frontend_x11_smoke.sh   # uses Makefile build/Cipher5200
```

A successful Xvfb smoke check confirms that the frontend creates/exits a desktop window; it is **not** a gameplay, controller or audio certification. You must provide your own legally obtained 2 KiB Atari 5200 BIOS and appropriate cartridge image to run games.

For the new hotkey and capture smoke check (requires `xvfb`, `xauth`, `libxtst6`):

```bash
xvfb-run -a -s '-screen 0 1280x900x24' python3 tests/frontend_desktop_smoke.py build/full/Cipher5200
```
