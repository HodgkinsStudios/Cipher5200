# Cipher5200 — Hardware accuracy and limitations

[Documentation index](README.md) · [Project README](../README.md)

Cipher5200 v0.3.1 is a pre-alpha implementation of the Atari 5200. It is not cycle-exact, and startup compatibility is distinct from hardware fidelity.

| Subsystem | Current implementation | Remaining work |
|---|---|---|
| 6502C CPU | All 151 official encodings, 242/256 total recognized encodings; decimal flags, dummy bus accesses, interrupt polling and bus synchronization | Exact reset, late interrupt overlap, unstable undocumented instructions and hardware JAM behavior |
| Memory and cartridges | 16 KiB RAM, mandatory 2 KiB BIOS, ANTIC $D400–$D4FF, cartridge maps through 512 KiB, CART validation, side-effect-free debug peek | Open bus, power-on state, raw mapper ambiguity and additional hardware variants |
| ANTIC | Display-list operands, scheduled normal DMA, character and bitmap fetching, vertical and horizontal scroll, DLI/VBI, suspended display-list sequencing | Abnormal DMA, fine register-latch timing and contention |
| GTIA | Incremental raster spans, player/missile shifting, priorities, collisions, special modes 9–11 | Exact colour clocks, raster transitions, collision edge cases, NTSC artifacting and calibrated palette |
| POKEY | Four channels, timer IRQ, linked channels, polynomial noise, filters, timed keypad and POT scans, partial serial behavior | Divider and serial edge timing, analog waveform fidelity and real-device comparisons |
| Controllers | Four core ports, eight POT channels, nominal 1–228 range, keypad, fire, continuous analog and digital overrides | Physical calibration, trackball, simultaneous multiplayer frontend controllers |
| Frontend | SDL2; four ports, analog and keypad input, SDL queued PCM; optional legacy X11 | Physical device testing, portability and performance profiling |

## Verification boundaries

See [testing and reproduction](TESTING.md) for the recorded regression groups and reproduction procedures, and [game compatibility](COMPATIBILITY.md) for the separate cartridge inventory. A comprehensive scored external diagnostic ROM register is not established in the published evidence.

The independent Klaus Dormann NMOS 6502 functional test passed during CP35/CP36 (success loop `$3469`, 30,646,177 instructions); it was not rerun for v0.2 preparation. The production CPU is unchanged from that checkpoint. Internal tests cover 524,288 arithmetic combinations and representative bus and interrupt sequences. No external ROM or BIOS data is included.

The v0.3 release retains the v0.2/CP40 hardware implementation; host-only snapshot, RAM-write and audio-output hooks were added. The full ROM sweep is inherited. See [Compatibility](COMPATIBILITY.md) for the historical reviewed startup survey and fresh v0.3.1 execution survey, [Testing](TESTING.md) for its reproduction and [Changelog](../CHANGELOG.md) for changes since v0.1. No claim of exact audio/video reproduction, full-game playability or locked full speed is made.

## References

Hardware development used the Altirra Hardware Reference Manual, Atari 5200 technical/developer documentation, historical Atari800 5200 memory decoding and NMOS 6502 instruction/interrupt references. The nominal analog endpoints are not physical calibration measurements. Future fixes should reproduce hardware behavior generally, not rely on title-specific exceptions.

**v0.3.1:** No core source or public header changes. All 215 short regression comparisons match v0.3.0, including the identical Gorf stop; this is not a new hardware accuracy or title-screen certification. See TESTING.md.

Release-candidate verification: all 215 files complete the 600-frame sweep with historical execution metrics unchanged. No new hardware-accuracy claim is made.
