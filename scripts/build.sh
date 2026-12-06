#!/usr/bin/env bash
# Build the Keychron K6 RGB ANSI firmware from the sources in src/.
#
# Requirements: Linux/WSL, git, Python 3, arm-none-eabi-gcc 10.3.1 (xPack).
# Set ARM_TOOLCHAIN=/path/to/xpack-arm-none-eabi-gcc-10.3.1-2.1 if it is not on
# PATH. The first run clones SonixQMK (several hundred MB with submodules).
set -euo pipefail

REPO_URL="https://github.com/SonixQMK/qmk_firmware.git"
REPO_COMMIT="c9f3803ff1cb910a713c6202cab357268cf98fa6"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK="${QMK_WORKDIR:-$HOME/k6-qmk-build}"

if [ -n "${ARM_TOOLCHAIN:-}" ]; then
    export PATH="$ARM_TOOLCHAIN/bin:$PATH"
fi

if ! command -v arm-none-eabi-gcc >/dev/null 2>&1; then
    echo "arm-none-eabi-gcc not found; set ARM_TOOLCHAIN" >&2
    exit 1
fi

if [ ! -d "$WORK/.git" ]; then
    git clone "$REPO_URL" "$WORK"
fi

cd "$WORK"
git fetch --all --tags
git checkout "$REPO_COMMIT"
git submodule update --init --recursive

# Replace the in-tree K6 port with the sources from this repo.
rm -rf keyboards/keychron/k6
cp -a "$HERE/src/keyboards/keychron/k6" keyboards/keychron/k6

make keychron/k6/rgb/v2/ansi:via

mkdir -p "$HERE/firmware"
cp .build/keychron_k6_rgb_v2_ansi_via.bin "$HERE/firmware/keychron_k6_rgb_v2_ansi_via_bt.bin"
cp .build/keychron_k6_rgb_v2_ansi_via.hex "$HERE/firmware/keychron_k6_rgb_v2_ansi_via_bt.hex"
cp keyboards/keychron/k6/rgb/v2/via_json/k6_ansi.json "$HERE/firmware/keychron_k6_ansi_via.json"

cd "$HERE"
sha256sum firmware/keychron_k6_rgb_v2_ansi_via_bt.bin
echo "Built: firmware/keychron_k6_rgb_v2_ansi_via_bt.bin"
