# Status of the Armbian pull requests

Base: `armbian/build` at commit `31f19c4d` (`armbian/BASE-COMMIT.txt`). The series is in `armbian/series/`;
each pull request has its text in `armbian/pull-requests/`.

| # | Change | Patches | State |
|---|---|---|---|
| 1 | PCIe: reset the NVMe endpoint on every boot | series 0001 | Ready; tested without upstream patch 0013 (MSI-X). |
| 2 | HDMI: sync and aspect on the forced timing | series 0002 | Ready. |
| 3 | U-Boot: prefer 1080p60 on HDMI | series 0003 | Ready. |
| 4 | Kernel config: game controllers, and the config of the working board | series 0004, 0005 | Ready; options not tested one by one. |
| 5 | Board defaults: boot environment, initramfs and HDMI scripts, overlay | series 0006 | Ready. |

Pull requests 1 to 3 are independent. Pull request 5 depends on 2 (the overlay uses the forced timing).

The branch `orangepi4pro` of https://github.com/djairjr/armbian holds the six commits on top of the base commit.
No pull request has been opened. Verification is in [testing.md](testing.md).

## Not proposed to Armbian

- The open GPU stack: the family builds the closed driver, and replacing it is a larger change.
- Video decoding, Stremio, SC Controller packages: they are separate software.
- `cfg80211.ieee80211_regdom`: it depends on the user's country.
