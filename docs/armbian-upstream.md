# Status of the Armbian pull requests

Base: `armbian/build` at commit `31f19c4d` (`armbian/BASE-COMMIT.txt`). The series is in `armbian/series/`;
each pull request has its text in `armbian/pull-requests/`.

Five pull requests were opened on 2026-12-04. Their state on that day: open, no human review yet. The CodeRabbit bot
commented on all five and made two findings; one is fixed (#11691), the other (#11688) is still open:

| Pull request | Change | Series | State |
|---|---|---|---|
| [armbian/build#11687](https://github.com/armbian/build/pull/11687) | PCIe: reset the NVMe endpoint on every boot | 0001 | Open. Tested without upstream patch 0013 (MSI-X). |
| [armbian/build#11688](https://github.com/armbian/build/pull/11688) | HDMI: sync and aspect on the forced timing | 0002 | Open. Bot finding: deriving the sync polarity from the vertical size alone would give positive polarity to a standard 1024x768@60 timing, which needs negative. Not fixed yet. |
| [armbian/build#11689](https://github.com/armbian/build/pull/11689) | U-Boot: prefer 1080p60 on HDMI | 0003 | Open. |
| [armbian/build#11690](https://github.com/armbian/build/pull/11690) | Kernel config: game controllers, and the config of the working board | 0004, 0005 | Open. The options were not tested one by one. |
| [armbian/build#11691](https://github.com/armbian/build/pull/11691) | Board defaults: boot environment, initramfs and HDMI scripts, overlay | 0006 to 0009 | Open. Bot finding: `a733-hdmi-reenable` could report success when the DPMS write was rejected. Fixed in series 0009 (pushed to the PR branch): the script reads the DPMS property back after each write. Tested on the board: a rejected write now fails with the modetest message. It depends on #11688. |

Pull requests 1 to 3 are independent. The overlay of pull request 5 uses the forced timing of pull request 2.

The fork https://github.com/djairjr/armbian has these branches: `main` (untouched copy of Armbian), `hagreen`
(the maintainer's earlier branch), `pr/*` (one per pull request) and `orangepi4pro`, which holds the series on top
of the base commit plus this documentation under `documentation/orangepi4pro/`.
Verification is in [testing.md](testing.md).

## Not proposed to Armbian

- The open GPU stack: the family builds the closed driver, and replacing it is a larger change.
- Video decoding, Stremio, SC Controller packages: they are separate software.
- `cfg80211.ieee80211_regdom`: it depends on the user's country.
