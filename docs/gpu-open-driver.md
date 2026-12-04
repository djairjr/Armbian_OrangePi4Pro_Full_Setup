# Open GPU driver (PowerVR BXM-4-64)

The board's GPU is an Imagination PowerVR BXM-4-64 MC1. The Armbian image builds Orange Pi's closed driver
(`pvrsrvkm`). This project provides an open alternative: the `drm/imagination` kernel driver ported to the vendor
kernel and the Mesa `powervr` Vulkan driver, with OpenGL on top through Zink.

## State (measured on the board, 2026-12-02 to 2026-12-04)

- The GNOME desktop on Wayland runs on the open stack, and so do Stremio and mpv.
- Device `PowerVR B-Series BXM-4-64 MC1`. The driver reports Vulkan API 1.2.363; why it does not claim 1.3 was not
  investigated. 114 device extensions are advertised.
- Zink gives OpenGL 3.3 since the GPU timestamp work (the driver inventory records this; before it Zink gave 3.2).
- It is **not Vulkan-conformant**. The full Vulkan CTS has never been run; only samples (see [testing.md](testing.md)).

## Parts

| Part | What | Where |
|---|---|---|
| Kernel module | `drm/imagination` (`powervr.ko`) ported from Linux 6.18.64 to the 6.6.98 vendor kernel, with the A733 platform glue (power domain, clocks, resets) and GPU timestamp support, plus the helper modules `drm_exec`, `gpu-sched`, `drm_shmem_helper` | `packages/powervr-kernel-module/` |
| Firmware | `rogue_36.56.104.183_v1.fw`, the file from the upstream `linux-firmware` repository, copied to `/lib/firmware/powervr/`. No Debian package owns it on the board. | `a733-powervr-modules` package |
| Mesa | 18 patches on commit `e737139f66e` of the Mesa fork https://gitlab.freedesktop.org/mojyack/mesa (Mesa 27.0.0-devel) | `packages/mesa/` (`BASE-COMMIT.txt`) |
| Packages | `a733-powervr-modules` (modules, firmware, blacklist of the closed driver) and `a733-mesa-open` (Mesa under `/opt/a733-mesa`; the board runs `27.0.0~git202610251245.e737139f66+a733.15`) | `packages/powervr-kernel-module/build-a733-powervr-modules-deb.sh`, `packages/build-scripts/` |
| Tools | Driver switch, health check, inventory, isolated Xorg and Zink test, Vulkan CTS runner | `packages/gpu-tools/` |

The switch from the closed to the open driver is done by `/etc/modprobe.d/a733-open-gpu.conf`
(`blacklist pvrsrvkm`) and `/etc/modules-load.d/a733-open-gpu.conf` (`powervr`).

## What the Mesa patches add

Compiler fixes (64-bit accesses, register allocation for asynchronous requests); dma-buf import fixes; ASTC LDR;
`dualSrcBlend`; `depthClamp`; GPU timestamp queries and calibrated timestamps; multiview occlusion queries; compiled
shader pipeline cache; `VK_EXT_vertex_input_dynamic_state`; lower CPU cost per draw (20 000 draws: 1621 ms to 46 ms in a
synthetic test).

## Not implemented

By the number of CTS sample cases each one blocks: `VK_KHR_maintenance6` to `10`, ray tracing (acceleration
structures), `VK_EXT_shader_object`, `VK_EXT_conditional_rendering`, DRM format modifiers for more formats,
`VK_EXT_shader_module_identifier`, `VK_EXT_graphics_pipeline_library`, 64-bit buffer atomics, geometry shaders,
sparse resources, `depthBounds`, `shaderFloat16`, tessellation, mesh shaders. Descriptor indexing is turned off on
purpose until it is complete. BC1 to BC7 texture compression gives black output and its cause is not known.
Known crashes and wrong results are listed in [testing.md](testing.md).

## Safe installation

A bad build can break the desktop (builds a733.13 and a733.14 did). A package is not validated until all of this is true:

1. The packages and the module are installed.
2. The board was rebooted.
3. The graphical login came up on the TV (no `Session never registered` in `journalctl -u gdm`).
4. The isolated Xorg plus Zink test passes (`packages/gpu-tools/xtest-xorg-zink.sh`).
5. The health check passes (`packages/gpu-tools/verify-a733.sh`, with `A733_USER` set).

If login fails, boot to a console, remove `a733-open-gpu.conf` from `/etc/modprobe.d` and `/etc/modules-load.d`, and
reboot: the closed driver loads again. `rmmod powervr` hangs, so changing the module needs a reboot.

## Where the kernel module comes from

One source, no copies to choose from: `packages/powervr-kernel-module/`.
`BASE.txt` there states the base (Linux v6.18.64 `drivers/gpu/drm/imagination`), the single patch on top of it,
the helper modules, and how it was checked against the module that runs on the board.
To rebuild: `build-helpers.sh`, `build-powervr.sh` (Docker, against the built vendor 6.6.98 tree), then
`build-a733-powervr-modules-deb.sh` to make the `.deb`.
