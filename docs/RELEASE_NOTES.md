# Cipher5200 v0.3 — UI/Frontend update

**Proposed tag:** `v0.3.0` · **Release type:** pre-release · **Platform:** Ubuntu/Linux SDL2 · **Local candidate (not published)**

Cipher5200 v0.3 replaces the default v0.2 X11 desktop with the supplied CipherSMS-style SDL2 frontend. The separate core and C ABI v1 are preserved. New desktop features include native dialogs, four-port controller configuration, fullscreen modes, state slots, rewind, TAS, RAM cheats, POKEY channel selection, PNG/AVI capture and configurable recording output. The old X11 application remains available as an optional build.

Core changes are limited to additive host hooks for clone snapshots, RAM-only writes and audio channel masking. The prior 215/215 startup survey is inherited rather than re-certified. Fresh CMake Release tests: 37/37; virtual-display desktop smoke and a 300-frame Centipede run passed. Additionally, 1,800 frames across three supplied ROMs matched the original v0.2 core video and PCM output exactly. See [User Guide](USER_GUIDE.md) and [Testing](TESTING.md) for implementation differences and verification limits.

Before publishing: confirm overall Cipher5200 license/artwork terms; review the source tree and release notes; test physical controllers, audio, dialogs and gameplay; verify the binary on the target Ubuntu version. Do not publish or tag until the owner authorizes it. No ROMs or BIOS files are bundled. Atari names and marks belong to their respective owners.
