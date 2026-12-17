#!/bin/sh
# Cross-build glpass for aarch64 (container, never on the board).
set -e
docker run --rm -u "$(id -u):$(id -g)" -v /srv/OrangePi4Pro/mesa-rebase/glpass:/w -w /w a733-mesa-build:trixie sh -c '
wayland-scanner client-header /usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml xdg-shell-client-protocol.h &&
wayland-scanner private-code /usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml xdg-shell-protocol.c &&
aarch64-linux-gnu-gcc -O2 -Wall -o glpass glpass.c xdg-shell-protocol.c -I/usr/include -L/usr/lib/aarch64-linux-gnu -lwayland-client -lwayland-egl -lEGL -lGLESv2 -lm'
file glpass | cut -c1-80
