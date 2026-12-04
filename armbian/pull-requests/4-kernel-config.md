# sun60iw2: vendor kernel: config of the working Orange Pi 4 Pro

## Goal
Use the same kernel config that runs on a working Orange Pi 4 Pro, including game controllers.

## Result
Two commits:
1. Game controller drivers: hidraw, uhid, Sony, Nintendo, Steam, Xbox, Logitech pads (29 options).
2. The board config: NVMe as module, eMMC, AIC8800 Wi-Fi and Bluetooth, HDMI 2.0, CEC, USB Type-C and OTG,
   thermal, watchdog, RTC, boot logo. 358 options change in the final config.

The options are not tested one by one. The final config of an image built from this branch has
6433 options and no difference from the config of the board.

## Tested
- Orange Pi 4 Pro: NVMe root, HDMI, Wi-Fi, Bluetooth, USB, PS4 pad.
