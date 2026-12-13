# Open PowerVR Vulkan driver: pending work (reorganized 2026-12-11)

Scope: the open Vulkan driver for the PowerVR BXM-4-64 MC1 (Allwinner A733, BVNC 36.56.104.183): Mesa (`/srv/OrangePi4Pro/mesa-rebase/`) and the ported `drm/imagination` module.
Goal (owner, 2026-12-11): full Vulkan conformance of the driver.

This file lists only what is OPEN, in one ranked queue. Everything finished or closed, with its evidence, is in `docs/gpu-driver-evidence-2026-12.md` (sections E1-E11, moved
verbatim from the previous version of this file). Companion state documents: `notes/PENDING-NEXT-SESSION.md`, `notes/PVR-DRIVER-INVENTORY.md`,
`notes/VULKAN-FULL-COMPAT-PLAN.md`; research roadmap `CLAUDE.md` (P0-P15). IDs P1-P25 below are the same as before.

Labels: FACT (measured or read in code), INFERENCE (derived, not tested), UNKNOWN. A feature is advertised only after the implementation is complete and the relevant CTS groups
pass. The full CTS is run once at the end.

## 1. State now (FACT, 2026-12-11)

- Board (2026-12-12): kernel `6.6.98-vendor-sun60iw2 #20`, `a733-powervr-modules 1.2.2` (kernel patches 0001-0003), `a733-mesa-open a733.24` = series `packages/mesa/0001-0072`
  (`SERIES.md`), library md5 `a946903dfea93af3c652fe01b4b5d874`, built from the clean worktree `mesa-a18` branch `pkg/a733.24-wip` (no `PVR_*` test strings). Installed with
  `apt install` from a Terminal tab (the owner types the sudo password), reboot by `sysrq`. Owner saw the picture from boot to GDM. `verify-a733.sh` run as root: 0 failures
  (run without root it reports 3 false FAIL: SPI and `runuser` need root). `xtest-xorg-zink.sh`: glxgears 59.86 FPS, 0 SIGSEGV, GDM restored. `Job timeout` lines remain (item A1).
  Validated on the exact library before installing: `tessellation.*`, `clipping.*`, `api.smoke.*`, `robustness2 vertex_attribute_fetch null_descriptor` = 548 Pass, 926 NotSupported,
  0 Fail/CRASH/HANG; the A4 group (30 356 cases, run `a4full24` of 2026-12-12) = 10 728 Pass, 19 628 NotSupported, 0 Fail, 0 CRASH, 0 HANG, and the per-draw null binding removes
  the 35% vertex fetch cost (133.7 Mvert/s with `nullDescriptor` on and off).
  Since a733.22: A4 `nullDescriptor` queries and null vertex buffers (0068-0070), tessellation compile time (0071-0072; 13.5 s to 0.52 s for the slow case).
- The driver reports Vulkan 1.2.363, 114+ device extensions, one queue family (graphics + compute + transfer). Not conformant: the full CTS has not been run.
- Advertised and validated since a733.21: `pipelineStatisticsQuery` (CTS 6 100 Pass, 0 Fail) and `tessellationShader` (CTS `tessellation.*` 0 Fail; the 774 NotSupported need
  `geometryShader` or `multiViewport`). Earlier: `vertexPipelineStoresAndAtomics`, `variablePointers*`, `robustImageAccess`, `maintenance6`, transform feedback queries,
  primitives generated query (evidence log E1-E10).
- Source trees: `mesa` (branch `a733-on-fork`) has ONE uncommitted local gate, `PVR_TEST_SMALL_TYPES` (never commit or package it); `mesa-tess` (branch `tess-m5`) and
  `mesa-a18` (branch `pkg/a733.24-wip`) have no gates. The repository `main` is pushed to `origin`.
- Applications: Terraria (Vulkan direct), Stardew (wined3d/Zink) and Luanti run; Stremio plays. Game speed has not been measured since 2026-11-27 (P12).

## 2. Ranked queue

Ranking rule (owner memory "prioritize by cascade"): shared roots first, then the largest blocks of CTS cases, then isolated items. Every item is mine to do unless a row says
"owner". Method per item: `CLAUDE.md` section 3 (contract, hardware documents, code path, other drivers, hypothesis marked INFERENCE, smallest experiment, then the CTS, image proof
against an independent reference for anything that draws).

### A. Defects on features the driver ALREADY advertises (they block a conformance claim at any version)

