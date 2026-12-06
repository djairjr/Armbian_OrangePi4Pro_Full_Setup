# Orange Pi 4 Pro: NVMe boot recovery, HDMI PHY PLL fix, controller kernel config, board defaults and documentation

(Text of armbian/build#11740 as published on 2026-12-06. The bot summary that GitHub appends is not part of it.)

# Description

Orange Pi 4 Pro (Allwinner A733, `sun60iw2`, vendor kernel 6.6.98, Debian trixie): the changes that make the board find its
NVMe root after a warm reset and show the console on TVs whose preferred mode is not in the U-Boot table, plus the documentation
of the board under `documentation/orangepi4pro/`.

This branch carries the content of four smaller pull requests, which are independent of each other and can be
reviewed on their own:

| Part | Pull request | Files |
|---|---|---|
| PCIe: reset the NVMe endpoint and retrain the link on every boot | armbian/build#11729 | `patch/kernel/archive/sun60iw2-opi-vendor/0014-...patch` |
| U-Boot: calculate the HDMI top PHY PLL for pixel clocks that are not in the table | armbian/build#11730 | `patch/u-boot/u-boot-sun60iw2/0003-...patch` |
| Kernel config: game controller drivers, the config of the working board, the logo setting | armbian/build#11731 | `config/kernel/linux-sun60iw2-vendor.config`, `config/bootscripts/boot-sun60iw2.cmd` |
| Board defaults: boot environment, initramfs rescan of PCIe, console | armbian/build#11732 | `config/boards/orangepi4pro.csc`, `config/bootenv/orangepi4pro.txt`, `packages/bsp/orangepi4pro/a733-nvme-pcie-recover` |

The documentation (`documentation/orangepi4pro/`: building the image, boot and storage, recovery, HDMI and CEC,
controllers, testing, and the open GPU and video work) exists only here. It records what was measured and what was not,
and which parts are not proposed to Armbian (the open GPU stack, video decoding, Stremio and SC Controller packages).
Those packages live in https://github.com/djairjr/Armbian_OrangePi4Pro_Full_Setup and are linked from the pages.

Motivation: after a warm reset the root port sometimes had no device behind it, so the NVMe root was not found; and a
2017 TV whose EDID prefers 1366x768 (85.5 MHz) rejected the 74.25 MHz table entry that U-Boot used for that clock.

Dependencies: none between the four parts. Patch 0014 was tested without the upstream MSI-X patch 0013 and applies on
top of it.

# How Has This Been Tested?

Hardware: Orange Pi 4 Pro, root on NVMe (15b7:5019, Gen3 x1), a 2017 Samsung TV (EDID prefers 1366x768). Details and dates
are in `documentation/orangepi4pro/testing.md`.

- [x] PCIe reset (0014): 6 of 6 warm reboots find the SSD. Cold starts were not counted.
- [x] HDMI PLL (U-Boot 0003): U-Boot from SPI NOR, serial log shows `drm hdmi get mode: 1366x768@60Hz` and
  `tcon hdmi set rate: 85500000Hz`; the TV showed the picture from the logo to the desktop login with a readable console.
  The U-Boot compiles with `compile.sh uboot`.
- [x] Kernel config: NVMe root, HDMI, Wi-Fi, Bluetooth, USB and a PS4 pad on the board. The controller options were not
  tested one by one; the wired Xbox driver and the `${logo}` boot argument were not tested with a pad or a boot.
- [x] Board defaults: files and config compared with a working board.
- [ ] Not done: an image built and booted from this exact combined branch after the HDMI workaround was replaced by the
  PLL patch (the parts were tested separately). Not tested: the 24 MHz and 19.2 MHz HDMI references, other TVs, other
  sun60iw2 boards.

# Checklist:

- [ ] My code follows the style guidelines of this project
- [ ] I have performed a self-review of my own code
- [ ] I have commented my code, particularly in hard-to-understand areas
- [ ] My changes generate no new warnings
- [ ] Any dependent changes have been merged and published in downstream modules
