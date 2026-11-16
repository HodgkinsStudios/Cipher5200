# Cipher5200 — Verification Report

**Build:** CP21 source cleanup; CP22 GitHub v0.1 preparation | **Date:** 15 November 2026 | **Hardware code:** unchanged from verified CP20

## Current checkpoint results

**CP22 verification:** the GitHub preparation source was rebuilt with `./scripts/build.sh --test` and **all 21/21 CTest groups passed** on Linux. `make -j4 && make test` also passed all retained groups. The independent emulator-only build and Xvfb window smoke test passed. The CP21 sanitizer result remains historical; CP22 does not imply that sanitizers were rerun.

| Configuration | Result | Notes |
|---|---|---|
| CMake Release, all tests | **21/21 PASS, rerun CP22** | `./scripts/build.sh --test` |
| Makefile, all tests | **21/21 PASS, rerun CP22** | `make -j4 && make test` |
| CMake Debug + AddressSanitizer/UndefinedBehaviorSanitizer | **21/21 PASS in CP21** | Leak detection disabled (`ASAN_OPTIONS=detect_leaks=0`); Python test preloads sanitizer runtime |
| X11 virtual-display smoke | **PASS** | `xvfb-run ... ./build/Cipher5200 --smoke-test` |
| Emulator-only CMake | **PASS** | Both `Cipher5200` and `libCipher5200.so` compiled with tests disabled; no test executables in its build root |
| Code::Blocks IDE build | **NOT RERUN** | Existing `.workspace` / `.cbp` definitions retained, Makefile path tested |
| Physical joystick / gamepad / sound device | **NOT TESTED** | Virtual display cannot validate peripherals |
| Complete 208-ROM execution survey | **NOT RERUN** | Last completed in CP19, not a playability measure |
| Fully completed gameplay | **NOT VERIFIED** | Zero games certified fully playable |

## Test categories

Tests operate on synthetic fixture bytes and deterministic core assertions. The **21 CTest groups** include CPU instruction smoke, C ABI, video/ANTIC, cartridge mapping, GTIA player/missile rendering and priority, POKEY timers/IRQ/serial/audio, input and ZIP loading. Their source is retained in `tests/` and registered in `CMakeLists.txt` and `Makefile`. Test names keep historical `cp04`–`cp20` suffixes because they provide existing regression coverage, **not** because old source checkpoints are included.

The sanitizer command used a fresh CMake Debug tree with:

```bash
-DCMAKE_CXX_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer'
-DCMAKE_C_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer'
-DCMAKE_EXE_LINKER_FLAGS='-fsanitize=address,undefined'
-DCMAKE_SHARED_LINKER_FLAGS='-fsanitize=address,undefined'
```

and `ASAN_OPTIONS=detect_leaks=0 ctest --test-dir build/sanitized --output-on-failure`.

## Historical evidence kept for transparency

- **CP19 collection survey:** 203/208 selected user-supplied ROM images reached a **360 simulated frame-budget** target: 69/69 commercial, 29/29 prototypes, and 105/110 homebrew/hack images. Of five non-completions, four Hangly/HANG variants halt after BRK/KIL behavior and one 512 KiB Bosconian Ultimate cartridge is not mapped. **This is not a verified compatibility or playability percentage.** See `docs/evidence/CP19_ROM_360.csv`.
- **CP20 loader comparison:** five user-supplied titles at 4/8/16/32/40 KiB yielded matching raw and Deflate-ZIP cartridge-bus reads. The retained CSV lists names and sizes, not any copyrighted program bytes. See `docs/evidence/CP20_REAL_ROM_ZIP_REGRESSION.csv`.

No binaries, BIOS images, game ROMs or private screenshots belong in the source archive. See [System Accuracy Audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) for subsystem confidence and remaining work.
