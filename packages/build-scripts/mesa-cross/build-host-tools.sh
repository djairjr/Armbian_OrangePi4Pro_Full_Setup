#!/bin/sh
# Step 1: native (x86_64) build of the Mesa host tools needed by a cross build: mesa_clc and vtn_bindgen2 (installed to /host).
set -e
rm -rf /out/host-a20-build; mkdir -p /out/host-a20-build
cd /src
meson setup /out/host-a20-build --prefix=/out/host-a20-install --buildtype=release -Dmesa-clc=enabled -Dinstall-mesa-clc=true \
  -Dprecomp-compiler=enabled -Dinstall-precomp-compiler=true -Dllvm=enabled -Dgallium-drivers= -Dvulkan-drivers=imagination -Dglx=disabled \
  -Degl=disabled -Dgbm=disabled -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Dplatforms= -Dvalgrind=disabled -Dlibunwind=disabled \
  -Dbuild-tests=false -Dvulkan-layers= -Dtools= 2>&1 | tail -40
ninja -j6 -C /out/host-a20-build install 2>&1 | tail -15
ls -la /out/host-a20-install/bin
echo HOST_TOOLS_DONE
