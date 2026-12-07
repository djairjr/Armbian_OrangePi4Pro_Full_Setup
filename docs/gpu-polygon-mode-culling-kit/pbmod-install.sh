#!/bin/bash
# root: install the debug powervr.ko (logs "pvrfl:" page runs), keep the original, reboot
set -e
D=/lib/modules/6.6.98-vendor-sun60iw2/extra
[ -f $D/powervr.ko.orig-pbdebug ] || cp -a $D/powervr.ko $D/powervr.ko.orig-pbdebug
md5sum $D/powervr.ko.orig-pbdebug
install -m644 /home/djairguilherme/powervr-pbdebug.ko $D/powervr.ko
depmod -a
md5sum $D/powervr.ko
echo "rebooting in 5 s"; sleep 5; systemctl reboot
