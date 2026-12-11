#!/usr/bin/env bash
: "${WORK_DIR:?set WORK_DIR to the directory that holds the sources and build output}"
# Package the A733 Mesa rebased on the Armbian maintainers' Mesa 27 fork (commit e737139f66e2): PowerVR Vulkan (our patches on top, descriptor indexing
# not advertised so the Vulkan CTS consistency checks pass) + Zink/EGL/GLX/GBM, under /opt/a733-mesa. Built in docker a733-mesa-build:trixie.
set -euo pipefail
R=${WORK_DIR}/mesa-rebase; REV=${REV:-1}; VERSION="27.0.0~git202610251245.e737139f66+a733.${REV}"
OUT=${WORK_DIR}/packages/debs; PKG="a733-mesa-open_${VERSION}_arm64"
TAG=${BUILD_TAG:-tfull}   # out/<TAG>-build and out/<TAG>-install (a733.19: a19, a733.20: a20)
TREE=$R/out/${TAG}-install/opt/a733-mesa; VK=$R/out/${TAG}-build/src/imagination/vulkan/libvulkan_powervr_mesa.so
STAGE=$(mktemp -d ${WORK_DIR}/packages/build/stage.XXXXXX); trap 'rm -rf "$STAGE"' EXIT
mkdir -p "$STAGE/opt/a733-mesa"
rsync -a --exclude=include --exclude=pkgconfig --exclude='*.a' "$TREE/" "$STAGE/opt/a733-mesa/"
install -m755 "$VK" "$STAGE/opt/a733-mesa/lib/libvulkan_powervr_mesa.so"      # the last build (not the first full install)
for f in "$STAGE"/opt/a733-mesa/lib/libvulkan_powervr_mesa.so "$STAGE"/opt/a733-mesa/lib/libgallium-*.so; do
  [ "$(LC_ALL=C readelf -h "$f" | awk '/Machine/{print $2}')" = AArch64 ] || { echo "ABORT: $f is not AArch64" >&2; exit 1; }; done
install -D -m644 /dev/stdin "$STAGE/usr/share/doc/a733-mesa-open/10-a733-open-gpu.conf.example" <<'E'
# Session environment for the open stack (put in ~/.config/environment.d/10-a733-open-gpu.conf; remove the file to go back to the system Mesa).
LD_LIBRARY_PATH=/opt/a733-mesa/lib
VK_ICD_FILENAMES=/opt/a733-mesa/share/vulkan/icd.d/powervr_mesa_icd.aarch64.json
__EGL_VENDOR_LIBRARY_FILENAMES=/opt/a733-mesa/share/glvnd/egl_vendor.d/50_mesa.json
GBM_BACKENDS_PATH=/opt/a733-mesa/lib/gbm
LIBGL_DRIVERS_PATH=/opt/a733-mesa/lib/dri
PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1
E
install -D -m644 /dev/stdin "$STAGE/usr/share/doc/a733-mesa-open/README.md" <<E
# a733-mesa-open ${VERSION}
Mesa 27 (Armbian maintainers' fork, commit e737139f66e2) with the A733 patch set on top: PowerVR (imagination) Vulkan, Zink, EGL, GLX, GBM.
Our patches: NV12 plane offset for explicit-modifier imports (the maintainers' build shows wrong colours without it), EXT_swapchain_maintenance1 alias,
shader/compiler work (about 2x fewer dropped frames than the stock build in the mpv GL path), and VK_EXT_descriptor_indexing NOT advertised.
Vulkan CTS 1.4.7.1: info, api.smoke, api.info pass except dEQP-VK.info.device_extension_dependencies (the system libvulkan1 1.4.309 hides VK_KHR_surface_maintenance1).
Source: packages/sources/mesa/ (git branch a733-on-fork). Needs the open kernel driver powervr.ko and the firmware.
E
mkdir -p "$STAGE/DEBIAN"
cat > "$STAGE/DEBIAN/control" <<C
Package: a733-mesa-open
Version: ${VERSION}
Architecture: arm64
Maintainer: Djair Guilherme da Silva Junior <djair.jr@gmail.com>
Depends: libc6, libdrm2, libwayland-client0, libwayland-server0, libexpat1, libzstd1, zlib1g, libelf1t64
Installed-Size: $(du -sk "$STAGE/opt" | cut -f1)
Section: libs
Priority: optional
Description: Mesa 27 open GPU userspace (PowerVR Vulkan + Zink, A733 patches) for the Orange Pi 4 Pro, in /opt/a733-mesa
 Private prefix; does not replace the system Mesa. Built in a Debian trixie container to match the board.
C
mkdir -p "$OUT"; dpkg-deb --root-owner-group --build "$STAGE" "$OUT/$PKG.deb" >/dev/null
dpkg-deb -I "$OUT/$PKG.deb" | grep -E "Package|Version|Architecture|Installed-Size"; echo "$OUT/$PKG.deb"
