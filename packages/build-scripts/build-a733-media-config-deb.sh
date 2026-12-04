#!/usr/bin/env bash
: "${WORK_DIR:?set WORK_DIR to the directory that holds the sources and build output}"
# Small configuration package for the Orange Pi 4 Pro media setup (architecture: all):
#  - /etc/mpv/mpv.conf: profiles a733-cedar (Cedar decode -> dmabuf-wayland, no GPU conversion) and a733-vulkan (software decode + native Vulkan output)
#  - /usr/local/share/applications: mpv and Showtime launchers (mpv through mpv-cedar with the a733-cedar profile)
#  - /etc/kernel/postinst.d/zz-a733-depmod: re-index /lib/modules/<ver>/extra (powervr.ko and its helper modules) after every kernel package install;
#    the kernel package ships its own modules.dep, which does not know them (the open GPU stack then fails to load after a kernel update)
#  - a733-cpu-performance.service: CPU clusters at maximum frequency (video playback without frame drops); enabled on install
set -euo pipefail
R=${WORK_DIR}; BOARD=${BOARD:?set BOARD=user@host of the target board}; VERSION=${VERSION:-1.1.0}
OUT=$R/packages/debs; PKG="a733-media-config_${VERSION}_all"
STAGE=$(mktemp -d "$R/packages/build/stage.XXXXXX"); trap 'rm -rf "$STAGE"' EXIT
install -D -m644 /dev/stdin "$STAGE/etc/mpv/mpv.conf" <<'E'
# Orange Pi 4 Pro (Allwinner A733). Nothing here is global: profiles apply only with --profile=NAME (or from the launcher).

# CedarX hardware decode (h264_cedar/hevc_cedar/vp9_cedar) handed to the compositor as a dma-buf: no GPU conversion, ~7% CPU, no dropped frames.
# Start mpv through mpv-cedar so the Cedar libavcodec is used. Needs a733-mesa-open (pvr plane-offset fix) for the right colours.
[a733-cedar]
vo=dmabuf-wayland
hwdec=drm_prime

# Software decode + native Vulkan output (open PowerVR Vulkan driver).
[a733-vulkan]
vo=gpu-next
gpu-api=vulkan
gpu-context=waylandvk
hwdec=no
E
# launchers as deployed for the user
ssh "$BOARD" 'cat /home/djairguilherme/.local/share/applications/mpv.desktop'                | install -Dm644 /dev/stdin "$STAGE/usr/local/share/applications/mpv.desktop"
ssh "$BOARD" 'cat /home/djairguilherme/.local/share/applications/org.gnome.Showtime.desktop' | install -Dm644 /dev/stdin "$STAGE/usr/local/share/applications/org.gnome.Showtime.desktop"
ssh "$BOARD" 'cat /etc/systemd/system/a733-cpu-performance.service' | install -Dm644 /dev/stdin "$STAGE/etc/systemd/system/a733-cpu-performance.service"
install -D -m755 /dev/stdin "$STAGE/etc/kernel/postinst.d/zz-a733-depmod" <<'H'
#!/bin/sh
# Called by the kernel packages as: zz-a733-depmod <version> <image>. Keeps the out-of-tree modules in extra/ indexed.
ver="$1"
[ -n "$ver" ] && [ -d "/lib/modules/$ver/extra" ] && depmod -a "$ver" || true
H
mkdir -p "$STAGE/DEBIAN"
cat > "$STAGE/DEBIAN/control" <<C
Package: a733-media-config
Version: ${VERSION}
Architecture: all
Maintainer: Djair Guilherme da Silva Junior <djair.jr@gmail.com>
Depends: mpv
Recommends: a733-cedar-ffmpeg, a733-mesa-open
Installed-Size: $(du -sk "$STAGE/etc" "$STAGE/usr" | awk '{s+=$1} END{print s}')
Section: video
Priority: optional
Description: mpv profiles, launchers, CPU governor service and kernel depmod hook for the A733 setup
 Profiles a733-cedar and a733-vulkan in /etc/mpv/mpv.conf, mpv/Showtime launchers, and a service that keeps the CPU clusters at maximum frequency.
C
printf '#!/bin/sh\nset -e\nsystemctl daemon-reload >/dev/null 2>&1 || true\nsystemctl enable --now a733-cpu-performance.service >/dev/null 2>&1 || true\nupdate-desktop-database /usr/local/share/applications >/dev/null 2>&1 || true\n' > "$STAGE/DEBIAN/postinst"
printf '#!/bin/sh\nset -e\nif [ "$1" = remove ] || [ "$1" = purge ]; then systemctl disable --now a733-cpu-performance.service >/dev/null 2>&1 || true; fi\n' > "$STAGE/DEBIAN/prerm"
chmod 755 "$STAGE/DEBIAN/postinst" "$STAGE/DEBIAN/prerm"
mkdir -p "$OUT"; dpkg-deb --root-owner-group --build "$STAGE" "$OUT/$PKG.deb" >/dev/null
dpkg-deb -I "$OUT/$PKG.deb" | grep -E "Package|Version|Architecture|Installed-Size"; echo "$OUT/$PKG.deb"
