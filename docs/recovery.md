# Recovery

## The board does not boot after a change

1. **Boot from a microSD card.** The A733 User Manual (section 3.1.3.1, table 3-2) lists the SD card (SMHC0) first in the GPADC boot order, then SPI NOR. Whether this board always boots the SD card before a valid SPI U-Boot was not tested. If SPI holds a bad U-Boot, boot the SD card and restore the SPI from it (`nand-sata-install`, option "Boot from SPI", as in the Orange Pi manual section 3.36, or the commands below), or use FEL mode. The boot ROM checks the validity of `boot0` only (manual, figure 3-2): a bad `boot_package` with a valid `boot0` does not send the board to FEL by itself.
2. **Wrong `armbianEnv.txt`.** Mount the root file system on another computer and fix `/boot/armbianEnv.txt`.
   Remove `extraargs` changes first.
3. **Bad kernel or module.** Choose the previous kernel from the serial console, or reinstall the kernel `.deb` files.
   Run `depmod -a <version>` after copying any module to `/lib/modules/<version>/extra/`.
4. **Black screen after installing the open GPU driver.** Remove `a733-open-gpu.conf` from `/etc/modprobe.d` and
   `/etc/modules-load.d`, then reboot. The closed driver loads again. See [gpu-open-driver.md](gpu-open-driver.md).

## Restore the SPI NOR flash

Back up before you write anything (see [boot-and-storage.md](boot-and-storage.md)). To restore a backup:

Run this as root, in the directory that holds the backup. It checks the backup before it erases anything, and
checks the restored contents before you reboot.

```bash
set -euo pipefail
BACKUP=spi-backup.bin
SIZE=$(cat /sys/class/mtd/mtd0/size)
[ -r "$BACKUP" ] || { echo "cannot read $BACKUP: stop"; exit 1; }
[ "$(stat -c%s "$BACKUP")" -eq "$SIZE" ] || { echo "$BACKUP does not have the SPI size ($SIZE bytes): stop"; exit 1; }
sha256sum -c spi-backup.sha256 || { echo "backup does not match the hash saved when it was taken: stop"; exit 1; }
flash_erase /dev/mtd0 0 0
mtd_debug write /dev/mtd0 0 "$SIZE" "$BACKUP"
mtd_debug read  /dev/mtd0 0 "$SIZE" restored.bin
cmp "$BACKUP" restored.bin && echo "OK: safe to reboot" || echo "MISMATCH: do not reboot, repeat the write"
```

The hash file `spi-backup.sha256` is the one the update script in [boot-and-storage.md](boot-and-storage.md) saves
next to the backup. If you took the backup another way, create it then with `sha256sum spi-backup.bin > spi-backup.sha256`
before the first write.

## FEL mode (last resort)

Hold the BOOT button while you power the board over USB-C data. The board shows up as an Allwinner USB device
(`lsusb`: `1f3a:...`). Use `sunxi-fel` from `sunxi-tools` to load and write a bootloader.

## Before you update packages

`apt upgrade` can replace the kernel and the modules. The kernel packages of this project are held with
`apt-mark hold`; release them on purpose with `apt-mark unhold` and expect to rebuild `powervr.ko` for the new kernel.
