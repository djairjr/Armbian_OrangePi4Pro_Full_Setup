# Open GPU driver (PowerVR BXM-4-64)

The board's GPU is an Imagination PowerVR BXM-4-64 MC1. The Armbian image builds Orange Pi's closed driver
(`pvrsrvkm`). This project provides an open alternative: the `drm/imagination` kernel driver ported to the vendor
kernel and the Mesa `powervr` Vulkan driver, with OpenGL on top through Zink.

## State (measured on the board, 2026-12-02 to 2026-12-06)

- The GNOME desktop on Wayland runs on the open stack, and so do Stremio and mpv.
- Device `PowerVR B-Series BXM-4-64 MC1`. The driver reports Vulkan API 1.2.363. Vulkan 1.3 is withheld until the Vulkan CTS groups of the 1.3 core features have been run in full (see "Pending
  implementation" below). The device extensions it advertises are listed by `vulkaninfo`.
- Zink gives OpenGL 3.3 since the GPU timestamp work (the driver inventory records this; before it Zink gave 3.2).
- It is **not Vulkan-conformant**. The full Vulkan CTS has never been run; only samples (see [testing.md](testing.md)).

## Parts

| Part | What | Where |
|---|---|---|
| Kernel module | `drm/imagination` (`powervr.ko`) ported from Linux 6.18.64 to the 6.6.98 vendor kernel, with the A733 platform glue (power domain, clocks, resets) and GPU timestamp support, plus the helper modules `drm_exec`, `gpu-sched`, `drm_shmem_helper` | `packages/powervr-kernel-module/` |
| Firmware | `rogue_36.56.104.183_v1.fw`, the file from the upstream `linux-firmware` repository, copied to `/lib/firmware/powervr/`. No Debian package owns it on the board. | `a733-powervr-modules` package |
| Mesa | 30 patches (the installed package a733.18 has 0001-0027; 0028-0030 are not packaged yet) on commit `e737139f66e` of the Mesa fork https://gitlab.freedesktop.org/mojyack/mesa (Mesa 27.0.0-devel) | `packages/mesa/` (`BASE-COMMIT.txt`) |
| Packages | `a733-powervr-modules` (modules, firmware, blacklist of the closed driver) and `a733-mesa-open` (Mesa under `/opt/a733-mesa`; the board runs `27.0.0~git202610251245.e737139f66+a733.18`) | `packages/powervr-kernel-module/build-a733-powervr-modules-deb.sh`, `packages/build-scripts/` (project repository; the Mesa patches are in `packages/mesa/`, base commit in `packages/mesa/BASE-COMMIT.txt`) |
| Tools | Driver switch, health check, inventory, isolated Xorg and Zink test, Vulkan CTS runner | `packages/gpu-tools/` |

The switch from the closed to the open driver is done by `/etc/modprobe.d/a733-open-gpu.conf`
(`blacklist pvrsrvkm`) and `/etc/modules-load.d/a733-open-gpu.conf` (`powervr`).

## What the Mesa patches add

Compiler fixes (64-bit accesses, register allocation for asynchronous requests); dma-buf import fixes; ASTC LDR;
`dualSrcBlend`; `depthClamp`; GPU timestamp queries and calibrated timestamps; multiview occlusion queries; compiled
shader pipeline cache; `VK_EXT_vertex_input_dynamic_state`; lower CPU cost per draw (20 000 draws: 1621 ms to 46 ms in a
synthetic test).

Not packaged yet (series 0028-0030, development tree): 8 and 16-bit integer lowering in the compiler; the generic tessellator of Mesa's `poly`
library compiled by PCO as compute kernels (`pco/usclib/tess.cl`); and private memory for precompiled kernels. The BXM-4-64 has no tessellation
unit, so tessellation will be done as a compute dispatch before the draw (the same approach as Asahi). A precompiled kernel gets its scratch and
register-spill memory through six shared registers after its arguments (24..26 and 27..29), filled by the driver; `pco_clc` must always declare them,
because the PCO otherwise takes registers 0..2 (the kernel arguments) as the memory base. `tessellationShader` stays off until the pipeline plumbing
and the CTS are done; the first result, a triangle patch tessellated on the board and drawn, is in `gpu-tessellation-kit/`.

## Pending implementation (Vulkan 1.3 core features)

Measured on the board on 2026-12-06. A core feature is advertised when its CTS group passes; `fillModeNonSolid` is
advertised with the known defect described below. All of these are implementation gaps of the driver, not
limits of the hardware.

- `shaderZeroInitializeWorkgroupMemory`: implemented (series patches 0019 and 0020). The failures seen first were not
  in the zeroing: a 64-bit load or store of shared memory was translated as a single 32-bit access, so `int64_t` and
  `i64vec*` workgroup variables returned wrong data. Vulkan CTS `compute.pipeline.zero_initialize_workgroup_memory` on
  the board: `composites` 6 pass, `shared_memory_blocks` 7, `max_workgroup_memory` 6, `specialize_workgroup` 392,
  `types` 33 (the five 64-bit vector cases passed after the fix), 0 failures. Cases reported NotSupported need
  features not implemented yet in the driver (`shaderFloat16`, `shaderFloat64`, `shaderInt8`, `shaderInt16`); they are
  open work, not hardware limits.
  **Open:** `max_workgroups` (65535 workgroups doing global atomics) does not pass. Measured with a stand-alone
  program: each workgroup of 128 invocations with one `atomicAdd` each costs about 10 microseconds (0.43 microseconds
  with plain stores), so the dispatch needs about 650 ms and the kernel scheduler timeout is 500 ms
  (`pvr_queue.c`, `timeout = msecs_to_jiffies(500)`). After `Job timeout` the fence of that job is never signaled
  (a wait of 20 s returned `VK_TIMEOUT`); the kernel handler says "FIXME: We don't do anything here to unblock the
  situation". The GPU recovers for the next submit.
- `robustImageAccess` (`VK_EXT_image_robustness`): implemented (series patch 0021). Fetches of an array or cube
  image with a layer outside the image return zero, and the hand-computed address of image atomics is checked against
  the image bounds. CTS `robustness.image_robustness` on the board: 2664 pass, 0 fail (before: 1200 pass, 1424 fail).
- `VK_KHR_maintenance6`: implemented (series patch 0023). Memory binds attempt every bind and report each result in
  `VkBindMemoryStatusKHR`; `vkCmdBindIndexBuffer2` accepts `VK_NULL_HANDLE` (the draw reads the device zero page, so
  every index is zero). CTS `memory.binding.maintenance6.*`, `api.maintenance6_check` and the `draw.*maintenance6*`
  cases: 2645 cases, 1484 pass, 1161 not supported (features not implemented yet in the driver, such as `VK_EXT_multi_draw`),
  0 failures. Without the null index buffer change 74 indexed draw cases crashed.
- `fillModeNonSolid`: implemented (series patch 0022), **with one known defect**. The ISP draws a triangle as lines or
  points itself (object types `LINE_FILLED_TRIANGLE` and `POINT_FILLED_TRIANGLE`). Measured on the board with a small
  Vulkan program: with those object types in the front-face state word the ISP draws only triangles that are
  clockwise on screen; counter clockwise triangles are drawn only through the back-face word, and only when the
  front-face word is solid. The driver therefore (a) puts the kept face state in the back words when culling keeps
  the counter clockwise face, (b) draws a draw call twice, once per winding, when no culling is requested, and (c)
  keeps the state unchanged when culling keeps the clockwise face. CTS `rasterization.culling.*`,
  `line_continuity.*` and `polygon_as_*`: 55 cases, 40 pass, 11 not supported (polygon-as-large-points with mesh,
  geometry or tessellation shaders, and `culling.primitive_id`), 4 fail: `culling.{front,back}_triangle_{strip,fan}`
  `[_reverse]_line`. **Fixed on 2026-12-09 (series patch 0026):** the cause inside the ISP/Tiler is still unknown
  (measurements below), but the leak is avoided completely: when culling keeps the clockwise face, the driver reverses
  the vertex order of every triangle and flips the front face, so the draw takes the exact counter clockwise path.
  This covers direct, indirect and indexed draws, primitive restart and secondary command buffers (the vertex PDS
  program maps the vertices of non-indexed draws, a compute pass remaps indexed ones, with bounded memory). CTS
  `rasterization.*` and the indirect, restart and secondary draw groups (22 602 cases): the 4 cases pass, no
  regressions. Earlier measurements on the leak, kept for the record:
  when culling keeps the clockwise face, a culled counter clockwise
  triangle in line mode was drawn in part. Measured on the board with a stand-alone program (not the CTS; 64, 96 and 128
  pixel images, `cull=back`, `frontFace=clockwise`, 20 triangles): some triangles are culled completely (0 pixels), others
  leave 17 to 100 pixels. The leaked pixels are always on the true outline of the triangle, never outside it, and
  always form the part of the outline inside an axis aligned rectangle; where the set is cut on the side of larger x,
  the cut falls on a multiple of 16 pixels (the GPU has 16x16 tiles) and the pixels beyond it are not drawn. It is the same for triangle lists, strips
  and fans, so the topology is not the cause. The flag the ISP reports to the fragment shader for those pixels says
  "front", so a shader discard cannot remove them. What decides which tiles leak is unknown (no single property of
  the vertices relative to the tile separates them), and the earlier statement that the PPP does not cull line
  objects is not supported by these measurements. Edge flags (`TRI_LIST_EDGE`, `ix_edge_flag_*` in `ipf.xml`) are
  not documented and were not made to work.
  Parameter Buffer dump (2026-12-06): a visible triangle and a leaking culled triangle write identical Parameter Buffer
  pages, so the Tiler did not cull the leaking one. All measurements, failed probes and the documentation
  consulted are consolidated in [gpu-polygon-mode-culling.md](gpu-polygon-mode-culling.md).
  Depth bias is not applied in line or point mode (the driver enables it only for solid triangles).

Why it matters: DXVK 3.2 requires API 1.3 and also needs these features,
which are not implemented yet in the driver (open work, not hardware limits): `geometryShader`, `multiViewport`, `shaderInt16`,
`shaderInt8`, `textureCompressionBC`, `storageBuffer16BitAccess`, `storageBuffer8BitAccess`, `descriptorIndexing`,
`vulkanMemoryModel` and `robustBufferAccess2`. Windows games under Proton therefore fall
back to wined3d over Zink.

## Not implemented

CTS cases skipped because of a missing feature, counted from the reason the CTS prints, in the samples run on package
a733.17 (memory, indexed draw, buffers, vertex input, image robustness, culling, `api.info`, maintenance6; the sample
shows what is missing in those areas, not in the whole CTS): `shaderFloat16` 4643, `VK_EXT_legacy_vertex_attributes`
4080, `VK_KHR_ray_tracing_pipeline` 3240 (acceleration structures), `VK_KHR_extended_flags` 2295,
`VK_EXT_shader_image_atomic_int64` 2160, sparse resources 2045, `VK_EXT_multisampled_render_to_single_sampled` 1840,
`vertexPipelineStoresAndAtomics` 1622, an exclusive compute queue 1332, `shaderStorageImageMultisample` 864,
unsupported formats about 1600, `VK_KHR_fragment_shading_rate` 370, `VK_EXT_memory_priority` 336,
`VK_KHR_draw_indirect_count` 96, `VK_EXT_multi_draw` 96, `VK_KHR_maintenance8` to `10` 21. Also not implemented:
`VK_EXT_shader_object`, `VK_EXT_conditional_rendering`, DRM format modifiers for more formats,
`VK_EXT_shader_module_identifier`, `VK_EXT_graphics_pipeline_library`, 64-bit buffer atomics, geometry shaders,
`depthBounds`, tessellation, mesh shaders. Descriptor indexing is turned off on purpose until it is complete. BC1 to
BC7 texture compression gives black output and its cause is not known.
Known crashes and wrong results are listed in [testing.md](testing.md).

`VK_EXT_multi_draw`: the driver reports only `multiDrawIndirect`. Zink calls `vkCmdDrawMultiEXT` and
`vkCmdDrawMultiIndexedEXT` when the extension exists and a draw has more than one range
(`src/gallium/drivers/zink/zink_draw.cpp`); without it Zink loops over single draw calls. That works but costs more
calls. Measured with a temporary counter in Zink while the owner played Luanti on the board (2026-12-06): 24 000
draw calls, none with more than one range, none indirect. Luanti ran fluently, also with two copies at once (owner
observation), so for that game the extension would change nothing; its value is the Vulkan CTS (about 22 000 case names)
and applications that issue `glMultiDraw*`. No such application has been measured yet.

Known limit defect: `maxInlineUniformTotalSize` is reported as 0 and the Vulkan 1.3 minimum is 256. CTS
`api.info.vulkan1p3_limits_validation.max_inline_uniform_total_size` fails with packages a733.16 and a733.17.

## Safe installation

A bad build can break the desktop (builds a733.13 and a733.14 did). A package is not validated until all of this is true:

1. The packages and the module are installed.
2. The board was rebooted.
3. The graphical login came up on the TV (no `Session never registered` in `journalctl -u gdm`).
4. The isolated Xorg plus Zink test passes (`xtest-xorg-zink.sh`).
5. The health check passes (`verify-a733.sh`, with `A733_USER` set).

Both scripts are in `packages/gpu-tools/` of the project repository (https://github.com/djairjr/Armbian_OrangePi4Pro_Full_Setup/tree/main/packages/gpu-tools); they are not part of the Armbian pull requests.

If login fails, boot to a console, remove `a733-open-gpu.conf` from `/etc/modprobe.d` and `/etc/modules-load.d`, and
reboot: the closed driver loads again. `rmmod powervr` hangs, so changing the module needs a reboot.

## Where the kernel module comes from

One source, no copies to choose from: `packages/powervr-kernel-module/` in the project repository
(https://github.com/djairjr/Armbian_OrangePi4Pro_Full_Setup/tree/main/packages/powervr-kernel-module); it is not part of the Armbian pull requests.
`BASE.txt` there states the base (Linux v6.18.64 `drivers/gpu/drm/imagination`), the single patch on top of it,
the helper modules, and how it was checked against the module that runs on the board.
To rebuild: `build-helpers.sh`, `build-powervr.sh` (Docker, against the built vendor 6.6.98 tree), then
`build-a733-powervr-modules-deb.sh` to make the `.deb`.

**The modules must be rebuilt for every kernel build, even with the same version string** (`6.6.98-vendor-sun60iw2`).
Installing a kernel `.deb` replaces `/lib/modules/6.6.98-vendor-sun60iw2/` and the old out-of-tree modules still load, but the
open driver then fails with `powervr: probe of 1800000.gpu failed with error -2`, there is no `/dev/dri/renderD128` and the
desktop falls back to llvmpipe (measured 2026-12-07, see [testing.md](testing.md)). Build against the kernel tree of the same
Armbian build as the installed image: its `.config` must be identical to the board's `/boot/config-6.6.98-vendor-sun60iw2`
(compare the md5), for example the Docker build's `cache/sources/linux-kernel-worktree/6.6__sun60iw2__arm64` mounted read-only
as `/kernel`. The `linux-headers` package alone is not enough for cross-building on x86 (it lacks `arch/arm64/tools`).
`KBUILD_MODPOST_WARN=1` hides unresolved symbols: compare the module's undefined symbols (`nm -u`) with the kernel's
`Module.symvers` plus the helper modules before installing. After `dpkg -i`, reboot and check that `/dev/dri/renderD128`
exists and the UART/`dmesg` shows `Initialized powervr`.
