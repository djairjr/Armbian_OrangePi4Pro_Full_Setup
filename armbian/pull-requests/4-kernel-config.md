# sun60iw2: vendor kernel: config of the working Orange Pi 4 Pro

## Goal
Game controller drivers and the boot logo for the sun60iw2 vendor kernel.

## Result
Two commits:
1. Game controller drivers: hidraw, uhid, Sony, Nintendo, Steam, Xbox, Logitech pads (29 options).
2. The boot logo (`CONFIG_LOGO`) and the output of `./compile.sh rewrite-kernel-config BOARD=orangepi4pro BRANCH=vendor`.
   The `y` to `m` moves of the board config were dropped: no measured reason that applies to all five sun60iw2 boards.

The game controller options were not tested one by one; the PS4 pad was.

## Tested
- Orange Pi 4 Pro: NVMe root, HDMI, Wi-Fi, Bluetooth, USB, PS4 pad.
