<p align="center">
  <img src="assets/cipher5200-icon.png" width="144" alt="Cipher5200 logo" />
</p>
<h1 align="center">Cipher5200</h1>
<p align="center"><strong>Atari 5200 emulation for Linux</strong><br />C++17 / SDL2</p>
<p align="center">
  <a href="https://github.com/HodgkinsStudios/Cipher5200/releases/tag/v0.3.1"><img alt="Version v0.3.1 pre-alpha" src="https://img.shields.io/badge/version-v0.3.1-2563eb?style=flat-square" /></a>
  <img alt="Linux x86-64" src="https://img.shields.io/badge/platform-Linux%20x86--64-475569?style=flat-square" />
  <img alt="C++17" src="https://img.shields.io/badge/language-C%2B%2B17-00599C?style=flat-square" />
  <a href="docs/COMPATIBILITY.md"><img alt="Reviewed startup 215 of 215" src="https://img.shields.io/badge/startup-215%2F215-16803c?style=flat-square" /></a>
  <a href="docs/TESTING.md"><img alt="Regressions 38 of 38" src="https://img.shields.io/badge/regressions-38%2F38-16803c?style=flat-square" /></a>
  <img alt="Pre-alpha development status" src="https://img.shields.io/badge/status-pre--alpha-64748b?style=flat-square" />
</p>
<p align="center">
  <a href="https://github.com/HodgkinsStudios/Cipher5200/releases/tag/v0.3.1"><strong>Download</strong></a> ·
  <a href="docs/USER_GUIDE.md">User guide</a> ·
  <a href="docs/BUILDING.md">Build from source</a> ·
  <a href="docs/README.md">Documentation</a> ·
  <a href="docs/RELEASE_NOTES.md">Release notes</a> ·
  <a href="#compatibility">Compatibility</a>
</p>

## Overview

Cipher5200 is an Atari 5200 emulator for Linux written in C++17 with an SDL2 desktop frontend. Its standalone shared library exposes a versioned C ABI for integration and automated testing.

| Reviewed startup compatibility | BIOS-backed execution verification | Regression groups |
| :---: | :---: | :---: |
| **215 / 215 (100%)** | **215 / 215** | **38 / 38** |

Startup verdicts are historical; execution verification and regression results are from v0.3.1.

**Source version:** v0.3.1 (pre-alpha).

**Platform support:** Linux (available), Windows and macOS (coming soon).

## Release highlights — v0.3.1

- Updated desktop interface with System, Light and Dark themes, unified preferences and optional Cairo typography.
- Improved four-port controller configuration, native file dialogs and keyboard navigation.
- Retained save states, rewind, TAS, cheats, audio controls and recording.
- Verified all 215 cartridge files with matching historical execution metrics and 38 passing regression groups under GCC and Clang.
- Preserved the hardware core, C ABI v1 and C52RPL2 replay format.

[Release notes](docs/RELEASE_NOTES.md) · [Changelog](CHANGELOG.md) · [Testing and reproduction](docs/TESTING.md)

## Desktop experience

The SDL2 frontend supports configurable analog and keypad input, four controller ports, fullscreen modes, save states, rewind, screenshots, AVI recording and TAS movies. See the [user guide](docs/USER_GUIDE.md) for configuration and controls.

## Compatibility

| Status | Cartridge files | Share |
|---|---:|---:|
| PASS | 215 | 100.00% |
| FAIL | 0 | 0.00% |
| INCONCLUSIVE | 0 | 0.00% |
| **Total** | **215** | **100.00%** |

### Collection breakdown

| Collection | Total | PASS | FAIL | Inconclusive |
|---|---:|---:|---:|---:|
| Commercial collection | 69 | 69 | 0 | 0 |
| Prototypes | 29 | 29 | 0 | 0 |
| Homebrew and hacks | 117 | 117 | 0 | 0 |
| **All files** | **215** | **215** | **0** | **0** |

The tested collection contains 215 cartridge files representing 212 unique cartridge byte images; duplicate files are counted individually. The collection is not exhaustive; additional releases, revisions and homebrew may remain untested. All compatibility percentages refer to this collection only. PASS represents a recognizable title, menu, attract mode, gameplay screen or equivalent startup milestone, not complete gameplay. The reviewed startup observations originate from the historical survey.

