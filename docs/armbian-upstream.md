# Status of the Armbian pull requests

Base: `armbian/build` at commit `31f19c4d` (`armbian/BASE-COMMIT.txt`). The series is in `armbian/series/`;
each pull request has its text in `armbian/pull-requests/`.

Five pull requests were opened on 2026-12-04. Their state on that day: open, no human review yet. The CodeRabbit bot
commented on all five and made two findings, both fixed and pushed:

| Pull request | Change | Series | State |
|---|---|---|---|
| [armbian/build#11729](https://github.com/armbian/build/pull/11729) (was #11687) | PCIe: reset the NVMe endpoint on every boot | 0001 | Open. Tested without upstream patch 0013 (MSI-X). |
| [armbian/build#11688](https://github.com/armbian/build/pull/11688) | HDMI: sync and aspect on the forced timing | | Closed: the forced timing is no longer needed, the cause was the U-Boot PLL (#11730). |
| [armbian/build#11730](https://github.com/armbian/build/pull/11730) (was #11689) | U-Boot: calculate the HDMI top PHY PLL for clocks that are not in the table | 0012 | Open. Title and patch match the text in `armbian/pull-requests/3-uboot-hdmi-1080p.md` (checked on GitHub 2026-12-06). Tested on the board. |
| [armbian/build#11731](https://github.com/armbian/build/pull/11731) (was #11690) | Kernel config: game controllers, and the config of the working board | 0004, 0005, 0007 | Open. The options were not tested one by one. |
| [armbian/build#11732](https://github.com/armbian/build/pull/11732) (was #11691) | Board defaults: boot environment, initramfs and console files | 0006 | Open. The HDMI re-enable script (and the bot finding about it, fixed once in the former series 0009) was removed from the branch on 2026-12-06 because the PLL fix made it unnecessary. |
| [armbian/build#11740](https://github.com/armbian/build/pull/11740) | The four parts above together, plus the documentation (`documentation/orangepi4pro/`) | 0001, 0004, 0005, 0006, 0007, 0012 | Open. Branch `orangepi4pro`. Until 2026-12-06 it still carried the HDMI forced-timing workaround (kernel 0015, 0016, U-Boot 0002 and `overlays=hdmi-1080p`) that the PLL fix made unnecessary; it now has the content of the four branches. An image was not built from this exact combination yet. |

Pull requests 1 to 3 are independent.

The pull requests come from the fork https://github.com/nicolaudosbrinquedos/armbian-build, made directly from
`armbian/build`. It has `main` (untouched copy of Armbian), `pr/*` (one per pull request) and `orangepi4pro`, which
holds the series on top of the base commit plus this documentation under `documentation/orangepi4pro/`.

On 2026-12-06 the four open pull requests were reopened from this fork (the numbers above) and the old ones closed.
The earlier fork, https://github.com/djairjr/armbian, had been made from a third-party fork of Armbian built for the
Home Assistant Green board, so its fork network on GitHub pointed to that fork and not to `armbian/build`. Nothing in
the patches changed with the move.
Verification is in [testing.md](testing.md).

## Not proposed to Armbian

- The open GPU stack: the family builds the closed driver, and replacing it is a larger change.
- Video decoding, Stremio, SC Controller packages: they are separate software.
- `cfg80211.ieee80211_regdom`: it depends on the user's country.
