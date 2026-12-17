#!/bin/sh
# Build every commit of the pco-perf branch (and its base) incrementally and keep each library.
R=/srv/OrangePi4Pro/mesa-rebase; W=/srv/OrangePi4Pro/scratch-pco-wt; T=$R/ts-build; I=$T/out-inc
mkdir -p $I $T/logs $T/keep
n=0
for c in $(git -C $W rev-list --reverse zink-wayland..pco-perf | sed '1i zink-wayland'); do
  git -C $W checkout -q $c || exit 1
  tag=$(git -C $W log -1 --format=%h $c)
  echo "=== $n $tag $(git -C $W log -1 --format=%s $c)" >> $T/logs/commits.log
  docker run --rm --cpus=6 --memory=8g --memory-swap=8g -u "$(id -u):$(id -g)" -e HOME=/tmp -v $W:/src -v $I:/out -v $T/host-inc.sh:/b0.sh:ro a733-mesa-build:trixie sh /b0.sh > $T/logs/c$n-host.log 2>&1 || { echo "HOST FAIL $n" >> $T/logs/commits.log; exit 1; }
  docker run --rm --cpus=6 --memory=8g --memory-swap=8g -u "$(id -u):$(id -g)" -e HOME=/tmp -v $W:/src -v $I:/out -v $I/host-install:/host -v $R/cross-aarch64.ini:/cross.ini:ro -v $T/cross-inc.sh:/b.sh:ro a733-mesa-build:trixie sh /b.sh > $T/logs/c$n-cross.log 2>&1 || { echo "CROSS FAIL $n" >> $T/logs/commits.log; exit 1; }
  cp $I/cross-install/usr/local/lib/aarch64-linux-gnu/libvulkan_powervr_mesa.so $T/keep/libvulkan_powervr_mesa.so.c$n-$tag
  echo "built $n $tag $(sha256sum $T/keep/libvulkan_powervr_mesa.so.c$n-$tag | cut -c1-16)" >> $T/logs/commits.log
  n=$((n+1))
done
echo ALL_COMMITS_DONE >> $T/logs/commits.log
