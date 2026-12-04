#!/usr/bin/env bash
# driver-inventory.sh - measure what is installed and what the open PowerVR Vulkan driver advertises. Run on the board as root:
#   ssh root@BOARD 'bash -s' < driver-inventory.sh > inventory-$(date +%F).txt
# Read-only. Prints identity of the installed binaries first (so builds cannot be confused), then the advertised API.
set -u
LIB=/opt/a733-mesa/lib/libvulkan_powervr_mesa.so
ICD=/opt/a733-mesa/share/vulkan/icd.d/powervr_mesa_icd.aarch64.json
echo "== identity"
echo "date: $(date -Is)"; echo "kernel: $(uname -r)"; echo "uptime since: $(uptime -s)"
dpkg-query -W -f='package: ${Package} ${Version}\n' a733-mesa-open
echo "library md5: $(md5sum $LIB | cut -d' ' -f1)"
echo "library stamp strings: $(strings $LIB | grep -o 'git-[0-9a-f]\{10\}' | sort -u | tr '\n' ' ')"
KO=/lib/modules/$(uname -r)/extra/powervr.ko
echo "powervr.ko installed md5: $(md5sum $KO | cut -d' ' -f1)  size: $(stat -c %s $KO)"
echo "powervr loaded: $(lsmod | awk '$1=="powervr"{print "yes, used by " $3}')"
echo "firmware: $(ls /lib/firmware/powervr/ | tr '\n' ' ')"
export VK_ICD_FILENAMES=$ICD LD_LIBRARY_PATH=/opt/a733-mesa/lib PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1
T=$(mktemp -d); vulkaninfo > "$T/v.txt" 2>&1
echo; echo "== device"; grep -E "apiVersion|driverName|driverInfo|deviceName|vendorID|deviceID|conformanceVersion" -A1 "$T/v.txt" | grep -vE "^--" | head -12
echo; echo "== queue families and memory"; grep -E "queueCount|queueFlags|timestampValidBits|memoryHeaps|size   *=" "$T/v.txt" | head -12
echo; echo "== device extensions"; awk '/^Device Extensions/{f=1;next} /^[A-Za-z]/&&f{f=0} f' "$T/v.txt" | grep -oE 'VK_[A-Za-z0-9_]+' | sort -u
echo; echo "== features advertised TRUE"; grep -E '^\s+[A-Za-z0-9_]+ += true' "$T/v.txt" | sed -E 's/^\s+//; s/ +=.*//' | sort -u
echo; echo "== features advertised FALSE"; grep -E '^\s+[A-Za-z0-9_]+ += false' "$T/v.txt" | sed -E 's/^\s+//; s/ +=.*//' | sort -u
rm -rf "$T"
