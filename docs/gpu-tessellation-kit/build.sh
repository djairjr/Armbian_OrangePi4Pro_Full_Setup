#!/bin/sh
set -e
cd /w
mkdir -p spv
glslangValidator -V d.vert -o spv/dvert.spv >/dev/null
glslangValidator -V d.frag -o spv/dfrag.spv >/dev/null
aarch64-linux-gnu-gcc -O2 -Wall -I/mesa/include -o tessdraw tessdraw.c -ldl 2>&1 | grep -v "unused\|ignoring" || true
gcc -O2 -I/mesa/include -o tessdraw_x86 tessdraw.c -ldl 2>&1 | grep -c error || true
ls -l tessdraw tessdraw_x86 | cut -c1-60
