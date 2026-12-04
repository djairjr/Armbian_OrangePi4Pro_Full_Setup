# Open GPU driver (PowerVR BXM-4-64)

The board's GPU is an Imagination PowerVR BXM-4-64 MC1. The Armbian image builds Orange Pi's closed driver
(`pvrsrvkm`). This project provides an open alternative: the mainline `drm/imagination` kernel driver and the Mesa
`powervr` Vulkan driver, with OpenGL on top through Zink.

## State

- The GNOME desktop on Wayland runs on the open stack.
- The driver reports Vulkan API 1.2.363, device `PowerVR B-Series BXM-4-64 MC1`.
- It is **not Vulkan-conformant**. The full Vulkan CTS has not been run.
- Zink reaches OpenGL 3.3 on this driver after the timestamp work.

## Parts

| Part | What | Where |
|---|---|---|
| Kernel module | `drm/imagination` (`powervr.ko`) ported from Linux 6.18 to the 6.6.98 vendor kernel, with the A733 platform glue (power domain, clocks, resets) and GPU timestamp support, plus the helper modules `drm_exec`, `gpu-sched`, `drm_shmem_helper` | `packages/powervr-kernel-module/` |
| Firmware | `rogue_36.56.104.183_v1.fw` from `linux-firmware` | `linux-firmware` package |
| Mesa | Mesa 26.3.1 `powervr` driver with 18 patches | `packages/mesa/` |
| Package | `a733-mesa-open`, installs under `/opt/a733-mesa` | build script in `packages/` |

The module switch is done with `/etc/modprobe.d/a733-open-gpu.conf` (`blacklist pvrsrvkm`) and
`/etc/modules-load.d/a733-open-gpu.conf` (`powervr`).

## What the Mesa patches add

Compiler fixes (64-bit accesses, register allocation for asynchronous requests); dma-buf import fixes; ASTC LDR;
`dualSrcBlend`; `depthClamp`; GPU timestamp queries and calibrated timestamps; multiview occlusion queries; compiled
shader pipeline cache; `VK_EXT_vertex_input_dynamic_state`; lower CPU cost per draw (20 000 draws: 1621 ms to 46 ms in a
synthetic test).

## Not implemented

Geometry and tessellation shaders, `depthBounds`, `shaderFloat16`, `VK_EXT_graphics_pipeline_library`,
`VK_EXT_shader_object`, BC texture compression (black output, cause unknown), descriptor indexing (disabled on
purpose until complete), sparse resources, ray tracing, fragment shading rate.

## Safe installation

A bad build can break the desktop (builds a733.13 and a733.14 did). Install in this order and stop at the first failure:

1. Install the packages and the module.
2. Reboot.
3. Check that the graphical login works on the TV.
4. Run an isolated Xorg plus Zink test.
5. Run the verification script.

If login fails, boot to a console, remove `a733-open-gpu.conf` from `/etc/modprobe.d` and `/etc/modules-load.d`, and
reboot: the closed driver loads again.

## Where the kernel module comes from

One source, no copies to choose from: `packages/powervr-kernel-module/`.
`BASE.txt` there states the base (Linux v6.18.64 `drivers/gpu/drm/imagination`), the single patch on top of it,
the helper modules, and how it was checked against the module that runs on the board.
To rebuild: `build-helpers.sh`, `build-powervr.sh` (Docker, against the built vendor 6.6.98 tree), then
`build-a733-powervr-modules-deb.sh` to make the `.deb`.
