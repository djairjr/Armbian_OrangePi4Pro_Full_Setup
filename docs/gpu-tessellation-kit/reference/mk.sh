#!/bin/sh
cd /w && mkdir -p spv
v(){ n=$1; shift; glslangValidator -V "$@" -o spv/$n.spv $2 >/dev/null; }
glslangValidator -V t.vert -o spv/vert.spv >/dev/null
glslangValidator -V t.frag -o spv/frag.spv >/dev/null
for m in TRI QUAD DISK ISO; do glslangValidator -V -D$m t.tesc -o spv/tesc_$m.spv >/dev/null || echo FAIL tesc $m; done
for m in TRI QUAD DISK ISO; do for s in equal_spacing fractional_odd_spacing fractional_even_spacing; do glslangValidator -V -D$m -DSPACING=$s t.tese -o spv/tese_${m}_$s.spv >/dev/null || echo FAIL tese $m $s; done; done
ls spv | wc -l