| # | Item | Evidence / size | Next action |
|---|---|---|---|
| A1 | GPU jobs that hang until the 500 ms job timeout, and `FW context reset` (`reason=1 dm=3`) when the process ends (section 3) | in the user session every package a733.15-.21 shows ~41 `Job timeout` per `glxgears` run and 19 of 84 runs reset; the reset address is the region-headers buffer of a freshly created render target dataset | cause UNKNOWN. Next: find why the 3D job does not finish (first frame of a new dataset); bisect a733.15-.21 in bare Xorg (the only path where a difference showed); test the older kernel module (needs board reinstall and reboot: ask first). Also decides the package gate |
| A2 | `info.device_extension_dependencies` Fail: `VK_KHR_swapchain_maintenance1` advertised, `VK_KHR_surface_maintenance1` not in the instance list although `pvr_instance.c:46` sets it | CTS `info.*` on a733.20 (also at 1.2) | read the common WSI gating (`PVR_USE_WSI_PLATFORM`, loader view); small, independent. Started 2026-12-11: grep shows only `pvr_instance.c:46` and `pvr_physical_device.c:187-188` | **2026-12-11 diagnosis (FACT):** the driver DOES list `VK_KHR_surface_maintenance1` (queried through `vk_icdGetInstanceProcAddr` with ctypes, no loader); the Debian trixie loader 1.4.309 on the board only knows the `EXT` name and drops the `KHR` one, so the CTS sees the device extension without its instance dependency. Not a driver defect. Open decision: keep advertising (correct with a newer loader) or test with a newer loader built from source. **2026-12-11 PROVEN: with the loader 1.4.341 (`libvulkan1_1.4.341.0-1_arm64.deb` from the local Armbian apt cache, extracted to `~/ld341` on the board, selected with `LD_LIBRARY_PATH`, system loader untouched) the case is Pass and `vulkaninfo` lists `VK_KHR_surface_maintenance1`. CLOSED as a driver item: the Debian trixie loader 1.4.309 is the only cause. Needs a loader newer than 1.4.309 for a clean CTS run; record it in any conformance run description.**
| A3 | P7 `maxInlineUniformTotalSize` reports 0 (minimum 256) | `api.info.vulkan1p3_limits_validation.max_inline_uniform_total_size` Fail | find where the limit is filled (`pvr_physical_device.c`, descriptor set code); small, independent | **2026-12-11: DONE. `mesa-tess` 40e55a02f25 / package branch `pkg/a733.22` 95e725442ce (`maxInlineUniformTotalSize` = 4 sets x 4 blocks x 256 B = 4096). Board a733.22 (lib md5 4d86c46a…; installed and rebooted, owner confirmed the TV picture, `verify-a733.sh` 0 failures, `xtest-xorg-zink.sh` Xorg alive, glxgears 59.9 FPS, 0 SIGSEGV, no FW reset line): CTS `api.info.vulkan1p3_limits_validation.max_inline_uniform_total_size` = Pass (needs `MESA_VK_VERSION_OVERRIDE=1.3`; the native version is 1.2 until B1).**
| A4 | `nullDescriptor` is advertised (`pvr_physical_device.c:430`) but `robustness.robustness2.*null_descriptor*` fails: 1 944 Fail + 36 CRASH (`sampled_image` in vertex, fragment and compute; `vertex_attribute_fetch` in vertex) | run `t4b`, reproduced alone with the installed library and no gate | cause not investigated; minimal case first. Largest block of real Fails | **2026-12-11 FIXED in source, NOT yet packaged (needs the regression and the Zink cost check below).** Two independent causes, both FACT: (1) `sampled_image` (1 944 Fail): for a null view the driver writes a valid non-zero 1x1 texture state (so sampling needs no run-time test), but the null-descriptor test only matches all-zero dwords, so `textureSize` returned 1x1; measured with a minimal compute program (`mesa-rebase/nulltest`). Fix: bit 9 of `pck_info` marks the null state; `textureSize`/`textureQueryLevels`/`textureSamples`/`textureQueryLod` return 0 when set. (2) `vertex_attribute_fetch` (36 CRASH): `CmdBindVertexBuffers2` dereferenced a NULL buffer. Fix: null buffer = range 0, the vertex fetch PDS is generated in the bounded mode when `nullDescriptor` is enabled, the three PDS entry handlers accept a null buffer. Branch `pkg/a733.23` (mesa-a18) commits 210afe957a0 and 70b86502393. Result with library md5 2eb06523…: the whole `robustness.robustness2.*null_descriptor*` group, 30 356 cases = 10 728 Pass, 19 628 NotSupported, 0 Fail, 0 CRASH, 0 HANG (before: 8 748 / 19 628 / 1 944 / 36). OPEN before packaging: (a) regression run of other groups, (b) cost of the bounded vertex fetch: MEASURED worst case 35% fewer vertices/s when `nullDescriptor` is enabled (133.7 -> 86.7 Mvert/s, evidence E13); no change when it is off; real-application effect not measured; OWNER DECISION whether to accept it or to look for a cheaper design (a null binding selected per draw instead of a bounded program for every pipeline), (c) port to `mesa-tess` (tess-m5).
| A5 | Depth/stencil and blend defects: 20 `dynamic_rendering...ignore_ds_aspect.{d24_unorm_s8_uint,d32_sfloat_s8_uint}`, 8 `depth_stencil_resolve.samples_{2,4}.d32_sfloat_s8_uint`, 5 `low_resolution_z.blend.color_masked_after_color_depth`, 4 `draw.renderpass.depth_bias_*_{line,point}` (also fails for plain `triangle_list`) | runs `t4c`, `t4b`; control with the installed library | one minimal case each (P10-F, P22) |
| A6 | `renderpass1...multisample_resolve.resolve_into_3d_image.render_pass_resolve_{3_1_1_0,4_2_4_2,8_7_1_0}`: wrong result; two of them reset the firmware repeatedly | run `t4c` | belongs with A1 and P10-H; minimal case first |
| A7 | P10 correctness list: A 64-bit subgroup arithmetic (5 `i64/u64` HANG), B attachment without location, C transform feedback with primitive restart (fixed for the dynamic-topology cases; re-check the rest), D shared binary semaphore (`synchronization2.signal_order.shared_binary_semaphore.*`), E queries (inheritedQueries and multi-subpass statistics queries below), F depth/fragment ops (= A5), G intermittent timestamp (`timestamp.basic_compute_tests.*_out_of_render_pass*` DEVICE_LOST once), H long-run crashes (`offscreen_viewport.x_off_screen_positive_y_on_screen`, `texturesamples.usampler2dms_fragment`, `texture.mipmap.cubemap.projected.nearest_nearest_linear_clamp`, `depth_bias` constant, `multiview.*`, `remaining_array_layers`, `memory.binding.regular`, `graphicsfuzz.*`) | 2026-12-06 inventory; re-measure on a733.21 before working each | one minimal program each; do not group crashes under one cause without evidence |
| A8 | P11 WSI assertion, power-of-two and STRIDE image layouts | cause unknown | minimal program first |
| A9 | `robustness.buffer_access.*out_of_alloc` (9 cases): buffers are bound with page alignment, so the test cannot reach past the allocation | not a missing feature, a design property | owner to decide |

### B. Roots that unblock many features

