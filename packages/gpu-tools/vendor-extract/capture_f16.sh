#!/bin/sh
# Runs on the board in VENDOR mode. For every f16_*.spv: run, keep the output, snapshot the process heap at the compute kick.
cd ~/vx || exit 1
unset DISPLAY WAYLAND_DISPLAY
export VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/img_icd.json LD_LIBRARY_PATH=/usr/local/lib/a733-gl
lsmod | grep -q '^pvrsrvkm' || { echo "NOT in vendor mode"; exit 1; }
rm -rf cap_ops; mkdir -p cap_ops
for s in f16_*.spv; do
  n=${s%.spv}
  rm -rf /var/tmp/closed-probe/spy; mkdir -p /var/tmp/closed-probe/spy
  SPY_SNAP=129:9 LD_PRELOAD=$HOME/vx/spy.so timeout 60 ./sm $s 2 > cap_ops/$n.out 2>&1
  cp /var/tmp/closed-probe/spy/snap000_000_*_anon.bin cap_ops/$n.heap.bin 2>/dev/null
  echo "$n: $(tail -1 cap_ops/$n.out) heap=$(ls cap_ops/$n.heap.bin 2>/dev/null | wc -l)"
done
echo ALLDONE
