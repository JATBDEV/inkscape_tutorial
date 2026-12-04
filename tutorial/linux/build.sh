#!/usr/bin/env bash
# Build and install Tutorial Mode on Linux (x86_64 or arm64). Linux twin of tutorial/build.sh.
# Uses the same CMake options as the Windows build so the two behave the same.
#   First build on 4 cores: about 40-60 min (ccache makes rebuilds after small changes a few minutes).
# Output: build-linux/install/bin/inkscape
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="${TMR_BUILD_DIR:-$ROOT/build-linux}"
PREFIX="$BUILD/install"

python3 "$ROOT/tutorial/lessons/lessonlint.py" "$ROOT/tutorial/lessons"
python3 "$ROOT/tutorial/lessons2xml.py"

LAUNCHER=()
command -v ccache >/dev/null && LAUNCHER=(-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache)

cmake -S "$ROOT" -B "$BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    "${LAUNCHER[@]}" \
    -DWITH_NLS=OFF \
    -DWITH_LIBCDR=OFF -DWITH_LIBVISIO=OFF -DWITH_LIBWPG=OFF \
    -DENABLE_POPPLER=OFF -DENABLE_POPPLER_CAIRO=OFF \
    -DWITH_X11=ON -DWITH_INTERNAL_2GEOM=ON \
    -DBUILD_TESTING=OFF
ninja -C "$BUILD" -k 0
ninja -C "$BUILD" install >/dev/null
echo
echo "Built: $PREFIX/bin/inkscape"
echo "Test it headless with: tutorial/linux/selftest.sh"
