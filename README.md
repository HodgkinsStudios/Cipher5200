<p align="center">
  <img src="assets/cipher5200-icon.png" alt="Cipher5200 logo — stylized Atari 5200 console and controller" width="300" />
</p>

<h1 align="center">Cipher5200</h1>
<p align="center"><strong>An experimental Atari 5200 emulator for Linux</strong></p>
<p align="center">
  <strong>v0.1 pre-alpha</strong> · C++17 · Ubuntu / X11 · Standalone shared core
</p>

<p align="center">
  Developed by <strong>HodgkinsStudios</strong>
</p>

---

## Overview

**Cipher5200** is a work-in-progress Atari 5200 emulator built in **C++17** with a native **X11 desktop frontend** and a separately compiled **`libCipher5200.so`** core. The core exposes a versioned **C ABI v1** so that applications can interact with the emulator independently of its Linux frontend.

Version **0.1** provides a functional development baseline, not an accuracy or game-compatibility guarantee. Several important ANTIC, GTIA, POKEY, timing and cartridge-mapping behaviors still require more accurate modeling and reference-hardware validation. **No commercial game is currently certified fully playable.** See the [hardware accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) for a subsystem-by-subsystem assessment.

> [!IMPORTANT]
> **BIOS and game files are not included.** You must supply a legally obtained Atari 5200 BIOS (2 KiB) and your own cartridge images. This project is independent and is not affiliated with, sponsored by, or endorsed by Atari.

## Features in v0.1

- **Native Linux desktop application:** X11 frontend with File and Config menus, ROM/BIOS loading, configuration and input mapping.
- **Independent emulator core:** `libCipher5200.so` with an opaque-handle C interface (`CIPHER5200_ABI_VERSION == 1`).
- **Atari 5200 hardware emulation:** CPU, 16 KiB RAM, BIOS mapping, ANTIC graphics, GTIA player/missile functions, POKEY timers/audio/input and cartridge decoding — all **partial**, with known limitations.
- **Raw and ZIP ROM input:** `.a52`, `.bin`, `.rom`, `.car`, or a ZIP containing **exactly one** supported ROM file; stored and Deflate ZIP compression with CRC checks and resource limits.
- **Build choices:** CMake, Makefile and the existing Code::Blocks project files, plus separate full-developer and emulator-only scripts.
- **Regression suite:** 21 deterministic test groups that exercise selected CPU, graphics, sound, input, API and ZIP-loading behaviors.

## Requirements

- Ubuntu Linux or another compatible Linux distribution with **X11 / XWayland**
- A C++17 compiler, CMake 3.16+, Make, `pkg-config`, X11 development headers and zlib
- An externally supplied Atari 5200 BIOS and legally obtained cartridge image
- Optional: PulseAudio runtime (`libpulse-simple.so.0`) for audio output; `xvfb` for headless frontend smoke testing

Install the build dependencies on Ubuntu:

```bash
sudo apt update
sudo apt install build-essential cmake make pkg-config libx11-dev zlib1g-dev python3
```

## Build and run

### Emulator only (recommended for users)

```bash
./scripts/build_emulator_only.sh
./build/emulator-only/Cipher5200
```

The script builds the X11 executable **and** its required `libCipher5200.so` shared library; it does **not** build the test executables. Run it from a checked-out copy of the project. Keep the executable and its required shared-library files together when distributing a binary build.

### Full developer build and tests

```bash
./scripts/build.sh --test
./build/full/Cipher5200
```

The full script builds the emulator, the standalone core and all **21** regression test targets, then executes CTest. The Makefile alternative is `make -j2 && make test`; the Code::Blocks workspace is `Cipher5200.workspace`.

See [Building](docs/BUILDING.md) for CMake options, troubleshooting, and virtual-display checks.

## Loading a game

1. Launch `Cipher5200`.
2. Select **File → Load 5200 BIOS** and choose your own 2 KiB BIOS image. The emulator stores an imported copy in its user-data directory.
3. Select **File → Load Atari 5200 ROM / ZIP** and choose a supported raw cartridge or single-ROM ZIP archive.
4. Use **Config → Input configuration** to review or change keyboard/controller mappings.

