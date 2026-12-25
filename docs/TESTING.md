# Cipher5200 — Testing and reproduction

[Documentation index](README.md) · [Project README](../README.md)

## v0.3.1 release-candidate validation (2026-12-13)

- Clean Release CMake builds with GCC and Clang; both 38/38 groups pass, including storage containment, C ABI, CPU, hardware, ZIP and host replay tests. Core/public-header hashes checked against the original baseline.
- BIOS-backed 600-frame execution verification: 215/215 files finish, 129,000 frames; no rejects or stops. All per-row cartridge identities and execution/CPU/audio/color statistics match the historical CSV. See [fresh execution CSV](verification/v031_startup_execution.csv). Earlier 120-frame Gorf stop is input-dependent evidence, not a newly introduced failure.
- Virtual-display desktop hotkeys, save/restore across processes, PNG, AVI, fullscreen; GTK ROM chooser cancel/select; synthetic-media TAS record, select and play to completion. The GTK test explicitly focuses windows because bare Xvfb does not supply a window manager.
- Makefile build and test target, optional legacy X11 smoke, extracted emulator-only ZIP, no-Cairo bitmap fallback (layout corrected and visually inspected), and a virtual display at 192 DPI pass. The last test is not a real high-DPI compositor certification.
- Physical controllers and speaker output, actual high-DPI desktop scaling and target Ubuntu host performance/portability still need hands-on testing. Historical visual title-screen observations remain separate from the new automated execution results.

## Initial v0.3.1 implementation validation

- Original v0.3.0 Release: 37/37 CTest. Upgraded Release: 38/38 (new storage-policy regression). Both standalone SDL2 and optional X11 compiled. Core sources and public header SHA-256 manifests identical.
- Compare all 215 supplied ROM files using 120-frame deterministic budget, Start pressed at frame 60 and released at 72, sampled frame SHA-256 and complete drained PCM hash. All results match; 214 completed, Gorf stopped at 60 on both builds. This is regression evidence only, not a new title-screen sweep. See `verification/rom_comparison.csv` and `scripts/compare_rom_regression.py`.
- Virtual display: original synthetic-media smoke passed, including cross-process state restoration. Additional real Centipede interaction: save/load, PNG, AVI, keyboard menus, dark theme persistence, TAS recording, fullscreen transitions. SDL dummy previews rendered all seven Preferences sections, controller, hardware, shortcuts, about, cheats and loaded game.
- At the initial checkpoint, physical gamepad and speaker testing, native chooser interaction, target Ubuntu build/ABI portability, complete TAS playback and long gameplay/title-screen survey were pending; see the release-candidate results above. No hardware accuracy claim.

## Fresh v0.3 validation

- Release CMake build: 37/37 CTest groups passed with assertions explicitly enabled for tests.
- New deterministic clone/replay test compares CPU, RAM, frame count and video, checks replay CRC/media rejection, PCM equivalence and output mask, and validates the RAM-only cheat API.
- Xvfb/SDL dummy audio: desktop startup, controller/About/hardware/cheats previews, Centipede 300-frame run, synthetic-media hotkeys (save/load across restart, PNG, AVI, fullscreen, rewind key exercise).
- Fresh v0.2 versus v0.3 comparison: 600 frames each of Ballblazer, Bounty Bob Strikes Back and Centipede, matching rolling CRCs of every framebuffer and generated PCM stream (all POKEY channels enabled, identical input). 1,800 matched frames total.
- Physical controllers, speaker output, native dialog interactions, complete TAS UI lifecycle and full ROM startup sweep were not certified in this pass.

## Historical v0.2 validation

The release candidate is prepared from CP40, with hardware sources unchanged. Fresh Release build and 36/36 CTest groups passed with assertions enabled in the tests. The BIOS-backed startup sweep completed 215/215; 1,075 screenshots match the prior reviewed CP40 captures exactly. Seven targeted 3,600-frame runs completed with all 189 captures matching CP40. Two slow-start titles were additionally tested to 1,800 frames and later captures reviewed. Virtual X11 startup with a real cartridge passed.

## Reproduce

```bash
./scripts/build.sh --test
./scripts/build_emulator_only.sh
sudo apt install python3-numpy python3-pil xvfb
mkdir -p /tmp/c5200-data/bios
cp /path/to/your/5200.rom /tmp/c5200-data/bios/atari5200.rom
python3 scripts/startup_sweep.py build/full/libCipher5200.so /tmp/c5200-data /path/to/extracted/romset /tmp/c5200-startup
python3 scripts/startup_sweep.py build/full/libCipher5200.so /tmp/c5200-data /path/to/extracted/romset /tmp/c5200-slow 4,53
python3 scripts/issue_rom_sweep.py build/full/libCipher5200.so /tmp/c5200-data /path/to/extracted/romset /tmp/c5200-targeted 8,80,103,186,194,207,215 3600
xvfb-run -a ./build/emulator-only/Cipher5200 --smoke-test --bios /path/to/5200.rom --rom /path/to/game.a52
```

Numeric IDs refer to the sorted relative ROM paths of the supplied collection; validate names and SHA-256 against [the compatibility CSV](ROM_COMPATIBILITY.csv) before using them with another collection. The targeted script contains test input sequences, not emulator hacks. Startup screenshots are sampled, not continuous video. The standard script captures frames 60, 180, 360, 450 and 600. No ROM bytes or BIOS data are included.

`rom_input_sweep.py` and `rom_sweep.py` remain available for additional execution surveys (`--help`). The older CP40 Debug/UBSan/ASan and Makefile baselines and CP36 external CPU result remain historical; only fresh tests explicitly stated here were rerun for v0.2. Hardware fidelity, physical peripherals, complete gameplay and performance on other Linux systems remain unverified.

### Native chooser and TAS lifecycle

```bash
sudo apt install xvfb xauth libxtst6 x11-utils
xvfb-run -a -s '-screen 0 1280x900x24' python3 tests/frontend_native_tas_smoke.py build/full/Cipher5200
```

The test creates synthetic BIOS and ROM bytes and exercises the actual GTK chooser and TAS UI. No proprietary media required.
