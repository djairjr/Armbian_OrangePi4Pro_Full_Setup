# Status of the Armbian pull requests

Base: `armbian/build` at commit `31f19c4d` (`armbian/BASE-COMMIT.txt`). The series is in `armbian/series/`;
each pull request has its text in `armbian/pull-requests/`.

Five pull requests were opened on 2026-12-04. Their state on that day: open, no human review yet. The CodeRabbit bot
commented on all five and made two findings, both fixed and pushed:

| Pull request | Change | Series | State |
|---|---|---|---|
| [armbian/build#11687](https://github.com/armbian/build/pull/11687) | PCIe: reset the NVMe endpoint on every boot | 0001 | Open. Tested without upstream patch 0013 (MSI-X). |
| [armbian/build#11688](https://github.com/armbian/build/pull/11688) | HDMI: sync and aspect on the forced timing | 0002, 0010 | Open. Bot finding: the polarity came from the vertical size alone, which is wrong for non-CEA timings such as 1024x768. Fixed in series 0010 (pushed to the PR branch): the flags are kept only when `drm_match_cea_mode()` finds a VIC, otherwise flags 0 as before. Tested on the board with the forced 1920x1080: `select vic 16`, picture from power-on to the desktop (maintainer confirmed). The non-CEA case was not run on hardware. |
| [armbian/build#11689](https://github.com/armbian/build/pull/11689) | U-Boot: prefer 1080p60 on HDMI, and calculate the HDMI top PHY PLL | 0003, 0012 | Open. The PLL patch (0012) was added after the first review; the reviewer asked for the 1080p preference to be opt-in. |
| [armbian/build#11690](https://github.com/armbian/build/pull/11690) | Kernel config: game controllers, and the config of the working board | 0004, 0005 | Open. The options were not tested one by one. |
| [armbian/build#11691](https://github.com/armbian/build/pull/11691) | Board defaults: boot environment, initramfs and HDMI scripts, overlay | 0006 to 0009 | Open. Bot finding: `a733-hdmi-reenable` could report success when the DPMS write was rejected. Fixed in series 0009 (pushed to the PR branch): the script reads the DPMS property back after each write. Tested on the board: a rejected write now fails with the modetest message. It depends on #11688. |
| Not opened yet | HDMI: opt-in `hdmi-prefer-1080p` (answers the review of #11689, which asked for an opt-in) | 0011 | Branch `pr/hdmi-prefer-1080p` pushed to the fork; the pull request text is in `armbian/pull-requests/6-hdmi-prefer-1080p.md`. Independent of the other pull requests (it applies with or without 0002/0016). |

Pull requests 1 to 3 are independent. The overlay of pull request 5 uses the forced timing of pull request 2.

The fork https://github.com/djairjr/armbian has these branches: `main` (untouched copy of Armbian), `hagreen`
(the maintainer's earlier branch), `pr/*` (one per pull request) and `orangepi4pro`, which holds the series on top
of the base commit plus this documentation under `documentation/orangepi4pro/`.
Verification is in [testing.md](testing.md).

## Not proposed to Armbian

- The open GPU stack: the family builds the closed driver, and replacing it is a larger change.
- Video decoding, Stremio, SC Controller packages: they are separate software.
- `cfg80211.ieee80211_regdom`: it depends on the user's country.
