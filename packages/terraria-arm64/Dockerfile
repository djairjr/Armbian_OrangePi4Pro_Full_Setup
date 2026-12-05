# Cross build (aarch64) of FNA3D in the SAME distribution as the board (Debian 13 "trixie"; Armbian trixie),
# so it links against the board's libSDL3 (3.2.10).
FROM debian:trixie
ENV DEBIAN_FRONTEND=noninteractive
RUN dpkg --add-architecture arm64 && apt-get update && apt-get install -y --no-install-recommends \
      build-essential gcc-aarch64-linux-gnu pkgconf git ca-certificates cmake file dpkg-dev \
    && rm -rf /var/lib/apt/lists/*
RUN apt-get update && apt-get install -y --no-install-recommends libsdl3-dev:arm64 \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /work