| # | Item | Why it ranks here | Next action |
|---|---|---|---|
| B1 | P9-B `vulkanMemoryModel` and `vulkanMemoryModelDeviceScope` (P16 report Vulkan 1.3) | the only mandatory 1.3 features missing (`info.device_mandatory_features` at the 1.3 override); DXVK needs 1.3 | `nir_lower_memory_model`; compare v3dv, PanVK, Turnip; then check the rest of the 1.3 list with `MESA_VK_VERSION_OVERRIDE=1.3` |
| B2 | P9-E `geometryShader` (M0-M5, design in section 4) | largest single block: about 11 054 statistics-query cases, about 97% of the 139 309 primitives-generated cases, 774 tessellation cases, 5 645 `transformFeedbackRasterizationStreamSelect`, 2 927 + other groups | G0 FIRST (new 2026-12-11): the vendor performance guide says Series 6/6XT/7XE/8XE cores have geometry shaders in hardware (section 6); read `vdm.xml` `gs_enable`, `ppp.xml` `TESSELLATED_OBJECT_WITH_GS`, the ISA `UVSW`, then a smallest board experiment, before choosing between hardware and the compute lowering. G0 RESULT 2026-12-12 (E16, E17): the VDM GS block (four dwords) and the `uvsw` emit/cut operations are decoded from the closed UMD and match our ISA; the vendor runs geometry AND its fixed-function tessellation through this GS stage in one kick; open unknown: how the GS task receives its input vertices (E17). DECISION 2026-12-12 (evidence, not preference): the compute lowering (M0-M5) stays the primary path because the native GS has four open unknowns that only board experiments can answer, each with a risk of hanging the GPU: (1) how the GS task receives its input vertices, (2) the PDS program of the GS, (3) PCO code generation for a GS stage (the ops `uvsw.cut`/`uvsw.emit.cut` and the NIR lowering of `emit_vertex`/`end_primitive`), (4) the meaning of the bit ranges of dword 3 of the GS block (E16). The native path stays documented as a later optimisation. M0: compile the GS kernels of `geometry.cl` through the PCO OpenCL path and add the missing system values; then M1-M5 with image proof |
| B3 | P1 small types: finish `shaderInt8/16`, `storageBuffer8/16BitAccess`, `shaderFloat16` (separate front) | compiler part is series 0028; only the feature gate is local; CTS sample 4 075 Pass, 0 Fail with the gate | run the listed groups (`spirv_assembly` 8/16 bit, `shader_int16/int8`, `storage_buffer`, `shader_float16`, `zero_initialize_workgroup_memory`), remove the gate, advertise | **2026-12-13 update:** advertised by series 0078; native `f16sop` is patch 0079 (off, `PVR_F16SOP=1`; CTS float16 7066 Pass, 0 Fail). The 114 `float16.arithmetic_*_frag` timeouts are the scalar group only (65 536 fragments x 1024 loop iterations, jobs of 1-1.5 s; the kernel handler does not abort a job); they do not depend on float16 (same count with `f16sop`; A1 shows timeouts without float16): see `docs/vendor-reference/small-types/README.md`, same-day section.

### C. Extensions and features, by size of the CTS block

| # | Item | Size | Notes |
|---|---|---|---|
| C1 | P19 `VK_EXT_shader_object` (the 243 853-case group), `VK_EXT_graphics_pipeline_library` (15 778), `shader_module_identifier` (304), `pipeline_library`, `pipeline_robustness` | very large | not exposed; it is how the driver splits compile and link of pipelines; independent of the hardware |
| C2 | P2 `VK_EXT_legacy_vertex_attributes` | about 4 080 | extend the vertex input path |
| C3 | P23 `longVector` | 2 286 | not investigated |
| C4 | `VK_NV_raw_access_chains` 2 800, `VK_KHR_shader_untyped_pointers` 528 (P24), `shader64BitIndexing` 159, `VK_EXT_shader_image_atomic_int64` 198, storage texel buffer formats (A2B10G10R10 and others) | medium | found by the P3 sweep |
| C5 | P4 compute-only queue family | about 1 332 | DDK has an independent compute context (`RGXFWIF_FWCOMPUTECTX`, DM_CDM); check winsys and kernel |
| C6 | `inheritedQueries` (1 616 statistics cases), statistics query that spans several subpasses (finished after the first render job), VS invocations = logical count (INFERENCE) | medium | follow-ups of `pipelineStatisticsQuery` |
| C7 | P20 `VK_EXT_conditional_rendering` (1 030 in the P3 slices; the compute passes of a tessellated draw must be skipped too), sampler minmax, protectedMemory, `shaderFloat64` (362; soft lowering), sparse features, most `extendedDynamicState3*` | medium | none is a proven hardware limit (evidence log E9) |
| C8 | P5 `memory_priority`, `draw_indirect_count`, `multi_draw`, `maintenance8/9/10` (maintenance9: 2 436) | small each | in that order; do not enable an extension because another driver enables it cheaply; the `DRAW_ID_BASE` PDS constant of P15 is reusable |
| C9 | P8 BC1-BC7 render black (`textureCompressionBC` off) | n/a | compare against the working ETC2 state; each format separately |
| C10 | P9-C `robustBufferAccess2` / `robustImageAccess2`; P9-D `descriptorIndexing` (off on purpose until complete) | n/a | `nir_lower_robust_access`; compare RADV, ANV, NVK, Turnip |
| C11 | P18 `depthBounds` (174), `depth_range_unrestricted`, `depth_clamp_control`, `depth_clip_control` | small | no hardware document found yet |
| C12 | P21 formats: blending on some formats (179), `D16_UNORM_S8_UINT` (32), 3-component 16-bit vertex formats (17) | small | check against the documents before any hardware claim |
| C13 | P22 runtime defects: first pipeline compile is synchronous, `rmmod powervr` hangs, transfer jobs carry no timestamp slots, `polygonModePointSize`, `FRONT_AND_BACK` | small | inventory section 5 |
| C14 | `meshShader` (16 cases), P25 `VK_KHR_variable_pointers` (1) | tiny | not investigated |

