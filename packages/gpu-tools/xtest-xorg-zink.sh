#!/bin/sh
# usage: xtest.sh ICD_JSON  -- bare Xorg with the open stack + a GL client; reports survival; restores gdm
ICD=${1:-/opt/a733-mesa/share/vulkan/icd.d/powervr_mesa_icd.aarch64.json}
systemctl stop gdm; sleep 2
export LD_LIBRARY_PATH=/opt/a733-mesa/lib VK_ICD_FILENAMES=$ICD
export __EGL_VENDOR_LIBRARY_FILENAMES=/opt/a733-mesa/share/glvnd/egl_vendor.d/50_mesa.json GBM_BACKENDS_PATH=/opt/a733-mesa/lib/gbm LIBGL_DRIVERS_PATH=/opt/a733-mesa/lib/dri PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1
dmesg -C
gdb -batch -ex run -ex bt --args /usr/lib/xorg/Xorg.real :9 vt3 -keeptty -noreset -nolisten tcp -ac > /tmp/xtest.out 2>&1 &
sleep 8
echo "Xorg alive after 8s: $(pgrep -c Xorg.real)"
DISPLAY=:9 timeout 8 glxgears > /tmp/glx.out 2>&1; echo "glxgears exit=$? $(tail -1 /tmp/glx.out)"
sleep 2; echo "Xorg alive after client: $(pgrep -c Xorg.real)"
pkill -x Xorg.real; sleep 2
grep -cE "SIGSEGV" /tmp/xtest.out | sed "s/^/SIGSEGV count: /"
dmesg | grep -iE "FW context reset|fault" | tail -3
systemctl start gdm
