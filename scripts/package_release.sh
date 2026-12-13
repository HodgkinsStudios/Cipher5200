#!/usr/bin/env bash
# Package an emulator-only CMake build without publishing anything.
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${1:-$ROOT/build/emulator-only}"
OUT="${2:-$ROOT/dist}"
VERSION="$(sed -n 's/^project(Cipher5200 VERSION \([0-9.]*\) LANGUAGES C CXX)$/\1/p' "$ROOT/CMakeLists.txt")"
[[ -n "$VERSION" && -x "$BUILD/Cipher5200" && -f "$BUILD/libCipher5200.so.1" ]]
[[ "$(uname -m)" == x86_64 ]] || { echo 'Package script currently targets Linux x86-64.' >&2; exit 1; }
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
STAGE="$(mktemp -d)"; trap 'rm -rf -- "$STAGE"' EXIT
mkdir -p "$STAGE/Cipher5200/docs" "$STAGE/Cipher5200/assets" "$STAGE/Cipher5200/third_party"
cp "$BUILD/Cipher5200" "$STAGE/Cipher5200/"
cp -L "$BUILD/libCipher5200.so.1" "$STAGE/Cipher5200/libCipher5200.so.1"
cp "$ROOT/README.md" "$ROOT/NOTICE.md" "$ROOT/CHANGELOG.md" "$ROOT/CONTRIBUTING.md" "$STAGE/Cipher5200/"
# Include every public guide referenced by README; omit internal checkpoint metadata.
for name in ACCURACY ARCHITECTURE BUILDING COMPATIBILITY CORE_ABI RELEASE_NOTES ROM_LOADING TESTING USER_GUIDE; do cp "$ROOT/docs/$name.md" "$STAGE/Cipher5200/docs/"; done
cp "$ROOT/docs/ROM_COMPATIBILITY.csv" "$STAGE/Cipher5200/docs/"
cp -r "$ROOT/docs/screenshots" "$STAGE/Cipher5200/docs/"
cp -r "$ROOT/assets/"*.png "$STAGE/Cipher5200/assets/"
cp -r "$ROOT/third_party/ciphernes_ui" "$ROOT/third_party/ciphersms_ui" "$STAGE/Cipher5200/third_party/"
if [[ -d "$ROOT/docs/verification" ]]; then
  mkdir -p "$STAGE/Cipher5200/docs/verification"
  cp "$ROOT/docs/verification/"*.csv "$STAGE/Cipher5200/docs/verification/"
fi
NAME="Cipher5200_v${VERSION}_Linux_x86_64.zip"
(cd "$STAGE" && zip -qr "$STAGE/$NAME" Cipher5200)
cp "$STAGE/$NAME" "$OUT/$NAME"
(cd "$OUT" && sha256sum "$NAME" > SHA256SUMS.txt && unzip -tq "$NAME")
printf 'Created %s/%s\n' "$OUT" "$NAME"
