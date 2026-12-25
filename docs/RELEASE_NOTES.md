# Cipher5200 — v0.3.1 release notes

[Documentation index](README.md) · [Project README](../README.md)

Pre-alpha release for Linux (SDL2, C++17, shared core ABI v1).

## Highlights

- Updated six-menu SDL2 desktop, system/light/dark themes, optional Cairo typography, seven-section Preferences, compact controls and keyboard navigation.
- Redesigned four-port Atari 5200 controller configuration, native GTK3 file dialogs, drag-and-drop, status bar, idle screen and shortcut reference.
- Retained save states, rewind, TAS, RAM freeze cheats, POKEY channel controls, PNG screenshots, AVI/PCM recording and fullscreen modes.
- Standalone application data under `~/.local/share/HodgkinsStudios/Cipher5200/`; custom automatic capture locations are confined to that root. Existing external files are not moved or deleted.
- Hardware core and public API headers unchanged; existing C52RPL2 input replay format retained. Optional legacy X11 frontend remains available from source.

## Verification

- 38/38 CTest groups pass with GCC and Clang.
- Fresh BIOS-backed 600-frame survey: 215/215 cartridge files complete (212 unique byte images, 129,000 frames). All recorded CPU/audio/color and execution statistics match the historical survey.
- Independent short 120-frame v0.3.0 comparison: 215/215 match, including an identical Gorf stop under earlier Start input; Gorf completes the longer survey.
- Virtual-display save/load across restarts, PNG, AVI, fullscreen, native ROM chooser and synthetic TAS record/playback pass. Makefile build/tests, legacy X11 smoke and extracted release package smoke also pass.

Historical title-screen observations are not a new full-game or hardware-accuracy certification. Physical gamepads, speaker output, actual high-DPI compositor behavior and target-host performance still require testing.

## Linux package

CI targets Ubuntu 24.04 x86-64. Extract the archive, keep the executable and shared library together, and install SDL2 plus GTK3 runtimes (Cairo recommended). See the bundled README and user guide. No proprietary BIOS or game files are included; supply your own 2 KiB Atari 5200 BIOS and cartridge images.