### D. Not conformance, still open

| # | Item | Next action |
|---|---|---|
| D1 | P12 game performance (Terraria world pass, blend/fill rate) | measure first; nothing has been measured since 2026-11-27 |
| D2 | P13 reproducible Cedar image (the build script copies `vendor/` and `tools/` from a running board) | clean build |
| D3 | P14 port the patches to official Mesa (`mesa-official`, branch `a733-on-official`) | after P1; PDS programs moved to `pdsc`, `args.buffer[...]`; port the P15 PDS entries and tessellation too |
| D4 | P15 root cause (ISP/TA face culling in LINE/POINT) | workaround DONE and installed (series 0026); cause UNKNOWN; the parked date (2026-12-09) has passed, so the deep diagnosis may resume (`docs/gpu-polygon-mode-culling.md`) |
| D5 | Armbian PR #11740 open (review by EvilOlaf); Imagination forum: Q1 posted 2026-12-06 with no answer after days; owner decision 2026-12-12: the forum is NOT a channel for solutions. Q2-Q15 in `notes/FORUM-QUESTIONS-DRAFT.md` are now an inventory of unknowns to be found by our own work (firmware disassembly, closed-UMD capture with `closed-probe/spy.so`, register/ISA XML and DDK reading, minimal hardware probes) | wait only for the Armbian maintainers; everything else is ours |
| D6 | Tessellation limits that remain by design (`docs/gpu-tessellation-limitations.md`): a draw above about 3/4 of the free memory fails with a message (no windowing), the prefix sum is serial, the application sees a failed submit as device lost | optional, none blocks conformance |

## 3. A1 in detail: GPU jobs that hang and `FW context reset` (measured 2026-12-11, OPEN, cause UNKNOWN)

Primary data, all on the board with the same `glxgears` and the kernel and module of the day (module 1.2.2):
- User session (Mutter + Xwayland), 6 s per run, 12 runs per package, interleaved (`~/diag/sweep.sh`): every package from a733.15 to a733.21 gives 40.6-41.8 kernel
  `Job timeout` lines per run, and 19 of 84 runs have a `FW context reset` (a733.15: 4, .16: 2, .17: 4, .18: 2, .19: 2, .20: 1, .21: 4). No package is clean in this path.
- Per run, the glxgears jobs of its first frames do not finish; the scheduler timeout repeats every 0.5 s until the process is killed, and the reset (`reason=1 dm=3`, 3D lockup)
  appears when the process is killed. The driver submits only 22-28 job groups in 6 s (gaps of 1.0, 1.5, 2.1 s = multiples of the timeout).
- With a driver log of every buffer and job (patch kept in `/srv/OrangePi4Pro/mesa-rebase/diag/pvr-diag-2026-12-11.patch`, never committed): in 3 of 3 captured resets the
  `fault_addr` is the start of the region-headers array of one `rt_data` of a render target dataset created from scratch (`pool_hit=0`, 300x300, region headers 896 bytes
  per `rt_data` inside a 4096-byte buffer, sized correctly). It is not the fragment-counter buffer of `pipelineStatisticsQuery` nor a poly-params buffer.
- Bare Xorg (`xtest-xorg-zink.sh`, which clears dmesg first and greps resets after the client): older packages gave 0 resets in the runs recorded in the session
  transcripts (a733.16, .19, .20). Today, 4 interleaved runs each: a733.21 `Job timeout` 10, 3, 5, 5, 1 reset, 58.5-59.0 FPS; a733.15 `Job timeout` 2, 0, 2, 2, 0 resets,
  59.7-59.9 FPS. An earlier A/B of a733.21 against a733.20 (3 runs each) showed equal FPS and one reset.
- UNKNOWN: why the 3D job locks up on the region headers; whether a733.21 is worse than a733.15-.20 in bare Xorg (4 runs per package is too few; the in-session sweep shows no
  difference); the older kernel module was not tested. The `Job timeout` message alone only means a job ran longer than 500 ms (P6 fixed the lost fence).
- Consequence: the package gate "0 resets in `xtest`" cannot be met by any package until A1 is solved; `verify-a733.sh` and the journal check before the client only prove a quiet desktop.
- Lesson recorded: the resets seen earlier ("0 FW resets") were checked at boot or by the `xtest` script in bare Xorg, never in the user session.

## 3b. Compile time of large tessellation shaders (2026-12-12, E18) — FIXED, not yet packaged

FACT: the CTS cases `tessellation.user_defined_io.*.vertex_io_array_size_*` took 13.5 s of CPU each in the PCO compiler. Cause: a workaround of 2026-12-11 (e05421e788a) lowered every indirect `gl_in[]` access of the evaluation shader to if/else trees (NIR instructions 567 -> 4 343, then 34 761 after `poly_nir_lower_tes`). Reverting it alone gave 0.53 s. Real defect behind the workaround: `nir_lower_io.c` `get_io_offset` computes the offset of a compact array (`gl_ClipDistance`) correctly only for a constant index; the caller must lower the indirect dereferences of compact variables first. Fix (mesa-tess): lower only the compact input variables (`nir_lower_indirect_var_derefs_to_if_else_trees` with a set of them). Result on the board: slow case 0.52 s; `clipping.*dynamic_index.vert_tess*` 32 Pass / 0 Fail (32 NotSupported, unchanged); `dEQP-VK.tessellation.*` 340 Pass / 774 NotSupported, identical to the 2026-12-10 baseline, run time 65 s (was 310 s). Also two quadratic PCO passes made linear (`pco_shrink_vecs`, `pco_opt_comp_only_vecs`). Not yet in the installed package.

## 3c. Audit of the packaged commits for symptom patches (2026-12-12)

