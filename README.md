<p align="center">
  <img src="assets/cipher5200-icon.png" alt="Cipher5200 logo — stylized Atari 5200 console and controller" width="300" />
</p>

<h1 align="center">Cipher5200</h1>
<p align="center"><strong>An experimental Atari 5200 emulator for Linux</strong></p>
<p align="center"><strong>v0.2 pre-alpha</strong> · C++17 · Ubuntu / X11 · Standalone shared core</p>
<p align="center">Developed by <strong>HodgkinsStudios</strong></p>

---

## Overview

Cipher5200 is a work-in-progress Atari 5200 emulator with a native X11 desktop frontend and separately compiled `libCipher5200.so` core exposing a versioned C ABI. Version 0.2 expands hardware coverage, timing accuracy and cartridge support over v0.1.

> [!IMPORTANT]
> BIOS and game files are not included. Supply your own legally obtained 2 KiB Atari 5200 BIOS and cartridge images. This project is independent and is not affiliated with or endorsed by Atari.

## Features in v0.2

- Native X11 desktop interface with File and Config menus, BIOS/ROM loading, reset and configurable keyboard/gamepad input.
- Independent C++17 shared core with portable C ABI v1, 6502C CPU and 16 KiB RAM.
- Shared CPU/ANTIC/POKEY timing, scheduled normal DMA, incremental GTIA rendering, player/missile graphics and collision registers.
- POKEY audio, timers, keypad and potentiometer scans; continuous analog input and four controller ports in the core (one active gamepad in the frontend).
- Raw `.a52`, `.bin`, `.rom`, `.car` and single-ROM ZIP loading; standard cartridge maps, Bounty Bob 40 KiB and Super Cart maps through 512 KiB.
- CMake, Makefile and Code::Blocks build paths; 36 regression groups.

## Compatibility

| BIOS-backed startup survey | Result |
|---|---:|
| ROM files tested | 215 |
| Recognizable startup or equivalent | **215/215** |
| Rejected or prematurely halted | 0 |
| Regression groups | **36/36** |

The [complete compatibility chart](docs/COMPATIBILITY.md) lists every tested ROM with its result and observation. These are startup results, not full-game compatibility or hardware-accuracy percentages. Cipher5200 remains pre-alpha; see [hardware accuracy and limitations](docs/ACCURACY.md).

## Requirements

Ubuntu or a compatible Linux distribution with X11/XWayland, C++17 compiler, CMake 3.16+, Make, X11 and zlib development libraries. Optional PulseAudio runtime (`libpulse-simple.so.0`) for audio.

```bash
sudo apt update
sudo apt install build-essential cmake make pkg-config libx11-dev zlib1g-dev python3
```

## Build and run

### Emulator only

```bash
./scripts/build_emulator_only.sh
./build/emulator-only/Cipher5200
```

Keep the executable and its required shared library files together.

### Developer build and tests

```bash
./scripts/build.sh --test
./build/full/Cipher5200
```

Alternatively use `make -j2 && make test`, or open `Cipher5200.workspace` in Code::Blocks. See [Building](docs/BUILDING.md).

## Loading a game

1. Select **File → Load 5200 BIOS** and import a 2 KiB BIOS image.
2. Select **File → Load Atari 5200 ROM / ZIP** and choose a raw cartridge or a ZIP containing exactly one supported ROM.
3. Use **Config → Input configuration** to review or change controls.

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
| [Release notes](docs/RELEASE_NOTES.md) | v0.2 release details |
| [Contributing](CONTRIBUTING.md) | Contribution and testing requirements |

## Project structure

```text
Cipher5200/
├── assets/      # Project logo and icon
├── docs/        # Current public documentation
├── include/     # C ABI and core headers
├── scripts/     # Build and verification tools
├── src/         # Core and native X11 frontend
├── tests/       # Active regression tests
├── CMakeLists.txt
├── Makefile
└── Cipher5200.workspace
```

## Licensing and project status

v0.2 is a pre-alpha source release candidate. No software license has been selected or granted; standard copyright restrictions apply until the owner chooses a license. Atari names and trademarks remain the property of their respective owners. No Atari BIOS or game ROM data is distributed.
