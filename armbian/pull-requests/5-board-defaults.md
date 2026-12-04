# orangepi4pro: board defaults, NVMe and HDMI fixes in the image

## Goal
Boot reliably from NVMe and keep the HDMI picture without manual steps after flashing.

## Result
- Boot environment: readable kernel console, `rootdelay=1`, `cma=512M`, `panic=5`.
- initramfs script: rescan PCIe when the NVMe root is missing.
- HDMI re-enable after TV hotplug (Wayland through Mutter, console through modetest; the modetest path reads the DPMS state back after each write, because modetest exits 0 on a rejected write).
- Quiet console after boot, large console font.
- Overlay `hdmi-1080p` for TVs that reject their preferred mode (enabled by default with `overlays=hdmi-1080p` because the author's old TV needs it; untested on other TVs, remove the line to use the display's own mode).

## Tested
- Image built from the branch without local patches: files and config compared with a working board.
- Boot, HDMI and NVMe behavior of the new image: see docs/testing.md for what was run.
