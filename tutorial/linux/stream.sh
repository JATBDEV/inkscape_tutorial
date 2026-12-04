#!/usr/bin/env bash
# Stream Tutorial Mode to a web browser (noVNC): anyone with the link and password can use it.
#   TMR_VNC_PASSWORD=secret tutorial/linux/stream.sh       runs in the foreground; Ctrl+C stops it
# Then open http://<server>:6080/vnc.html  (port: TMR_WEB_PORT)
# One shared screen: everyone who connects sees and drives the same app.
# The app is restarted if it is closed. Profile kept in ~/.tmr-stream-profile (TMR_PROFILE).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
: "${TMR_VNC_PASSWORD:?set TMR_VNC_PASSWORD}"
export TMR_DISPLAY="${TMR_DISPLAY:-:77}" DISPLAY="${TMR_DISPLAY:-:77}"
export TMR_PROFILE="${TMR_PROFILE:-$HOME/.tmr-stream-profile}"
export TMR_SCREEN="${TMR_SCREEN:-1600x900x24}"
PORT="${TMR_WEB_PORT:-6080}"
STATE="/tmp/tmr-session${DISPLAY#:}"
cleanup() { kill "${VNC:-}" "${WEB:-}" 2>/dev/null || true; "$HERE/session.sh" stop >/dev/null 2>&1 || true; }
trap cleanup EXIT INT TERM

"$HERE/session.sh" start
mkdir -p "$STATE"
x11vnc -storepasswd "$TMR_VNC_PASSWORD" "$STATE/vncpass" >/dev/null 2>&1
x11vnc -display "$DISPLAY" -rfbauth "$STATE/vncpass" -localhost -rfbport 5977 -forever -shared \
  -noxdamage -quiet >"$STATE/x11vnc.log" 2>&1 &
VNC=$!
websockify --web /usr/share/novnc "$PORT" localhost:5977 >"$STATE/websockify.log" 2>&1 &
WEB=$!
echo "Streaming on http://$(hostname -I | awk '{print $1}'):$PORT/vnc.html"
while sleep 5; do
  kill -0 "$VNC" 2>/dev/null && kill -0 "$WEB" 2>/dev/null || { echo "stream stopped"; exit 1; }
  if ! kill -0 "$(cat "$STATE/app.pid")" 2>/dev/null; then   # learner closed the app: bring it back
    EXE="${TMR_EXE:-$HERE/../../build-linux/install/bin/inkscape}"
    XDG_CONFIG_HOME="$HERE/gtk-config" GDK_BACKEND=x11 NO_AT_BRIDGE=1 INKSCAPE_PROFILE_DIR="$TMR_PROFILE" \
      setsid dbus-run-session -- "$EXE" >>"$STATE/app.log" 2>&1 &
    echo $! > "$STATE/app.pid"
  fi
done
