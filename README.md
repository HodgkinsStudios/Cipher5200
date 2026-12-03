<p align="center">
  <img src="assets/cipher5200-icon.png" alt="Cipher5200 logo — stylized Atari 5200 console and controller" width="300" />
</p>

<h1 align="center">Cipher5200</h1>
<p align="center"><strong>An experimental Atari 5200 emulator for Linux</strong></p>
<p align="center"><strong>v0.3 pre-alpha</strong> · C++17 · Ubuntu / SDL2 · Standalone shared core</p>
<p align="center">Developed by <strong>HodgkinsStudios</strong></p>

---

## Overview

Cipher5200 is a work-in-progress Atari 5200 emulator with a CipherSMS-style SDL2 desktop frontend and separately compiled `libCipher5200.so` core exposing a versioned C ABI. Version 0.3 is the UI/frontend update, retaining the v0.2 hardware baseline and C ABI v1.

> [!IMPORTANT]
> BIOS and game files are not included. Supply your own legally obtained 2 KiB Atari 5200 BIOS and cartridge images. This project is independent and is not affiliated with or endorsed by Atari.

## Features in v0.3

- CipherSMS-style dark desktop, nine menus, native GTK3 file/folder chooser, ROM drag-and-drop, pause, reset, fullscreen and stretched fullscreen.
- Four-port controller configuration with analog sticks, 12-key keypad, remappable keyboard/gamepad controls and hotplug discovery.
- Five save slots (instant cached restoration in the same session; deterministic input replay across sessions), bounded rewind, fast-forward, 25/50/100% speed, TAS recording/playback, raw RAM freeze cheats, PNG screenshots and AVI recording with PCM audio, configurable output location, POKEY channel controls and About panel.
- Independent C++17 shared core with portable C ABI v1, 6502C CPU and 16 KiB RAM.
- Shared CPU/ANTIC/POKEY timing, scheduled normal DMA, incremental GTIA rendering, player/missile graphics and collision registers.
- POKEY audio, timers, keypad and potentiometer scans; continuous analog input and four controller ports in the core (four configurable ports in the SDL2 frontend).
- Raw `.a52`, `.bin`, `.rom`, `.car` and single-ROM ZIP loading; standard cartridge maps, Bounty Bob 40 KiB and Super Cart maps through 512 KiB.
- CMake, Makefile and Code::Blocks build paths; 37 regression groups.

## Compatibility

The ROM startup survey below is inherited from v0.2; it has not been repeated for v0.3.

| BIOS-backed startup survey | Result |
|---|---:|
| ROM files tested | 215 |
| Recognizable startup or equivalent | **215/215** |
| Rejected or prematurely halted | 0 |
| Regression groups | **37/37** (v0.3 regression run) |

The [complete compatibility chart](docs/COMPATIBILITY.md) lists every tested ROM with its result and observation. These are startup results, not full-game compatibility or hardware-accuracy percentages. Cipher5200 remains pre-alpha; see [hardware accuracy and limitations](docs/ACCURACY.md).

## Requirements

Ubuntu or a compatible Linux distribution with X11/XWayland, C++17 compiler, CMake 3.16+, Make, zlib development libraries, SDL2 runtime and GTK3 runtime for native dialogs. The optional legacy X11 frontend additionally needs X11 development libraries.

```bash
sudo apt update
sudo apt install build-essential cmake make zlib1g-dev python3 libsdl2-2.0-0 libgtk-3-0
```

## Build and run

### Emulator only

```bash
./scripts/build_emulator_only.sh
./build/emulator-only/Cipher5200
```

Keep the executable and its required shared library files together. GTK3 may be packaged as `libgtk-3-0t64` on recent Ubuntu releases. See the [user guide](docs/USER_GUIDE.md) for save-state replay limitations and keyboard defaults.

### Developer build and tests

```bash
./scripts/build.sh --test
./build/full/Cipher5200
```

Alternatively use `make -j2 && make test`, or open `Cipher5200.workspace` in Code::Blocks. See [Building](docs/BUILDING.md).

## Loading a game

1. Select **File → Load 5200 BIOS** and import a 2 KiB BIOS image.
2. Select **File → Load Rom** and choose a raw cartridge or a ZIP containing exactly one supported ROM.
3. Use **Configure → Controller Input** to review or change controls.

```bash
./build/emulator-only/Cipher5200 --bios /path/to/5200.rom --rom /path/to/game.a52
```

Multi-game ZIPs are not supported directly; extract the individual cartridge first. See [ROM loading](docs/ROM_LOADING.md).

## Documentation

| Document | Description |
|---|---|
| [Compatibility](docs/COMPATIBILITY.md) | Complete per-ROM startup chart and results |
| [Testing](docs/TESTING.md) | Verification and reproducible surveys |
| [Accuracy](docs/ACCURACY.md) | Hardware implementation and outstanding limitations |
| [Architecture](docs/ARCHITECTURE.md) | Core and frontend structure |
| [Building](docs/BUILDING.md) | Build instructions and dependencies |
| [ROM loading](docs/ROM_LOADING.md) | Supported cartridge maps and ZIP limits |
| [Core ABI](docs/CORE_ABI.md) | Shared-library API |
| [Changelog](CHANGELOG.md) | Release history |
| [User guide](docs/USER_GUIDE.md) | Desktop controls, capture, states and TAS |
| [Release notes](docs/RELEASE_NOTES.md) | v0.3 release details |
| [Contributing](CONTRIBUTING.md) | Contribution and testing requirements |

## Project structure

```text
Cipher5200/
├── assets/      # Project logo and icon
├── docs/        # Current public documentation
├── include/     # C ABI and core headers
├── scripts/     # Build and verification tools
├── src/         # Core and SDL2 desktop (optional legacy X11)
├── tests/       # Active regression tests
├── CMakeLists.txt
├── Makefile
└── Cipher5200.workspace
```

## Licensing and project status

v0.3 is a pre-alpha local release candidate. No overall Cipher5200 software license has been selected; the imported MIT-licensed UI components retain their original notices (see [Notices](NOTICE.md)). Atari names and trademarks remain the property of their respective owners. No Atari BIOS or game ROM data is distributed.
