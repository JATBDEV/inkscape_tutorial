#!/usr/bin/env bash
# Automatic lesson playthrough: starts the installed app in test mode, plays every lesson with
# the "- Solve:" answers in the lesson files, and prints a PASS/FAIL/SKIP report.
# It opens windows on screen for a minute or two but never touches the mouse or keyboard.
# Exit code 0 = no failures.
set -uo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
EXE="${TMR_EXE:-$ROOT/build/install/bin/inkscape.exe}"
PROFILE="$(mktemp -d)"
REPORT="$ROOT/build/selftest-report.txt"
rm -f "$REPORT"
python "$ROOT/tutorial/lessons/lessonlint.py" "$ROOT/tutorial/lessons" || exit 1
INKSCAPE_PROFILE_DIR="$(cygpath -w "$PROFILE")" TMR_SELFTEST="$(cygpath -w "$REPORT")" timeout 600 "$EXE" >/dev/null 2>&1
if [ ! -f "$REPORT" ]; then
  echo "FAIL: the app closed without writing a report (crash or timeout)"
  exit 1
fi
cat "$REPORT"
rm -rf "$PROFILE"
grep -q "FAIL" "$REPORT" && exit 1 || exit 0
