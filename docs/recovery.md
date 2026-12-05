# Recovery

## The board does not boot after a change

1. **Boot from a microSD card.** The A733 User Manual (section 3.1.3.1, table 3-2) lists the SD card (SMHC0) first in the GPADC boot order, then SPI NOR. Whether this board always boots the SD card before a valid SPI U-Boot was not tested. If SPI holds a bad U-Boot, boot the SD card and restore the SPI from it (`nand-sata-install`, option "Boot from SPI", as in the Orange Pi manual section 3.36, or the commands below), or use FEL mode. The boot ROM checks the validity of `boot0` only (manual, figure 3-2): a bad `boot_package` with a valid `boot0` does not send the board to FEL by itself.
2. **Wrong `armbianEnv.txt` or overlay.** Mount the root file system on another computer and fix `/boot/armbianEnv.txt`.
   Remove `overlays=` and `user_overlays=` first.
3. **Bad kernel or module.** Choose the previous kernel from the serial console, or reinstall the kernel `.deb` files.
   Run `depmod -a <version>` after copying any module to `/lib/modules/<version>/extra/`.
4. **Black screen after installing the open GPU driver.** Remove `a733-open-gpu.conf` from `/etc/modprobe.d` and
   `/etc/modules-load.d`, then reboot. The closed driver loads again. See [gpu-open-driver.md](gpu-open-driver.md).

## Restore the SPI NOR flash

Back up before you write anything (see [boot-and-storage.md](boot-and-storage.md)). To restore a backup:

```bash
sudo flash_erase /dev/mtd0 0 0
sudo mtd_debug write /dev/mtd0 0 $(stat -c%s spi-backup.bin) spi-backup.bin
```

## FEL mode (last resort)

Hold the BOOT button while you power the board over USB-C data. The board shows up as an Allwinner USB device
(`lsusb`: `1f3a:...`). Use `sunxi-fel` from `sunxi-tools` to load and write a bootloader.

## Before you update packages

`apt upgrade` can replace the kernel and the modules. The kernel packages of this project are held with
`apt-mark hold`; release them on purpose with `apt-mark unhold` and expect to rebuild `powervr.ko` for the new kernel.
