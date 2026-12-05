# Building the image

The image is built with the Armbian build framework inside Docker. Nothing is installed on the host except Docker.

## Requirements

- Linux x86_64 host, Docker 24 or newer, 50 GB of free disk, network access.
- An Orange Pi 4 Pro, a microSD card or an NVMe SSD, a serial adapter (3.3 V, 115200 baud) for debugging.

## 1. Get the framework with the Orange Pi 4 Pro changes

The changes are eight small commits on top of `armbian/build` (see [armbian-upstream.md](armbian-upstream.md)).
Until they are merged, use the branch `orangepi4pro` of the fork:

```bash
git clone --branch orangepi4pro https://github.com/djairjr/armbian.git armbian-build
cd armbian-build
```

To apply the same changes to your own clone of `armbian/build`, use the patch series of this repository:

```bash
git am path/to/armbian/series/*.patch
```

## 2. Build

```bash
./compile.sh build BOARD=orangepi4pro BRANCH=vendor RELEASE=trixie \
  BUILD_MINIMAL=yes BUILD_DESKTOP=no KERNEL_CONFIGURE=no PREFER_DOCKER=yes
```

The image appears in `output/images/`. A minimal Debian trixie image with the 6.6.98 vendor kernel builds in about
ten minutes on a fast machine once the sources are cached. The image has no desktop. The maintainer's board runs GNOME on Debian trixie, installed on top of the
minimal image; the exact desktop package set is not recorded in this repository.

## 3. Flash

```bash
sudo dd if=output/images/Armbian-unofficial_*_Orangepi4pro_trixie_vendor_6.6.98_minimal.img \
  of=/dev/sdX bs=4M conv=fsync status=progress
```

Replace `/dev/sdX` with the card. Check the name with `lsblk` first: `dd` overwrites the target without asking.

## 4. First boot

1. Connect HDMI, Ethernet and the serial adapter. Power the board with a 5 V / 3 A USB-C supply.
2. The kernel console shows on the TV and on the serial line from power-on.
3. The image makes 1920x1080@60 the preferred HDMI mode (`overlays=hdmi-prefer-1080p` in `/boot/armbianEnv.txt`) because the
   maintainer's old TV prefers 1366x768 and the console and desktop were wrong without it; other TVs are untested. To use the display's own mode, remove that line
   (see [hdmi-and-cec.md](hdmi-and-cec.md)).
4. To run the root file system from NVMe, copy the system to the SSD and point `rootdev=UUID=...` in
   `/boot/armbianEnv.txt` to it. The bootloader stays on the SD card or in the SPI flash
   (see [boot-and-storage.md](boot-and-storage.md)).

## What the build does not include

The open GPU driver, the hardware video decoder stack and SC Controller are separate packages.
Build and install them with the scripts in `packages/`; see [gpu-open-driver.md](gpu-open-driver.md),
[video-decoding.md](video-decoding.md) and [game-controllers.md](game-controllers.md).
