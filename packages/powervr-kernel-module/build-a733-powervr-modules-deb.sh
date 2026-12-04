#!/usr/bin/env bash
# Package the open PowerVR kernel modules (drm/imagination ported to the vendor 6.6.98 kernel, plus the helper modules
# drm_exec, drm_shmem_helper, gpu-sched) and the GPU firmware as one .deb for the Orange Pi 4 Pro.
# Runs on the build host (x86_64); nothing is compiled or installed on the board.
#
#   MODULE_DIR  directory with powervr.ko drm_exec.ko gpu-sched.ko drm_shmem_helper.ko rogue_36.56.104.183_v1.fw
#               (built with build-helpers.sh + build-powervr.sh against linux-headers-vendor-sun60iw2)
#   VERSION     package version (default 1.0.0)
#   OUT_DIR     where the .deb is written (default ./out)
set -euo pipefail
MODULE_DIR=${MODULE_DIR:?set MODULE_DIR to the directory holding the built modules and the firmware}
VERSION=${VERSION:-1.0.0}; OUT_DIR=${OUT_DIR:-$PWD/out}
KVER=6.6.98-vendor-sun60iw2; VERMAGIC="$KVER SMP preempt mod_unload aarch64"
PKG=a733-powervr-modules_${VERSION}_arm64
STAGE=$(mktemp -d); trap 'rm -rf "$STAGE"' EXIT

for f in powervr drm_exec gpu-sched drm_shmem_helper; do
    m=$MODULE_DIR/$f.ko; [ -f "$m" ] || { echo "error: $m missing" >&2; exit 1; }
    vm=$(modinfo -F vermagic "$m"); [ "$vm" = "$VERMAGIC" ] || { echo "error: $f.ko vermagic '$vm' != '$VERMAGIC'" >&2; exit 1; }
    install -Dm644 "$m" "$STAGE/lib/modules/$KVER/updates/a733-powervr/$f.ko"
done
install -Dm644 "$MODULE_DIR/rogue_36.56.104.183_v1.fw" "$STAGE/lib/firmware/powervr/rogue_36.56.104.183_v1.fw"
# The vendor driver (pvrsrvkm) and the open driver cannot own the GPU together: keep the vendor one out.
install -Dm644 /dev/stdin "$STAGE/etc/modprobe.d/a733-open-gpu.conf" <<'E'
blacklist pvrsrvkm
install pvrsrvkm /bin/false
E
install -Dm644 /dev/stdin "$STAGE/etc/modules-load.d/a733-open-gpu.conf" <<'E'
powervr
E
install -Dm644 /dev/stdin "$STAGE/usr/share/doc/a733-powervr-modules/copyright" <<'E'
Kernel modules: GPL-2.0 (drm/imagination and the DRM helpers; port patch in packages/powervr-kernel-module).
Firmware rogue_36.56.104.183_v1.fw: Imagination Technologies, redistributable under the linux-firmware terms.
E
mkdir -p "$STAGE/DEBIAN"
cat > "$STAGE/DEBIAN/control" <<C
Package: a733-powervr-modules
Version: ${VERSION}
Architecture: arm64
Maintainer: Djair Guilherme da Silva Junior <djair.jr@gmail.com>
Installed-Size: $(du -sk "$STAGE" | cut -f1)
Section: kernel
Priority: optional
Description: Open PowerVR kernel driver for the Orange Pi 4 Pro (vendor kernel ${KVER})
 drm/imagination ported to the vendor kernel, its helper modules and the BXM-4-64 firmware.
 Blacklists the vendor pvrsrvkm driver. Pair with a733-mesa-open for Vulkan and OpenGL (Zink).
 Built for kernel ${KVER} only; rebuild the modules for another kernel.
C
cat > "$STAGE/DEBIAN/preinst" <<P
#!/bin/sh
set -e
[ -d /lib/modules/${KVER} ] || { echo "a733-powervr-modules: kernel ${KVER} modules not found" >&2; exit 1; }
exit 0
P
cat > "$STAGE/DEBIAN/postinst" <<P
#!/bin/sh
set -e
depmod -a ${KVER}
echo "a733-powervr-modules: reboot to switch the GPU to the open driver."
exit 0
P
cat > "$STAGE/DEBIAN/postrm" <<P
#!/bin/sh
set -e
if [ "\$1" = remove ] || [ "\$1" = purge ]; then depmod -a ${KVER} || true; fi
exit 0
P
chmod 755 "$STAGE"/DEBIAN/preinst "$STAGE"/DEBIAN/postinst "$STAGE"/DEBIAN/postrm
mkdir -p "$OUT_DIR"; dpkg-deb --root-owner-group --build "$STAGE" "$OUT_DIR/$PKG.deb" >/dev/null
dpkg-deb -I "$OUT_DIR/$PKG.deb" | grep -E "Package|Version|Architecture"; dpkg-deb -c "$OUT_DIR/$PKG.deb" | awk '{print $3, $6}'
echo "$OUT_DIR/$PKG.deb"
