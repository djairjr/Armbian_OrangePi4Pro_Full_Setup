#!/usr/bin/env bash
: "${WORK_DIR:?set WORK_DIR to the directory that holds the sources and build output}"
# Build stremio-linux-shell natively for the Orange Pi 4 Pro (Armbian trixie) as a .deb, cross-compiled in a trixie container.
# The shell is built against the board's own GTK 4.18 / libadwaita 1.7 / WebKitGTK 2.54 / libmpv 0.40 (only the Cargo feature levels are lowered
# from v4_20/v1_8, no source changes). It runs outside Flatpak, so it uses the open GPU stack in /opt/a733-mesa and the Cedar libavcodec directly.
set -euo pipefail
ROOT=${WORK_DIR}/stremio; SRC=$ROOT/shell-trixie; OUT=${OUT:-$ROOT/out}
IMAGE=stremio-cross:trixie                     # docker/Dockerfile.stremio-trixie
SERVER_JS=${SERVER_JS:-$ROOT/server.js}        # Stremio streaming server (Node), same file the Flatpak ships
VERSION=$(grep -m1 '^version' "$SRC/Cargo.toml" | cut -d'"' -f2); REV=${REV:-1}
PKG="stremio_${VERSION}-a733trixie.${REV}_arm64"

docker run --rm --cpus=4 -u "$(id -u):$(id -g)" -v "$ROOT":/work -w /work/shell-trixie \
  -e HOME=/work/.home -e CARGO_HOME=/work/.cargo-home-trixie -e RUSTUP_HOME=/opt/rustup -e PKG_CONFIG_ALLOW_CROSS=1 \
  -e PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig \
  -e CARGO_TARGET_AARCH64_UNKNOWN_LINUX_GNU_LINKER=aarch64-linux-gnu-gcc -e CC_aarch64_unknown_linux_gnu=aarch64-linux-gnu-gcc \
  -e PATH=/opt/cargo/bin:/usr/bin:/bin "$IMAGE" \
  bash -c 'mkdir -p $HOME $CARGO_HOME && nice cargo build --release -j4 --target aarch64-unknown-linux-gnu'

BIN=$SRC/target/aarch64-unknown-linux-gnu/release/stremio-linux-shell
file "$BIN" | grep -q "ARM aarch64" || { echo "error: $BIN is not aarch64" >&2; exit 1; }
[ -f "$SERVER_JS" ] || { echo "error: $SERVER_JS missing" >&2; exit 1; }
STAGE=$(mktemp -d "$OUT/stage.XXXXXX"); trap 'rm -rf "$STAGE"' EXIT
install -Dm755 "$BIN" "$STAGE/usr/libexec/stremio/stremio"
# DT_RPATH (not RUNPATH) on this binary only, so libmpv's own dependency libavcodec resolves to the Cedar build.
docker run --rm -v "$STAGE":/s "$IMAGE" sh -c 'apt-get update -qq >/dev/null && apt-get install -y -qq patchelf >/dev/null && patchelf --force-rpath --set-rpath /usr/local/lib/a733-cedar/lib /s/usr/libexec/stremio/stremio'
install -Dm755 /dev/stdin "$STAGE/usr/bin/stremio" <<'W'
#!/bin/sh
# Stremio launcher for the Orange Pi 4 Pro. The streaming server is a Node script shipped with the package.
export SERVER_PATH=/usr/share/stremio/server.js
# Same renderer the Flatpak uses; WebKitGTK's DMABuf renderer cannot allocate on the display node here (page stays black).
# /etc/environment on this board sets GSK_RENDERER=cairo for every GTK4 app; with it each frame of the window is composed on the CPU and the
# GtkGLArea texture is read back with glReadPixels (measured: ~60% dropped frames instead of ~44%). Force the GL renderer unless asked otherwise.
export GSK_RENDERER=${STREMIO_GSK_RENDERER:-ngl}
# Allwinner Cedar hardware decoder through the DRM_PRIME path (mpv's auto-safe list does not include it).
export STREMIO_MPV_HWDEC=${STREMIO_MPV_HWDEC:-drm_prime}
export WEBKIT_DISABLE_DMABUF_RENDERER=${WEBKIT_DISABLE_DMABUF_RENDERER:-1}
# Open GPU stack (patched PowerVR Vulkan + zink); set only what the session did not already provide.
if [ -d /opt/a733-mesa ]; then
    export PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=${PVR_I_WANT_A_BROKEN_VULKAN_DRIVER:-1}
    export VK_ICD_FILENAMES=${VK_ICD_FILENAMES:-/opt/a733-mesa/share/vulkan/icd.d/powervr_mesa_icd.aarch64.json}
    export LIBGL_DRIVERS_PATH=${LIBGL_DRIVERS_PATH:-/opt/a733-mesa/lib/dri}
    export __EGL_VENDOR_LIBRARY_FILENAMES=${__EGL_VENDOR_LIBRARY_FILENAMES:-/opt/a733-mesa/share/glvnd/egl_vendor.d/50_mesa.json}
    case ":${LD_LIBRARY_PATH:-}:" in *:/opt/a733-mesa/lib:*) ;; *) export LD_LIBRARY_PATH=/opt/a733-mesa/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH};; esac
