#!/usr/bin/env bash
: "${WORK_DIR:?set WORK_DIR to the directory that holds the sources and build output}"
# Package mpv 0.41.0 + libmpv (cross-built against the private FFmpeg in /opt/a733) as a runtime .deb for the Orange Pi 4 Pro.
set -euo pipefail
O=${WORK_DIR}/cedar-work/mpv/out/opt/a733; OUT=${WORK_DIR}/images; VER="0.41.0+a733.${1:-1}"; FFVER="${2:-8.0.1+cedar1}"
for f in bin/mpv lib/libmpv.so.2.5.0; do
  [ "$(LC_ALL=C readelf -h "$O/$f" | awk '/Machine/{print $2}')" = AArch64 ] || { echo "ABORT: $f is not AArch64"; exit 1; }
  LC_ALL=C readelf -d "$O/$f" | grep -q 'RUNPATH.*\[/opt/a733/lib\]' || { echo "ABORT: $f has no RUNPATH /opt/a733/lib (it would load the system FFmpeg)"; exit 1; }
done
S=$(mktemp -d); trap 'rm -rf "$S"' EXIT
mkdir -p "$S/opt/a733" "$S/DEBIAN"
cp -a "$O/bin" "$O/share" "$S/opt/a733/"; mkdir -p "$S/opt/a733/lib"; cp -a "$O"/lib/libmpv.so* "$S/opt/a733/lib/"
mkdir -p "$S/usr/share/doc/a733-mpv"; printf 'mpv 0.41.0 (Ubuntu source) built against the private FFmpeg in /opt/a733 (h264_cedar). GPL-2+ (gpl=true).\n' > "$S/usr/share/doc/a733-mpv/README.Debian"
cat > "$S/DEBIAN/control" <<EON
Package: a733-mpv
Version: $VER
Architecture: arm64
Maintainer: Djair Guilherme da Silva Junior <djair.jr@gmail.com>
Depends: a733-ffmpeg (>= $FFVER), libc6, libegl1, libasound2t64, libass9, libdisplay-info3, libdrm2, libgbm1, libjpeg-turbo8, libluajit-5.1-2, liblcms2-2, libpipewire-0.3-0t64, libplacebo360, libpulse0, libuchardet0, libvulkan1, libwayland-client0, libwayland-cursor0, libwayland-egl1, libxkbcommon0, zlib1g
Section: video
Priority: optional
Description: mpv and libmpv built against the Cedar-enabled FFmpeg in /opt/a733 (Orange Pi 4 Pro)
 Private prefix /opt/a733 (does not replace the system mpv/libmpv). Not redistributable: it needs a733-ffmpeg, which links proprietary Cedar libraries.
EON
dpkg-deb --root-owner-group --build "$S" "$OUT/a733-mpv_${VER}_arm64.deb" >/dev/null
dpkg-deb -I "$OUT/a733-mpv_${VER}_arm64.deb" | grep -E "Package|Version|Architecture"
