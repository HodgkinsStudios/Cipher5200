# Cipher5200 — Shared Core and Portable C ABI

**ABI version:** `1` (`CIPHER5200_ABI_VERSION`). The standalone emulator core is compiled to **`libCipher5200.so`**, independently of the SDL2 desktop frontend. The C++ implementation is internal and ABI-unstable; only the declarations in `include/Cipher5200/cipher5200.h` are the public C interface.

## Ownership and lifetime

`cipher5200_create(data_directory)` returns an opaque handle; pair it with `cipher5200_destroy()`. Use `NULL` to select `~/.local/share/HodgkinsStudios/Cipher5200`. Calls on one handle must be serialized by the client; the handle is **not thread-safe**. `cipher5200_last_message()` returns borrowed text, valid until the next modifying call; callers do not own returned pointers. Error conditions return zero where defined by the header and do not throw across the ABI boundary.

## Core operations

| Operations | Function(s) |
|---|---|
| Version and instance | `cipher5200_abi_version`, `cipher5200_create`, `cipher5200_destroy` |
| Firmware and cartridge | `cipher5200_import_bios`, `cipher5200_load_installed_bios`, `cipher5200_load_rom`, `cipher5200_reset` |
| Status | `cipher5200_last_message`, `cipher5200_has_bios`, `cipher5200_has_rom`, `cipher5200_frames` |
| Emulation | `cipher5200_set_paused`, `cipher5200_is_paused`, `cipher5200_run_frame`, `cipher5200_step`, `cipher5200_peek`, `cipher5200_cpu_state` |
| Input | `cipher5200_set_button`, `cipher5200_set_port_connected`, `cipher5200_set_port_button`, `cipher5200_set_analog` |
| Video | `cipher5200_video_width`, `cipher5200_video_height`, `cipher5200_copy_video` |
| Audio | `cipher5200_audio_sample_rate`, `cipher5200_drain_audio` |

**Video:** 320×240 packed `0xAARRGGBB`, 32-bit host-endian, 320-pixel stride; `copy_video` needs a buffer of at least 76,800 pixels. **Audio:** signed 16-bit mono host-endian PCM at 44,100 Hz, drained from a bounded FIFO; neither output is hardware-fidelity certified. `cipher5200_run_frame` advances an **approximate** execution budget, not a certified visually correct frame.

### Logical actions

- `0..3`: Up, Down, Left, Right
- `4..5`: Bottom Fire, Top Fire
- `6..8`: Start, Pause, Reset
- `9..18`: Keypad `0..9`
- `19..20`: Keypad `*`, `#`

Input mappings, gamepad detection and keyboard assignment belong to the frontend; core receives abstract actions. The `.zip` loader is in the shared core and requires `zlib` at runtime. The original C ABI v1 signatures and version are retained. The v1 API also provides three additive functions: `set_port_connected(handle, port, connected)` for ports 0–3 (only port 0 connected by default), `set_port_button(handle, port, action, pressed)` for the same action indices, and `set_analog(handle, port, axis, value)` for axes 0=horizontal, 1=vertical, signed 16-bit values −32768..32767. A digital direction overrides the corresponding analog axis while held. The SDL2 frontend configures all four ports; the optional legacy X11 frontend handles one active gamepad. `peek` reads cartridge mapping without switching banks. `step` returns elapsed wall-clock slots including DMA stalls.

## Example integration

```bash
cc -std=c11 -Iinclude my_client.c -Lbuild -lCipher5200 \
  -Wl,-rpath,'$ORIGIN' -o build/my_client
```

Keep the client beside `libCipher5200.so`, or set a suitable runtime library search path. The existing C11 integration test is `tests/test_abi.c`. The SDL2 desktop calls the C ABI directly; the legacy X11 frontend uses `src/frontend/CoreClient.hpp`.

## Additive v0.3 host hooks

- `cipher5200_clone(handle)` returns an independent deep in-process copy of the opaque handle, including media, CPU, bus and peripheral state; destroy it using `cipher5200_destroy`. It may return null on failure. No pointer bytes are persisted.
- `cipher5200_write_ram(handle,address,value)` writes only physical RAM `$0000–$3FFF`; returns 0 for out-of-range addresses or null handles. Intended for explicit user cheats/debugging, not hardware execution.
- `cipher5200_set_audio_mask(handle,mask)` selects POKEY output channels in bits 0–3. Default 15 retains the original mix. It does not change timer, register, IRQ or waveform evolution.

The ABI version remains 1; existing function signatures are unchanged. The desktop state/TAS file format is private to the frontend.
