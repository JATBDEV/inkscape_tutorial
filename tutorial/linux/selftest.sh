#!/usr/bin/env bash
# Linux twin of tutorial/selftest.sh: lint the lessons, then play every lesson through the real app
# on a virtual screen, with a screenshot of every step.
#   tutorial/linux/selftest.sh [output folder]      (default build-linux/selftest)
# Writes: report.txt (PASS/FAIL/SKIP), shots/*.png (a = before answering, b = after), contact-sheet.png
# Exit code 0 = no failures.
set -uo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
EXE="${TMR_EXE:-$ROOT/build-linux/install/bin/inkscape}"
OUT="${1:-$ROOT/build-linux/selftest}"
rm -rf "$OUT"; mkdir -p "$OUT/shots"
PROFILE="$(mktemp -d)"
python3 "$ROOT/tutorial/lessons/lessonlint.py" "$ROOT/tutorial/lessons" || exit 1
INKSCAPE_PROFILE_DIR="$PROFILE" TMR_SELFTEST="$OUT/report.txt" TMR_SHOTS="$OUT/shots" \
  timeout 600 "$ROOT/tutorial/linux/headless.sh" "$EXE" > "$OUT/app.log" 2>&1
rm -rf "$PROFILE"
if [ ! -f "$OUT/report.txt" ]; then
  echo "FAIL: the app closed without writing a report (crash or timeout). Last lines of $OUT/app.log:"
  tail -20 "$OUT/app.log"
  exit 1
fi
cat "$OUT/report.txt"
n=$(ls "$OUT/shots" | wc -l)
if [ "$n" -gt 0 ] && command -v montage >/dev/null; then
  montage "$OUT"/shots/*-a.png -geometry 480x300+4+4 -tile 6x -label '%t' -pointsize 10 "$OUT/contact-sheet.png" 2>/dev/null
fi
echo "Screenshots: $n in $OUT/shots"
grep -q "FAIL" "$OUT/report.txt" && exit 1 || exit 0
