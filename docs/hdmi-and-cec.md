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
  console and the logo show from power-on. Series patch `0012` makes U-Boot calculate the HDMI PHY PLL for clocks that are not in
  its table (the cause below); it was run on the board without the 1080p preference and the TV showed the picture at 1366x768 (see Open questions).
- **Linux** (vendor `sunxi-drm` driver) ignores `video=` on the kernel command line. It uses the preferred mode of the EDID,
  or the device tree property `force-output-timing` when `force-output` is set, or the 1080p preference described below.

## Test with the calculated PLL (2026-12-05)

U-Boot with series `0012` and without the 1080p preference (`0003`) starts the picture at 1366x768 on the maintainer's TV. Two boots, both with a picture from the logo to the desktop login and a readable console (`fbcon` 170x48 = 1366x768; serial log of the Radxa capture):

| Linux overlay | Console | Desktop (X) |
|---|---|---|
| `hdmi-prefer-1080p` | 1366x768 | switches to 1920x1080 about 30 s after the console (`select vic 16`) |
| none | 1366x768 | stays at 1366x768 (`mode set: 1366*768`, `fb0` 1366x1536); maintainer: "sem o overlay, o X fica em 1366x768" |

So, with the calculated PLL, the overlay is no longer needed for a readable console (that corruption came from U-Boot drawing at 1080p while the kernel switched to 1366x768). The overlay only decided whether the desktop was 1920x1080 or 1366x768, and that is a GNOME setting (next section), so the image no longer enables the overlay. Why the overlay took effect only at the second mode set was not investigated.

## Desktop resolution (GNOME)

No boot overlay is needed. With the PHY PLL calculated in U-Boot (series `0012`), the picture works from the logo to the desktop login at the TV's preferred 1366x768 (see the test above). The desktop mode is a GNOME monitor setting: Mutter lists `1920x1080@60.000` among the modes of the TV, and the kernel accepts it (`select vic 16`, `mode set: 1920*1080` in the log).

To keep 1920x1080, set it in GNOME (Settings, Displays) or write `~/.config/monitors.xml`:

```xml
<monitors version="2">
  <configuration>
    <logicalmonitor>
      <x>0</x><y>0</y><scale>1</scale><primary>yes</primary>
      <monitor>
        <monitorspec><connector>HDMI-1</connector><vendor>SAM</vendor><product>SAMSUNG</product><serial>0x00000000</serial></monitorspec>
        <mode><width>1920</width><height>1080</height><rate>60.000</rate></mode>
      </monitor>
    </logicalmonitor>
  </configuration>
</monitors>
```

The connector, vendor and product are those of the maintainer's TV (`gdbus call --session --dest org.gnome.Mutter.DisplayConfig --object-path /org/gnome/Mutter/DisplayConfig --method org.gnome.Mutter.DisplayConfig.GetCurrentState` shows yours). The login screen (GDM) reads its own copy, `/var/lib/gdm3/.config/monitors.xml`, owned by `Debian-gdm`; copy the file there as root to make the login screen use the same mode.

The device tree property `hdmi-prefer-1080p` (series `0011`, overlay `sun60i-a733-hdmi-prefer-1080p`) and the older forced-timing overlay `hdmi-1080p` are still in the kernel patches but are no longer used by default: they were workarounds for the wrong PLL at 85.5 MHz. The 1080p preference in U-Boot (series `0003`) is not needed either for a readable console.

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
- Why the TV rejects 1366x768 from U-Boot but accepts it from Linux. The HDMI PHY PLL (`PLL_HDMI`) is documented in the A733
  User Manual V1.00 (table 4-2: VCO 1.26 to 2.52 GHz, pre-divider 1/2, post-divider P0 1 to 128, reference 26 MHz) and the PLL
  control register layout is the one documented for the other PLLs of the chip (`PLL_AUDIO0_CTRL_REG`: M1 bit 1, N bits 15:8,
  P0 bits 22:16); the Allwinner HDMI2.0 DRM developer guide (section 6.5.2) uses the same fields for the PHY PLL at `0x05600020`.
  The reference clock (24, 19.2 or 26 MHz) is set by two pins of the board and read from `XO_CTRL0_REG` bits 15:14 (manual
  9.1.4 and 9.1.7.16); on this board `hdmi_source` shows `ref clk 26M`. The U-Boot source only has a fixed table of PLL settings
  and, for a clock that is not in it, uses the nearest entry (74.25 MHz for 85.5 MHz); the Linux BSP driver calculates N, M1 and
  P0 for the exact clock. Measured on the board (Linux, no overlay, 1366x768 on the TV): `hdmi_source` shows
  `pixel clk 85500`, `[top phy] ref clk 26M, lock, cal clock 85500 KHz, pll 0xE819AA02`, i.e. N=171, M1=2, P0=26: 26 MHz x 171 / 2 / 26
  = 85.5 MHz. Tested on 2026-12-05: a U-Boot with the calculated PLL (series `0012`) and without the 1080p preference showed the picture on the maintainer's TV from the logo to the desktop at 1366x768 (85.5 MHz), so the table entry was the cause of the rejection on that TV; the U-Boot does not print the PLL value, so the calculated register value was not read there.
  The `tcon hdmi set rate ... get diff` line is not related: it prints `clk_round_rate() - rate`, and the log shows it for 1080p too.
- The first enable of the boot is rejected by one tested TV; the cause is not known.
