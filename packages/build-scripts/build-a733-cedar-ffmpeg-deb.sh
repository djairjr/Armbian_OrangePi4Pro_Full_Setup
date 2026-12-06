#!/usr/bin/env bash
: "${WORK_DIR:?set WORK_DIR to the directory that holds the sources and build output}"
# Package the Cedar-enabled FFmpeg 7.1.3 libavcodec (h264_cedar / hevc_cedar / vp9_cedar, AV_PIX_FMT_DRM_PRIME output with one stable dma-buf fd per
# Cedar buffer and modifier DRM_FORMAT_MOD_INVALID) plus the mpv-cedar launcher that puts it in front of mpv's own libavcodec.so.61.
# Source: cedar-work/ffmpeg71 (patch: Patch_gst-omx/patches/ffmpeg-7.1.3/0001-avcodec-add-allwinner-cedar-decoders.patch), built in docker a733-cedar-ffmpeg:trixie.
# NOTE: linked against Allwinner's proprietary Cedar libraries (nonfree): for use on your own board, not redistributable.
set -euo pipefail
R=${WORK_DIR}; BOARD=${BOARD:?set BOARD=user@host of the target board}; REV=${REV:-1}; VERSION="7.1.3+cedar${REV}"
OUT=$R/packages/debs; PKG="a733-cedar-ffmpeg_${VERSION}_arm64"
LIB=$R/cedar-work/ffmpeg71-trixie/build/libavcodec/libavcodec.so.61
STAGE=$(mktemp -d "$R/packages/build/stage.XXXXXX"); trap 'rm -rf "$STAGE"' EXIT
[ "$(LC_ALL=C readelf -h "$LIB" | awk '/Machine/{print $2}')" = AArch64 ] || { echo "ABORT: $LIB is not AArch64" >&2; exit 1; }
B=$STAGE/usr/local/lib/a733-cedar
install -Dm755 "$LIB" "$B/lib/libavcodec.so.61.19.101"; ln -s libavcodec.so.61.19.101 "$B/lib/libavcodec.so.61"
# vendor/ (symlinks to Allwinner's libraries in the system image) and tools/ (ffmpeg/ffprobe built with the same decoders) as deployed
ssh "$BOARD" 'cd /usr/local/lib/a733-cedar && tar -cf - vendor tools' | tar -xf - -C "$B"
install -Dm755 "$(dirname "$(readlink -f "$0")")/../ffmpeg-cedar/mpv-cedar" "$STAGE/usr/local/bin/mpv-cedar"   # the launcher is in the repository
mkdir -p "$STAGE/DEBIAN"
cat > "$STAGE/DEBIAN/control" <<C
Package: a733-cedar-ffmpeg
Version: ${VERSION}
Architecture: arm64
Maintainer: Djair Guilherme da Silva Junior <djair.jr@gmail.com>
Depends: libcedarc-dev-2.0.0-arm64, libc6
Installed-Size: $(du -sk "$STAGE/usr" | cut -f1)
Section: video
Priority: optional
Description: FFmpeg 7.1.3 libavcodec with the Allwinner Cedar hardware decoders (A733), private prefix /usr/local/lib/a733-cedar
 mpv-cedar runs mpv with this libavcodec first on the library path. The native Stremio package (stremio) finds it through an RPATH.
 Linked against proprietary Cedar libraries: not redistributable.
C
mkdir -p "$OUT"; dpkg-deb --root-owner-group --build "$STAGE" "$OUT/$PKG.deb" >/dev/null
dpkg-deb -I "$OUT/$PKG.deb" | grep -E "Package|Version|Architecture|Installed-Size"; echo "$OUT/$PKG.deb"
