# Changelog

## v0.3.1 — CipherNES desktop overhaul (local candidate)

- Six menus, seven-section Preferences, system/light/dark appearance, Cairo text with bitmap fallback, compact controls, redesigned four-port controller configuration, idle screen, keyboard navigation and shortcut reference.
- Preserve host commands and C52RPL2 replay data; standalone paths confined to the application root (including custom automatic AVI locations).
- Original core and public headers unchanged. Release CTest: 38/38; 215/215 ROM comparison matches; fresh 600-frame execution survey completes 215/215 with matching historical metrics. Virtual-display interaction, cross-session restore, GTK chooser and synthetic TAS playback pass. Historical visual startup compatibility is not newly certified.
- No GitHub writes. Physical device and target-host checks remain pending. Fix release version guard, relative runtime library path, no-Cairo menu layout and Makefile storage-test registration.

## v0.3.0 — UI/Frontend update (local pre-alpha candidate)

- Ported the CipherSMS SDL2 desktop style, native GTK3 file/folder chooser, menus, status bar, About panel, fullscreen modes, toasts and capture tools.
- Added four-port input remapping, analog controller axes, keypad, hotplug discovery, host speed control, mute and POKEY channel selection.
- Added five save slots with cached in-process snapshots and persistent checked input replay, bounded rewind, TAS input files, and per-ROM RAM freeze codes.
- Preserved hardware execution and C ABI v1; added opaque clone, RAM-only write and host audio-mask hooks. Legacy X11 frontend remains optional.
- Updated CMake, Makefile, Code::Blocks, local CI configuration and documentation. 37/37 regression groups and virtual-display desktop smoke passed; no new full-collection compatibility claim.

## v0.2.0 — Pre-alpha (release candidate)

### Hardware and compatibility
- Corrected NMOS decimal flags, CPU bus sequences and interrupt polling; expanded instruction coverage to 242 encodings.
- Added shared CPU/ANTIC/POKEY timing, scheduled normal DMA and display-list, character, bitmap and player/missile fetches.
- Added incremental raster rendering, sprite latching, corrected GTIA mixing and special modes, ANTIC reflection and scrolling, interrupt status bits and suspended DMA behavior.
- Added 64–512 KiB Super Cart mappings, CART type 20 and checksum validation; improved general raw 16 KiB mapper inference and debugger reads.
- Added four core controller ports, continuous analog input, timed POKEY keypad and potentiometer scans, and nominal full 1–228 POT range.
- Corrected ANTIC register address decoding, resolving Bounty Bob's black screen; full POT range enables right rotation in the Doom demo. No title-specific core patches.
- Expanded active regression coverage from 21 to 36 groups. Prior independent NMOS CPU functional test passed.

### Release preparation
- Refreshed version metadata, logo-first README, public documentation and GitHub templates; removed historical checkpoint logs and superseded reports from the publication tree.
- Retained the existing X11 application, C ABI v1, Code::Blocks projects, Makefile, CMake, both build scripts and all active regression tests.
- See [Compatibility](docs/COMPATIBILITY.md) for the complete per-ROM v0.2 survey and its limits.

## v0.1.0 — Pre-alpha

Initial native X11 application, standalone shared core and C ABI v1, CPU/ANTIC/GTIA/POKEY emulation, BIOS import, common cartridge maps, single-ROM ZIP loading, configurable input and 21 regression groups.
