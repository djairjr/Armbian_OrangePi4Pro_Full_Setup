#!/bin/sh
# Build the ported powervr.ko against the vendor 6.6.98 tree (read-only). Full log in /work/powervr-build.log
cd /work
make -C /kernel M=/work/powervr ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- KBUILD_EXTRA_SYMBOLS=/work/helpers/Module.symvers modules -k > /work/powervr-build.log 2>&1
echo "exit=$?"; grep -c "error:" /work/powervr-build.log; ls -la /work/powervr/powervr.ko 2>&1 | tail -1
