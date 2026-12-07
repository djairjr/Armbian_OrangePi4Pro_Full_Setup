## tl;dr
`config/kernel/linux-sun60iw2-vendor.config` only: game controller drivers for the sun60iw2 vendor kernel (30 lines). One commit.

## What changes
- HID: `HIDRAW`, `UHID` (userspace drivers such as SC Controller, BlueZ HID over GATT), Sony, PlayStation, Nintendo, Steam, Microsoft (Bluetooth Xbox), Logitech and a few other pads.
- Wired Xbox 360 / Xbox One: `INPUT_JOYSTICK`, `JOYSTICK_XPAD` with force feedback and LEDs.
- Not included: `CONFIG_LOGO` and any boot script change. They were in the first version and were dropped after review: `bootlogo=true` is the Plymouth switch, not the kernel logo.

## Tested
- Orange Pi 4 Pro, kernel built from this branch on `armbian/build` main (`aa20496d0`) with the clean-room Docker build; the board's `/boot/config` is identical to the built `.config`. NVMe root, HDMI, Wi-Fi, Bluetooth, USB, 5 warm reboots.
- A PS4 pad works. The other options were not tested one by one, and the wired Xbox driver was not tested with a pad.
