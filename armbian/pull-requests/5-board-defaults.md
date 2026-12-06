# orangepi4pro: board defaults and NVMe fixes in the image

## Goal
Boot reliably from NVMe without manual steps after flashing.

## Result
- Boot environment: readable kernel console, `rootdelay=1`, `cma=512M`, `panic=5`.
- initramfs script: rescan PCIe when the NVMe root is missing.
- Quiet console after boot, large console font.

## Tested
- Image built from the branch without local patches: files and config compared with a working board.
- Boot, HDMI and NVMe behavior of the new image: see docs/testing.md for what was run.