Why: the tessellation `gl_in[]` workaround (series 0055, replaced by 0072) made the CTS pass while multiplying the shader by 60 and hiding the real defect. Method: read the message of each of the 72 commits of `pkg/a733.24-wip` and check (1) is the cause stated with evidence, (2) was the real defect found, (3) was the cost measured. Limit: this reads messages, not every diff; the first commit (`8232dfced32`, stage A) is one bulk change and was not audited line by line.

Most commits state a cause with evidence (merged tessellation mode, winding, the three transform feedback causes, RA vector spill, `depthClamp` found by comparing the vendor control stream, the `nir_lower_robust_access` contract). The ones that fall short:

| Series | Commit | Problem | Action |
|---|---|---|---|
| 0055 | tessellation evaluation inputs without indirect array indexing | symptom patch; 60x shader size | DONE: replaced by 0072 (compact variables only) |
| 0026 | draw polygon mode LINE and POINT with the kept face clockwise exactly | works around the P15 behaviour whose cause is still UNKNOWN (parked until 2026-12-09 resume); heavy mechanism (compute rewrite of indices, up to 256 MiB scratch); cost not measured | measure the cost on a line-mode scene; keep it marked as a workaround until P15 is resolved |
| 0036 | fix tessellation chain (64-bit sysvals, host index buffer) | "the indirect indexed draw does not handle a large first index" is worked around with a host-allocated index buffer, the limitation was not investigated | find why the indirect indexed draw fails with a large first index |
| 0038, 0039 | do not merge robust UBO/SSBO accesses; never merge robust SSBO stores | cause is sound (contract of `nir_lower_robust_access`); cost of no store merging under `robustBufferAccess` not measured | measure on a store-heavy shader |
| 0008 | implement depthClamp by clamping the fragment depth | cause sound (vendor control stream); depth written from the fragment shader normally disables early depth test; cost not measured | measure with depthClamp on and off |
| 0021 | return zero for out-of-range image accesses | cause sound; run-time bounds checks on every fetch and image atomic; cost not measured | measure with `robustImageAccess` on and off |

Measured costs (2026-12-12, board a733.24, `packages/gpu-tools/costbench`, feature off against on in the same driver, minimum of 4 runs, 3 interleaved rounds):

| Series | Test | Off | On | Verdict |
|---|---|---|---|---|
| 0008 depthClamp | 41 overlapping 512x512 layers, front to back, heavy fragment shader, depth test | 18.8 ms | **741.9 ms (39x)** | FACT: 18.1 ms per layer = every hidden layer is shaded; the shader depth write disables early depth rejection. Real defect, see below |
| 0021 robustImageAccess | 64 imageLoad per invocation, 4096x64 invocations x20 | 4443 ms | 4509 ms (+1.5%) | within noise: accepted |
| 0038/0039 robustBufferAccess | 16 rounds of 4 vec4 loads and 4 stores per invocation | 2448 ms | 2371 ms (-3%) | within noise: accepted (that the checks are active is shown by the passing CTS robustness groups, not by this test) |
| 0026 polygon mode LINE + cull front (kept clockwise) | 262 144 clockwise triangles x20 | fill 315 ms, line without cull 498 ms | line + cull front 812 ms non indexed (2.7x fill), 394 ms indexed (1.3x fill) | cost bounded to polygon mode LINE/POINT with culling; ODD: the non indexed path (PDS reverses the vertex index) is twice as slow as the indexed one (compute rewrite): investigate |

0008 DIAGNOSIS (2026-12-12, FACT unless marked). What the hardware offers for depth clamp: (1) `TA_STATE_PPP_CTRL.clip_mode = FRONT_REAR_DEPTH` ("perform front and rear clipping and generate depth clamped primitive", `ppp.xml`); (2) `TA_OUTPUT_SEL.isp_position_depth_clamp_z` ("the Z value written into the ISP vertex data is depth clamped"). The driver used neither: with `depthClamp` it programs `NO_FRONT_OR_REAR` and clamps in the fragment shader through ISP depth feedback (0008). Experiments on the board (temporary env switches, reverted), each with the shader clamp removed: both mechanisms keep early depth rejection (costbench `dc`: 742 ms -> 19 ms, the same as depthClamp off) and give exactly the same CTS status as the shader path on the 1 237 `*depth_clamp*`/`*depth_clip*` cases, including every `depth_bias_clamp_input_*` case. But both saturate the window-space depth to a FIXED [0,1]: viewport minDepth 0.25, maxDepth 0.75 and z = 2.0 stores 1.0000 with either mechanism, 0.7500 with the shader (Vulkan requires clamping to the viewport range). Root cause of the cost: the clamp to [minDepth,maxDepth] needs a per-fragment min/max that the ISP does not offer, so the shader writes depth and the early depth test is off. Conclusion: for a viewport range of exactly [0,1] (the common case) `FRONT_REAR_DEPTH` is conformant and free; the shader path is needed only when the range differs. Implementation (not done): two fragment shader variants chosen at draw time by the range of the viewport (dynamic state) plus the clip mode; `isp_position_depth_clamp_z` is not needed. Not tested: whether the vendor driver does the same (the vendor Vulkan library advertises `depthClamp`, so the oracle exists: see the vendor run below).

