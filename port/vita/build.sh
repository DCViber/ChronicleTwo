#!/usr/bin/env bash
# Builds port/build/vita/port/darkchronicle.vpk with VitaSDK (Linux or WSL).
#
#   export VITASDK=~/vitasdk
#   tools/kazarov/tools/vita/deps.sh      # once: zstd, libiconv and FFmpeg for the Vita in .kazarov/vita
#   port/vita/build.sh
#
# VitaSDK must have SDL3 (vdpm's install-all.sh installs it). CLEAN=1 starts the build directory afresh;
# CT_VITA_RENDERER=vgl picks the vitaGL renderer instead of the one that draws nothing.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
: "${VITASDK:?set VITASDK to your VitaSDK install, e.g. ~/vitasdk}"
export PATH="$VITASDK/bin:$PATH"
build="$root/port/build/vita"
[ "${CLEAN:-0}" = 1 ] && rm -rf "$build"
cmake -S "$root" -B "$build" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" \
    -DPLATFORM=VITA -DCMAKE_BUILD_TYPE=Release \
    ${CT_VITA_RENDERER:+-DCT_VITA_RENDERER="$CT_VITA_RENDERER"}
cmake --build "$build" --target darkchronicle.vpk-vpk -j "${JOBS:-$(nproc)}"
echo "built $build/port/darkchronicle.vpk"
