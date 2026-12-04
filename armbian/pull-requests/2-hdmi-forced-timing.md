# sun60iw2: hdmi: set sync and aspect on the forced timing

## Goal
Make `force-output-timing` in the device tree produce a picture.

## Result
The forced mode gets sync polarity and 16:9 aspect only when that combination identifies a CEA mode (`drm_match_cea_mode()`); any other timing keeps flags 0 and no aspect ratio, as before. The driver finds the CEA mode.
Without a forced timing, nothing changes.

## Tested
- Orange Pi 4 Pro with `force-output-timing` for 1920x1080@60 on a TV that rejects 1366x768.
- Re-tested after the CodeRabbit review (kernel built from the PR branches): `select vic 16`, picture from power-on to the desktop.
- Not tested: non-CEA forced timings on hardware, other TVs, other sun60iw2 boards.
