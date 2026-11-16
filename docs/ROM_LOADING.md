# Cipher5200 — Cartridge and ZIP Loading

**Version 0.1 pre-alpha | Source behavior inherited from CP20; GitHub documentation prepared in CP22**

## Supported input

From the original native X11 frontend use **File → Load Atari 5200 ROM / ZIP**. The same loader is reachable through the C API `cipher5200_load_rom(handle, path)` or the executable's `--rom /path/to/game.zip` argument. Supply your own Atari 5200 BIOS separately using the File menu or `--bios`.

- Raw cartridge files with `.a52`, `.bin`, `.rom`, `.car` suffixes (subject to known cartridge map), and `CART` headers with supported type IDs.
- A ZIP archive containing **exactly one** `.a52`, `.bin`, `.rom`, or `.car` entry. Candidate suffix checks are case-insensitive; nested paths, ZIP comments, unrelated README entries and data-descriptor ZIPs are accepted.
- ZIP method **0 (stored)** or **8 (Deflate)** using zlib. The cartridge bytes stay in memory; there is **no extraction to disk**. Cartridge header/mapper checks are the same as for raw input.
- ZIP detection uses the filename extension or supported local-header signatures. CRC-32, structure and length bounds are validated, and failed imports leave the previous cartridge available.

## Intentional limits

- Multiple eligible ROMs in one ZIP are rejected as ambiguous. There is no in-archive game picker yet.
- Encrypted ZIPs, ZIP64, multi-disk ZIPs and methods other than stored/Deflate are rejected.
- Maximum ZIP archive size: **16 MiB**. Maximum extracted ROM member: **4 MiB**, before cartridge-size/mapping validation.
- Raw 4/8/16/32 KiB and 40 KiB Bounty Bob mappings have paths in the core. Unsupported bank-switching and uncommon 64/512 KiB mapper images are not executable; loader acceptance should not be interpreted as playability.

A multi-game collection archive, including a ZIP with hundreds of Atari 5200 ROMs, is **not** suitable for direct loading. Choose or package a one-ROM ZIP, or use an individual raw cartridge.

## Verification and source

`tests/test_zip_loader_cp20.py` tests stored/Deflate, comments, nested names, case variations, CART headers, renamed ZIP signatures, data descriptors, ambiguity, CRC failures, malformed metadata, encryption flags, the size limit and preservation on failed loads. `docs/evidence/CP20_REAL_ROM_ZIP_REGRESSION.csv` records the historical five-game raw-vs-ZIP cartridge-bus comparison without bundling any game bytes. For details see [System Accuracy Audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).

Implementation: `src/core/ZipRom.cpp`, `src/core/Core.cpp`, and `src/frontend/X11Main.cpp`. Compile-time dependency: `zlib1g-dev` on Ubuntu.
