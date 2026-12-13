#!/bin/sh
# Runs on the board in VENDOR mode. For every f16_v_*.spv: run, keep the output, keep the heap snapshot taken at the compute kick.
cd ~/vx || exit 1
unset DISPLAY WAYLAND_DISPLAY
export VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/img_icd.json LD_LIBRARY_PATH=/usr/local/lib/a733-gl
lsmod | grep -q '^pvrsrvkm' || { echo "NOT in vendor mode"; exit 1; }
rm -rf cap_v; mkdir -p cap_v
for s in f16_v_*.spv f16_w_*.spv f16_x_*.spv f16_y_*.spv f16_z_*.spv; do
  n=${s%.spv}
  rm -rf /var/tmp/closed-probe/spy; mkdir -p /var/tmp/closed-probe/spy
  SPY_SNAP=129:9 LD_PRELOAD=$HOME/vx/spy.so timeout 60 ./sm $s 2 > cap_v/$n.out 2>&1
  cp /var/tmp/closed-probe/spy/snap000_000_*_anon.bin cap_v/$n.heap.bin 2>/dev/null
  echo "$n: $(tail -1 cap_v/$n.out) heap=$(ls cap_v/$n.heap.bin 2>/dev/null | wc -l)"
done
echo ALLDONE