All 215 cartridge files completed the v0.3.1 BIOS-backed 600-frame execution verification (129,000 simulated frames), matching historical SHA-256, frame count, CPU position, halt status, nonzero audio sample count and sampled color statistics. A separate 120-frame video/PCM comparison also matched v0.3.0 for every file. Gorf stopped on both builds under earlier Start input but completed the longer execution test. No new independent visual certification or reference-hardware comparison is claimed for this release.

[Complete compatibility register](docs/COMPATIBILITY.md) · [Per-ROM CSV and SHA-256 hashes](docs/ROM_COMPATIBILITY.csv) · [v0.3.1 execution results](docs/verification/v031_startup_execution.csv)

## Hardware accuracy

| Verification | Result |
|---|---|
| CTest regression groups (GCC and Clang) | **38 / 38 passed** |
| Short video/PCM regression comparison against v0.3.0 | **215 / 215 matched** |
| Independent Klaus Dormann NMOS 6502 functional test | Historical PASS |
| Internal arithmetic test coverage | 524,288 combinations |

The core implements all 151 official 6502 instruction encodings, with 242 of 256 total encodings recognized. Shared CPU/ANTIC/POKEY timing, scheduled normal DMA, incremental GTIA rendering and timed controller scans are implemented. The historical independent CPU test was not rerun for v0.3.1; these results do not constitute a universal hardware accuracy percentage.

The [accuracy documentation](docs/ACCURACY.md) describes the diagnostic sources, subsystem coverage and outstanding limitations. A comprehensive scored external diagnostic ROM register has not been established.

[Hardware accuracy and limitations](docs/ACCURACY.md) · [Testing and reproduction](docs/TESTING.md) · [Core architecture](docs/ARCHITECTURE.md)

## Getting started

