# sun60iw2: hdmi: opt-in hdmi-prefer-1080p to make 1920x1080@60 the preferred mode

## Goal
Keep U-Boot, the console and the desktop at the same resolution on TVs whose EDID prefers a non-CEA native mode.

## Problem
On a 2017 Samsung TV (EDID preferred mode 1366x768) with a U-Boot that runs at 1080p:
1. the console framebuffer is created at the boot size (1920x1080, `fb0` virtual size 1920x2160);
2. the driver then logs `check mode: change` and switches the signal to the EDID preferred mode (1366x768);
3. the console is corrupted (framebuffer and signal differ) and the desktop starts at 1366x768.
The TV itself shows "invalid resolution" for the 1366x768 signal in older setups (message on the TV screen, not in logs). With an unpatched
U-Boot the serial log shows `tcon hdmi set rate: 85500000Hz and get diff: -85500000Hz`.

## Result
New optional device tree property `hdmi-prefer-1080p` on the HDMI node: if the EDID offers 1920x1080 progressive at 60 Hz, that mode is made
the preferred one. Without the property nothing changes. The overlay `sun60i-a733-hdmi-prefer-1080p` sets it; unlike `sun60i-a733-hdmi-1080p`
it forces no timing and leaves HDCP and CEC as they are.

## Tested
- Orange Pi 4 Pro, that TV: console and desktop at 1920x1080 (confirmed by the maintainer), log `select vic 16`, `mode set: 1920*1080`,
  `hdmi_hdcp1x_enable=1`, `hdmi_cec_enable=1`, `/dev/cec0` present.
- Not tested: other TVs, other sun60iw2 boards; whether the pixel clock of 1366x768 (85.5 MHz) can be fixed instead is not investigated.
