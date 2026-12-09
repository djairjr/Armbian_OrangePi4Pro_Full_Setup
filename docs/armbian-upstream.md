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
| [armbian/build#11792](https://github.com/armbian/build/pull/11792) | Open since 2026-12-09, 1 commit and 1 file: kernel config options the BSP leaves off (`TMPFS_POSIX_ACL`, `PSI`, `UNIX_DIAG`, `PACKET_DIAG`, `CRYPTO_USER_API_HASH`, `INPUT_MISC`, `INPUT_UINPUT`) and `FHANDLE` no longer disabled. Without the tmpfs ACLs GNOME shows no Bluetooth adapter. Branch `djair/kernel-userspace-config`. |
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

## State on 2026-12-07 (after review)

Reviews: iav (technical), igorpecovnik and EvilOlaf (scope). The pull requests were rebased on the new `armbian/build`
`main` (`aa20496d0`) and force-pushed to the fork (`pr/kernel-config`, `orangepi4pro`, `pr/uboot-patch-header`). The first pull request ever opened inside the fork itself (fork#1, by mistake, from `djairjr:pr/board-defaults` to the fork's `main`) is closed and its text says so. The fork's `djair/opi4pro-all-test` is a test branch only: do not open a pull request from it (GitHub offers one after every push).

| Pull request | State |
|---|---|
| [armbian/build#11730](https://github.com/armbian/build/pull/11730) | Merged 2026-12-07 (HDMI PLL, approved by iav). |
| [armbian/build#11729](https://github.com/armbian/build/pull/11729) | Merged 2026-12-09 (the PCIe reset patch 0014, approved by iav). |
| [armbian/build#11732](https://github.com/armbian/build/pull/11732) | Closed 2026-12-07 as a duplicate: 13 commits; the same content is in #11740 in 3 commits. |
| [armbian/build#11750](https://github.com/armbian/build/pull/11750) | Merged 2026-12-07 (`format-patch` header on the merged U-Boot patch, approved by EvilOlaf). |
| [armbian/build#11731](https://github.com/armbian/build/pull/11731) | Merged 2026-12-07 (controller options only, approved by iav). |
| [armbian/build#11740](https://github.com/armbian/build/pull/11740) | Open, 1 commit and 3 files (board defaults and the NVMe recovery script) since 2026-12-09: rebased on `main`, `verbosity=1` (EvilOlaf asked why 7; it was a debug value), the PCIe patch left to #11729 and the controller config already merged in #11731. All threads resolved; waiting for a new review (changes were requested before the reduction). |

Verification of the rebuilt branch: clean-room Docker build on `main` `aa20496d0`, packages installed with `dpkg -i`, five
warm reboots reach the NVMe root ([testing.md](testing.md)). The kernel `.deb` replaces `/lib/modules/6.6.98-vendor-sun60iw2/`:
the out-of-tree GPU modules must be rebuilt for each kernel build ([gpu-open-driver.md](gpu-open-driver.md)).

## Not proposed to Armbian

- The open GPU stack: the family builds the closed driver, and replacing it is a larger change.
- Video decoding, Stremio, SC Controller packages: they are separate software.
- `cfg80211.ieee80211_regdom`: it depends on the user's country.