Alternatively, the executable supports these command-line arguments:

```bash
./build/emulator-only/Cipher5200 --bios /path/to/5200.rom --rom /path/to/game.a52
./build/emulator-only/Cipher5200 --rom /path/to/single-game.zip
./build/emulator-only/Cipher5200 --help
```

A multi-game ROM collection ZIP is **not** supported as a single input. Unsupported cartridge formats and corrupted or ambiguous ZIP files are rejected. See [ROM and ZIP loading](docs/ROM_LOADING.md).

## Compatibility and accuracy

**The project remains pre-alpha.** The current automated suite passing does not establish cycle accuracy, visual fidelity, audio quality, real-device input behavior, game completion or full-speed playability. A historical CP19 survey of **203/208 ROM images** completing 360 approximate frame budgets measures only short-term execution progress; it is **not** a compatibility percentage.

| Area | Present state | Main limitation |
|---|---|---|
| CPU | 235/256 opcode encodings recognized | Not bus-cycle exact; 21 encodings unsupported |
| ANTIC and GTIA | Functional drawing and partial DMA/sprite behavior | Scanline timing, priority and collision edge cases |
| POKEY | Timers, IRQ, audio and keypad modeled | Hardware clock phases and analog sound approximated |
| Cartridges | Common 4/8/16/32 KiB, Bounty Bob 40 KiB paths | Uncommon/large mappers not implemented |
| ZIP loading | Single-ROM stored/Deflate ZIP, CRC checks | No multi-ROM selection, ZIP64 or encryption |

Read the [complete accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) and [compatibility evidence](docs/COMPATIBILITY.md) before interpreting the results.

## Documentation

| Document | What it covers |
|---|---|
| [Building and testing](docs/BUILDING.md) | Dependencies, scripts, CMake, Makefile, Code::Blocks |
| [Architecture](docs/ARCHITECTURE.md) | Core/frontend layout and emulator subsystems |
| [System completeness and accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) | Detailed hardware implementation status and known gaps |
| [ROM and ZIP loading](docs/ROM_LOADING.md) | Supported inputs and archive validation limits |
| [C ABI reference](docs/CORE_ABI.md) | Public shared-library API and ownership rules |
| [Test results](docs/TEST_RESULTS.md) | Reproducible results and evidence boundaries |
| [Compatibility and limitations](docs/COMPATIBILITY.md) | What test results do and do not prove |
| [Current development status](docs/DEVELOPMENT_STATUS.md) | Release-readiness and future priorities |
| [Changelog](CHANGELOG.md) | Release history |
| [v0.1 release notes](docs/RELEASE_NOTES_v0.1.md) | Prepared GitHub release description |
| [Release checklist](docs/RELEASE_CHECKLIST.md) | Outstanding publication decisions |
| [Contributing](CONTRIBUTING.md) | Build/test expectations for contributions |

## Project layout

```text
Cipher5200/
├── assets/                 # Project artwork and app icon
├── docs/                   # Public technical documentation
│   └── evidence/           # Historical CSV test evidence (no ROM bytes)
├── include/Cipher5200/     # Public C ABI and core headers
├── scripts/                # Developer and emulator-only build scripts
├── src/core/               # Emulated hardware and C ABI implementation
├── src/frontend/           # Original native X11 frontend
├── tests/                  # Deterministic regression tests
├── CMakeLists.txt
├── Makefile
└── Cipher5200.workspace    # Code::Blocks workspace
```

## Project status and licensing

Cipher5200 **v0.1 is a pre-alpha source release candidate**; gameplay compatibility and hardware accuracy are still under development. The repository is prepared for GitHub publication but **no software license has been selected or granted in this package**. Before public release, the project owner must choose and include a `LICENSE` file; in the absence of one, standard copyright restrictions apply.

All Atari names, hardware markings and trademarks remain the property of their respective owners. The icon is project artwork and does not imply Atari endorsement. No copyrighted Atari BIOS or game-ROM data is supplied.
