# Boot chain and storage

## Boot chain

1. The SoC boot ROM loads `boot0` from the boot medium chosen by the GPADC pin. The A733 User Manual (table 3-2) lists the microSD card (8 KiB offset) first and SPI NOR next. Which one wins on this board when both are valid was not tested.
2. `boot0` initializes DRAM and loads `boot_package` (U-Boot 2018.07 plus firmware, device tree and the board
   configuration). In SPI NOR it sits at offset 0x40000; on the SD card at sector 16400.
3. U-Boot runs `boot.scr`, reads `/boot/armbianEnv.txt`, applies device tree overlays, loads the kernel and the initramfs.
4. The kernel mounts the root file system (SD card or NVMe).

The board has a 16 MiB SPI NOR flash (`/dev/mtd0`). Putting the bootloader in SPI lets the board boot from NVMe
without an SD card.

## Boot options

`/boot/armbianEnv.txt` of the image:

| Option | Value | Why |
|---|---|---|
| `verbosity` | `7` | The default (`1`) hides the kernel console on the serial line and on the TV. |
| `console` | `both` | Console on serial and HDMI. |
| `bootlogo` | `true` | Show the boot logo. |
| `earlycon` | `off` | Turns off the obsolete early printk of the boot script. The 8250 earlycon in `extraargs` replaces it. |
| `rootdelay=1` (in `extraargs`) | | The NVMe appears late. |
| `cma=512M` | | Contiguous memory for the display engine and the video decoder. |
| `panic=5` | | Reboot five seconds after a kernel crash. |
| `earlycon=uart8250,mmio32,0x02500000` | | Early console on the debug UART. |
| `coherent_pool=2M` | | Armbian default for this family. |
| `no_console_suspend`, `fsck.fix=yes fsck.repair=yes` | | Already part of Armbian's default command line (`MAIN_CMDLINE` in `config/sources/common.conf`); repeating them in `extraargs` is redundant and harmless. |
| `usbstoragequirks=0x2537:0x1066:u,0x2537:0x1068:u` | | Disable UAS for two USB bridges. The reason was not recorded. |

The image sets no HDMI overlay. The HDMI PHY PLL is calculated in U-Boot (series `0012`), so the maintainer's TV, whose EDID prefers 1366x768, shows the picture from the logo to the desktop without one. The desktop resolution is a GNOME setting, see [hdmi-and-cec.md](hdmi-and-cec.md).

## NVMe

The M.2 slot is PCIe 3.0 x1. The tested SSD (15b7:5019) links at 8 GT/s x1.

Problem: after a warm reset, or when U-Boot reads the kernel from the SSD, the PCIe root port sometimes had no
device behind it, so the system had no root file system.

Fix, in three parts:

- **Kernel patch** (series patch `0001`): the driver always resets the endpoint (PERST#), restarts the link
  training and waits for the link. Result: 6 of 6 warm reboots found the SSD. Cold starts were not counted.
- **initramfs script** `a733-nvme-pcie-recover`: if the root device is missing and the root port has no endpoint, rescan
  PCIe up to five times.
- **initramfs content**: `MODULES=most`, because NVMe is a kernel module in this config.

An upstream Armbian patch (`0013`, MSI-X) fixes a different NVMe problem: I/O stalls on SSDs that only support MSI-X.
Our patch applies on top of it. It was tested without it.

## Flashing U-Boot to SPI

Only do this if you want to boot from NVMe without an SD card. A wrong write can make the board unbootable;
recovery needs the FEL USB mode.

```bash
# 1. Back up the whole SPI and keep the file
sudo cat /dev/mtd0 > spi-backup.bin
sha256sum spi-backup.bin

# 2. Write only the boot_package region (do not touch boot0)
sudo flash_erase /dev/mtd0 262144 22
sudo mtd_debug write /dev/mtd0 262144 $(stat -c%s boot_package.fex) boot_package.fex

# 3. Read back and compare before rebooting
sudo mtd_debug read /dev/mtd0 262144 $(stat -c%s boot_package.fex) readback.fex
cmp boot_package.fex readback.fex && echo OK
```

`boot_package.fex` comes from the build (`linux-u-boot-orangepi4pro-vendor` package, file
`/usr/lib/linux-u-boot-vendor-orangepi4pro/boot_package.fex`). The package script flashes only when the environment
variable `FORCE_UBOOT_UPDATE=yes` is set.

Known references: `boot0` is 237568 bytes, SHA-256 `7f0babc242c1e4614c7243bd2c45a980e4385727ffbb544a7c8f2d324cf8dc07`.
A `boot_package` with the 1080p patch was validated on hardware (1392640 bytes, SHA-256
`b926eb7098429512038fd315b286eca3115f7d1cf4cdee92ad031060e3b37723`). Two builds from the same sources never give
the same bytes, because the vendor U-Boot embeds 128 random bytes at every build. Compare packages like this:

| Bytes | Where | Cause |
|---|---|---|
| 128 | The array `sunxi_challenge` in U-Boot data (offset 0xB7580 of the package) | The top `Makefile` of the vendor U-Boot writes `board/sunxi/sunxi_challenge.c` from `/dev/urandom` (`dd if=/dev/urandom bs=128 count=1`) at every build. It differs in every build, including the validated one. |
| 8 | Two 4-byte checksum fields of the package header (offsets 0x14 and 0x80c) | They cover the U-Boot item, so they change with the random block. |
| 3 | The version string, `...-Sb791-P2154-...` or `...-P1756-...` | Armbian's `P` tag is a hash of the patch files, including their relative path (`calculate_hash_for_files`). The same patch under another path or name gives another tag. |

Measured: the clean rebuild (patch under `patch/u-boot/...`) differs from the validated file in 139 bytes = 3 + 8 + 128.
A rebuild with the original patch path (tag `P2154`) differs in 135 bytes = 4 + 4 + 127, where one random byte happened
to match. Two builds with identical sources and tag differ in 136 bytes. All other bytes of the package, 1392501 of them,
are identical, and `boot0` is identical. A package with the PHY PLL patch (series `0012`, SHA-256 `246df872636f535cbad5650548d1188d1b8ac0317293ab9d5df303b3d9e5f0e7`) differs from the validated one in 784188 bytes, because the new code shifts what follows. It was flashed on 2026-12-05 with the commands above (readback identical) and the board booted from NVMe with a picture on the TV.
