#!/usr/bin/env bash
# Run a command on a private virtual screen (Xvfb) with a small window manager (Openbox, app
# windows maximised like on a learner's PC) and its own D-Bus session.
#   tutorial/linux/headless.sh <command> [args...]
# Screen size: TMR_SCREEN (default 1600x1000x24).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
if [ -z "${TMR_IN_XVFB:-}" ]; then
  export TMR_IN_XVFB=1
  exec xvfb-run -a -s "-screen 0 ${TMR_SCREEN:-1600x1000x24} -nolisten tcp" "$0" "$@"
fi
export GDK_BACKEND=x11 NO_AT_BRIDGE=1
export XDG_CONFIG_HOME="${TMR_XDG_CONFIG:-$HERE/gtk-config}"  # Adwaita icons, see gtk-config/
command -v openbox >/dev/null && { openbox --config-file "$HERE/openbox-rc.xml" >/dev/null 2>&1 & sleep 0.5; }
exec dbus-run-session -- "$@"
