#!/usr/bin/env bash
# One-shot setup of a Tutorial Mode streaming server (Ubuntu 24.04, Intel or ARM, e.g. Oracle
# Cloud Always Free Ampere A1). Run as root on the server:
#   curl -fsSL https://raw.githubusercontent.com/JATBDEV/inkscape_tutorial/<branch>/tutorial/linux/server-setup.sh | sudo TMR_BRANCH=<branch> bash
# Takes about an hour (mostly the build). Safe to run again to update to the latest commit.
# Afterwards: http://<server-ip>:6080/vnc.html , password in /etc/tmr-stream.env
# Oracle also needs an ingress rule for TCP 6080 in the subnet's security list (see README.md).
set -euo pipefail
BRANCH="${TMR_BRANCH:-master}"
REPO="${TMR_REPO:-https://github.com/JATBDEV/inkscape_tutorial}"
DIR=/opt/tmr/inkscape_tutorial
id tmr >/dev/null 2>&1 || useradd -m -s /bin/bash tmr
mkdir -p /opt/tmr && chown tmr: /opt/tmr

apt-get update -qq && apt-get install -y -qq git curl >/dev/null
if [ -d "$DIR/.git" ]; then
  sudo -u tmr git -C "$DIR" fetch -q --depth 1 origin "$BRANCH"
  sudo -u tmr git -C "$DIR" checkout -q -B "$BRANCH" FETCH_HEAD
else
  sudo -u tmr git clone -q --depth 1 --branch "$BRANCH" "$REPO" "$DIR"
fi
"$DIR/tutorial/linux/install-deps.sh"
apt-get install -y -qq x11vnc novnc websockify >/dev/null
sudo -u tmr "$DIR/tutorial/linux/build.sh"

if [ ! -f /etc/tmr-stream.env ]; then
  echo "TMR_VNC_PASSWORD=$(tr -dc 'a-km-z2-9' </dev/urandom | head -c 8)" > /etc/tmr-stream.env
  chmod 640 /etc/tmr-stream.env && chgrp tmr /etc/tmr-stream.env
fi
cat > /etc/systemd/system/tmr-stream.service <<UNIT
[Unit]
Description=TMR Inkscape Trainer streamed to the browser
After=network-online.target
[Service]
User=tmr
EnvironmentFile=/etc/tmr-stream.env
ExecStart=$DIR/tutorial/linux/stream.sh
Restart=always
RestartSec=5
[Install]
WantedBy=multi-user.target
UNIT
systemctl daemon-reload
systemctl enable -q tmr-stream
systemctl restart tmr-stream

# Oracle's Ubuntu images block every port except SSH in the server's own firewall.
if command -v iptables >/dev/null && ! iptables -C INPUT -p tcp --dport 6080 -j ACCEPT 2>/dev/null; then
  iptables -I INPUT 1 -p tcp --dport 6080 -j ACCEPT
  command -v netfilter-persistent >/dev/null && netfilter-persistent save >/dev/null 2>&1 || true
fi
IP="$(curl -fsS https://ifconfig.me 2>/dev/null || hostname -I | awk '{print $1}')"
echo
echo "Done. Open http://$IP:6080/vnc.html?autoconnect=1&resize=scale"
echo "Password: $(cut -d= -f2 /etc/tmr-stream.env)"
