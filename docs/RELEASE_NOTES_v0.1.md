# Cipher5200 v0.1 — Pre-alpha

**HodgkinsStudios · Atari 5200 emulator · Ubuntu Linux / X11 · C++17**

Cipher5200 is an experimental emulator with a standalone `libCipher5200.so` core, native X11 frontend and a public C ABI v1. This first release candidate shares its development baseline for testing and contribution; it is **not** an assertion of cycle accuracy or finished game compatibility.

## Highlights

- Independent emulator core and native Linux X11 frontend.
- Support for externally supplied 2 KiB BIOS and common raw Atari 5200 cartridge layouts.
- Bounded single-ROM ZIP loading with stored/Deflate compression, CRC checks and rejection of invalid or ambiguous archives.
- Basic keyboard/gamepad input mapping, frame output and audio generation.
- CMake, Makefile, and Code::Blocks project support with dedicated emulator-only and developer build scripts.
- 21 deterministic CTest groups passing on the GitHub-preparation source baseline.

## Known limitations

Timing and accuracy gaps remain in CPU/ANTIC arbitration, ANTIC and GTIA graphics, POKEY timers and audio, and uncommon cartridge mappers. **No games are yet certified fully playable.** The historical 203/208 ROM execution-budget result must not be interpreted as a playability percentage.

## Requirements

Linux with X11/XWayland, C++17 build tools, X11 development headers, zlib, and a legally acquired Atari 5200 BIOS and cartridge image. No proprietary BIOS or game files are distributed.

## Documentation

Start with [README](../README.md), [Building](BUILDING.md), [ROM/ZIP Loading](ROM_LOADING.md), [Compatibility](COMPATIBILITY.md), and the [System Completeness and Accuracy Audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).

**Publication note:** These release notes are prepared for a future GitHub release; no public tag, release or software license is issued by the preparation package. The owner must approve a license before publishing.
