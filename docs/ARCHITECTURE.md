# Cipher5200 — Core architecture

[Documentation index](README.md) · [Project README](../README.md)

**Version:** v0.3.1 pre-alpha · **Language:** C++17 · **Primary target:** Ubuntu Linux/X11

Cipher5200 separates emulation logic from the presentation layer. The core is compiled as `libCipher5200.so`, and the Linux frontend links against the public C ABI rather than embedding the core into the windowing code.

## Data flow

```text
          SDL2 desktop (src/frontend/DesktopMain.cpp)
                keyboard/controller input, menus, video, optional audio
                               |
                          C ABI v1
               include/Cipher5200/cipher5200.h
                               |
                 libCipher5200.so (src/core/)
          +--------------------+---------------------+
          | CPU + memory bus   | ANTIC + GTIA video  |
          | POKEY/I/O + audio  | cartridge + ZIP     |
          +--------------------+---------------------+
                               |
                  External BIOS and user ROM
```

The standalone library owns CPU/memory/register state, cartridge contents, rendered frame pixels and the audio FIFO. The frontend supplies abstract controls, advances frames and presents output. The code contains approximations; this diagram shows software ownership, **not cycle-exact hardware parallelism**.

## Components

| Location | Responsibility |
|---|---|
| `src/core/Core.cpp`, `include/Cipher5200/Core.hpp` | Machine state, RAM/BIOS, cartridge maps and system coordination |
| `src/core/Cpu6502C.cpp`, `include/Cipher5200/Cpu.hpp` | 6502C instruction execution, interrupts and state |
| `src/core/Video.cpp` | ANTIC display and frame generation |
| `src/core/Gtia.cpp` | GTIA player/missile graphics, color and collisions |
| `src/core/Pokey.cpp` | POKEY timing, audio generation, input and IRQ paths |
| `src/core/ZipRom.cpp` | Bounded, CRC-checked single-ROM ZIP loader |
| `src/core/CApi.cpp` | Exports opaque-handle C ABI v1 |
| `src/frontend/DesktopMain.cpp` | SDL2 desktop app, four-port controls, menus, capture, state/TAS orchestration |
| `src/frontend/DesktopUi.hpp`, `NativeChooser.hpp`, `HostFeatures.hpp` | CipherSMS-derived drawing, controller and capture helpers, GTK helper process, file and replay codecs |
| `src/frontend/X11Main.cpp` | Optional legacy X11 frontend |
| `src/core/Input.cpp` | Legacy frontend input-mapping integration |
| `tests/` | CPU, hardware, C ABI and loader regression suites |

## API contract

The **only stable binary interface** is `include/Cipher5200/cipher5200.h`, version `CIPHER5200_ABI_VERSION == 1`. Core C++ headers are implementation interfaces and are not a stable external ABI. Clients create and destroy an opaque handle, import a BIOS, load a cartridge, update logical buttons, run frames and copy video/audio data. The API is not designed for concurrent unsynchronized calls on a single handle.

For detailed functions, memory ownership and output formats, see [Core ABI](CORE_ABI.md).

## v0.3 host boundary

The frontend owns input bindings, journal encoding, save slots, TAS, history eviction, cheat lists, file dialogs, speed and capture. Three additive C ABI hooks provide a copy of opaque machine state, a RAM-only write and a four-bit host POKEY output mask. Core hardware registers and timers are not altered by audio selection. No CPU, ANTIC, GTIA, cartridge or POKEY timing algorithms were replaced.

## What remains incomplete

The CPU bus clock synchronizes POKEY and normal ANTIC DMA. ANTIC schedules refresh, display-list instruction and operand reads, player/missile and playfield/glyph DMA. CPU reads stall for DMA while writes progress. Incremental raster spans incorporate delayed GTIA writes, collision clears and sprite latches. POKEY clocks keypad and potentiometer scanning. Timing remains approximate at individual color-clock, subcycle and abnormal-DMA boundaries. The frame budget is 262 × 114 master-cycle slots with instruction overrun accounting, not proof of hardware-exact frames. See [Accuracy and limitations](ACCURACY.md).

## v0.3.1 presentation layer

`DesktopStyle.h` adapts CipherNES theme tokens and bounded Cairo texture/width caches. `DesktopMain.cpp` centralizes six menus and seven preference pages around existing host dispatch. `DataPaths.hpp` provides standalone path containment and HOME resolution shared with the optional X11 application. No changes to core or public headers.
