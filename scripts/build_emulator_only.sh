#!/usr/bin/env bash
# Release-oriented build: ONLY standalone core + SDL2 desktop emulator, no tests.
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${CIPHER5200_BUILD_DIR:-${ROOT}/build/emulator-only}"
JOBS="${CIPHER5200_JOBS:-2}"
if [[ $# -ne 0 ]]; then
    printf 'Usage: %s\n' "$0" >&2
    exit 2
fi
cmake -S "$ROOT" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE="${CIPHER5200_BUILD_TYPE:-Release}" \
    -DCIPHER5200_BUILD_UI=ON \
    -DCIPHER5200_BUILD_TESTS=OFF \
    -DBUILD_TESTING=OFF
cmake --build "$BUILD_DIR" --parallel "$JOBS"
if find "$BUILD_DIR" -maxdepth 1 -type f -name '*_tests' | grep -q .; then
    echo 'ERROR: unexpected test executable in emulator-only build directory' >&2
    exit 1
fi
printf '\nEmulator-only executable: %s/Cipher5200\n' "$BUILD_DIR"
printf 'Standalone core library: %s/libCipher5200.so\n' "$BUILD_DIR"
