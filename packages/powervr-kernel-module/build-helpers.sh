#!/bin/sh
# Build the DRM helper modules against the vendor 6.6.98 tree (read-only) in the kernel build container.
set -e
cd /work
make -C /kernel M=/work/helpers ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- modules 2>&1 | tail -25
ls -la /work/helpers/*.ko
