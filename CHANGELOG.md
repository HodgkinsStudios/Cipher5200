# Changelog

This file records public-facing changes to **Cipher5200**. Internal checkpoint numbers identify development history, not separate end-user versions.

## [Unreleased] — GitHub v0.1 preparation (15 November 2026)

### Documentation and packaging
- Replaced the internal source index with a GitHub-ready README, including the Cipher5200 icon.
- Added architecture, compatibility, development-status, contribution and release-checklist documentation.
- Added continuous integration for Linux CMake builds, 21 deterministic tests, emulator-only build and Xvfb window smoke check.
- Consolidated internal Google Drive handoff instructions outside the GitHub-ready source tree.
- Preserved the C++17 core, native X11 frontend, C ABI v1, ROM/ZIP loader and existing tests without introducing emulator hardware changes.

## [0.1.0-pre-alpha] — Functional baseline (CP20/CP21)

- Implemented a native X11 frontend with separate `libCipher5200.so` core and public C ABI v1.
- Added BIOS loading, input mapping, common cartridge layouts and partial CPU, ANTIC, GTIA and POKEY emulation.
- Added safe single-ROM ZIP loading (stored/Deflate, CRC validation, size and structural checks).
- Consolidated 21 deterministic regression groups and cleaned generated/obsolete project files.
- Audited source completeness; documented significant timing, graphics, audio and compatibility limitations.

**Note:** `0.1.0-pre-alpha` denotes development maturity, not certification of game playability.
