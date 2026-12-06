# Game controllers

## Kernel

The image kernel has `hidraw`, `uhid` and the gamepad HID drivers: Sony (DualShock 4, DualSense), Nintendo, Steam
controller, Xbox, Logitech, Wii remote and several generic pad drivers, with force feedback.

## SC Controller

SC Controller (`scc-daemon`) maps pads to a virtual Xbox 360 pad. It ships only Xbox profiles; this is normal for
this program. Tested with a generic PS4 pad (USB id 054c:09cc) over Bluetooth.

Debian trixie's package needs two fixes. They are in `packages/sc-controller/` of the project repository
(https://github.com/djairjr/Armbian_OrangePi4Pro_Full_Setup/tree/main/packages/sc-controller),
with the Dockerfile and `build-debs.sh` that build the two `.deb` files; they are not part of the Armbian pull requests:

- `0005`: the daemon failed to start on the trixie `python3-evdev` (`InputDevice[str]` raised `TypeError`). The patch
  postpones annotation evaluation.
- `0006`: the DualShock driver opens `/dev/hidrawN`, which is `root:root 0600`, and failed with `PermissionError`.
  The patch adds `uaccess` udev rules for the hidraw nodes of Sony pads (054C:05C4, 09CC, 0CE6, 0DF2).

Packages: `sc-controller 0.6.1-1+a733.1` and `python3-ioctl-opt 1.3.1-2+a733.1`.

## Pairing a PS4 pad

```bash
bluetoothctl
power on
agent on
scan on
```

Hold the PS and Share buttons until the light bar flashes quickly. When the pad shows in the scan:

```
pair <address>
trust <address>
connect <address>
```

Then start `scc-daemon` (or the SC Controller application) and check the pad with `evtest`.

## Not supported

The board has no IR receiver. An external receiver on header pin 7 (PL4) would need the `AW_IR_RX` driver.
