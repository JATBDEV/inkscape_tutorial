#!/usr/bin/env bash
# Install everything needed to build, run and test Tutorial Mode on Linux.
# Tested on Ubuntu 24.04 (x86_64). The same package names exist for arm64 (aarch64),
# so this also works on an Oracle Cloud Ampere (ARM) machine running Ubuntu 24.04.
set -euo pipefail
SUDO=""; [ "$(id -u)" -ne 0 ] && SUDO="sudo"
export DEBIAN_FRONTEND=noninteractive
$SUDO apt-get update -qq
$SUDO apt-get install -y --no-install-recommends \
  build-essential cmake ninja-build pkg-config ccache gettext git \
  libboost-dev libboost-filesystem-dev libboost-stacktrace-dev \
  libdouble-conversion-dev libgc-dev libgsl-dev libpotrace-dev libreadline-dev \
  libgtkmm-3.0-dev libgtk-3-dev libgtksourceview-4-dev libgspell-1-dev libepoxy-dev \
  libharfbuzz-dev libpango1.0-dev libcairo2-dev libfontconfig-dev libfreetype-dev \
  libjpeg-dev libpng-dev liblcms2-dev libxml2-dev libxslt1-dev zlib1g-dev libsoup2.4-dev \
  libgraphicsmagick++1-dev libexif-dev \
  python3 python3-yaml python3-lxml python3-numpy python3-tinycss2 python3-cssselect \
  librsvg2-common adwaita-icon-theme hicolor-icon-theme fonts-dejavu-core fonts-liberation \
  xvfb xauth dbus-x11 openbox at-spi2-core xdotool imagemagick x11-utils
# Optional, for the browser-streamed version later (see tutorial/linux/README.md):
#   sudo apt-get install -y xpra   (or tigervnc-standalone-server novnc websockify)
echo "Dependencies installed."
