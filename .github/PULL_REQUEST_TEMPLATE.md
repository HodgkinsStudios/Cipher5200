## Summary

Describe the source changes, affected hardware subsystem, and why they are needed.

## Accuracy evidence

What real hardware documentation, trace or deterministic regression demonstrates the expected behavior? Avoid game-specific patches.

## Verification

- [ ] `./scripts/build.sh --test` (21 tests)
- [ ] `./scripts/build_emulator_only.sh`
- [ ] Relevant new or updated tests
- [ ] Documentation updated where functionality/limits changed
- [ ] No BIOS, proprietary ROMs, generated binaries or private configuration added

## Compatibility notes

State whether the public C ABI, X11 frontend, Code::Blocks, Makefile or archive-loading behavior changes.
