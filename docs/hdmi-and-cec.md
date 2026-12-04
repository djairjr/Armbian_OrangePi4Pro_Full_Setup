# HDMI and CEC

## No picture on some TVs

On the maintainer's TV (a 2017 Samsung) the EDID preferred mode is 1366x768, and the TV rejects the signal the board
sends for that mode: the screen stays black. Whether other TVs behave like this is not known.

There are two places where the mode is chosen:

- **U-Boot** picks the first EDID mode. Series patch `0003` makes it prefer 1920x1080@60 when the TV offers it, so the
  console and the logo show from power-on.
- **Linux** (vendor `sunxi-drm` driver) ignores `video=` on the kernel command line. It reads the mode only from the
  device tree property `force-output-timing`.

## Forcing 1080p in Linux

The image enables the overlay by default with this line in `/boot/armbianEnv.txt`:

```
overlays=hdmi-1080p
```

This is enabled by default because the maintainer's TV is an old 1366x768 model with HDMI compatibility problems: without the overlay it showed a corrupted console, including the first-boot screen. It has been tested on that one TV only. It can be disabled by removing the line, and whether other TVs need it is still to be tested.

The overlay (`sun60i-a733-hdmi-1080p`) sets `force-output = <1>` and the CEA 1080p60 timing
`148500-1920-2008-2052-2200-1080-1084-1089-1125`, keeps CEC on and HDCP off. HDCP off is a leftover of earlier experiments; whether it is needed was not tested.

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

- With the corrected U-Boot, are the forced timing and the HDCP-off settings still needed? Not tested yet.
- The first enable of the boot is rejected by one tested TV; the cause is not known.
