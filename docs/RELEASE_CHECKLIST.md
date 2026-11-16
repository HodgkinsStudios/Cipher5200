# v0.1 GitHub Publication Checklist

This checklist is intentionally not a claim that the release is published.

## Included and verified

- [x] Source and original native X11 frontend retained
- [x] Independent `libCipher5200.so` core and C ABI v1 retained
- [x] Branded icon integrated into repository README
- [x] README, build/architecture/ROM/API/accuracy/compatibility guides prepared
- [x] Changelog and contributing guide prepared
- [x] Linux CI workflow added
- [x] Full developer and emulator-only build scripts retained
- [x] 21 regression groups and historical verification evidence preserved
- [x] No BIOS, commercial ROMs or compiled files included in source package
- [x] Private checkpoint policies removed from public GitHub source package

## Before pressing “Publish”

- [ ] **Choose a software license** and add the owner-approved `LICENSE` file (none is granted by this preparation).
- [ ] Decide whether the artwork is governed by that license or separate terms.
- [ ] Review the username, repository location, tag and GitHub release notes.
- [ ] Confirm the GitHub-hosted workflow passes on the target Ubuntu runner.
- [ ] If publishing executable assets, verify linked `.so` files and distribution portability on another Linux installation.
- [ ] Review trademarks and avoid implying endorsement by Atari.
- [ ] Do not advertise 203/208 as playable; do not claim full-speed or hardware accuracy without independent evidence.

## Suggested release labels

**Repository description:** `Experimental Atari 5200 emulator in C++17 with a native X11 frontend and standalone shared core.`

**Suggested tag:** `v0.1.0` (pre-alpha)

**Suggested release title:** `Cipher5200 v0.1 — Pre-alpha`

Use the [CHANGELOG](../CHANGELOG.md) and [accuracy audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) to prepare release notes; do not create unsupported compatibility claims.
