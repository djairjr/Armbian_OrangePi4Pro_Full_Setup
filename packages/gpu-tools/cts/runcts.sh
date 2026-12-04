#!/bin/bash
# usage: runcts.sh <name> <case-pattern>
CTS_USER=${CTS_USER:?set CTS_USER to the desktop user that owns the Wayland session}
ENVV=$(runuser -u ${CTS_USER} -- env XDG_RUNTIME_DIR=/run/user/1000 systemctl --user show-environment | grep -E "^(LD_LIBRARY_PATH|VK_ICD_FILENAMES|PVR_I_WANT_A_BROKEN_VULKAN_DRIVER)=" | tr '\n' ' ')
mkdir -p /var/tmp/cts; chown ${CTS_USER} /var/tmp/cts
r0=$(dmesg | grep -c "FW context reset")
cd /opt/a733-cts
runuser -u ${CTS_USER} -- sh -c "env XDG_RUNTIME_DIR=/run/user/1000 WAYLAND_DISPLAY=wayland-0 $ENVV PVR_IGNORE_FINISHME_WARNINGS=1 ./deqp-vk --deqp-case='$2' --deqp-log-filename=/var/tmp/cts/$1.qpa --deqp-surface-type=window --deqp-log-images=disable --deqp-log-shader-sources=disable > /var/tmp/cts/$1.out 2>&1"
echo "exit=$? resets=$(( $(dmesg | grep -c 'FW context reset') - r0 ))" >> /var/tmp/cts/$1.out
