#!/bin/bash
set -e
D=/lib/modules/6.6.98-vendor-sun60iw2/extra
cp -a $D/powervr.ko.orig-pbdebug $D/powervr.ko; depmod -a; md5sum $D/powervr.ko; echo "restored; reboot to load it"
