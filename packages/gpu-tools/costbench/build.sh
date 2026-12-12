#!/bin/sh
set -e
cd /w
for s in dc.vert dc.frag ri.comp rb.comp pm.vert pm.frag dv.vert; do glslangValidator -V $s -o $s.spv >/dev/null; done
aarch64-linux-gnu-gcc -O2 -Wall -I/mesa/include -o cb cb.c -ldl 2>&1 | grep -v "unused\|ignoring" || true
ls -l cb *.spv | cut -c1-60