VENDOR ORACLE (2026-12-12, board booted with `pvrsrvkm`, vendor Vulkan 24.2, Vulkan 1.3.277; same tests, `a733-gpu-select vendor`, back to open afterwards; results `closed-probe/results` is not used, the run is on the board in `~/ctsrun/vprobe`):
- 0008: with viewport [0.25, 0.75] and z = 2.0 the vendor stores 0.7500 (correct, as our shader path). Its `depthClamp` cost is also large: 25.3 ms off, 398 ms on (16x; ours 18.8 ms and 742 ms, 39x). FACT: the vendor loses early depth rejection too, so the shader depth write of 0008 is the same design as the vendor's; the cost is a property of this hardware, not a defect of ours. The two unused hardware mechanisms would beat the vendor in the [0,1] case.
- 0026: the vendor does NOT support polygon mode LINE/POINT: `vkCreateDevice` with `fillModeNonSolid` returns `VK_ERROR_FEATURE_NOT_PRESENT` (the feature string exists in `libVK_IMG.so`), and the 25 `rasterization.culling` line/point cases are NotSupported. So there is no oracle for 0026. The cause of the leak is UNKNOWN (no public documentation, no vendor implementation); what exists is the measured knob matrix of `gpu-polygon-mode-culling.md`: the PPP cull mode has no effect on LINE_FILLED objects in the front word, and `bfcull1_disable` removes the leak together with the correctly kept triangle. The workaround 0026 stays as a documented workaround, not a diagnosis.
- Same `depth_clamp`/`depth_clip` glob (1 237 cases): vendor 194 Pass, ours 80 Pass, and we pass nothing that the vendor fails. The 114 differences are 15 CRASH of ours plus 99 NotSupported of ours: `VK_EXT_depth_clip_control` (60 cases in `pipeline.monolithic.depth.depth_clip_control.*`), `extendedDynamicState3DepthClipEnable` (23) and `extendedDynamicState3DepthClampEnable` (16). These are features the vendor advertises and we do not (implementation tasks; the driver already reads the dynamic depth clamp/clip state in `pvr_arch_cmd_buffer.c`).
- `gl_FragDepth` crash: FIXED (patch 0073, root cause measured). The 15 `dEQP-VK.glsl.builtin_var.fragdepth.*_no_depth_clamp` CRASH (also in a733.23 and since 2026-12-11) are a segmentation fault in `nir_serialize` (`write_cf_list`, called from `pvr_shader_cache_key`) on a dangling ALU source. Bisected with `gdb` by serializing the shader at the entry of each pass: it is valid at the entry of `nir_opt_sink` and unreadable at the entry of the next pass. Cause: `pco_nir_lower_stats_fs` (fragment shader invocations of pipeline statistics queries, 2026-12-11) inserts an `if` but returned `nir_metadata_control_flow` as preserved, so block indices and dominance were stale for `nir_opt_sink` (only shaders that write memory trigger it). Return `nir_metadata_none`: the same case goes from SIGSEGV to Pass; the `fragdepth` group is 27 Pass and 18 NotSupported, the same as the vendor. The mechanism inside `nir_opt_sink` was not traced (INFERENCE: it uses the stale dominance to pick the target block); the same contract was missing in `pco_lower_sw_vs` (if/return added without invalidating the metadata, no crash seen), fixed too. Not caused by this change and failing the same way before it: `draw.renderpass.depth_bias.*_line` and `*_point` (4 cases, polygon mode LINE/POINT, belongs to 0026).

Rule recorded in the agent memory: a fix that only makes the failing test pass is not a fix; state the cause, then compare shader size and compile time or run time.

## 4. B2 geometryShader: analysis of 2026-12-10 (before any code)

- Current state (FACT): `geometryShader = false` (`pvr_physical_device.c`); pipeline creation hits `UNREACHABLE("Unsupported stage.")` for the geometry stage
  (`pvr_arch_pipeline.c`). Hardware (FACT, DDK 1.18 BVNC list): `GS_RTA_SUPPORT` and `VDM_DRAWINDIRECT` exist; there is no geometry shader FEATURE FLAG in the Rogue
  configs (geometry shaders are not an optional feature there). UPDATE 2026-12-11: the vendor performance guide says Series 6, 6XT, 7XE and 8XE cores have geometry shaders
  in hardware (tessellation emulated), and `vdm.xml` has `gs_enable`; so the premise "the stage is a lowering to compute, like tessellation" is NOT established for geometry. Step G0 of B2 checks the
  hardware path first.
- Contract: per input primitive (point, line, triangle, lines/triangles with adjacency; `invocations` up to 32 per primitive), the shader emits up to
  `max_vertices` vertices in 1 to 4 streams (`EmitVertex`, `EndPrimitive`), output topology points, line strip or triangle strip; `gl_PrimitiveID`,
  `gl_InvocationID`, `gl_Layer`, `gl_ViewportIndex` (see the multiViewport note below) are outputs; transform feedback and the geometry statistics queries
  observe it. Output order must follow input order.
- Reference (FACT, local tree): `src/poly/nir/poly_nir_lower_gs.c` (1 504 lines) splits the shader into four programs, as `hk_shader.c:1373` shows:
  the main GS (compute, one thread per input primitive and instance, writes vertices to a heap and strips to an index buffer), the count GS (only for
  transform feedback and queries), the pre-GS (one thread: xfb offsets and query counters) and the rasterization shader (a hardware vertex shader that reads
  the vertex written by the GS, selected by the index buffer). The vertex shader before it runs as compute writing a buffer (`poly_nir_lower_vs_before_gs`),
  the same mechanism `pco_nir_sw_vs.c` already has for tessellation. Dispatch order (`hk_launch_gs_prerast`): VS compute, [count, prefix sum, pre-GS],
  GS compute, then an indexed draw (shape `POLY_GS_SHAPE_DYNAMIC_INDEXED`, 4-byte indices, or the static shapes without an index buffer).
- What the PCO driver already has (FACT): `poly` is built for Imagination (M0 of tessellation); the sw VS (`pco_nir_sw_vs.c`); compute passes before a render
  (`pvr_arch_add_precompute_pass`, `pvr_arch_tess.c`), indirect indexed draws, windows of reserved memory sized at submit (series 0047), a threaded submit.
  What it lacks (FACT): the system values of the GS lowering (`load_geometry_param_buffer_poly`, `load_input_topology_poly`, `load_stat_query_address_poly`;
  `pco_trans_nir.c:2928` handles only the vertex and tess parameter buffers), the library functions of `geometry.cl` in the PCO OpenCL library (`usclib` has
  only `tess.cl`), the GS stage in the pipeline (`pvr_arch_pipeline.c`), and the command buffer plumbing (stage mask, state, draw dispatch).
