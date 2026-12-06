# sun60iw2: u-boot: calculate the HDMI top PHY PLL for clocks that are not in the table

## Goal
Show the U-Boot console and the boot logo on TVs whose EDID prefers a mode whose pixel clock is not in the PHY PLL table, such as 1366x768 (85.5 MHz).

## Result
**Calculate the PHY PLL** (`phy_top.c`, `top_phy_config()`). U-Boot only had a fixed table of PLL settings
(13.5, 27, 54, 74.25, 148.5, 185.625, 297, 371.25, 594 MHz) and, for a pixel clock between two entries, used the nearest
one: 74.25 MHz for the 85.5 MHz of 1366x768. The Linux BSP driver (aiot-linux-v1.4.8) takes an entry within 0.1 %, and
otherwise calculates N, M1 and P0 for the exact clock. This patch does the same in U-Boot, with the limits of the A733 User
Manual V1.00 (PLL_HDMI: M1 1 to 2, P0 1 to 128, N = field + 1), with the VCO range of the BSP (1.26 to 2.25 GHz; the manual allows up to 2.52 GHz)
and the register fields of the Allwinner HDMI2.0 DRM developer guide, section 6.5.2, and adds an 85.5 MHz entry for the
26 MHz reference.

## Notes for reviewers
- The "invalid resolution" text is a message shown by the TV on its own screen, so it is not in any log.
- The line `tcon hdmi set rate ... get diff` prints `clk_round_rate() - rate`; the serial logs show it for 1080p too, so it does
  not point to the clock of 1366x768 and is not related to this change.
- Measured with the Linux BSP driver on the board (1366x768 on the TV, 26 MHz reference):
  `[top phy] ref clk 26M, lock, cal clock 85500 KHz, pll 0xE819AA02, 0x00035000, 0x00000000, 0x30000000`, i.e. N=171, M1=2,
  P0=26. The new table entry has exactly these values.
- The reference clock (24, 19.2 or 26 MHz) is set by two board pins (`DCXO_ST0/1`) and read from `XO_CTRL0_REG`; U-Boot already
  selected its table from `get_hosc()`.

## Tested
- Orange Pi 4 Pro, this U-Boot running from SPI NOR: serial log `drm hdmi get mode: 1366x768@60Hz`, `detailed mode clock 85500 kHz`,
  `tcon hdmi set rate: 85500000Hz`; the TV (2017 Samsung, EDID prefers 1366x768) showed the picture from the logo to the desktop login,
  with a readable console. Before this change the same TV rejected the 74.25 MHz entry the table used for this clock. U-Boot does not
  print the calculated register value, so it was not read there.
- The U-Boot compiles (Armbian `compile.sh uboot`, gcc 14.2).
- Tested with this patch running in U-Boot from SPI NOR (85.5 MHz, 26 MHz reference).
- Not tested: the 24 MHz and 19.2 MHz references, other TVs, other sun60iw2 boards.
