# HDMI and CEC

## No picture on some TVs

On the maintainer's TV (a 2017 Samsung) the EDID preferred mode is 1366x768, and the TV rejects the signal the board
sends for that mode: the TV shows the message "invalid resolution" on its own screen (observed by the maintainer; it
is a message of the TV, so it is not in any serial or kernel log). Whether other TVs behave like this is not known.

What the logs do show (serial capture `opi4pro-uart.log`, 2026-11-18 to 11-29, 154 U-Boot starts, U-Boot without the 1080p patch
for most of them): U-Boot printed `drm hdmi get mode: 1366x768@60Hz` on 109 boots and `1920x1080@60Hz` on 41. On 19 boots the
EDID read failed (`EDID invalid.`) and U-Boot used `1920x1080@60Hz` (clock 148500 kHz) instead. The line
`tcon hdmi set rate: <rate>Hz and get diff: <-rate>Hz` appears for **both** modes (`85500000` with 1366x768, `148500000` with
1080p), so it does not tell the two apart; it is not shown to be the cause of the TV's rejection of 1366x768. Which of these
boots showed a picture is not in the log (the TV's message is on the TV).

## What was found on 2026-12-05 (the console and the desktop resolution)

With the 1080p U-Boot in SPI and no Linux overlay, the maintainer's TV shows a picture, but in this order (every boot, five
recorded): the logo is right (U-Boot at 1920x1080); the console text is visible but wrong; the desktop starts at 1366x768
(larger icons) instead of 1920x1080, the mode the desktop used before. The kernel log explains the order:

1. `Console: switching to colour frame buffer device 240x67` at 4.85 s: the console framebuffer is 1920x1080
   (`/sys/class/graphics/fb0/virtual_size` = `1920,2160`), the size inherited from U-Boot.
2. `drm hdmi check mode: change`, `select vic 0`, `mode set: 1366*768` at 4.86 to 4.87 s: the driver switches the signal to the
   preferred mode of the EDID, 1366x768, while the console is still drawn at 1080p.
3. The desktop then starts in the preferred mode, 1366x768.

So the resolution is changed in the kernel, by the choice of the preferred mode. Turning off the `a733-hdmi-reenable` service
did not change the console (it only runs after the console stage). Setting the new device tree property `hdmi-prefer-1080p`
(series `0011`, overlay `sun60i-a733-hdmi-prefer-1080p`) makes the 1920x1080@60 mode of the EDID the preferred one. Result,
confirmed by the maintainer: console and desktop at 1920x1080; the log shows `select vic 16`, `mode set: 1920*1080`; HDCP and CEC
are unchanged (`hdmi_hdcp1x_enable=1`, `hdmi_cec_enable=1`, `/dev/cec0`).

There are two places where the mode is chosen:

- **U-Boot** picks the first EDID mode. Series patch `0003` makes it prefer 1920x1080@60 when the TV offers it, so the
  console and the logo show from power-on.
- **Linux** (vendor `sunxi-drm` driver) ignores `video=` on the kernel command line. It uses the preferred mode of the EDID,
  or the device tree property `force-output-timing` when `force-output` is set, or the 1080p preference described below.

## Choosing 1080p in Linux

The image enables an overlay by default with this line in `/boot/armbianEnv.txt`:

```
overlays=hdmi-prefer-1080p
```

It makes the EDID's 1920x1080@60 mode the preferred one, so U-Boot, the console and the desktop agree on 1080p. It is on by
default because the maintainer's TV is an old model whose EDID prefers 1366x768 (see above). It has been tested on that one TV
only. It can be disabled by removing the line (the display's own preferred mode is then used); whether other TVs need it is still
to be tested. The overlay forces no timing and leaves HDCP and CEC as they are.

The older overlay `hdmi-1080p` is still available (`overlays=hdmi-1080p`): it forces the CEA 1080p60 timing
`148500-1920-2008-2052-2200-1080-1084-1089-1125` through `force-output-timing`, keeps CEC on and turns HDCP off (a leftover of
earlier experiments; whether HDCP off is needed was not tested). It is no longer the default.

The forced timing carries no sync polarity or aspect ratio in the device tree string. Without them the driver finds
no CEA mode ("vic 0"). Series patches `0002` and `0010` try positive then negative sync, with 16:9 when the size
matches, and keep the combination only if `drm_match_cea_mode()` finds a VIC; any other timing (for example
1024x768) keeps flags 0 and no aspect ratio, as before. Checked on the board with the forced 1920x1080: the log shows
`select vic 16` and the picture is there from power-on to the desktop. The non-CEA case was not run on hardware.

## Picture lost after the TV drops the link

A TV can drop the hotplug signal in the first seconds after boot. The vendor driver then turns its output off and
nothing turns it on again. The image installs `a733-hdmi-reenable`:

- a udev rule runs it on every DRM hotplug event;
- a one-shot service runs it once after boot, because the first enable of the boot can be rejected by the TV.

It toggles the output off and on: through Mutter (`PowerSaveMode`) when a Wayland session is active, through
`modetest` DPMS on the console. Every failure is logged with the tag `a733-hdmi`.

## CEC

The HDMI controller registers a CEC adapter (`/dev/cec0`) when the device tree property `hdmi_cec_enable` is `1`.
It is `1` in the board device tree and in the overlay. Test:

```bash
sudo apt install v4l-utils
cec-ctl --playback            # claim a logical address
cec-ctl --show-topology       # list the devices on the bus
```

Tested with the Samsung TV: it answers with its power status and vendor id.

## Open questions

- With the 1080p preference, is `a733-hdmi-reenable` still needed? Without it (and without the overlay) the desktop appeared on
  every one of five recorded boots, but this was not re-run with `hdmi-prefer-1080p`.
- Why the TV rejects 1366x768 from U-Boot but accepts it from Linux. Found in the code (`phy_top.c`, `top_phy_config()`, source of
  the U-Boot 2018.07 tree for sun60iw2 and of the vendor 6.6 BSP): U-Boot only has a fixed table of PLL settings for the HDMI PHY
  (13.5, 27, 54, 74.25, 148.5, 185.625, 297, 371.25, 594 MHz) and, for a pixel clock between two entries, uses the nearer one. For
  85.5 MHz (1366x768) the nearer entry is 74.25 MHz, so the PHY PLL is set for 74.25 MHz while the pixel clock is 85.5 MHz. The BSP
  kernel driver instead accepts a table entry within 0.1 %, and otherwise calculates the PLL (N, M, P) for the exact clock. This
  difference is a fact of the code; that it is what makes the TV show "invalid resolution" was **not** tested on hardware (that would
  need a U-Boot with an 85.5 MHz entry or the calculation, flashed to SPI). The `tcon hdmi set rate ... get diff` line is not
  related: it prints `clk_round_rate() - rate`, and the log shows it for 1080p too.
- The first enable of the boot is rejected by one tested TV; the cause is not known.
