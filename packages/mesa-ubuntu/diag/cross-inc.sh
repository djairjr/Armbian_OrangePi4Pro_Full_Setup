#!/bin/sh
# Cross build (aarch64, Debian trixie libs) of ONLY the PowerVR Vulkan driver, Mesa 26.3.1 + A733 patches.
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
rm -rf /out/cross-install; mkdir -p /out/cross-build /out/cross-install; cd /src
[ -f /out/cross-build/build.ninja ] || meson setup /out/cross-build --cross-file /cross.ini --prefix=/usr/local --libdir=lib/aarch64-linux-gnu --buildtype=release \
  -Dmesa-clc=system -Dprecomp-compiler=system -Dllvm=disabled -Dvulkan-drivers=imagination -Dgallium-drivers= -Ddisplay-info=disabled \
  -Dplatforms=x11,wayland -Dglx=disabled -Degl=disabled -Dgbm=disabled -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Dglvnd=disabled \
  -Dvideo-codecs= -Dlmsensors=disabled -Db_ndebug=true -Dvalgrind=disabled -Dlibunwind=disabled -Dbuild-tests=false -Dvulkan-layers= -Dtools= \
  -Dzstd=enabled -Dexpat=enabled -Dimagination-srv=false 2>&1 | tail -40
nice -n 19 ninja -j2 -C /out/cross-build 2>&1 | tail -25
DESTDIR=/out/cross-install ninja -C /out/cross-build install 2>&1 | tail -4
find /out/cross-install -name 'libvulkan_powervr*' -o -name 'powervr*json' | head
echo CROSS_BUILD_DONE
