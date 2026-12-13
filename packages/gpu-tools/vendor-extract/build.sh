#!/bin/sh
# Builds the vendor-extract programs inside the a733-mesa-build container (see ../costbench/build.sh for the mounts).
set -e
cd /w
for s in sgn32 f16 i16 i8 $(ls f16_*.comp 2>/dev/null | sed "s/.comp//"); do glslangValidator -V --target-env vulkan1.2 $s.comp -o $s.spv >/dev/null; done
aarch64-linux-gnu-gcc -O2 -Wall -I/mesa/include -o sm sm.c -ldl
ls -l sm *.spv | cut -c1-60
