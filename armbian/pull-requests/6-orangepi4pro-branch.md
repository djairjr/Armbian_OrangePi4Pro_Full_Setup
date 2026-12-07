## tl;dr
Orange Pi 4 Pro (A733, `sun60iw2`, vendor kernel 6.6.98): the NVMe root is found after a warm reset. 3 commits, 5 files, no documentation.

## What changes
1. `patch/kernel/archive/sun60iw2-opi-vendor/0014-...patch`: reset the NVMe endpoint and retrain the PCIe link on every boot (after a warm reset the root port sometimes had no device behind it).
2. Board defaults: `config/boards/orangepi4pro.csc` (`MODULES=most`, console font, installs the recovery script), `config/bootenv/orangepi4pro.txt`, `packages/bsp/orangepi4pro/a733-nvme-pcie-recover` (rescan of the PCIe bus from the initramfs).
3. Kernel config for game controllers (same content as #11731).

The HDMI PLL fix that was in the first version is armbian/build#11730, already merged. The documentation was removed from this PR after review; it lives in https://github.com/djairjr/Armbian_OrangePi4Pro_Full_Setup.

## Tested
Orange Pi 4 Pro, root on NVMe (WD Green SN350), image built from this exact branch on `main` `aa20496d0` (clean-room Docker build, `BRANCH=vendor`, trixie), kernel and DTB packages installed with `dpkg -i`:
- [x] 5 of 5 warm reboots reach the NVMe root and the desktop; the boot log shows the 0014 cold-start sequence and the recovery script is in the initramfs.
- [x] Earlier, on the patch alone: 6 of 6 warm reboots. Cold starts were not counted.
- [ ] Not tested: other sun60iw2 boards; the wired Xbox driver with a pad.
