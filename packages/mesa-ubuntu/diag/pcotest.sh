#!/bin/sh
# Test one candidate Vulkan library without installing it: ICD override through VK_DRIVER_FILES.
# usage: pcotest.sh <tag> <library>   (run on the board; results in ~/a733-work/pcotest/out/<tag>.*)
set -e
tag=$1; lib=$2; D=$HOME/a733-work/pcotest; O=$D/out
export WAYLAND_DISPLAY=wayland-0 XDG_RUNTIME_DIR=/run/user/1000
F="$HOME/.local/share/stremio-native/cache/streaming-server/torrent-cache/Blade Runner 2099 - Season 1/Blade Runner 2099 - S01E02 - Birther of Worlds.mkv"
cat > $O/$tag.icd.json <<J
{"file_format_version":"1.0.0","ICD":{"library_path":"$lib","api_version":"1.4.0"}}
J
export VK_DRIVER_FILES=$O/$tag.icd.json
rm -f $O/$tag.sock $O/$tag.png
# 1) groups and pixels: one paused frame, GPU-rendered window screenshot, shader statistics
PCO_DEBUG_PRINT=fs,stats mpv --no-config --fs --vo=gpu --gpu-context=wayland --hwdec=no --pause --start=60 \
  --input-ipc-server=$O/$tag.sock "$F" > $O/$tag.stats.txt 2>&1 &
pid=$!
sleep 9
printf '%s\n' "{\"command\":[\"screenshot-to-file\",\"$O/$tag.png\",\"window\"]}" | python3 -c '
import socket,sys
s=socket.socket(socket.AF_UNIX); s.connect(sys.argv[1]); s.sendall(sys.stdin.read().encode()); import time; time.sleep(3)
' $O/$tag.sock
kill $pid 2>/dev/null || true
wait $pid 2>/dev/null || true
grep -c . $O/$tag.png >/dev/null 2>&1 && md5sum $O/$tag.png | cut -c1-32 > $O/$tag.png.md5
grep -o "[0-9]* inst group count" $O/$tag.stats.txt | awk '{print $1}' > $O/$tag.groups.txt
# 2) dropped frames, 15 s of software decode through the GL path
mpv --no-config --fs --vo=gpu --gpu-context=wayland --hwdec=no --start=60 --length=15 \
  --term-status-msg='ST drop=${frame-drop-count}' "$F" 2>&1 | tr '\r' '\n' | grep '^ST' | tail -1 > $O/$tag.drops.txt || true
# 3) es2gears
stdbuf -oL timeout 8 es2gears_wayland 2>&1 | grep -i fps | tail -1 > $O/$tag.gears.txt || true
echo "tag=$tag groups_total=$(awk '{s+=$1} END{print s}' $O/$tag.groups.txt) shaders=$(wc -l < $O/$tag.groups.txt) png=$(cat $O/$tag.png.md5 2>/dev/null) $(cat $O/$tag.drops.txt) | $(cat $O/$tag.gears.txt)"
