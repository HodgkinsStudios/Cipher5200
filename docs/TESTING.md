# Verification and reproduction — v0.3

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
