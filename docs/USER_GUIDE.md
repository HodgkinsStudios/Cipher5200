# Cipher5200 — User guide

[Documentation index](README.md) · [Project README](../README.md)

The SDL2 desktop supports NTSC Atari 5200 emulation with four configurable controller ports. The core still requires a 2 KiB BIOS. No ROM or BIOS is included.

## Menus

| Menu | Available controls |
|---|---|
| File | Open ROM, Import Atari 5200 BIOS, Quit |
| Emulation | Pause, reset, save/load state, slot 1–5, speed 25/50/100% |
| View | Windowed, fullscreen, stretched fullscreen, status bar, screenshot |
| Settings | Preferences, controller configuration, four port toggles, mute, POKEY channels, hardware |
| Tools | Video recording (start/stop/timer/toast/folder), TAS (record/play/stop/reset), RAM cheats |
| Help | Keyboard shortcuts, About Cipher5200 |

ESC cycles windowed → aspect-preserving fullscreen → stretched fullscreen → windowed. F11 toggles ordinary fullscreen. In fullscreen, move the mouse to the top edge to access menus. ESC also cancels binding capture or returns from configuration pages. Menus and settings suspend gameplay; native GTK3 dialogs run in a separate helper. Ctrl+O opens a ROM. F1 opens menu navigation; use arrows and Enter, or Esc to close. Preferences has General, Video, Audio, Input, Emulation, Recording and Advanced sections. System/light/dark appearance and status bar settings persist. Drag a supported ROM or single-ROM ZIP onto the window.

## Default keyboard and controller bindings

| Action | Default keyboard |
|---|---|
| Direction | Arrow keys |
| Bottom / top fire | Z / X |
| Controller Start / Pause / Reset | Enter / P / R |
| Keypad 0–9 | Number row 0–9 |
| Keypad * / # | Minus / Equals |
| Save / load state | F5 / F8 |
| Next slot | F6 |
| Screenshot | F9 |
| Start / stop AVI | F10 / F12 |
| Rewind (hold) / fast-forward (hold) | Q / T |

The 5200's Pause and Reset buttons are console controller inputs, distinct from Emulation → Pause emulation and Emulation → Reset emulator. Q is rewind instead of SMS's R because R is assigned to the 5200 Reset button. The default keyboard is assigned to port 1; additional ports can be configured manually. Connected physical controllers are discovered and assigned in order; cycle the device row to change assignment. The primary analog stick is read continuously with a small center deadzone; D-pad and keyboard directions override analog values while pressed. The keypad has no default gamepad bindings but can be mapped. Click a key/pad cell to capture a replacement; scroll down for additional actions. Unassign clears the selected cell, Save commits edits, Return discards unsaved edits. The SDL2 desktop uses a new config format; legacy X11 `input.cfg` is preserved but not automatically migrated.

## Save states, rewind and TAS

Five per-ROM slots are available. During the current session, a saved slot also retains a deep machine snapshot for fast restoration. Persistent `.state` files contain a versioned, CRC-checked input timeline from hardware reset, including four-port input, analog axes, cheat writes and audio-mask selections. Reopening after a restart reconstructs state by replaying that timeline using the same ROM file and BIOS; long sessions can take time. ESC cancels reconstruction and preserves the current state. Repackaging a ZIP changes the file identity. The journal is limited to 600,000 frames (about 2 h 47 min); reset after reaching the limit to start a new timeline. The unchanged C52RPL2 format is compatible with v0.3.0 and is not a portable hardware snapshot.

Hold Q to rewind through up to 60 in-memory snapshots (roughly one second of history). Release to resume from the chosen point; future journal entries are discarded. Rewind is unavailable during AVI or TAS capture/playback and does not provide reverse audio. Save states and rewind are not available after a partially executed halted frame until reset or successful state restore.

TAS records the complete input timeline (including the prefix if Reset Before Input Recording is disabled). Stop Recording Inputs writes a `.tas` file; playback verifies the ROM/BIOS identity, resets the machine and replays inputs frame by frame. The TAS format is Cipher5200-specific. These are frame-level inputs, not cycle-level TAS events.

## Cheats and output

Enter raw RAM freeze codes in `AAAA:VV` hexadecimal form, for addresses `0000–3FFF` only (maximum 16 per ROM). Toggle individual codes and Enable Cheats. Enabled values are written before each emulated frame. Sega Game Genie/PAR codes, ROM patches, SMS card/expansion media, SMS region/VDP/FM profiles and SMS-specific peripheral types do not apply to Atari 5200 and are not included.

Files are saved under `~/.local/share/HodgkinsStudios/Cipher5200/`: `bios/atari5200.rom`, `config/desktop.ini`, `SaveStates/`, `Screenshots/`, `Videos/`, `TAS/`, `Cheats/`. The AVI directory may be customized only within the application data root. Previously configured external destinations fall back to Videos without moving or deleting old recordings. HOME is resolved from the account if unavailable; there is no working-directory fallback for standalone applications. Explicit CLI preview paths remain caller-selected diagnostics. PNG captures are the native 320×240 framebuffer; AVI is uncompressed video and PCM at native timing, so files can be large. Muting host output does not change the hardware's timers or IRQs. Audio channel masks affect recorded PCM too.

## Known limitations

This is a pre-alpha frontend release, not a hardware-accuracy upgrade. Native GTK3 dialogs require the GTK3 runtime; ROM selection/cancellation and TAS playback were exercised under Xvfb. Cairo is recommended but optional; the bitmap fallback is available. Physical gamepads, actual audio devices and low-powered-host performance still require testing. Long persistent state restore is slower than CipherSMS's direct serialized state implementation. See [testing](TESTING.md).