- multiViewport (FACT, evidence log E5): closed, PPP takes one viewport transform. A GS that writes `gl_ViewportIndex` therefore cannot be honoured
  for indices above 0; `gl_Layer` is a separate matter (`GS_RTA_SUPPORT`, to be checked). The CTS cases that need `multiViewport` stay NotSupported.
- Milestones (same discipline as tessellation; image proof against an independent reference at every step):
  M0 compile the GS kernels of `geometry.cl` (`poly_pre_gs`, setup indirect, prefix sum) through the PCO OpenCL path and add the missing system values;
  M1 one GS that copies a triangle (points, lines, triangles in; triangle strip out), direct non-indexed draw, compared with lavapipe;
  M2 `EndPrimitive`, `max_vertices` above the input, `invocations`, instancing, `gl_PrimitiveID`, indexed and restart draws;
  M3 adjacency topologies and `gl_Layer`; M4 indirect draws, transform feedback and the GS queries (count GS, prefix sum, pre-GS);
  M5 CTS `geometry.*` and the cases of other groups that need the stage (`tessellation` with GS, `clipping`), then advertise `geometryShader`.
- Next action: M0.

## 5. Feature flags that are false, and why (code `pvr_physical_device.c`, checked 2026-12-11)

| Flags | Disposition | Item |
|---|---|---|
| `multiViewport`, `shaderOutputViewportIndex` | CLOSED, see section 6. `shaderOutputLayer`: not investigated separately (the DDK lists `GS_RTA_SUPPORT`; UNKNOWN) | P9-A |
| `geometryShader`, `multiviewGeometryShader`, `shaderTessellationAndGeometryPointSize` (optional even with tessellation) | not implemented yet; analysis and milestones in section 4, no code | B2 |
| `multiviewTessellationShader` | optional; not implemented | C14 |
| `shaderInt16`, `shaderInt8`, `storageBuffer16/8BitAccess`, `uniformAndStorageBuffer16/8BitAccess`, `storagePushConstant16/8`, `storageInputOutput16`, `shaderFloat16` | partial behind `PVR_TEST_SMALL_TYPES`; Float16 is a separate front | B3 |
| `descriptorIndexing` and the `*NonUniformIndexing`, `*UpdateAfterBind` members | off on purpose until complete | C10 |
| `vulkanMemoryModel*` | not implemented yet (`nir_lower_memory_model`) | B1 |
| `robustBufferAccess2`, `robustImageAccess2` | not implemented yet | C10 |
| `textureCompressionBC` | BC1-BC7 render black; cause not found | C9 |
| `depthBounds` | not implemented; no hardware document found | C11 |
| `drawIndirectCount` | not implemented yet | C8 |
| `shaderBufferInt64Atomics`, `shaderSharedInt64Atomics`, `shaderFloat64`, `shaderFmaFloat16/64` | not investigated | A7-A, C7 |
| `inheritedQueries` | not implemented | C6 |
| `sparse*`, `protectedMemory`, `variableMultisampleRate`, `shaderStorageImageMultisample`, `shaderResource*`, `samplerFilterMinmax` | not investigated | C7 |
| other `extendedDynamicState3*` members | not investigated | C7 |

Advertised since the last list: `tessellationShader`, `extendedDynamicState2PatchControlPoints`, `extendedDynamicState3TessellationDomainOrigin` (series 0053, 0066),
`pipelineStatisticsQuery`, `transformFeedbackQueries`, `primitivesGeneratedQuery`, `vertexPipelineStoresAndAtomics`, `variablePointers*`.

## 6. Decisions taken and investigations closed (do not reopen without new evidence)

| Item | Decision / result | Evidence |
|---|---|---|
| `multiViewport` (P9-A) | CLOSED, not implemented: the PPP accepts one viewport transform; with 2 or more viewports the TA draws nothing (3 rounds, a 64-combination factorial, sweeps of the viewport words); the vendor Vulkan reports false; the DDK and firmware have no viewport feature. `PVR_MAX_VIEWPORTS` stays 1. Only untested lead: ISP object type `VIEWPORT_OBJECT` in `ppp.xml`. Marked in the code by series 0050 | E5; `packages/gpu-tools/multiviewport/` |
| Hardware tessellator (B4, investigated 2026-12-11) | NO usable hardware tessellator on this core class; tessellation stays a lowering to compute. FACT (vendor performance guide, `imgtec-docs/performance-guides/graphics-recommendations/.../geometry-shaders-and-tessellation-shaders.html`): Series 6XE has neither stage; Series 6, 6XT, 7XE and 8XE have geometry shaders in hardware and run tessellation "through software emulation"; only Series 7XT and 8XT have hardware tessellation. FACT (DDK 1.18): `RGX_FEATURE_TESSELLATION` is defined in 11 of 11 Volcanic configs and 0 of 33 Rogue configs (including every other BXM `36.V.*`), while `GS_RTA_SUPPORT` is in 32 of 33 Rogue; `kmd_stream.xml` gates a command field on it. FACT: the vendor Vulkan reports `tessellationShader` false on this board; the open PCO ISA has no `TESSW`. The register definitions (`vdm.xml` `tess_enable`, `ppp.xml` `TESSELLATED_OBJECT_*`, the ISA reference `TESSW`) are common-family layouts. INFERENCE: BXM-4-64 belongs to the non-XT class (basis above; the guide predates the B-Series names, so the series mapping is not written anywhere). Not done: a board probe of `tess_enable`; it was judged not worth it because the vendor documents emulation for this class and the operands of `TESSW` are undocumented. So the compute lowering is the same kind of solution the vendor documents for these cores. This corrects both my earlier plain claim ("no hardware", given without a source) and my correction of it ("unknown") | E8; B2 for the geometry consequence |
| Polygon mode LINE/POINT culling (P15) | worked around (series 0026), cause inside the ISP/TA UNKNOWN; DONE and installed | E3, `gpu-polygon-mode-culling.md` |
| Job timeout leaves the fence unsignalled (P6) | FIXED in the kernel (`drm_sched_start(sched, true)`); the `Job timeout` message only means a job ran longer than 500 ms | E7 |
| `unknown FWCCB command 2abc006b` | `FWCCB_CMD_UPDATE_STATS`, the firmware reporting out-of-memory and store counters; harmless; one event per free-list growth step; accepted silently by the kernel patch 0003 | E7 |
| `vertexPipelineStoresAndAtomics` (P3) | was off only because upstream never turned it on; ON since 0038 | E6 |
| `descriptorIndexing` | off on purpose until complete | C10 |
| Free list limit and growth | limit = RAM/6 between 256 MiB and 1 GiB; growth 16 MiB (series 0048, 0049) | E7 |

