# Orange Pi 4 Pro (Allwinner A733) on Armbian

Complete support for the Orange Pi 4 Pro in Armbian. That is the goal: every component of the board working in an
Armbian image, delivered to Armbian as small pull requests to `armbian/build`, and rebuildable from source by anyone.
The table below says what works today and what has not been tested yet; the open-source GPU stack (PowerVR BXM-4-64)
and hardware video decoding are part of that goal.

The base is the official Armbian image for this board (Orange Pi vendor kernel 6.6.98, U-Boot 2018.07).
This project adds fixes and features on top of it.

## What works

| Area | State |
|---|---|
| Boot from NVMe (M.2) | Works on the running board: six warm reboots found the SSD; cold starts were not counted. Needs the PCIe reset patch ([details](docs/boot-and-storage.md)). |
| HDMI picture from power-on | Works on the maintainer's 2017 Samsung TV, whose EDID prefers 1366x768: logo, console and desktop login show a picture, because U-Boot calculates the HDMI PHY PLL. Other TVs are untested ([details](docs/hdmi-and-cec.md)). |
| HDMI CEC | Works (`/dev/cec0`). |
| Wi-Fi and Bluetooth (AIC8800) | Works. |
| Ethernet | Works. |
| Game controllers (PS4 over Bluetooth, others) | Works ([details](docs/game-controllers.md)). |
| Open GPU driver (Vulkan 1.2, OpenGL 3.3 through Zink) | Runs the GNOME desktop on Wayland. 30 Mesa patches in the series; the installed package `a733-mesa-open` a733.18 contains 0001-0027 (includes `VK_KHR_maintenance6`, the register allocator fixes and polygon mode LINE/POINT). 0028-0030 (8/16-bit integer lowering and the compute-lowered tessellator, not advertised yet) are not packaged. Not Vulkan-conformant: the full CTS was never run, only samples of it (for example 18277 cases on the paths changed by a733.17, 0 fail). The CTS cases skipped for missing features are listed in the details ([details](docs/gpu-open-driver.md), [tests](docs/testing.md)). |
| Hardware video decoding (mpv) | Works, no dropped frames; verified with H.264 and HEVC (8 and 10 bit). Showtime and Kodi also play ([details](docs/video-decoding.md)). |
| Stremio | Plays the streams chosen in its interface, with Cedar hardware decoding, inside its own window ([details](docs/video-decoding.md#stremio)). |
| eMMC, MIPI camera and display, NPU, audio jacks | Not tested by this project (the NPU module loads; the board has no eMMC fitted). |

This unit has no eMMC, no RTC battery and no IR receiver.

**Status of the image built only from the pull request branches:** it boots from a microSD card with a picture at every
stage on the maintainer's TV (fourth build, confirmed by the maintainer on 2026-12-05; the Armbian first boot was completed
on the second build on 2026-12-04) ([details](docs/testing.md)). Not yet covered by that test: NVMe install from that image, GPU and video stack.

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
| `packages/` | Sources and build scripts for what Armbian does not carry: Mesa driver patches, GPU kernel module port and its `.deb` script, GPU tools (driver switch, health check, Vulkan CTS runner), Cedar ffmpeg, mpv, media configuration, SC Controller, Stremio. |

## Licenses

This repository is under GPL-2.0 (see `LICENSE`). Patches keep the license of the component they change: Linux kernel and U-Boot GPL-2.0,
Mesa MIT. Armbian files follow the Armbian build framework license (GPL-2.0).

## Credits

Armbian build framework and community. The Orange Pi kernel and U-Boot trees.
The Allwinner A733 work of the `jonas5/Allwinner-A733-kernel` project.
Imagination Technologies and the Mesa and Linux `drm/imagination` developers.
