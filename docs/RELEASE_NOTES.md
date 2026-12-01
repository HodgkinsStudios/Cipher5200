# Cipher5200 v0.2 — Pre-alpha

**Proposed GitHub tag:** `v0.2.0` · **Release type:** pre-release · **Platform:** Linux/X11 · **Source distribution**

Cipher5200 v0.2 substantially expands Atari 5200 hardware emulation over the v0.1 baseline. Improvements include CPU bus timing and interrupt handling, scheduled ANTIC DMA, incremental GTIA rendering, POKEY keypad/POT timing, additional cartridge maps and four core controller ports.

The release preserves the native X11 frontend, shared core and C ABI v1. BIOS and cartridges are required separately and are not included. See [build instructions](BUILDING.md), [complete ROM compatibility chart](COMPATIBILITY.md), [verification](TESTING.md) and [known limitations](ACCURACY.md).

## Before publication

- Obtain the owner's software license decision; none is granted by this package. Decide artwork terms as appropriate.
- Review tag, release notes, repository contents and pre-release flag.
- Push only after explicit authorization; run hosted CI after push.
- If distributing binaries, separately verify shared-library packaging and portability on another installation. This is a source-only candidate.

No guarantee of full gameplay, cycle accuracy or hardware fidelity is made. Atari names and marks belong to their respective owners; this independent project is not endorsed by Atari.