## 7. How to work

- Board tests: always detached (`systemd-run --user --working-directory=<abs path>`), with absolute paths, watching `journalctl -k | grep "FW context reset"`. The board journal is
  volatile (current boot only): save the evidence in the same run. The test library is separate from the installed one (`~/tessm1/lib*/`, `~/oldlibs/lib15..21.so` with
  `icdNN.json`); the installed library has no gates. Tessellation test tools: `docs/gpu-tessellation-kit/`; CTS runs: `~/ctsrun/go_clean6.sh <name> <minutes> "<filter>"`.
- Root on the board: `ssh -t 192.168.15.12 'sudo bash ~/script.sh'` in a Terminal tab; the owner types the password. Name the exact tab.
- Firmware trace without rebuilding: `fw_trace_mask` in `/sys/kernel/debug/dri/1/pvr_params/` (`0x542` = MAIN, PM, SPM, HWR), read `/sys/kernel/debug/dri/1/pvr_fw/trace_0`
  (`mesa-rebase/fwtrace.sh`).
- Build flow of the Mesa package: `packages/build-scripts/mesa-cross/` (host tools, cross build of the full stack in docker `a733-mesa-build:trixie`), then
  `WORK_DIR=/srv/OrangePi4Pro BUILD_TAG=aNN REV=NN packages/build-scripts/build-a733-mesa-open-rebase-deb.sh`; modules:
  `MODULE_DIR=<dir with the 4 .ko and the firmware> VERSION=1.2.2 packages/powervr-kernel-module/build-a733-powervr-modules-deb.sh`. Backups of earlier packages:
  `/srv/OrangePi4Pro/packages/debs/` (a733.17-.21) and `recovery-binaries/`.
- Rules: contract, hardware documents, code path, other drivers, INFERENCE marked, smallest experiment; minimal Vulkan program before the CTS; one layer at a time; do not
  advertise early; record Pass, Fail, NotSupported, Crash, Timeout and Device Lost separately; before every test: commit, working tree, absolute library path in the ICD JSON,
  library hash, environment, kernel and module version; the driver is the only suspect; hardware claims need official documents (never "the hardware cannot", say "not implemented
  yet"); a Wi-Fi drop of the laptop is not a board hang.
- Package gate: install, reboot, graphical login on the TV (the owner confirms), `xtest-xorg-zink.sh`, `verify-a733.sh`. See A1 for why the "0 resets" part cannot pass today.
- Before ranking or recommending an item, read its section in this file and in the evidence log, not only its table row (on 2026-12-10 `multiViewport` was proposed as the next
  item after its closure had been recorded only in a paragraph of a section titled "not solved").
- Old results are not memory: check the primary data (transcripts, the script itself, the tool output) and the test path before using one as a baseline.

## 8. Lessons

- A test that reads a rendered image needs a barrier (`COLOR_ATTACHMENT_OUTPUT` to `TRANSFER`) before `vkCmdCopyImageToBuffer`; the implicit end-of-render-pass
  dependency does not order a later transfer read. The "blank tessellation scenes" were this missing barrier in the test program (copy before render with long
  compute kernels), not a driver or kernel defect; a CPU wait added as a workaround was removed. Check the test's own synchronisation before suspecting the driver's.
- A kernel timeout is a minimal-test candidate: a loop count sweep (`mesa-rebase/syncgap`) found the 500 ms boundary in three runs.

- A PDS program cannot chain a fetched value into the attribute DMAs (DMA results go to the USC), so any remap that
  needs data from memory before the vertex fetch needs a compute pass.
- The PDS `LIMM` immediate is 16 bits and sign extended; build 32-bit constants from values with bit 15 clear.
- The PDS 64-bit `MAD` accumulates into its destination: clear it before reuse.
- Subpass dependencies that are not framebuffer-local already force separate renders (`flush_on_dep`), so a
  compute pass placed before a render sees the writes of an earlier subpass.
- A test needs a case that can fail: the first indirect strip/fan tests passed on triangles with `x < 3` and hid a
  wrong constant; the 4-vertex quad with two triangles exposed it.
- An unbounded analysis script froze the 32 GB laptop (2026-12-09): it used `index_count` read from GPU memory as a loop bound, the value was the
  fill pattern `0xCAFE8000`, and the script tried to build a list of 1.1 billion triangles (26.5 GB; `journalctl -k -b -1` showed the `python3` process,
  not docker or ninja). Cap every size by the data really read and run ad-hoc analysis under `ulimit -v`.
- A hypothesis that did not show an effect alone is not a change to keep: the `usc_unified_size` edit stayed in the tree "because the result was
  validated with it". It was isolated afterwards from the primary source and by a test with the original value, and removed.
- When a precompiled kernel misbehaves, put a marker through the suspect path (scratch, spill) and look for it in every buffer: it located the scratch
  base bug in one run after eight runs of reasoning had not.
