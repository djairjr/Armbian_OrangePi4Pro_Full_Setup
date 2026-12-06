# sun60iw2: vendor kernel: enable game controller drivers and the boot logo

## Goal
Game controller drivers (including wired Xbox pads) and the boot logo for the sun60iw2 vendor kernel.

## Result
Three commits:
1. Game controller drivers: hidraw, uhid, Sony, Nintendo, Steam, Xbox over Bluetooth (`HID_MICROSOFT`), Logitech pads (27 options).
2. The boot logo (`CONFIG_LOGO`) and the output of `./compile.sh rewrite-kernel-config BOARD=orangepi4pro BRANCH=vendor`.
   The `y` to `m` moves of the board config were dropped: no measured reason that applies to all five sun60iw2 boards.
3. Wired Xbox 360 and Xbox One pads (`INPUT_JOYSTICK`, `JOYSTICK_XPAD` with force feedback and LEDs, placed by `rewrite-kernel-config`), and `boot-sun60iw2.cmd` now puts `${logo}` in `bootargs`, so `logo=disabled` in `armbianEnv.txt` works with `CONFIG_LOGO=y`.

The game controller options were not tested one by one; the PS4 pad was. The wired Xbox driver and the `${logo}` change were not tested with a pad or a boot yet; the four joystick options are already set in the running board kernel.

## Tested
- Orange Pi 4 Pro: NVMe root, HDMI, Wi-Fi, Bluetooth, USB, PS4 pad.
