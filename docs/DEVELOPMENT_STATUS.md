# Development Status — Cipher5200 v0.1

**Release maturity:** Pre-alpha · **Primary target:** Ubuntu Linux / native X11 · **Core:** `libCipher5200.so`, C ABI v1

## Release preparation

The v0.1 project has been organized for GitHub with a branded README, published-style technical documentation, changelog, contribution guide, Linux CI, issue/PR templates, retained Code::Blocks/CMake/Makefile support and the new icon under `assets/`. Prior developer checkpoint and Google Drive operational instructions are excluded from the **public repository package** and preserved in the separate private checkpoint.

This is a **release and documentation pass**, not new hardware emulation work. All CPU, graphics, audio, cartridge and frontend behavior is inherited from CP21 (itself a cleanup of CP20). The build and tests have been rerun; see [Test Results](TEST_RESULTS.md).

## Readiness summary

| Area | Status |
|---|---|
| Core/frontend build on Linux | Verified locally |
| Public C ABI v1 | Preserved and regression-tested |
| Test suite | 21/21 current deterministic groups passing |
| Single-ROM ZIP loader | Regression-tested |
| Code::Blocks / Makefile definitions | Retained; standalone Code::Blocks IDE not freshly tested |
| Accuracy certification | Incomplete; known hardware-timing gaps |
| Fully playable game certification | None |
| Commercial BIOS/ROM redistribution | Not permitted; none included |
| Redistribution license | **Not selected — publication decision needed** |

## Priorities after v0.1

1. Validate CPU/ANTIC DMA arbitration, interrupt timing and WSYNC against reference traces.
2. Resolve known execution divergences without ROM-specific shortcuts.
3. Test GTIA graphics/collisions and POKEY timer/audio against hardware references.
4. Expand mapper and physical controller testing.
5. Establish a reproducible, evidence-backed game compatibility protocol.

## Publication decisions still needed

The owner must choose a software license, determine whether the artwork has separate license/usage terms, choose the GitHub repository name and tag, and review the public docs before publishing. **No repository was pushed and no GitHub release was created** as part of this preparation.
