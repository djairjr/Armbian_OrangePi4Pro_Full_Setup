# orangepi4pro: board defaults and NVMe fixes in the image

## Goal
Boot reliably from NVMe without manual steps after flashing.

## Result
- Boot environment: readable kernel console, `rootdelay=1`, `cma=512M`, `panic=5`.
- initramfs script: rescan PCIe when the NVMe root is missing (UUID, PARTUUID, LABEL, PARTLABEL and device-path roots).
- Large console font (only when the release ships it).

## Tested
- Image built from the branch without local patches: files and config compared with a working board.
- Boot, HDMI and NVMe behavior of the new image: see docs/testing.md for what was run.
