# Cipher5200 — System Completeness & Accuracy Audit

**HodgkinsStudios** | Atari 5200 emulator | **v0.1 pre-alpha** | **CP21 hardware/source baseline, reviewed for CP22 publication** | 15 November 2026

> **Provenance:** This is the CP21 hardware/code audit, retained unchanged in substance for CP22 GitHub preparation. CP22 changes are documentation, artwork, release metadata and CI; no emulation subsystem is modified.

> **Engineering assessment — not a playability certification.** This audit distinguishes implemented behavior from hardware-equivalent behavior, and automated regressions from real-console validation. It is suitable for publication with a future source release; it does not assert that v0.1 is hardware-accurate or fully playable.

## Executive summary

Cipher5200 has a functional C++17 architecture with a self-contained `libCipher5200.so` core, unchanged portable **C ABI v1**, and its original native X11 frontend. BIOS installation, cartridge decoding, partial 6502C emulation, ANTIC display processing, GTIA graphics/collisions, POKEY timers/IRQ/audio, controller/keypad input and single-ROM ZIP loading are represented in code. The frontend and all 21 automated regression groups build and pass in the present source-only cleanup checkpoint (see [Test Results](TEST_RESULTS.md)).

**Overall judgment: substantially implemented functional baseline, incomplete timing and electrical accuracy; pre-alpha.** No games are certified completely playable. The last complete private-collection execution survey is **CP19: 203/208 ROM images reached 360 simulated frame budgets**; CP20/CP21 did not repeat this survey. A budget completion proves neither correct game progression nor correct sound, graphics, input or speed.

### Audit methodology and evidence boundaries