fi
exec /usr/libexec/stremio/stremio "$@"
W
install -Dm644 "$SERVER_JS" "$STAGE/usr/share/stremio/server.js"
# mpv options for the shell's libmpv (measured on the board: bilinear scalers and an rgba8 FBO keep the GL pass as cheap as it gets on the PowerVR/zink stack).
install -Dm644 /dev/stdin "$STAGE/usr/share/stremio/a733-mpv.conf" <<'M'
scale=bilinear
cscale=bilinear
dscale=bilinear
dither=no
correct-downscaling=no
sigmoid-upscaling=no
deband=no
interpolation=no
blend-subtitles=no
gamma-auto=no
fbo-format=rgba8
M
install -Dm644 /dev/stdin "$STAGE/usr/share/glib-2.0/schemas/50_com.stremio.Stremio.a733.gschema.override" <<'O'
[com.stremio.Stremio]
mpv-config-location='/usr/share/stremio/a733-mpv.conf'
O
install -Dm644 "$SRC/data/com.stremio.Stremio.desktop" "$STAGE/usr/share/applications/com.stremio.Stremio.desktop"
sed -i '/^DBusActivatable/d' "$STAGE/usr/share/applications/com.stremio.Stremio.desktop"
install -Dm644 "$SRC/data/com.stremio.Stremio.gschema.xml" "$STAGE/usr/share/glib-2.0/schemas/com.stremio.Stremio.gschema.xml"
install -Dm644 "$SRC/data/icons/com.stremio.Stremio.svg" "$STAGE/usr/share/icons/hicolor/scalable/apps/com.stremio.Stremio.svg"
install -Dm644 "$SRC/LICENSE" "$STAGE/usr/share/doc/stremio/copyright"
mkdir -p "$STAGE/DEBIAN"
cat > "$STAGE/DEBIAN/control" <<C
Package: stremio
Version: ${VERSION}-a733trixie.${REV}
Architecture: arm64
Maintainer: Djair Guilherme da Silva Junior <djair.jr@gmail.com>
Depends: nodejs, libmpv2, libwebkitgtk-6.0-4, libadwaita-1-0, libgtk-4-1, libsoup-3.0-0, libepoxy0
Recommends: a733-cedar-ffmpeg, a733-mesa-open
Installed-Size: $(du -sk "$STAGE/usr" | cut -f1)
Section: video
Priority: optional
Homepage: https://github.com/Stremio/stremio-linux-shell
Description: Stremio client (stremio-linux-shell) for the Orange Pi 4 Pro, native (no Flatpak)
 Official Stremio Linux shell ${VERSION} built against Debian trixie. Uses the open PowerVR stack in /opt/a733-mesa and the Cedar libavcodec in /usr/local/lib/a733-cedar.
C
cat > "$STAGE/DEBIAN/postinst" <<'P'
#!/bin/sh
set -e
glib-compile-schemas /usr/share/glib-2.0/schemas >/dev/null 2>&1 || true
gtk-update-icon-cache -q -t /usr/share/icons/hicolor >/dev/null 2>&1 || true
P
cp "$STAGE/DEBIAN/postinst" "$STAGE/DEBIAN/postrm"; chmod 755 "$STAGE/DEBIAN/postinst" "$STAGE/DEBIAN/postrm"
mkdir -p "$OUT"; dpkg-deb --root-owner-group --build "$STAGE" "$OUT/$PKG.deb" >/dev/null
dpkg-deb -I "$OUT/$PKG.deb" | grep -E "Package|Version|Architecture"; echo "$OUT/$PKG.deb"
