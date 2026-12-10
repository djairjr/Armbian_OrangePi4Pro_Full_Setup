#!/bin/sh
cd /w && mkdir -p spv && glslangValidator -V comp.comp -o spv/comp.spv >/dev/null && glslangValidator -V t.vert -o spv/vert.spv >/dev/null && glslangValidator -V t.frag -o spv/frag.spv >/dev/null && echo spv ok
