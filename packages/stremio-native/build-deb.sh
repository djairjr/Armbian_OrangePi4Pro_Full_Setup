#!/usr/bin/env bash
# Build the stremio-native .deb for the Orange Pi 4 Pro (arm64, Ubuntu resolute).
#   1. cross-compile in the container (same flow as docs/video-decoding.md, 18 GB cap: rustc peaks above 14 GB on the generated app.rs), unless NO_BUILD=1
#   2. stage the files and run dpkg-deb
# Source tree: https://github.com/stremio-native/stremio-native, commit in packages/stremio-native/README.md,
# with patches/0001-*.patch applied. Output: $OUT/stremio-native_<version>_arm64.deb
set -euo pipefail
B=${B:-/srv/OrangePi4Pro/stremio-native}
OUT=${OUT:-$B/out}
REV=${REV:-a733.2}
HERE=$(cd "$(dirname "$0")" && pwd)
BIN=$B/work/target/aarch64-unknown-linux-gnu/release/stremio-native

if [ "${NO_BUILD:-0}" != 1 ]; then
  docker run --rm --memory=18g --memory-swap=18g --cpus=4 -u "$(id -u):$(id -g)" -e HOME=/tmp \
    -v "$B/src:/src" -v "$B/work:/work" -v "$B/cross:/cross:ro" \
    a733-stremio-native-cross:resolute sh /cross/cargo-stage.sh
fi

VER=$(sed -n 's/^version = "\(.*\)"/\1/p' "$B/src/app/Cargo.toml" | head -1)-$REV
file "$BIN" | grep -q "ARM aarch64" || { echo "binary is not aarch64" >&2; exit 1; }

STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT
install -D -m 0755 "$BIN" "$STAGE/usr/bin/stremio-native"
install -D -m 0644 "$HERE/stremio-native.desktop" "$STAGE/usr/share/applications/stremio-native.desktop"
install -D -m 0644 "$B/src/app/ui/assets/images/stremio-logo.svg" "$STAGE/usr/share/icons/hicolor/scalable/apps/stremio-native.svg"
install -D -m 0644 "$B/src/LICENSE" "$STAGE/usr/share/doc/stremio-native/copyright"
install -d "$STAGE/DEBIAN"
SIZE=$(du -sk "$STAGE/usr" | cut -f1)
cat > "$STAGE/DEBIAN/control" <<CTL
Package: stremio-native
Version: $VER
Architecture: arm64
Maintainer: Djair Guilherme da Silva Junior <djair.jr@gmail.com>
Installed-Size: $SIZE
Depends: libc6, libstdc++6, libgcc-s1, libmpv2, libasound2t64, libfontconfig1, libfreetype6, util-linux
Recommends: libwayland-client0, libxkbcommon0, libegl1, mpv
Conflicts: stremio
Replaces: stremio
Section: video
Priority: optional
Homepage: https://github.com/stremio-native/stremio-native
Description: Stremio Native (Rust, Slint) client for the Orange Pi 4 Pro
 Native Stremio client built from stremio-native with the A733 patch
 (drm_prime hardware decoding first, playback diagnostics).
 Replaces the stremio-linux-shell (GTK/WebKit) package.
CTL
mkdir -p "$OUT"
dpkg-deb --root-owner-group --build "$STAGE" "$OUT/stremio-native_${VER}_arm64.deb"
ls -la "$OUT/stremio-native_${VER}_arm64.deb"
