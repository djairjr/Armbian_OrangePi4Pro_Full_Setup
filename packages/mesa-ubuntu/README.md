# Vulkan driver of the Ubuntu 26.04 board (Mesa 26.3.1 + patches)

This is what the Orange Pi 4 Pro runs under Ubuntu 26.04, as an unpackaged library:
`/usr/local/lib/aarch64-linux-gnu/libvulkan_powervr_mesa.so` (the system Mesa 26.0.3 supplies GL/EGL; zink uses this Vulkan driver).
It is NOT the `packages/mesa` series (79 patches, `a733.21`, built for the earlier Armbian trixie install): only 6 of those
79 are fully present here, see `packages/mesa/RATIONALE.md`.

Base: Mesa 26.3.1 plus a commit named `base` (`fdeaa49d952`) that carries the patches of the reference project
`by-ai-for-ai/linux-a733` (`mesa/0001-0008`, squashed; 6 of the 8 verified present, 0003 and 0004 in modified form).
The patches in this folder are applied on top of that commit:

| Patch | Why |
|---|---|
| 0004 | 64-bit buffer and global accesses split into 32-bit accesses (from `packages/mesa/0004`) |
| 0020 | 64-bit shared memory accesses split; `shaderZeroInitializeWorkgroupMemory` (from `packages/mesa/0020`) |
| zero_initialize | lists `VK_KHR_zero_initialize_workgroup_memory` |
| plane offset | honours the plane offset of an explicit DRM format modifier layout |
| dualSrcBlend | `dualSrcBlend`, which gives zink OpenGL 3.3 (`packages/mesa/0007`) |
| 0009 | CPU cost of `vkCmdBeginRendering` and per-draw uploads under zink (`packages/mesa/0009`) |
| 0010 | per-instance spill/scratch memory shared across draws; zink at thousands of draws per frame (`packages/mesa/0010`) |
| WSI | no STORAGE usage for swapchain images (WSI part of `packages/mesa/0001`) |

Not applied, on purpose (checked 2026-12-17): `packages/mesa/0012` (timestamps already advertised by the base) and
`packages/mesa/0018` (fixes `0016`, which this tree does not have).

## Build (cross, in Docker on the development machine)

Tree `/srv/OrangePi4Pro/scratch-ts-mesa`, branch `zink-wayland`; scripts and Docker image `a733-mesa-build:trixie` in
`/srv/OrangePi4Pro/mesa-rebase/ts-build/{host.sh,cross.sh}` (host tools first, then the aarch64 build, `--memory=8g`).
Result of 2026-12-17: `libvulkan_powervr_mesa.so` sha256 prefix `6e92dd032d359cd8`
(`ts-build/keep/libvulkan_powervr_mesa.so.zink-wayland`); the previous library `87e19d6d0e4a7cc6` is kept next to it.

## Install (needs the board's sudo; the owner types the password)

Copy to the board under `~/a733-work/`, back up the installed library as `.prev-zink-wayland`, install, check the sha256, reboot
(gnome-shell keeps the old mapping until the session restarts). Validate with the graphical login on the TV and the frame counters
of `docs/video-decoding.md` (mpv `vo=gpu`, `es2gears_wayland`). Installed and validated on 2026-12-17 (reboot, graphical login and mpv playback confirmed by the owner).

## Measured effect (2026-12-17, one run each, same clip and scripts as before, counters only)

| Test | Before (`87e19d6d`) | After (`6e92dd03`) |
|---|---|---|
| mpv `vo=gpu`, software, 360 frames dropped | 301 | 292 |
| mpv `vo=gpu`, `profile=fast`, software | 260 | 231 |
| mpv `vo=gpu`, `profile=fast`, Cedar | 242 | 200 |
| `es2gears_wayland` | 16.5 FPS | 52.1 FPS |

FACT: the gears rate tripled and the mpv drops fell by 3-17%; no `Job timeout` or `FW reset` in the kernel log during the runs.
UNKNOWN: which of the three changes (0009, 0010, WSI part of 0001) causes each gain; mpv at 24 fps is still far from smooth on
the GL path. Single runs, so small differences are within noise.
