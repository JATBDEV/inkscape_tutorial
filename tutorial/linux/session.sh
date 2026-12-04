#!/usr/bin/env bash
# Drive the app by hand on a virtual screen, one command at a time (for agents and for scripts).
#   session.sh start [file.svg]   start Xvfb + the app with a fresh profile (display :77)
#   session.sh shot <name.png>    screenshot of the whole screen
#   session.sh click <x> <y>      left click at screen pixels (read them off a screenshot)
#   session.sh dclick <x> <y>     double click
#   session.sh drag <x1> <y1> <x2> <y2>
#   session.sh key <keys>         e.g. "ctrl+shift+d", "Return", "Escape"
#   session.sh type <text>        type text into whatever has focus
#   session.sh windows            list window titles
#   session.sh stop
# Env: TMR_EXE (app), TMR_SCREEN (default 1600x1000x24), TMR_DISPLAY (default :77),
#      TMR_PROFILE (profile folder; default a fresh one per start, so the start menu shows).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
EXE="${TMR_EXE:-$ROOT/build-linux/install/bin/inkscape}"
export DISPLAY="${TMR_DISPLAY:-:77}"
STATE="/tmp/tmr-session${DISPLAY#:}"
cmd="${1:-}"; shift || true
case "$cmd" in
  start)
    "$0" stop >/dev/null 2>&1 || true
    mkdir -p "$STATE"
    Xvfb "$DISPLAY" -screen 0 "${TMR_SCREEN:-1600x1000x24}" -nolisten tcp >"$STATE/xvfb.log" 2>&1 &
    echo $! > "$STATE/xvfb.pid"
    for _ in $(seq 50); do xdpyinfo >/dev/null 2>&1 && break; sleep 0.1; done
    openbox --config-file "$(dirname "$0")/openbox-rc.xml" >/dev/null 2>&1 &
    echo $! > "$STATE/wm.pid"
    PROFILE="${TMR_PROFILE:-$STATE/profile}"; [ -z "${TMR_PROFILE:-}" ] && rm -rf "$PROFILE"; mkdir -p "$PROFILE"
    XDG_CONFIG_HOME="$(cd "$(dirname "$0")" && pwd)/gtk-config" GDK_BACKEND=x11 NO_AT_BRIDGE=1 INKSCAPE_PROFILE_DIR="$PROFILE" \
      setsid dbus-run-session -- "$EXE" "$@" >"$STATE/app.log" 2>&1 &
    echo $! > "$STATE/app.pid"
    for _ in $(seq 120); do xdotool search --onlyvisible --name . >/dev/null 2>&1 && break; sleep 0.5; done
    sleep 3
    echo "Started on $DISPLAY. App log: $STATE/app.log" ;;
  shot)  import -window root "${1:?name.png}" && echo "$1" ;;
  click) xdotool mousemove --sync "$1" "$2" click 1 ;;
  dclick) xdotool mousemove --sync "$1" "$2" click --repeat 2 1 ;;
  drag)  xdotool mousemove --sync "$1" "$2" mousedown 1 mousemove --sync "$3" "$4" mouseup 1 ;;
  key)   xdotool key --clearmodifiers "$@" ;;
  type)  xdotool type --delay 30 -- "$*" ;;
  windows) for w in $(xdotool search --onlyvisible --name . 2>/dev/null); do
             echo "$w $(xdotool getwindowname "$w") $(xdotool getwindowgeometry "$w" | tr '\n' ' ')"; done ;;
  stop)
    for p in app wm xvfb; do [ -f "$STATE/$p.pid" ] && kill "$(cat "$STATE/$p.pid")" 2>/dev/null || true; done
    pkill -f "Xvfb $DISPLAY " 2>/dev/null || true
    echo "Stopped." ;;
  *) sed -n 2,14p "$0"; exit 1 ;;
esac
