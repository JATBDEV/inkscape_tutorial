#!/usr/bin/env bash
# Build and install the TMR tutorial fork. Run from the MSYS2 UCRT64 shell,
# or double-click "Build Tutorial Mode.bat" in the repo root.
#   First build: about an hour. Rebuilds after small changes: a few minutes.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build"
PREFIX="$BUILD/install"

# Lessons are Markdown + YAML; the app reads the generated XML.
python "$ROOT/tutorial/lessons/lessonlint.py" "$ROOT/tutorial/lessons"
python "$ROOT/tutorial/lessons2xml.py"

# Always (re)configure: cheap after the first time, and picks up option changes.
# Poppler (PDF import) is off: MSYS2's current poppler is newer than Inkscape 1.4.4 supports.
cmake -S "$ROOT" -B "$BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DWITH_NLS=OFF \
    -DWITH_LIBCDR=OFF -DWITH_LIBVISIO=OFF -DWITH_LIBWPG=OFF \
    -DENABLE_POPPLER=OFF -DENABLE_POPPLER_CAIRO=OFF \
    -DBUILD_TESTING=OFF
ninja -C "$BUILD" -k 0  # keep going so every error shows in one pass
ninja -C "$BUILD" install

# Inkscape 1.4.4's install list misses some DLLs that newer MSYS2 packages need
# (e.g. libz, libx264). Copy every missing dependency of every installed binary.
for _ in 1 2 3; do
  find "$PREFIX" -name '*.exe' -o -name '*.dll' -o -name '*.pyd' | while read -r f; do
    ldd "$f" 2>/dev/null | awk '/=> \/ucrt64\/bin\// {print $3}' || true  # some files are not PE binaries
  done | sort -u | while read -r dll; do
    [ -f "$PREFIX/bin/$(basename "$dll")" ] || cp -v "$dll" "$PREFIX/bin/"
  done
done
echo
echo "Built. Start it with 'Launch Tutorial Mode.bat' in $ROOT"
