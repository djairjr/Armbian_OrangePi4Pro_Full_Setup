#!/bin/sh
# Mesa a733.20: host tools, then the cross build of the full stack, from the clean worktree mesa-a18 (branch pkg/a733.20).
R=/srv/OrangePi4Pro/mesa-rebase
docker run --rm --cpus=6 -u "$(id -u):$(id -g)" -e HOME=/tmp -v $R/mesa-a18:/src -v $R/out:/out -v $R/build-host-a20.sh:/b0.sh:ro a733-mesa-build:trixie sh /b0.sh > $R/host-a20.log 2>&1
echo HOST_RC=$? >> $R/host-a20.log
docker run --rm --cpus=6 -u "$(id -u):$(id -g)" -e HOME=/tmp -v $R/mesa-a18:/src -v $R/out:/out -v $R/out/host-a20-install:/host -v $R/cross-aarch64.ini:/cross.ini:ro -v $R/build-cross-a20.sh:/b.sh:ro a733-mesa-build:trixie sh /b.sh > $R/cross-a20.log 2>&1
echo CROSS_RC=$? >> $R/cross-a20.log
