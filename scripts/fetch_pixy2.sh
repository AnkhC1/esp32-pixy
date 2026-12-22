#!/usr/bin/env bash
# Downloads the official Pixy2 Arduino library (GPL v2) for testing only.
set -euo pipefail
cd "$(dirname "$0")/.."
commit=d7c38d49ae8071b58e46f5b35eda927dd2b7c621
dir=third_party/pixy2
if [ "$(git -C "$dir" rev-parse HEAD 2>/dev/null || true)" = "$commit" ] && [ "$(git -C "$dir" rev-parse --show-toplevel)" = "$PWD/$dir" ]; then exit 0; fi
rm -rf "$dir"; mkdir -p "$dir"
git -C "$dir" init -q
git -C "$dir" remote add origin https://github.com/charmedlabs/pixy2
git -C "$dir" sparse-checkout set src/host/arduino
git -C "$dir" fetch -q --depth 1 --filter=blob:none origin "$commit"
git -C "$dir" checkout -q FETCH_HEAD
