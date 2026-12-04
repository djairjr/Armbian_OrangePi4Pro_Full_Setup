# Orange Pi 4 Pro (Allwinner A733) on Armbian

Support for the Orange Pi 4 Pro on the Armbian build framework, plus an open-source GPU stack (PowerVR BXM-4-64)
and hardware video decoding. The goal is a board that boots from NVMe, shows a picture on any TV, plays video with
hardware decoding, and can be rebuilt from source by anyone.

The base is the official Armbian image for this board (Orange Pi vendor kernel 6.6.98, U-Boot 2018.07).
This project adds fixes and features on top of it and proposes them to Armbian as small pull requests.

## What works

| Area | State |
|---|---|
| Boot from NVMe (M.2) | Works. Needs the PCIe reset patch ([details](docs/boot-and-storage.md)). |
| HDMI picture from power-on | Works, including TVs that reject their preferred mode ([details](docs/hdmi-and-cec.md)). |
| HDMI CEC | Works (`/dev/cec0`). |
| Wi-Fi and Bluetooth (AIC8800) | Works. |
| Ethernet | Works. |
| Game controllers (PS4 over Bluetooth, others) | Works ([details](docs/game-controllers.md)). |
| Open GPU driver (Vulkan, OpenGL through Zink) | Runs the GNOME desktop. Not Vulkan-conformant yet ([details](docs/gpu-open-driver.md)). |
| Hardware video decoding (mpv) | Works, no dropped frames; verified with H.264 and HEVC (8 and 10 bit). Showtime and Kodi also play ([details](docs/video-decoding.md)). |
| Stremio | Plays the streams chosen in its interface, with Cedar hardware decoding, inside its own window ([details](docs/video-decoding.md#stremio)). |
| eMMC, MIPI camera and display, NPU, audio jacks | Not tested by this project. |

This unit has no eMMC, no RTC battery and no IR receiver.

## Quick start

Build the image from the Armbian pull request branches, flash it, boot:
see [docs/building-the-image.md](docs/building-the-image.md).

## Documentation

Read in this order:

1. [Building the image](docs/building-the-image.md)
2. [Boot chain and storage](docs/boot-and-storage.md)
3. [HDMI and CEC](docs/hdmi-and-cec.md)
4. [Game controllers](docs/game-controllers.md)
5. [Video decoding](docs/video-decoding.md)
6. [Open GPU driver](docs/gpu-open-driver.md)
7. [Tests and results](docs/testing.md)
8. [Status of the Armbian pull requests](docs/armbian-upstream.md)
9. [Recovery](docs/recovery.md)

## Repository layout

| Path | Content |
|---|---|
| `docs/` | Documentation for users and contributors. |
| `armbian/` | The changes proposed to Armbian, as patches and files, with the text of each pull request. |
| `packages/` | Sources and build scripts for what Armbian does not carry: Mesa driver patches, GPU kernel module port, Cedar ffmpeg, mpv, media configuration, SC Controller. |
| `recovery/` | Scripts and files to verify a board and restore it. |
| `notes/` | Working notes and measurements from development. Not needed to use the project. |
| `vendor-docs/` | Manufacturer datasheets and manuals (not redistributed). |

## Licenses

This repository is under GPL-2.0 (see `LICENSE`). Patches keep the license of the component they change: Linux kernel and U-Boot GPL-2.0,
Mesa MIT. Armbian files follow the Armbian build framework license (GPL-2.0).

## Credits

Armbian build framework and community. The Orange Pi kernel and U-Boot trees.
The Allwinner A733 work of the `jonas5/Allwinner-A733-kernel` project.
Imagination Technologies and the Mesa and Linux `drm/imagination` developers.
