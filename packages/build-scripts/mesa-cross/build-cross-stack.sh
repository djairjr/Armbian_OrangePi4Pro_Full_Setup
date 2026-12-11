#!/bin/sh
# Mesa 26.3.1 + A733 patch: ONE stack (imagination Vulkan + zink GL/GLES/EGL/GLX/GBM + kmsro for sunxi-drm) under /opt/a733-mesa.
# Replaces the separate Vulkan-only and GL-only builds (see GL3-ZINK-GAP.md for why zink needs this Vulkan driver).
# trixie image: same glibc/libs as the board. display-info and lmsensors are OFF on purpose: they are only for VK_KHR_display and the HUD, and a sandbox (Flatpak GNOME runtime) does not ship them.
set -e
export PATH=/tmp/wbin:/host/bin:$PATH
mkdir -p /tmp/wbin/pc
cat > /tmp/wbin/wayland-scanner <<'W'
#!/bin/sh
out=""; for a in "$@"; do [ "$a" = "--strict" ] && continue; out="$out '$a'"; done; eval "exec /usr/bin/wayland-scanner $out"
W
chmod +x /tmp/wbin/wayland-scanner
sed 's#^wayland_scanner=.*#wayland_scanner=/tmp/wbin/wayland-scanner#' /usr/share/pkgconfig/wayland-scanner.pc > /tmp/wbin/pc/wayland-scanner.pc
export PKG_CONFIG_PATH=/tmp/wbin/pc:${PKG_CONFIG_PATH:-}
rm -rf /out/a20-build /out/a20-install; mkdir -p /out/a20-build /out/a20-install
cd /src
meson setup /out/a20-build --cross-file /cross.ini --prefix=/opt/a733-mesa --libdir=lib --buildtype=release \
  -Dmesa-clc=system -Dprecomp-compiler=system -Dllvm=disabled -Dvulkan-drivers=imagination -Dgallium-drivers=zink,softpipe -Ddisplay-info=disabled \
  -Dplatforms=x11,wayland -Dglx=dri -Dglx-direct=true -Degl=enabled -Dgbm=enabled -Dopengl=true -Dgles1=enabled -Dgles2=enabled -Dglvnd=enabled \
  -Dgallium-va=disabled -Dvideo-codecs=all -Dgallium-extra-hud=true -Dlmsensors=disabled -Db_ndebug=true -Dgallium-rusticl=false \
  -Dvalgrind=disabled -Dlibunwind=disabled -Dbuild-tests=false -Dvulkan-layers= -Dtools=  \
  -Dzstd=enabled -Dexpat=enabled 2>&1 | tail -45
nice -n 19 ninja -j6 -C /out/a20-build 2>&1 | tail -25
DESTDIR=/out/a20-install ninja -C /out/a20-build install 2>&1 | tail -4
find /out/a20-install -type f \( -name 'libgallium*' -o -name 'libEGL_mesa*' -o -name 'libgbm*' -o -name '*zink*' -o -name '*.json' -o -name 'libglapi*' \) | head -20
echo TFULLBUILD_DONE
