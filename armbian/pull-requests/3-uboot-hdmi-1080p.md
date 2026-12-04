# sun60iw2: u-boot: prefer 1080p60 on HDMI

## Goal
Show the U-Boot console and the boot logo on TVs whose EDID lists 1366x768 first.

## Result
U-Boot picks 1920x1080@60 when the TV offers it. Other TVs keep the same behavior.

## Tested
- Orange Pi 4 Pro, U-Boot in SPI NOR, 2017 TV with 1366x768 as first EDID mode.
  The console, the boot logo and the desktop show from power-on.
- Not tested: other TVs, other sun60iw2 boards.
