#!/bin/bash
# Builds sc-controller (arm64, cross) and python3-ioctl-opt (all) for Debian trixie. Run inside the scc-build:trixie container.
set -euo pipefail
export HOME=/tmp DEBFULLNAME="Djair Guilherme da Silva Junior" DEBEMAIL="djair.jr@gmail.com"
W=/tmp/w; rm -rf $W; mkdir -p $W; cp -a /work/scc $W/scc; cp -a /work/ioctl $W/ioctl
# local version suffix: marks the rebuild for trixie arm64 (the Debian version stays the base)
for d in scc ioctl; do
  ( cd $W/$d
    v=$(dpkg-parsechangelog -S Version)
    dch --force-bad-version -v "${v}+a733.1" -D trixie "Rebuild for Debian trixie (arm64 board Orange Pi 4 Pro), no source changes." )
done
( cd $W/ioctl && DEB_BUILD_OPTIONS=nocheck dpkg-buildpackage -b -us -uc -rfakeroot )
( cd $W/scc   && DEB_BUILD_OPTIONS=nocheck dpkg-buildpackage -aarm64 -d -b -us -uc -rfakeroot )
cp $W/*.deb /out/
ls -la /out
