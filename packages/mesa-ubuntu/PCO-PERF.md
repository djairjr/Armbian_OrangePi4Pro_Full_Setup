# PCO performance patches for the Ubuntu board (Mesa 26.3.1, branch `zink-wayland`)

Six patches ported from the earlier Armbian-era series (`packages/mesa`, stage-A squash 0001 and 0071) onto the
Ubuntu tree. Each is one commit in `patches-pco-perf/` and applies on top of the base commit `fdb3551c376`
(`pvr: do not advertise STORAGE usage for swapchain images`, library sha256 prefix `6e92dd032d359cd8`).

## Patches

| # | Commit | What it does |
|---|---|---|
| 1 | `pco_shrink_vecs` collated vecs | Drops whole trailing sources of collated vecs (texture-sample data vec) |
| 2 | `pco_opt_vreg_fwd` | Forwards `mbyp %ssa, $vreg` copies into later uses in the block |
| 3 | `pco_opt_cse_movi` | Reuses identical immediate loads within a block |
| 4 | `pco_pair_movs` | Pairs adjacent independent copies into `mbyp2` |
| 5 | `pco_schedule` smp batching | Up to three `smp` in flight per `wdf` |
| 6 | `pco_pair_fp` | Dual-issue FP pairs, opt-in with `PCO_FP_PAIR=1` (off by default: one unattributed GPU page fault in about 20 runs on the old tree) |

## Reproduce

1. Apply: `git -C <mesa 26.3.1 + zink-wayland tree> am packages/mesa-ubuntu/patches-pco-perf/*.patch`.
2. Build in Docker (never on the board): host tools with `diag/host-inc.sh`, cross build with `diag/cross-inc.sh`
   (image `a733-mesa-build:trixie`, `--memory=8g`); `diag/run-commits.sh` builds every commit in turn and keeps
   one library per commit. The build of the base commit reproduces the installed library bit for bit
   (`6e92dd032d359cd8`).
3. Test without installing anything: copy a library to the board and run
   `sh diag/pcotest.sh <tag> <absolute path of the library>`. It points the Vulkan loader at that library through
   `VK_DRIVER_FILES`, then records (a) the fragment-shader group counts printed by `PCO_DEBUG_PRINT=fs,stats`,
   (b) the md5 of a window screenshot of one paused frame, (c) dropped frames in 15 s of software decode through
   the GL path (`vo=gpu`, zink), (d) `es2gears_wayland` FPS.

## Measurements (one run each, board `6.18.65-a733`, Mesa library under test only)

| Commit | Group total (32 fragment shaders) | Screenshot md5 | mpv dropped / 360 | es2gears FPS |
|---|---|---|---|---|
| base `fdb3551` (installed) | 1489 | 52a0301e... | 292 | 54.5 |
| 1 shrink_vecs | 1453 | same | 291 | 54.8 |
| 2 vreg_fwd | 1320 | same | 289 | 53.0 |
| 3 cse_movi | 1304 | same | 288 | 54.9 |
| 4 pair_movs | 1266 | same | 287 | 52.5 |
| 5 smp batching | 1266 | same | 289 | 54.6 |
| 6, default | 1350 (36 shaders: set differs, not comparable) | same | 288 | 55.3 |
| 6, `PCO_FP_PAIR=1` | 1252 | same | 287 | 53.6 |

FACTS: static group count falls 15.9% (1489 to 1252 with FP pairs); the rendered frame is pixel-identical
(same screenshot md5) at every step; dropped frames do not move beyond run-to-run noise (287 to 292).
Patch 5 changes the order of `wdf`, not the group count.

Consequence (FACT for this path): in the current GL path the ALU group count is not what limits mpv. The earlier
Armbian-era measurement that tied drops to group count was made on a different library and path. See
`docs/performance-guide-audit.md` and `docs/video-decoding.md`.

## Not covered

- Run-to-run variance was not measured (single runs); a difference below about 5 dropped frames is noise.
- A firmware page fault (`FW reset context 4, page fault`, 09:42:10) occurred with the unmodified base library
  while `mpv --length=5` ended; cause UNKNOWN, it is not caused by these patches.
- The `color_write_enable`/fbfetch relaxation (`PVR_STRICT_CWE`, -8% drops on the old tree) is not in any patch
  on disk and deviates from the Vulkan spec; it needs an owner decision and is not included.