1. **Static code review:** checked the current CP21 implementation, X11 UI, C API and build definitions. Source pointers below refer to this tree.
2. **Deterministic tests:** ran the retained 21 synthetic/regression groups using both CMake/CTest and Makefile; tested fresh emulator-only build and an X11/Xvfb UI smoke test. These validate specific cases—not real-console equivalence.
3. **Historical evidence:** retained the CP19 360-budget CSV and CP20 raw-versus-ZIP cartridge results under `docs/evidence/`. Historical results are labeled as such; no commercial ROMs or BIOS files are distributed.
4. **Reference hardware baseline:** cross-checked major blocks and memory map against the [Atari 5200 hardware FAQ](https://static.atariage.com/5200/faq.html?SystemID=5200), [AtariMax 5200 technical information](https://www.atarimax.com/jindroush.atari.org/5200tech.html), and [5200 technical notes](https://www.retroisle.com/atari/5200/Technical/Firmware/technotes.php). These references define expected hardware, **not** proof that each behavior is implemented correctly.
5. **Not performed:** physical-controller/speaker checks, reference waveform comparisons, exhaustive instruction-cycle or raster-clock traces, emulator-versus-real-hardware screenshot matching, and full-game completion tests. Their absence is part of this assessment.

## Hardware and subsystem coverage

**Interpretation:** *Implemented* = code path exists; *partial* = known unmodeled behavior; *not validated* = evidence does not prove equivalence. No numerical accuracy percentages are assigned without a comprehensive reference test suite.

| Subsystem | Present implementation | Accuracy / completeness remaining | Assessment |
|---|---|---|---|
| **6502C CPU** | All 151 documented NMOS 6502 opcodes; 27 stable unofficial NOPs; 57 additional deterministic undocumented opcodes. 235/256 opcode bytes dispatch to an implementation. IRQ/NMI, stack and decimal operations modeled. | 21 unstable/JAM/KIL codes explicitly unsupported; per-bus-cycle execution, exact interrupt edge/decimal corner cases and DMA interference not exhaustively measured. Some halted hack ROMs reach unsupported KIL after incorrect state. | **Functional; not cycle-exact** |
| **Memory/bus** | 16 KiB RAM, 2 KiB installed BIOS, GTIA/ANTIC/POKEY I/O decoding and cartridge window. Bounty Bob read/write hotspots. | Open-bus values and mirror/read-side effects approximated; per-cycle bus sharing with ANTIC incomplete; BIOS content only size-checked. | **Partial** |
| **BIOS / startup** | Imports/copies external 2 KiB BIOS; reset vector and BIOS-mediated boot execution supported. | No BIOS identity/hash authentication; real 2-port/4-port hardware variant verification incomplete; full boot/handoff correctness not established. | **Functional, incompletely validated** |
| **Cartridges** | Raw 4/8/16/32 KiB; 40 KiB Bounty Bob banking; explicit CART type decoding; 16 KiB one-/two-chip layouts with heuristic detection. | 64 KiB may be accepted into inspection state but not executable; extended and uncommon mapper types (including observed 512 KiB Bosconian Ultimate image) not implemented. Auto-layout detection is a heuristic. | **Common layouts only** |
| **ZIP ROM input** | Single-ROM `.zip`, stored/Deflate, CRC-32, safe bounds, CART member handling; C ABI and X11 both use shared path. | Archives with multiple ROM candidates intentionally rejected; ZIP64, encrypted and non-0/8 methods unsupported. | **Implemented within documented limits** |
| **ANTIC** | Display-list fetch, text/bitmap modes, character/scroll support, DLI/VBI bookkeeping, DMA estimates, PM DMA fetch and WSYNC. | Scanline-level renderer, not exact color-clock/raster pipeline. CPU/DMA cycle steals and WSYNC write-phase are estimates; advanced scroll/border/irregular display-list cases need tests. | **Partial graphics/timing** |
| **GTIA** | Player/missile drawing and DMA data, graphics priority modes 1/2/4/8, missile fifth-player and multicolor handling, collision latches, GTIA 9/10/11 rendering paths, trigger input. | Nonstandard priority combinations and difficult collision/overlap timing approximated; NTSC colors are calculated approximations rather than validated analog output. | **Partial graphics/timing** |
| **POKEY timers / IRQ** | Event-driven clock advance, 1.79 MHz and shared 64/15 kHz timer phase models, linked timers, 4-clock STIMER pipeline, IRQ status/masks. | Shared clocks are approximated pulse phases; real internal divider gate/carry pipeline, AUDF changes mid-count and IRQ edge latency not proven cycle-accurate. | **Partial timing** |
| **POKEY audio** | Four-channel audio, polynomial noise and filters, volume-only signal, 44.1 kHz mono PCM FIFO, integrated-per-sample waveform approximation. | Not measured against hardware; linear mix and simplified filter/output response omit analog nonlinearities. Frontend optional PulseAudio audio path not speaker-tested here. | **Diagnostic audio, not fidelity-certified** |
| **POKEY keypad / POT** | Matrix/key IRQ behavior, timed POT scans, eight POT reads, trigger actions; digital control actions map into POT targets. | Physical analog stick/trackball calibration and continuous movement, multi-controller scenarios, and scan-phase fidelity insufficiently validated. | **Partial input** |
| **POKEY serial** | In-core TX framing/holding/IRQ and synthetic RX state. | External SIO/expansion peripheral not connected to frontend; serial physical behavior not certified. | **Internal-only model** |
| **Framebuffer/video output** | 320×240 packed ARGB, 262×114 approximate frame-budget scheduler; C ABI video copy. | Rendering is scanline-level; real NTSC color phase, composite output, frame pacing and visual equivalence not established. | **Functional diagnostic display** |
| **Frontend & configuration** | Original native X11 application, file menu, BIOS/ROM/ZIP selection, keyboard/gamepad mappings and configuration persistence; optional runtime PulseAudio. | Xvfb smoke proves windowing/launch but not physical devices, fullscreen smoothness, end-to-end gameplay or all dialogs. | **Usable architecture; device validation pending** |
| **Public integration** | Independent shared core, exported C ABI v1, C11 ABI regression, CMake/Makefile/Code::Blocks projects. | C++ internal API is not stable ABI; macOS and Windows binaries are not part of this release-prep pass. | **Preserved and regression-tested on Linux** |

### CPU opcode accounting

Static inspection of `src/core/Cpu6502C.cpp` identifies **151 official**, **27 unofficial NOP**, **42 combined RMW**, and **15 additional unofficial** instruction encodings: **235 recognized codes**, leaving **21 intentionally unsupported codes**. The unsupported encodings are:

`02 12 22 32 42 52 62 6B 72 8B 92 93 9B 9C 9E 9F AB B2 BB D2 F2`

Recognition is **not** an opcode-by-opcode cycle-accuracy certification. The source's fixed scheduler and hardware approximations affect even otherwise supported instructions.

### Cartridge and ZIP acceptance limits

| Input | Handling |
|---|---|
| Raw `.a52`, `.bin`, `.rom`, `.car` | Supported where cartridge size and mapping are known |
| `CART` header types 4, 6, 7, 16, 19 | Explicitly mapped in `src/core/Core.cpp` |
| Raw 4, 8, 16, 32 KiB | Supported, with 16 KiB layout heuristic |
| 40 KiB Bounty Bob | Bank switching implemented |
| 64 KiB / unsupported CART mapper | May import for inspection, but execution rejected if unsupported |
| ZIP with precisely one supported ROM member | Stored or Deflate; CRC checked; no disk extraction |
| ZIP with multiple ROMs, ZIP64, encrypted, other compression | Rejected intentionally |
| ZIP archive / decompressed member limits | 16 MiB archive / 4 MiB member before cartridge mapping checks |

A 512 KiB ROM rejection is a **mapper limitation**, not a successful game-compatibility result.

## Test evidence and known failing behavior

**Current-source results (CP21 cleanup):** 21/21 CMake CTest suites and 21/21 Makefile test groups passed. The executable and `.so` also build with tests disabled; an Xvfb frontend smoke test passed. See `docs/TEST_RESULTS.md` for exact commands and environment limits.

**Historical execution-only ROM survey (CP19):** 203 of 208 user-supplied images completed an approximate 360-frame CPU execution budget. Four Hangly/HANG hack variants stopped near budget 262 after a BRK into an unsupported KIL instruction; a 512 KiB Bosconian Ultimate image was rejected by mapper constraints. **CP20/CP21 did not re-run this long survey.** The survey contains no certified gameplay results. Evidence: `docs/evidence/CP19_ROM_360.csv`.

**Historical CP20 ZIP regression:** Five user-supplied games (4/8/16/32/40 KiB) produced matching cartridge reads when loaded raw and Deflate-zipped. It tests the loader, not gameplay accuracy. Evidence: `docs/evidence/CP20_REAL_ROM_ZIP_REGRESSION.csv`. New current-source ZIP synthetic tests still pass.

## Prioritized engineering gaps (no development undertaken in CP21)

| Priority | Work needed | Measurable acceptance criterion |
|---|---|---|
| P0 | ANTIC/6502C CPU-DMA, WSYNC, interrupt phases | Exact trace comparison using documented CPU/ANTIC tests at individual hardware-clock boundaries; no regressions in 21 suites |
| P0 | Four Hangly/HANG execution failures | Root-cause trace to first divergent memory/bus/interrupt event; no game-title special-case patch |
| P0 | Real gameplay input and frame progress | Reproducible multi-minute captures plus hardware/reference comparison for several games with actual button/analog actions |
| P1 | POKEY timers/serial/IRQ edges | Compare event traces against real or reference implementation, including joined timers and mid-period register writes |
| P1 | GTIA/ANTIC visual accuracy | Compare edge cases for priorities, sprites, collisions, scrolling, text/bitmap modes and screen borders; retain reference frames |
| P1 | POKEY audio | Compare pulse/noise period and amplitude/waveform behavior with reference captures and audible output |
| P1 | Cartridge mapping coverage | Cartridge hardware mapping reference and targeted tests for unsupported 64/512 KiB/rare modes |
| P2 | Multi-ROM ZIP selection | Add selection UX without changing C ABI or reintroducing unsafe extraction |
| P2 | Peripheral/device verification | Physical controller hotplug, analog axes, keypad, PulseAudio, different 2-/4-port BIOS variants |

## Release-facing assessment

- **Appropriate label:** *v0.1 pre-alpha / work in progress*.
- **Supported description:** an experimental emulator with active hardware subsystems and regression-tested single-ROM ZIP loading; Linux X11 frontend and stable C ABI v1.
- **Do not claim:** high accuracy, commercial-game playability, 203/208 “working games,” full-speed gameplay, fully faithful audio/video or cross-platform binaries.
- **Privacy/distribution:** users supply their own legally obtained BIOS and ROMs. No proprietary firmware or cartridge bytes are bundled.
- **Scope of CP21:** clean documentation/build packaging and audit only. Emulator behavior and exported ABI remain unchanged from CP20.

## Source and reference index

Implementation: `src/core/Cpu6502C.cpp`, `Core.cpp`, `Video.cpp`, `Gtia.cpp`, `Pokey.cpp`, `ZipRom.cpp`, `CApi.cpp`; frontend `src/frontend/X11Main.cpp`; ABI `include/Cipher5200/cipher5200.h`; build `CMakeLists.txt`, `Makefile`, and `scripts/`; active test suite `tests/`. See [Architecture & ABI](CORE_ABI.md), [Building](BUILDING.md), [ROM Loading](ROM_LOADING.md), and [Test Results](TEST_RESULTS.md).

**Audit confidence:** high for source presence/build/test outcomes; limited for hardware-accuracy judgments and game compatibility due to missing reference traces and physical testing. Any future accuracy claim must cite a separate, reproducible verification result.
