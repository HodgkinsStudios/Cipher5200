# Cipher5200 — Developer Building Guide

**Target:** Ubuntu Linux, C++17, Code::Blocks-compatible project. **Interface:** native X11/XWayland, separate `libCipher5200.so` core. No BIOS or game files are distributed.

## Prerequisites

```bash
sudo apt update
sudo apt install build-essential cmake make pkg-config libx11-dev zlib1g-dev python3
```

Install `xvfb` for virtual-display smoke checks. Optional audio is resolved at runtime from `libpulse-simple.so.0` by `dlopen`; missing PulseAudio means sound is unavailable, not a compile error.

## Recommended scripts

The scripts are independent and deliberately use **different CMake build directories**, so test executables never contaminate an emulator-only build:

```bash
./scripts/build_emulator_only.sh      # executable + libCipher5200.so only
./build/emulator-only/Cipher5200

./scripts/build.sh                    # emulator, core and 21 test targets
./scripts/build.sh --test             # rebuild and run all 21 CTest groups
./build/full/Cipher5200
```

Both scripts accept `CIPHER5200_JOBS` (default `2`), `CIPHER5200_BUILD_TYPE` (default `Release`) and `CIPHER5200_BUILD_DIR` overrides. Do **not** point both scripts at the same build directory: CMake option values are cached. Build output stays under `build/` and is excluded from source ZIPs.

## Makefile alternative

```bash
make -j2                       # native X11 executable and standalone shared core
make test                      # builds and runs all 21 headless test groups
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

Open `Cipher5200.workspace` in Code::Blocks. The existing custom-make `.cbp` projects and Makefile integration are preserved. If the IDE does not inherit `pkg-config`'s X11 discovery, install the Ubuntu packages above and use the existing make targets.

## Smoke check

```bash
sudo apt install xvfb
./tests/frontend_x11_smoke.sh   # uses Makefile build/Cipher5200
```

A successful Xvfb smoke check confirms that the frontend creates/exits a native X11 window; it is **not** a gameplay, controller or audio certification. You must provide your own legally obtained 2 KiB Atari 5200 BIOS and appropriate cartridge image to run games.
