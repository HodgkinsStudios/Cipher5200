#!/usr/bin/env bash
# Full developer build: core, SDL2 desktop frontend and all automated test binaries.
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${CIPHER5200_BUILD_DIR:-${ROOT}/build/full}"
JOBS="${CIPHER5200_JOBS:-2}"
cmake -S "$ROOT" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE="${CIPHER5200_BUILD_TYPE:-Release}" \
    -DCIPHER5200_BUILD_UI=ON \
    -DCIPHER5200_BUILD_TESTS=ON \
    -DBUILD_TESTING=ON
cmake --build "$BUILD_DIR" --parallel "$JOBS"
if [[ "${1:-}" == "--test" ]]; then
    ctest --test-dir "$BUILD_DIR" --output-on-failure
elif [[ $# -gt 0 ]]; then
    printf 'Usage: %s [--test]\n' "$0" >&2
    exit 2
fi
printf '\nDeveloper build: %s/Cipher5200\n' "$BUILD_DIR"
