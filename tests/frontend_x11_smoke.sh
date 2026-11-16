#!/usr/bin/env sh
# Requires xvfb-run and a 24-bit X11 virtual display; no game/BIOS data needed.
set -eu
cd "$(dirname "$0")/.."
if command -v xvfb-run >/dev/null 2>&1; then
  xvfb-run -a -s '-screen 0 1024x768x24' ./build/Cipher5200 --smoke-test
elif [ -n "${DISPLAY:-}" ]; then
  ./build/Cipher5200 --smoke-test
else
  echo 'SKIP: no Xvfb or DISPLAY available' >&2
  exit 77
fi
