#!/bin/sh
# Native (x86_64) Mesa host tools for the 26.3.1 + A733 patches tree: mesa_clc, vtn_bindgen2, precomp compiler.
set -e
mkdir -p /out/host-build; cd /src
[ -f /out/host-build/build.ninja ] || meson setup /out/host-build --prefix=/out/host-install --buildtype=release -Dmesa-clc=enabled -Dinstall-mesa-clc=true \
  -Dprecomp-compiler=enabled -Dinstall-precomp-compiler=true -Dllvm=enabled -Dgallium-drivers= -Dvulkan-drivers=imagination -Dglx=disabled \
  -Degl=disabled -Dgbm=disabled -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Dplatforms= -Dvalgrind=disabled -Dlibunwind=disabled \
  -Dbuild-tests=false -Dvulkan-layers= -Dtools= 2>&1 | tail -30
nice -n 19 ninja -j2 -C /out/host-build install 2>&1 | tail -12
ls /out/host-install/bin
echo HOST_TOOLS_DONE
