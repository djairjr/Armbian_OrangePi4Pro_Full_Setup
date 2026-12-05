#!/usr/bin/env bash
# Build two aarch64 .deb files for running the GOG Linux build of Terraria on the Orange Pi 4 Pro:
#   libfna3d0_<FNA3D version>-1_arm64.deb   libFNA3D.so.0 (FNA3D, cross built in a Debian trixie container)
#   terraria-arm64_<version>_arm64.deb      the launcher and the Lutris 7-Zip fix; depends on Mono and the libraries
# Usage: bash packages/terraria-arm64/build-debs.sh      (output in ./out)
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
FNA3D_TAG=26.12
FAUDIO_TAG=26.12
PKG_VERSION=1.3
OUT=$PWD/out
mkdir -p "$OUT"

docker build -q -t opi4pro-fna3d-trixie -f Dockerfile . >/dev/null
docker run --rm -v "$OUT:/out" -e FNA3D_TAG="$FNA3D_TAG" -e FAUDIO_TAG="$FAUDIO_TAG" opi4pro-fna3d-trixie bash -ec '
  git clone -q --depth 1 --branch "$FNA3D_TAG" --recurse-submodules --shallow-submodules https://github.com/FNA-XNA/FNA3D /work/FNA3D
  cmake -S /work/FNA3D -B /work/build -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
    -DCMAKE_C_COMPILER=aarch64-linux-gnu-gcc -DCMAKE_CXX_COMPILER=aarch64-linux-gnu-g++ \
    -DSDL3_INCLUDE_DIRS=/usr/include -DSDL3_LIBRARIES=/usr/lib/aarch64-linux-gnu/libSDL3.so >/dev/null
  cmake --build /work/build -j"$(nproc)" >/dev/null
  cp -L /work/build/libFNA3D.so.0 /out/libFNA3D.so.0
  git clone -q --depth 1 --branch "$FAUDIO_TAG" https://github.com/FNA-XNA/FAudio /work/FAudio
  cmake -S /work/FAudio -B /work/buildfa -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
    -DCMAKE_C_COMPILER=aarch64-linux-gnu-gcc -DBUILD_SDL3=ON -DBUILD_UTILS=OFF -DBUILD_TESTS=OFF \
    -DSDL3_INCLUDE_DIRS=/usr/include -DSDL3_LIBRARIES=/usr/lib/aarch64-linux-gnu/libSDL3.so >/dev/null
  cmake --build /work/buildfa -j"$(nproc)" >/dev/null
  cp -L /work/buildfa/libFAudio.so.0 /out/libFAudio.so.0
  cp /work/FAudio/LICENSE /out/FAudio.LICENSE
  cp /work/FNA3D/LICENSE /out/FNA3D.LICENSE
  chown -R '"$(id -u):$(id -g)"' /out
'
# The architecture is read from the binary, never typed by hand.
file "$OUT/libFNA3D.so.0" "$OUT/libFAudio.so.0" | grep -c "ARM aarch64" | grep -q 2 || { echo "error: libFNA3D.so.0 is not aarch64" >&2; exit 1; }

mkdeb() { # name version stage
  local name=$1 ver=$2 stage=$3 deps=$4 desc=$5
  chmod 755 "$stage"; mkdir -p "$stage/DEBIAN"
  cat > "$stage/DEBIAN/control" <<EOF
Package: $name
Version: $ver
Architecture: arm64
Maintainer: Djair Guilherme da Silva Junior <djair.jr@gmail.com>
Depends: $deps
Section: games
Priority: optional
Description: $desc
EOF
  dpkg-deb --root-owner-group --build "$stage" "$OUT/${name}_${ver}_arm64.deb" >/dev/null
}

S1=$(mktemp -d); S2=$(mktemp -d); trap 'rm -rf "$S1" "$S2"' EXIT
install -Dm755 "$OUT/libFNA3D.so.0" "$S1/usr/lib/aarch64-linux-gnu/libFNA3D.so.0"
install -Dm644 "$OUT/FNA3D.LICENSE" "$S1/usr/share/doc/libfna3d0/copyright"
mkdeb libfna3d0 "${FNA3D_TAG}-1" "$S1" "libsdl3-0, libc6" \
  "FNA3D graphics library for FNA (aarch64 build). FNA3D ${FNA3D_TAG} from FNA-XNA/FNA3D (zlib license), built for Debian 13 aarch64 against SDL3."

install -Dm755 "$OUT/libFAudio.so.0" "$S2/usr/lib/terraria-arm64/libFAudio.so.0"
install -Dm644 "$OUT/FAudio.LICENSE" "$S2/usr/share/doc/terraria-arm64/copyright.FAudio"
install -Dm755 launcher/terraria-arm64 "$S2/usr/bin/terraria-arm64"
install -Dm755 launcher/lutris-use-system-7z "$S2/usr/bin/lutris-use-system-7z"
mkdeb terraria-arm64 "$PKG_VERSION" "$S2" \
  "libfna3d0, libsdl3-0, mono-runtime, libmono-system-windows-forms4.0-cil, libmono-system-drawing4.0-cil, libmono-system-core4.0-cil, libgdiplus, libmono-system-runtime-serialization4.0-cil, libmono-system-xml-linq4.0-cil, libmono-system-numerics4.0-cil, libmono-system-configuration4.0-cil, libmono-windowsbase4.0-cil, 7zip | p7zip-full" \
  "Run the GOG Linux build of Terraria on aarch64 with the system Mono, and make Lutris use the system 7-Zip."
ls -l "$OUT"/*.deb
