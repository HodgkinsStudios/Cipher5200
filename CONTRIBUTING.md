# Contributing to Cipher5200

Thanks for helping improve Cipher5200. The emulator is experimental, and changes should prioritize **real Atari 5200 hardware behavior** over title-specific fixes.

## Before proposing changes

1. Read the [accuracy audit](docs/ACCURACY.md) and [architecture](docs/ARCHITECTURE.md).
2. Build using `./scripts/build.sh --test`. Ensure the existing **36 CTest groups pass** before and after your change.
3. Add or update deterministic, redistributable tests for bug fixes and hardware behavior. Prefer minimal synthetic fixtures and source-grounded evidence over bundled commercial ROMs.
4. Describe the affected hardware register/timing behavior, expected results, observed results and verification environment in a pull request.
5. Keep the SDL2 desktop frontend and optional legacy X11 frontend, standalone shared core, C ABI v1, Makefile and Code::Blocks compatibility intact unless an explicitly scoped change is approved.

## Code and tests

- Use **C++17** in the emulator and **C11** for public ABI test clients.
- Keep core logic independent of X11 and graphical presentation.
- Avoid per-game patches or assumptions that depend on ROM filenames.
- Do not commit build outputs, copyrighted BIOS files, game ROMs, proprietary diagnostic files or personal configuration data.
- Run `ctest --test-dir build/full --output-on-failure` after changes, and use `./scripts/build_emulator_only.sh` to ensure a test-free end-user build still works.

## Reporting issues

Include platform, compiler, source revision, command line, expected vs. actual behavior and a minimal reproduction. Where possible, supply logs, synthetic ROM source, or a hardware-register trace. **Do not upload commercial game images or firmware**.

A contributor license and project-wide redistribution license have **not yet been selected**; obtain the owner's direction before making assumptions about relicensing contributions.
