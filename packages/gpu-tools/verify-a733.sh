#!/usr/bin/env bash
# verify-a733.sh - read-only health check of the Orange Pi 4 Pro A733 stack. Run on the board as root, e.g. after `apt upgrade` or a reboot:
#   ssh root@BOARD 'bash -s' < verify-a733.sh
# Prints PASS/FAIL per item; exit status = number of failures. Changes nothing.
set -u
U=${A733_USER:?set A733_USER to the desktop user}
EXPECT_KERNEL=${EXPECT_KERNEL:-6.6.98-vendor-sun60iw2}
EXPECT_MESA_STAMP=${EXPECT_MESA_STAMP:-git-25b0804f01}
# SPI NOR boot chain, validated 2026-12-04 (docs/boot-and-storage.md)
EXPECT_SPI_BOOT0=${EXPECT_SPI_BOOT0:-7f0babc242c1e4614c7243bd2c45a980e4385727ffbb544a7c8f2d324cf8dc07}
EXPECT_SPI_BOOT_PACKAGE=${EXPECT_SPI_BOOT_PACKAGE:-b926eb7098429512038fd315b286eca3115f7d1cf4cdee92ad031060e3b37723}
FAIL=0
ok()   { printf 'PASS  %s\n' "$1"; }
bad()  { printf 'FAIL  %s\n' "$1"; FAIL=$((FAIL+1)); }
chk()  { if eval "$2" >/dev/null 2>&1; then ok "$1"; else bad "$1"; fi; }

echo "== kernel and modules"
KV=$(uname -r)
[ "$KV" = "$EXPECT_KERNEL" ] && ok "kernel $KV" || bad "kernel is $KV, expected $EXPECT_KERNEL (modules in extra/ are built per kernel version: see RECOVERY.md section 3)"
chk "powervr.ko present for running kernel"      "[ -f /lib/modules/$KV/extra/powervr.ko ]"
chk "powervr.ko vermagic matches running kernel" "modinfo -F vermagic /lib/modules/$KV/extra/powervr.ko 2>/dev/null | grep -q \"^$KV \""
chk "powervr module loaded"                      "lsmod | grep -q '^powervr '"
chk "closed pvrsrvkm not loaded"                 "! lsmod | grep -q '^pvrsrvkm '"
chk "/dev/dri/renderD128 (GPU) exists"           "[ -c /dev/dri/renderD128 ]"
chk "/dev/dri/card0 (display) exists"            "[ -c /dev/dri/card0 ]"
chk "Cedar decoder node /dev/cedar_dev"          "[ -c /dev/cedar_dev ]"
chk "NPU module vipcore loaded"                  "lsmod | grep -q '^vipcore '"
chk "GPU firmware rogue_36.56.104.183_v1.fw"    "[ -f /lib/firmware/powervr/rogue_36.56.104.183_v1.fw ]"
chk "no GPU firmware context resets in dmesg"    "[ \$(dmesg | grep -c 'FW context reset') -eq 0 ]"

echo "== boot configuration"
chk "armbianEnv: cma=512M"                       "grep -q 'cma=512M' /boot/armbianEnv.txt"
chk "armbianEnv: user_overlays=hdmi-1080p"       "grep -q '^user_overlays=.*hdmi-1080p' /boot/armbianEnv.txt"
chk "armbianEnv: A733 Orange Pi 4 Pro dtb"       "grep -q 'sun60i-a733-orangepi-4-pro.dtb' /boot/armbianEnv.txt"
chk "overlay file /boot/overlay-user/hdmi-1080p.dtbo" "[ -f /boot/overlay-user/hdmi-1080p.dtbo ]"
chk "modprobe blacklists pvrsrvkm"               "grep -q 'blacklist pvrsrvkm' /etc/modprobe.d/a733-open-gpu.conf"
chk "kernel hook zz-a733-depmod"                 "[ -x /etc/kernel/postinst.d/zz-a733-depmod ]"

