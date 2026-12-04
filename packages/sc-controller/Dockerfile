FROM debian:trixie
ENV DEBIAN_FRONTEND=noninteractive
RUN dpkg --add-architecture arm64 && apt-get update && apt-get install -y --no-install-recommends \
    build-essential crossbuild-essential-arm64 fakeroot devscripts dpkg-dev debhelper dh-python \
    pybuild-plugin-pyproject python3-all python3-setuptools python3-setuptools-scm python3-wheel \
    python3-pytest ca-certificates \
    python3-all-dev zlib1g-dev zlib1g-dev:arm64 libpython3-dev:arm64 \
    && rm -rf /var/lib/apt/lists/*