Download the Linux x86-64 archive and checksum from [v0.3.1 Releases](https://github.com/HodgkinsStudios/Cipher5200/releases/tag/v0.3.1). Extract the archive, install the runtime dependencies and run the included `Cipher5200` executable. Keep the required shared library beside it.

```bash
sudo apt update
sudo apt install libsdl2-2.0-0 libgtk-3-0t64 libcairo2
```

Older Ubuntu releases may use `libgtk-3-0` instead. Cairo is optional; GTK3 is required for native dialogs. The SDL2 desktop targets X11/XWayland.

For source builds, install the compiler and development tools:

```bash
sudo apt install build-essential cmake make zlib1g-dev python3
./scripts/build_emulator_only.sh
./build/emulator-only/Cipher5200
```

Run `./scripts/build.sh --test` for the developer build and regression suite. Makefile and Code::Blocks build paths are also supported. See the [build guide](docs/BUILDING.md) for dependencies, alternative builds and packaging.

### Loading a game

1. Select **File → Import Atari 5200 BIOS…** and import your own legally obtained 2 KiB BIOS.
2. Select **File → Open ROM…** and choose a supported cartridge image or a ZIP containing exactly one supported ROM.
3. Review or remap controls under **Settings → Controller configuration…**.

Alternatively, launch directly:

```bash
./build/emulator-only/Cipher5200 --bios /path/to/5200.rom --rom /path/to/game.a52
```

No BIOS or game files are bundled. Multi-game ZIP archives must be extracted before loading. See [ROM loading](docs/ROM_LOADING.md).

## Features

| Emulation | Desktop and peripherals |
|---|---|
| NTSC Atari 5200; 6502C CPU and 16 KiB RAM | Light/Dark/System appearance; windowed and fullscreen modes |
| ANTIC display lists, scheduled normal DMA and GTIA player/missile graphics | Four configurable controller ports, analog sticks and 12-key keypad |
| POKEY four-channel sound, timers, IRQs and keypad/POT scans | Keyboard/gamepad remapping, hotplug discovery and POKEY channel controls |
| Standard cartridge maps, Bounty Bob 40 KiB and Super Cart maps through 512 KiB | Raw .a52, .bin, .rom, .car and single-ROM ZIP loading |
| Standalone shared core and portable C ABI v1 | Five save slots, bounded rewind, fast-forward and 25/50/100% speed |
| Owner-supplied 2 KiB Atari 5200 BIOS | TAS recording/playback, RAM freeze cheats, PNG and AVI/PCM capture |

## Controls

| Action | Default |
| :--- | :--- |
| Direction | Arrow keys |
| Bottom / top fire | Z / X |
| Controller Start / Pause / Reset | Enter / P / R |
| Keypad 0–9 | Number row 0–9 |
| Keypad * / # | Minus / Equals |
| Open ROM | Ctrl+O |
| Display mode cycle / ordinary fullscreen | Esc / F11 |
| Save / load / next slot | F5 / F8 / F6 |
| Screenshot | F9 |
| Start / stop AVI | F10 / F12 |
| Rewind / fast-forward | Hold Q / T |
| Configure keyboard or controller | Settings → Controller configuration |

See the [user guide](docs/USER_GUIDE.md) for controller input, save file locations, save-state behavior and capture settings.

## Known limitations

- Cipher5200 is pre-alpha and is not cycle-exact. CPU interrupt/reset edge cases, abnormal ANTIC DMA, GTIA color-clock and raster timing, POKEY serial and analog behavior remain areas of development.
- Physical gamepads, simultaneous multiplayer controller behavior, trackball support, analog calibration, real audio devices, high-DPI displays and target-host performance are not fully implemented or verified.
- Save states are fast cached snapshots within the same session; persistent states reconstruct the machine by replaying input from reset using the same BIOS and ROM identity. Long restorations can take time.
- Raw cartridge mapper ambiguity and additional hardware variants remain limitations. ZIP loading supports a single cartridge image, not multi-game archives.
- Compatibility is startup-based, not full-game playability. No proprietary BIOS or game files are included.

## Documentation

| Getting started | Technical reference |
|---|---|
| [User guide](docs/USER_GUIDE.md) | [Core architecture](docs/ARCHITECTURE.md) |
| [Build and installation](docs/BUILDING.md) | [Hardware accuracy](docs/ACCURACY.md) |
| [ROM loading](docs/ROM_LOADING.md) | [Compatibility register](docs/COMPATIBILITY.md) |
| [Release notes](docs/RELEASE_NOTES.md) | [Testing and verification](docs/TESTING.md) |
| [Changelog](CHANGELOG.md) | [Shared core ABI](docs/CORE_ABI.md) |
| [Contributing](CONTRIBUTING.md) | [Third-party notices](NOTICE.md) |

See the [documentation index](docs/README.md) for additional technical references.

## Reporting issues

Please include the Cipher5200 version, Linux distribution, cartridge format and SHA-256, BIOS SHA-256 when relevant, expected and observed behavior, and steps to reproduce. Search [existing issues](https://github.com/HodgkinsStudios/Cipher5200/issues) first. Do not attach copyrighted game ROMs or firmware.

## Acknowledgements

Cipher5200 benefits from independent hardware research, diagnostic suites and the Atari preservation community.

| Project or reference | Contribution |
| :--- | :--- |
| Altirra Hardware Reference Manual | Atari hardware documentation used during core development. |
| Atari 5200 technical and developer documentation | Console architecture, memory mapping and hardware behavior. |
| Atari800 | Historical reference for Atari 5200 memory decoding. |
| Klaus Dormann's NMOS 6502 functional test | Independent CPU functional verification. |
| [CipherNES](https://github.com/HodgkinsStudios/CipherNES) and [CipherSMS](https://github.com/HodgkinsStudios/CipherSMS) | Shared desktop components and interface design. |

For full attribution and licensing information, see [Notices](NOTICE.md).

## License

An overall software license has not yet been selected for the original Cipher5200 source. Adapted MIT-licensed components retain their original copyright and license notices; see [Notices](NOTICE.md) for details. No commercial game ROMs or BIOS images are distributed.

Atari and Atari 5200 are trademarks of their respective owners. Cipher5200 is an independent HodgkinsStudios project and is not affiliated with or endorsed by Atari.