echo "== boot chain (SPI U-Boot must carry the 1080p60 patch)"
chk "SPI boot0 (237568 B) is the validated one"  "[ \"\$(dd if=/dev/mtd0 bs=1 count=237568 2>/dev/null | sha256sum | cut -d' ' -f1)\" = $EXPECT_SPI_BOOT0 ]"
chk "SPI boot_package (1392640 B at 0x40000) is the 1080p-patched one" "[ \"\$(dd if=/dev/mtd0 bs=1 skip=262144 count=1392640 2>/dev/null | sha256sum | cut -d' ' -f1)\" = $EXPECT_SPI_BOOT_PACKAGE ]"
chk "kernel console is 240x67 (1080p framebuffer handed over by U-Boot)" "journalctl -k -b --no-pager 2>/dev/null | grep -q 'frame buffer device 240x67' || dmesg | grep -q 'frame buffer device 240x67'"
chk "HDMI CEC enabled in the running DT (hdmi_cec_enable=1)" "[ \"\$(xxd -p /proc/device-tree/soc@3000000/hdmi0@5520000/hdmi_cec_enable 2>/dev/null)\" = 00000001 ]"
chk "/dev/cec0 exists"                           "[ -c /dev/cec0 ]"

echo "== packages"
for p in a733-mesa-open a733-cedar-ffmpeg a733-media-config stremio; do
  chk "package $p installed" "dpkg -s $p 2>/dev/null | grep -q '^Status: install ok installed'"
done
for p in linux-image-vendor-sun60iw2 linux-dtb-vendor-sun60iw2 linux-headers-vendor-sun60iw2 libcedarc-dev-2.0.0-arm64; do
  chk "package $p on hold" "apt-mark showhold | grep -qx $p"
done

echo "== GPU userspace (open Mesa in /opt/a733-mesa)"
chk "ICD file present"                           "[ -f /opt/a733-mesa/share/vulkan/icd.d/powervr_mesa_icd.aarch64.json ]"
chk "ICD stamp $EXPECT_MESA_STAMP"               "strings /opt/a733-mesa/lib/libvulkan_powervr_mesa.so | grep -q '$EXPECT_MESA_STAMP'"
chk "session env file ~/.config/environment.d/10-a733-open-gpu.conf" "[ -f /home/$U/.config/environment.d/10-a733-open-gpu.conf ]"
GS=$(pgrep -x gnome-shell | head -1)
if [ -n "$GS" ]; then
  chk "gnome-shell has the open-GPU environment" "tr '\0' '\n' </proc/$GS/environ | grep -q 'a733-mesa'"
  chk "gnome-shell maps /opt/a733-mesa libs"     "grep -q a733-mesa /proc/$GS/maps"
else bad "gnome-shell not running"; fi
VK=$(runuser -u "$U" -- env XDG_RUNTIME_DIR=/run/user/$(id -u "$U") LD_LIBRARY_PATH=/opt/a733-mesa/lib VK_ICD_FILENAMES=/opt/a733-mesa/share/vulkan/icd.d/powervr_mesa_icd.aarch64.json PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 vulkaninfo --summary 2>/dev/null)
echo "$VK" | grep -q 'PowerVR B-Series BXM-4-64' && ok "vulkaninfo: PowerVR BXM-4-64" || bad "vulkaninfo does not show the PowerVR GPU"

echo "== services and media config"
chk "a733-cpu-performance.service enabled"       "systemctl is-enabled a733-cpu-performance"
chk "a733-hdmi-reenable.service enabled"         "systemctl is-enabled a733-hdmi-reenable"
chk "mpv profiles a733-cedar / a733-vulkan"      "grep -q '^\[a733-cedar\]' /etc/mpv/mpv.conf && grep -q '^\[a733-vulkan\]' /etc/mpv/mpv.conf"
chk "mpv-cedar launcher"                         "[ -x /usr/local/bin/mpv-cedar ]"
chk "GDM autologin for $U"                       "grep -q 'AutomaticLogin *= *$U' /etc/gdm3/daemon.conf"
chk "no failed systemd units"                    "[ \$(systemctl --failed --no-legend | wc -l) -eq 0 ]"

echo; echo "failures: $FAIL"; exit $FAIL
