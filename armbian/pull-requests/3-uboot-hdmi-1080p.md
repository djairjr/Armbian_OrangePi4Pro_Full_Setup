# sun60iw2: u-boot: prefer 1080p60 on HDMI

## Goal
Show the U-Boot console and the boot logo on TVs whose EDID lists 1366x768 first.

## Result
U-Boot picks 1920x1080@60 when the TV offers it. Other TVs keep the same behavior.

## Notes for reviewers
- The "invalid resolution" text is a message shown by the maintainer's TV on its own screen, so it is not in any log.
- Logs of the unpatched U-Boot on this TV: `drm hdmi get mode: 1366x768@60Hz` followed by `tcon hdmi set rate: 85500000Hz and get diff: -85500000Hz`.
- Without the 1080p U-Boot but with the current kernel the picture was not tested; the patch only changes the mode U-Boot itself uses.

## Tested
- Orange Pi 4 Pro, U-Boot in SPI NOR, 2017 TV with 1366x768 as first EDID mode.
  The console, the boot logo and the desktop show from power-on.
- Not tested: other TVs, other sun60iw2 boards.
