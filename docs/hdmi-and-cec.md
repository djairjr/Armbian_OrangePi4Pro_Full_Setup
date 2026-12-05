# HDMI and CEC

## The picture from power-on

The HDMI output of the A733 uses a top PHY with its own PLL (`PLL_HDMI`). The A733 User Manual documents it (table 4-2: VCO 1.26 to 2.52 GHz, pre-divider 1/2, post-divider P0 1 to 128, 26 MHz reference on this board, read from `XO_CTRL0_REG` bits 15:14) and the register layout is the one of the other PLLs of the chip (`M1` bit 1, `N` bits 15:8, `P0` bits 22:16).

The Linux driver calculates `N`, `M1` and `P0` for the exact pixel clock. The U-Boot driver only had a fixed table and, for a clock that is not in it, used the nearest entry: 74.25 MHz for 85.5 MHz. A TV whose EDID prefers 1366x768 (85.5 MHz) rejected that signal and showed "invalid resolution" on its own screen.

Series patch `0012` makes U-Boot calculate the PLL for clocks that are not in the table, the way Linux does. Result on the maintainer's 2017 Samsung TV (EDID prefers 1366x768), tested on the board with the U-Boot in SPI:

- U-Boot picks the EDID preferred mode (`drm hdmi get mode: 1366x768@60Hz`, clock 85500 kHz) and the TV shows the picture from the logo.
- The console and the desktop login follow, at the same mode. No boot option is involved.
- Measured in Linux on the same TV: `[top phy] ref clk 26M, lock, cal clock 85500 KHz, pll 0xE819AA02`, i.e. N=171, M1=2, P0=26: 26 MHz x 171 / 2 / 26 = 85.5 MHz. U-Boot does not print the value it writes, so this register value was not read in U-Boot; the evidence there is the picture and the log of the mode.

The desktop resolution is chosen by the desktop environment from the modes the TV offers.

## Picture lost after the TV drops the link

A TV can drop the hotplug signal in the first seconds after boot. The vendor driver then turns its output off and
nothing turns it on again. The image installs `a733-hdmi-reenable`:

- a udev rule runs it on every DRM hotplug event;
- a one-shot service runs it once after boot, because the first enable of the boot can be rejected by the TV.

It toggles the output off and on: through Mutter (`PowerSaveMode`) when a Wayland session is active, through
`modetest` DPMS on the console. Every failure is logged with the tag `a733-hdmi`.

## CEC

The HDMI controller registers a CEC adapter (`/dev/cec0`) when the device tree property `hdmi_cec_enable` is `1`.
It is `1` in the board device tree. Test:

```bash
sudo apt install v4l-utils
cec-ctl --playback            # claim a logical address
cec-ctl --show-topology       # list the devices on the bus
```

Tested with the Samsung TV: it answers with its power status and vendor id.

## Open questions

- The first enable of the boot is rejected by one tested TV; the cause is not known.
- Whether `a733-hdmi-reenable` is still needed with the calculated PLL was not re-tested.
- The 24 MHz and 19.2 MHz reference clocks of the PLL calculation, other TVs and other sun60iw2 boards were not tested.
