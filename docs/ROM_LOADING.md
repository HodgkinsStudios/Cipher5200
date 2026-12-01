# Cipher5200 — Cartridge and ZIP Loading

**Version 0.2 pre-alpha**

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
- Raw 4/8/16/32 KiB, 40 KiB Bounty Bob and 64/128/256/512 KiB Super Cart mappings are implemented. CART IDs 4, 6, 7, 16, 19, 20 and 71–74 are supported. CART data lengths must match the header and the unsigned additive payload checksum must match. Raw 16 KiB mapping inference remains heuristic (prefers a two-chip candidate with an SEI startup opcode over a one-chip candidate lacking it); raw 64–512 KiB images are assumed to use Super Cart hardware. Loader acceptance is not proof of playability.

A multi-game collection archive, including a ZIP with hundreds of Atari 5200 ROMs, is **not** suitable for direct loading. Choose or package a one-ROM ZIP, or use an individual raw cartridge.

## Verification and source

`tests/test_zip_loader_cp20.py` tests stored/Deflate, comments, nested names, case variations, CART headers, renamed ZIP signatures, data descriptors, ambiguity, CRC failures, malformed metadata, encryption flags, the size limit and preservation on failed loads. See [compatibility](COMPATIBILITY.md) for the current BIOS-backed survey and its limits.

Implementation: `src/core/ZipRom.cpp`, `src/core/Core.cpp`, and `src/frontend/X11Main.cpp`. Compile-time dependency: `zlib1g-dev` on Ubuntu.
