# Compatibility and Validation — Cipher5200 v0.1

> **No titles are certified fully playable.** This page describes the evidence available, not a compatibility list or a promise that a specific game runs correctly.

## What is verified

- **21/21 deterministic regression groups** passed in the retained CP21 baseline and the v0.1 GitHub preparation build. These use synthetic fixtures and scoped functional assertions.
- The native X11 frontend passed a virtual-display startup/shutdown smoke test; this does not exercise a physical gamepad, audio device or extended gameplay.
- The separate `libCipher5200.so` library and C ABI v1 are built and tested.
- The ZIP loader has synthetic tests for valid single-ROM archives, CRC checks, resource limits and failure handling.

## Historical ROM execution data

The CP19 private ROM survey found that **203 of 208 selected ROM images completed 360 approximate simulated frame budgets**. These totals include commercial, prototype and homebrew/hack images; five samples did not reach the budget. This is a *CPU execution-progress survey only*.

It cannot be converted into a “203 supported games” figure. It does **not** demonstrate correct graphics, audio, controls, speed, scenario/game progression or even a usable title screen. Source evidence: [`evidence/CP19_ROM_360.csv`](evidence/CP19_ROM_360.csv).

CP20 also compared five user-provided cartridge images loaded raw and from Deflate ZIP files, obtaining matching cartridge-bus reads. The historical results are in [`evidence/CP20_REAL_ROM_ZIP_REGRESSION.csv`](evidence/CP20_REAL_ROM_ZIP_REGRESSION.csv). No copyrighted cartridge contents are included.

## Known limitations

- CPU instruction recognition is broader than hardware-timing accuracy; 21 opcode encodings are explicitly unsupported.
- ANTIC DMA/WSYNC/interrupt phases and GTIA priority/collision cases are approximated.
- POKEY timer edges, audio waveforms, analog output and physical input behavior are not reference-validated.
- Uncommon cartridge sizes and mapper variants are unsupported.
- Input archives must contain precisely one ROM candidate; multi-game ZIPs cannot be launched directly.

For a detailed subsystem matrix and suggested verification priorities, read [System Completeness and Accuracy Audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).

## How to report a compatibility observation

Include the exact source revision, region/BIOS variant when known, ROM mapper and size, emulator command line, observed behavior, and whether the result was only a boot attempt or extended gameplay. Do not upload proprietary ROM/BIOS content. A community observation should not become a “verified playable” result without reproducible input, video, audio and progression evidence.
