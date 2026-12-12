# Open PowerVR Vulkan driver: consolidated pending work (updated 2026-12-10 night)

Scope: the open Vulkan driver for the PowerVR BXM-4-64 MC1 (Allwinner A733, BVNC 36.56.104.183): Mesa branch
`a733-on-fork` (`/srv/OrangePi4Pro/mesa-rebase/mesa`) and the ported `drm/imagination` module.

This document merges three sources and does not replace them:

- the research roadmap `CLAUDE.md` (items P0-P15, drafted from the manufacturer documentation, the Native SDK and the
  pending list);
- the state documents `notes/PENDING-NEXT-SESSION.md`, `notes/PVR-DRIVER-INVENTORY.md` and
  `notes/VULKAN-FULL-COMPAT-PLAN.md` (measurements of 2026-12-02 to 2026-12-07);
- the work done on 2026-12-09 (polygon mode culling, item P15).

Labels: FACT (measured or read in code), INFERENCE (derived, not tested), UNKNOWN. A feature is advertised only after
the implementation is complete and the relevant CTS groups pass. The full CTS is run once at the end.

## 0. START HERE (written 2026-12-10 night for the session of 2026-12-11)

State in six lines (FACT, details in sections 1 to 1.3):
- Installed and verified: kernel #20, modules 1.2.2, Mesa a733.21 (series 0001-0066). `verify-a733.sh` 0 failures, owner saw the picture from boot to GDM. OPEN: GPU jobs that
  hang until the 500 ms job timeout and sporadic `FW context reset` during `glxgears` (section 1.0); present in every package tested back to a733.15, but see 1.0 for the bare-Xorg difference.
- `tessellationShader` and `pipelineStatisticsQuery` are advertised since a733.21 (the gate was replaced by fixed values; CTS: statistics 6100 Pass 0 Fail, tessellation 0 Fail).
- `geometryShader`: analysis and milestones M0-M5 written (section 2.2.0 P9-E); no code yet.
- `multiViewport` is CLOSED, `P6` is FIXED, `vertexPipelineStoresAndAtomics` is ON (section 1.2). Do not reopen them without new evidence.
- Two trees carry a local gate that must never be committed or packaged: `mesa` (`PVR_TEST_SMALL_TYPES`) and `mesa-tess` (`PVR_TEST_TESS`).
- To confirm with the owner: that the picture appeared on the TV after the 2026-12-10 reboot.

Work queue, in order (the order follows what unblocks what; every item is mine to do, none waits for a decision):

1. **Finish tessellation so that it can be advertised** (the gate stays until all of T1-T5 hold):
   - T1 DONE for direct and indirect draws (2026-12-11, series 0051 and 0052, branch `tess-m5`, not yet in a package). Direct: the 64M cap only sized reserved address space,
     now 1G indices; the prefix sum saturates; a draw above 3/4 of the free memory fails the submission with a message. FACT (board, gated library): 4000 and 6000 level-64
     patches (73M and 110M indices, previously dropped) draw byte-identical to the same patches split in 20 and 30 draws; 20000 and 40000 patches print `needs 4219 MiB ...
     4848 MiB are free` and fail, no hang. Indirect: the four work buffers are reserved at record time and backed after the setup pass with the size the kernel read from the
     draw command (it writes vertices and patches into the draw record, dwords 8-11). FACT: an indirect draw of 90000 vertices (30000 patches) draws byte-identical (md5
     `70f8ec58...`) to the direct draw of the same patches; the old library drops it (blank image `526ee109...`); below 64K direct, old and new agree; 720000 vertices (30
     instances) run in 10.7 s; 20M vertices fail with a message; `tessellation.*` 340 Pass, 0 Fail, 774 NotSupported; no FW reset from any of it. The address space of a call is
     a 48 GiB budget divided by the draw count (floor 64K vertices and 4M indices per draw, ceiling 8M vertices and 1G indices).
     Left over from T1 (not blockers; full table, reporting channels considered and rejected alternatives in `docs/gpu-tessellation-limitations.md`): (a) the application sees a
     failed submit as device lost (the fence wait returns -4 after 10 s) because the shared Mesa runtime (`vk_queue.c` lines 713 and 774) turns any failed `driver_submit` into
     `VK_ERROR_DEVICE_LOST`, which the specification allows for `vkQueueSubmit`; not changed (common code). Since series 0054 the cause is always on stderr and also goes to
     `VK_EXT_debug_utils`/`debug_report` messengers through `vk_errorf` (FACT, board: `tessdraw-large` with `DBG=1` installs a `VK_EXT_debug_utils` messenger and receives the cause as an error, then the runtime's "queue::driver_submit failed" with `VK_ERROR_DEVICE_LOST`); an error known while recording
     stays an error of the command buffer (`vkEndCommandBuffer` returns out of device memory); (b) no windows with buffer reuse, so a draw above the free memory (about 4 GiB here) fails instead of being split (it would need an offset for
     `gl_PrimitiveID` and `gl_InstanceID` per window in the poly kernels); (c) the prefix sum runs serially in one invocation over all patches (cost for millions of patches
     UNKNOWN); (d) `tessdraw-large INDEXED_INDIRECT` with more indices than the tool's 12-entry index buffer resets the firmware on the old and the new library alike (the
     tool reads indices out of range; not a driver result); `tessdraw-large.c` gained `IFV` (first vertex of the indirect command, default 3) so that `INDIRECT` with
     `IFV=512` draws the same patches as `DRAW` with `G`.
   - T2 DONE (2026-12-11, series 0053): nothing was baked in the pipeline after all. FACT (code): the patch size is read at draw time from `dyn->ts.patch_control_points`
     into the parameter buffer (`input_patch_size`, read by the control shader as `gl_PatchVerticesIn`) and sizes the work buffers; the domain origin picks the winding of the
     generated draw (`pvr_arch_cmd_buffer.c`, `reverse_winding`). The two features became true; no other change. FACT (board, gated library): all 34 cases
     `pipeline.monolithic.extended_dynamic_state.*{patch_control_points,patch_control_points_extra_pipeline,tess_domain_origin_lower_left,tess_domain_origin_upper_left}` in the
     eight placements (before_draw, after_pipelines, between_pipelines, cmd_buffer_start, before_good_static, two/three_draws_dynamic, two_draws_static) and
     `tessellation.misc_draw.switch_domain_origin_*` Pass; 0 Fail, 0 FW resets. NotSupported (11): geometryShader (6), `VK_EXT_shader_object` (2),
     `VK_EXT_graphics_pipeline_library` (2), meshShader (1); the `pipeline_library`, `fast_linked_library` and `shader_object` variants were not run.
   - T3 Interactions with other features (2026-12-11). FACT (board, gated library `lib5`, program `docs/gpu-tessellation-kit/interactions/tess-interactions.c`, each result computed
     independently, 0 FW resets): transform feedback of the evaluation shader output `xfb` OK (72 records, 19 distinct coordinates, all positions equal the interpolation of
     the patch), two draws in one capture `xfb2` OK (90 records in draw order, no hole), precise occlusion queries `occ` OK (tessellated 20 808 samples = the same triangle
     without tessellation; a patch with level 0 gives 0; two tessellated draws in one query give 2x), secondary command buffer `sec` OK and two secondary command buffers
     `sec2` OK (images identical to the inline recording). Contract notes (not defects): `shaderTessellationAndGeometryPointSize` is OPTIONAL even with tessellation (it says
     whether `PointSize` may be written in the tessellation and geometry stages), so false is conformant until the geometry stage exists; `multiviewTessellationShader` and
     `conditional rendering` and `pipelineStatisticsQuery` are optional features that are false or not advertised, so there is nothing to implement for them to advertise tessellation;
     the day `pipelineStatisticsQuery` or `VK_EXT_conditional_rendering` is added (P20) the compute passes of a tessellated draw must be counted/skipped too. Mistake of mine
     found on the way: `vkCmdBeginTransformFeedbackEXT` with no pipeline bound crashed the driver (null `gfx_pipeline`); the specification requires a bound graphics pipeline
     there, so that was invalid usage of my test, not a defect. CTS `query_pool.*` and `transform_feedback.*` with the gate (run `t3a`, 152 995 cases, 53 s, 0 FW resets): 1 082 Pass, 151 898 NotSupported, 9 Fail, 6 CRASH. The
     NotSupported are missing extensions and features, none about tessellation: `VK_EXT_primitives_generated_query` (107 866), pipeline statistics queries (18 767),
     `VK_EXT_graphics_pipeline_library` (15 778), `transformFeedbackRasterizationStreamSelect` (5 645), geometryShader (2 927), shaderFloat64 (362), maintenance9 (48). The 15
     Fail/CRASH give the identical result with the installed library and no gate (control FACT), so none is a tessellation defect. They were open items of the transform
     feedback implementation (not tessellation); the three groups below were FIXED on 2026-12-11 (cause and evidence in section 2.4.2, Mesa commit `d4de3861444`): 6 CRASH `transform_feedback.simple.resume_1_{256,512,131072}_{null_counter_buffers,null_ptrs_end_xfb}`;
     6 Fail `transform_feedback.simple.draw_indirect[_multiview]_counter_buffer_offset_{16,244,508}`; 2 Fail `transform_feedback.primitive_restart.*_primitive_restart_dynamic_primitive_topology`
     (the `got 240 and expected 240` message is the counter compared with the expected value reduced by the skipped degenerate triangles, so it was one symptom of the wrong primitive type, not a second defect); 1 Fail
     `query_pool.concurrent_queries.secondary_command_buffer` (query result verification). T3 is DONE for what tessellation needs.
   - T4 Run with the gate on the CTS groups that touch the stage and were never run with it: `api.info.*` (limits validation of the reported limits: level 64,
     patch 32, 64/64/120/2048/64/64 components), `pipeline.*`, `draw.*`, `clipping.*`, `rasterization.*`, `renderpass*`, `dynamic_state.*`, `robustness.*`.
     Classify Pass / Fail / NotSupported / Crash / Timeout / Device Lost separately; every Fail gets its own minimal case.
     T4 progress (2026-12-11, gated library `tessm1/lib4`, `MESA_VK_VERSION_OVERRIDE=1.3`): `tessellation.*` + `api.info.*` + `info.*` (11 627 cases): 7 236 Pass, 4 386
     NotSupported, 5 Fail, 0 FW resets. Two Fails were new with the gate: `info.device_properties` and `api.info.vulkan1p2_limits_validation.general`. Cause (FACT, CTS log):
     with `tessellationShader` the CTS requires the per-set descriptor limits for 5 stages (`maxDescriptorSetSamplers` 80, UBO 60, SSBO 20, sampled images 80, storage images
     20) and the driver reported 3 stages (48/36/12/48/12; the numbers are only reported, nothing in the driver uses them). Series 0055 raises them to 5 stages (6 will be needed
     with the geometry stage). Control (FACT, board, the two tests alone): installed library without gate Pass/Pass; gate with the old limits (`lib3`) Fail/Fail; gate with the new limits (`lib4`) Pass/Pass.
     the Fails are the 3 known ones and none touches tessellation: P7 `max_inline_uniform_total_size`, `device_extension_dependencies`
     (`VK_KHR_swapchain_maintenance1`), `device_mandatory_features` (`vulkanMemoryModel`). `api.info` limits of tessellation (level 64, patch 32, 64/64/120/2048/64/64) validate.
     First pass of the other groups (run `t4a`, stopped at 50 873 of 144 249 cases to apply a fix; 7 153 Pass, 43 688 NotSupported, 32 Fail, 0 FW resets): 28 Fails were REAL
     tessellation defects, all `clipping.user_defined.{clip_distance,clip_cull_distance}_dynamic_index.vert_tess.*` (static indices and one-element arrays passed).
     Cause (FACT by experiment; code read gave the lead): the evaluation shader's inputs were lowered by `nir_lower_io` before `pco_preprocess_nir` unrolled the loops, so
     `gl_in[k].gl_ClipDistance[i]` (a compact array indexed by a loop counter) was lowered with an indirect index and wrong offsets; the vertex and control shaders are
     preprocessed first and were fine. Fix (series 0056): `nir_lower_indirect_derefs_to_if_else_trees` on the inputs before the lowering. Control: same library otherwise,
     64 of 64 `clipping.user_defined.*vert_tess.*` Pass (28 were Fail), `tessellation.*` unchanged at 340 Pass / 774 NotSupported. The other 4 Fails of `t4a` are
     `draw.renderpass.depth_bias.depth_bias_{patch_list_tri,triangle_list}_{line,point}`: depth bias in line/point mode, open item P22, also failing for a plain
     `triangle_list` without tessellation, so not a tessellation defect.
     Found by the restarted run (not tessellation): `robustness.robustness2.*null_descriptor*` fails with the installed library and no gate. Reproduced alone without the
     gate: `sampled_image ... null_descriptor` (comp, frag, vert; 108 Fail in the partial count) and `vertex_attribute_fetch ... null_descriptor ... vert` (3 CRASH, a process
     crash). The driver advertises `nullDescriptor = true` (`pvr_physical_device.c:430`) while these cases fail: a feature announced without validation. New item, cause
     not yet investigated (see section 2.5 list once the run ends).
     RESULT of the full run `t4b` (library `tessm1/lib5` = series 0029-0056 with the gate; 2026-12-11 15:14-17:00, 106 min, groups `clipping`, `rasterization`,
     `dynamic_state`, `draw`, `robustness`; 144 249 cases): 19 048 Pass, 123 217 NotSupported, 1 948 Fail, 36 CRASH, 0 Timeout, 0 Device Lost, 0 firmware resets during the
     run. Every one of the 1 984 Fail/Crash is NOT a tessellation defect:
       - 4 Fail `draw.renderpass.depth_bias.depth_bias_{patch_list_tri,triangle_list}_{line,point}`: depth bias in line/point mode, open item P22 (the plain `triangle_list`
         cases fail without tessellation).
       - 1 980 `robustness.robustness2.*null_descriptor*` (1 944 Fail, 36 CRASH): `sampled_image` in the vertex, fragment and compute stages (648 each) and
         `vertex_attribute_fetch` in the vertex stage (36 CRASH). All 1 980 contain `null_descriptor`. The four reproduced alone with the installed library and no gate fail
         the same way, so they are independent of tessellation. NEW pending item: the driver advertises `nullDescriptor = true` while these fail; cause not investigated.
     The clip distance Fails of the first pass (28) are gone: the fix of series 0056 holds in the full run.
     RESULT of the run `t4c` (group `renderpasses`, same library, 2026-12-11 17:01-17:10; 81 687 cases): 28 531 Pass, 53 118 NotSupported, 38 Fail, 0 CRASH, 0 Timeout.
     Control (FACT): the 38 Fail cases run alone with the installed library and NO gate: 37 fail the same way; the 38th
     (`dynamic_rendering.primary_cmd_buff.suballocation.multisample_resolve.r16g16_snorm.samples_2_baseLayer1`) passes 5 of 5 times with and without the gate (it was
     intermittent, probably collateral of the firmware resets below in the same CTS process). So no Fail of the group is a tessellation defect. They are:
       - 20 `dynamic_rendering...ignore_ds_aspect.{d24_unorm_s8_uint,d32_sfloat_s8_uint}`, 8 `dynamic_rendering.depth_stencil_resolve.samples_{2,4}.d32_sfloat_s8_uint`,
         5 `low_resolution_z.blend.color_masked_after_color_depth` (dynamic_rendering, renderpass1, renderpass2): depth/stencil aspect handling and blend colour mask.
       - 3 `renderpass1...multisample_resolve.resolve_into_3d_image.render_pass_resolve_{3_1_1_0,4_2_4_2,8_7_1_0}`: resolve of a multisampled attachment into a 3D image.
         `4_2_4_2` caused 16 and `8_7_1_0` 8 firmware context resets when run alone with the installed library (`FW context reset ... reason=1 dm=3`, one context
         repeatedly); `3_1_1_0` fails without a reset. A hang of this kind is not caused by tessellation; it belongs to the open crash/DEVICE_LOST item P10-H.
     Not covered yet: (1) ~~group `renderpasses`~~ done (above); (2) `pipeline.*` (1.17 M cases, needs a cut: monolithic, no `shader_object`/library variants, tessellation names
     first); (3) groups that touch the interactions of T3: `transform_feedback` (133 719), `query_pool` (19 276), `multiview`, `conditional_rendering`, `shader_object`
     (243 853, NotSupported without the extension).
   - T5 Only then: a patch that replaces the gate by fixed values, a package, the package gate (install, reboot, login, `xtest-xorg-zink.sh`, `verify-a733.sh`).
2. **`geometryShader`** (section 2.2.0 P9-E): M0 compile the GS kernels of `geometry.cl` through the PCO OpenCL path and add the missing system values; then M1-M5.
   `gl_ViewportIndex` above 0 cannot be honoured (multiViewport closed); `gl_Layer` is to be checked (`GS_RTA_SUPPORT`).
3. The untouched rows of the table in section 2.2 (P1 small types, P2, P4, P5, P7, P8, P9-B/C/D, P10, P11, P12, P13, P14) and sections 2.3 (P16-P25); the full
   CTS stays for the end.
4. Open board items: kernel `UPDATE_STATS` is installed already (module 1.2.2); `docs/armbian-upstream.md` and `docs/gpu-polygon-mode-culling.md` have local edits
   (section 2.4); the repository is not pushed.

How to work (all of it was learned the hard way, see sections 3, 4 and 4.1):
- Method per item: contract, hardware documents for BVNC 36.56.104.183, code path, other drivers, hypothesis marked INFERENCE, smallest experiment, then the CTS
  (`CLAUDE.md` section 3). Image proof against an independent reference (lavapipe) for anything that draws; a count of passes proves nothing.
- Board tests: always detached (`systemd-run --user --working-directory=<abs path>`), with absolute paths, watching `journalctl -k | grep "FW context reset"`.
  The gated test library is separate from the installed one: `~/tessm1/lib2/libvulkan_powervr_mesa.so` with `~/icd-test/tess2.json` and `PVR_TEST_TESS=1`
  (built from `mesa-tess` with `/srv/OrangePi4Pro/mesa-rebase/bld-tess-drv.sh`); the installed library has no gates. Tessellation test tools: `docs/gpu-tessellation-kit/`
  (the big-draw tool `tessdraw-large.c` takes `G`, `SPLIT`, `RPS`, `FILL`, `CULLBACK`, `CULLFRONT`, `SIM`, `SUBMITS`); CTS runs: `~/ctsrun/go_clean.sh <name> 150 "<filter>"`.
- Root on the board: `ssh -t 192.168.15.12 'sudo bash ~/script.sh'` in a Terminal tab; the owner types the password. Name the exact tab.
- Firmware trace without rebuilding anything: `fw_trace_mask` in `/sys/kernel/debug/dri/1/pvr_params/` (value `0x542` = MAIN, PM, SPM, HWR), read `/sys/kernel/debug/dri/1/pvr_fw/trace_0`
  (script `mesa-rebase/fwtrace.sh`); this is how the out-of-memory events of the parameter buffer were found.
- Before ranking or recommending an item, read its investigation section in this document, not only its table row. On 2026-12-10 `multiViewport` was proposed as the
  next item after its closure had been recorded only in a paragraph of a section titled "not solved"; the closure now sits in sections 1.2, the code comment (series 0050) and the table.

## 1. Where the driver stands

FACT (inventory of 2026-12-02/03, board package a733.17 = patches 0001-0023):

- API version reported 1.2.363; one queue family (graphics + compute + transfer, 2 queues); 114 device extensions;
  131 features advertised true; one 4.28 GiB memory heap. Not conformant: the full CTS has not been run.
- Targeted CTS groups run so far have no failures in any area listed (counts in the inventory): ASTC/ETC2, dual
  source blend, depth clamp, timestamps, occlusion with multiview, pipeline cache, vertex input dynamic state, the
  image group (9 471 cases), memory/`maintenance6` (2 645), `robustImageAccess`, `ssbo.phys.layout` (27/27). The rest
  of each group is NotSupported, that is, features not implemented yet.
- Repository series (`packages/mesa/`): 0001-0050; ALL of it is installed (package a733.20). Highlights: 0028 (8/16-bit integer lowering), 0029-0036 (tessellation
  through compute, M0-M3), 0037-0041 (tessellation draw fixes, `vertexPipelineStoresAndAtomics`, robust store rule, `variablePointers*`), 0042-0049 (tessellation:
  descriptor data of the evaluation shader, merged tessellation state, front-face reversal, `firstInstance`, indirect draws, output sized by what the draw
  generates, parameter buffer sized by memory, 16 MiB free-list growth), 0050 (comment only: why `multiViewport` is off). Kernel module patches
  (`packages/powervr-kernel-module/`): 0001 (port), 0002 (job-timeout fence), 0003 (`UPDATE_STATS`); all in module 1.2.2.
  `tessellationShader` is still NOT advertised: it works only behind the local, never-committed gate `PVR_TEST_TESS` (`docs/gpu-tessellation-kit/tess-test-gate.diff`).
- Source trees (checked 2026-12-10 night): `mesa` (branch `a733-on-fork`, at 0045) has the uncommitted gate `PVR_TEST_SMALL_TYPES`; `mesa-tess` (branch `tess-m5`,
  = 0050) has the uncommitted gate `PVR_TEST_TESS`; `mesa-a18` (branch `pkg/a733.21`, = 0066, no gates) is the clean tree that was packaged. Neither gate may be
  committed or packaged. The repository `main` is about 30 commits ahead of `origin` (not pushed).
- Applications: Terraria (Vulkan direct), Stardew (wined3d/Zink) and Luanti run; Stremio plays.

## 1.0 Installed on the board now (2026-12-11, package a733.21, FACT)

Package a733.21 = series 0001-0066 (`packages/mesa/SERIES.md`; the series was regenerated from the packaged commits, so `git am` on base `e737139f66e` reproduces
`mesa-a18` branch `pkg/a733.21` exactly), library md5 `89adc63b012124a5ba1407f9156ca9bf`, installed with `sudo bash ~/inst21.sh` and a reboot. Owner: "boot complete
with image from the start to GDM". `verify-a733.sh` 0 failures (its expected md5 was updated). `xtest-xorg-zink.sh`: Xorg alive, glxgears 59.8 FPS, 0 SIGSEGV.
New since a733.20: `pipelineStatisticsQuery` (fragment shader invocations counted by an atomic in the fragment shader, timestamps of secondary command buffers kept),
`tessellationShader` advertised.

### 1.0.1 GPU jobs that hang and `FW context reset` (measured 2026-12-11, OPEN, cause UNKNOWN)

Primary data, all on the board with the same `glxgears` and kernel/module of the day (module 1.2.2):
- User session (Mutter + Xwayland), 6 s per run, 12 runs per package, interleaved (`diag/sweep.sh`): every package from a733.15 to a733.21 gives 40.6-41.8 kernel
  `Job timeout` lines per run, and 19 of 84 runs have a `FW context reset` (a733.15: 4, .16: 2, .17: 4, .18: 2, .19: 2, .20: 1, .21: 4). No package is clean in this path.
- Per run, the glxgears jobs of its first frames do not finish; the scheduler timeout repeats every 0.5 s until the process is killed, and the reset (`reason=1 dm=3`,
  3D lockup) appears when the process is killed. The driver submits only 22-28 job groups in 6 s (gaps of 1.0, 1.5, 2.1 s = multiples of the timeout).
- With a driver log of every buffer and job (patch kept in `/srv/OrangePi4Pro/mesa-rebase/diag/pvr-diag-2026-12-11.patch`, never committed): in 3 of 3 captured resets the
  `fault_addr` is the start of the region-headers array of one `rt_data` of a render target dataset created from scratch (`pool_hit=0`, 300x300, region headers 896 bytes
  per `rt_data` inside a 4096-byte buffer, sized correctly). It is not the fragment-counter buffer of `pipelineStatisticsQuery` nor a poly-params buffer.
- Bare Xorg (`xtest-xorg-zink.sh`, which clears dmesg first and greps resets after the client): older packages gave 0 resets in the runs recorded in the session
  transcripts (a733.16, .19, .20). Today, 4 interleaved runs each: a733.21 `Job timeout` 10, 3, 5, 5, 1 reset, 58.5-59.0 FPS; a733.15 `Job timeout` 2, 0, 2, 2, 0 resets,
  59.7-59.9 FPS. An earlier A/B of a733.21 against a733.20 (3 runs each) showed equal FPS and one reset.
- UNKNOWN: why the 3D job locks up on the region headers; whether a733.21 is worse than a733.15-.20 in bare Xorg (4 runs per package is too few; the in-session sweep shows no
  difference); the older kernel module was not tested. Bisecting a733.15-.21 in bare Xorg is the next measurement if this item is resumed.
- The package gate "0 resets in `xtest`" therefore cannot be met by any package; `verify-a733.sh` and the `xtest` journal check before the client only prove a quiet desktop.

## 1.1 Previous install (2026-12-10 night, a733.20, FACT)

Kernel `6.6.98-vendor-sun60iw2 #20`, `a733-powervr-modules 1.2.2` (patches 0001-0003), `a733-mesa-open a733.20` (series 0001-0050, library md5
`5f219babe510dcb25e963d63bed4e35e`, built from the clean worktree `mesa-a18` branch `pkg/a733.20`, no `PVR_*` test strings). Installed with
`sudo bash ~/inst20.sh` (owner types the password in a Terminal tab), which rebooted the board. After the reboot (FACT): `verify-a733.sh` 0 failures
(kernel, module, firmware, packages and holds, library md5, gnome-shell with the open stack, `vulkaninfo`); `xtest-xorg-zink.sh`: Xorg alive, glxgears
59.7 FPS, 0 SIGSEGV, gdm active; 0 firmware context resets and 0 `unknown FWCCB` messages in the journal since the boot. NOT yet confirmed: the owner
seeing the picture on the TV after this reboot (physical output counts only when the owner confirms it).
Backups of earlier packages: `/srv/OrangePi4Pro/packages/debs/` (a733.17-.20) and `powervr-build-20/out/` (modules 1.2.1). Build flow of the Mesa
package: `packages/build-scripts/mesa-cross/` (host tools, cross build of the full stack in docker `a733-mesa-build:trixie`) then
`WORK_DIR=/srv/OrangePi4Pro BUILD_TAG=a20 REV=20 packages/build-scripts/build-a733-mesa-open-rebase-deb.sh`; modules:
`MODULE_DIR=<dir with the 4 .ko and the firmware> VERSION=1.2.2 packages/powervr-kernel-module/build-a733-powervr-modules-deb.sh`.

## 1.2 Decisions taken and investigations closed (do not reopen without new evidence)

| Item | Decision / result | Evidence (section) |
|---|---|---|
| `multiViewport` (P9-A) | CLOSED, not implemented: the PPP accepts one viewport transform; with 2 or more viewports the TA draws nothing (3 rounds, a 64-combination factorial, sweeps of the viewport words); the vendor Vulkan reports false; the DDK and firmware have no viewport feature. `PVR_MAX_VIEWPORTS` stays 1. Only untested lead: ISP object type `VIEWPORT_OBJECT` in `ppp.xml`. Marked in the code by series 0050 | 2.2.0 P9-A; `packages/gpu-tools/multiviewport/` (test, `mvp-experiment.diff`) |
| Hardware tessellator | none in this BVNC (`RGX_FEATURE_TESSELLATION` only in Volcanic); tessellation is a lowering to compute (`src/poly`), implemented in series 0029-0049 | 2.2.1 |
| Polygon mode LINE/POINT culling (P15) | worked around (series 0026), cause inside the ISP/TA UNKNOWN; DONE and installed | 2.1, `gpu-polygon-mode-culling.md` |
| Job timeout leaves the fence unsignalled (P6) | FIXED in the kernel (`drm_sched_start(sched, true)`); the `Job timeout` message only means a job ran longer than 500 ms | P6 row, section 2.2.1 follow-up |
| `unknown FWCCB command 2abc006b` | `FWCCB_CMD_UPDATE_STATS`, the firmware reporting out-of-memory and store counters; harmless; one event per free-list growth step | 2.2.1 follow-up |
| `vertexPipelineStoresAndAtomics` (P3) | was off only because upstream never turned it on; ON since 0038 | 2.2.0 P3 |
| `descriptorIndexing` | off on purpose until complete | P9-D |
| Free list limit and growth | limit = RAM/6 between 256 MiB and 1 GiB; growth 16 MiB (series 0048, 0049) | 2.2.1 follow-up |

## 1.3 Feature flags that are false, and why (code `pvr_physical_device.c`, checked 2026-12-10)

| Flags | Disposition | Item |
|---|---|---|
| `multiViewport`, `shaderOutputViewportIndex` | closed decision above. `shaderOutputLayer`: not investigated separately (the DDK lists `GS_RTA_SUPPORT`; UNKNOWN) | P9-A |
| `geometryShader`, `multiviewGeometryShader`, `shaderTessellationAndGeometryPointSize` | not implemented yet; analysis and milestones M0-M5 written, no code; lowering to compute with `src/poly` | P9-E |
| `extendedDynamicState2PatchControlPoints`, `extendedDynamicState3TessellationDomainOrigin` | TRUE since series 0053 (34 CTS cases Pass); they only matter with tessellation | P17 |
| `tessellationShader`, `multiviewTessellationShader` | implemented behind `PVR_TEST_TESS`; CTS `tessellation.*` 340 Pass, 0 Fail, 774 NotSupported. NOT advertisable yet: see the blockers T3-T5 in section 0 and the known limits in `docs/gpu-tessellation-limitations.md` | P17 |
| `shaderInt16`, `shaderInt8`, `storageBuffer16/8BitAccess`, `uniformAndStorageBuffer16/8BitAccess`, `storagePushConstant16/8`, `storageInputOutput16`, `shaderFloat16` | partial behind `PVR_TEST_SMALL_TYPES`; Float16 is a separate front | P1 |
| `descriptorIndexing` and the `*NonUniformIndexing`, `*UpdateAfterBind` members | off on purpose until complete | P9-D |
| `vulkanMemoryModel*` | not implemented yet (`nir_lower_memory_model`) | P9-B |
| `robustBufferAccess2`, `robustImageAccess2` | not implemented yet | P9-C |
| `textureCompressionBC` | BC1-BC7 render black; cause not found | P8 |
| `depthBounds` | not implemented; no hardware document found | P18 |
| `drawIndirectCount` | not implemented yet | P5 |
| `shaderBufferInt64Atomics`, `shaderSharedInt64Atomics`, `shaderFloat64`, `shaderFmaFloat16/64` | not investigated | P10-A, P20 |
| `pipelineStatisticsQuery` | IMPLEMENTED and advertised (2026-12-11, see section 2.4.2); geometry bits wait for geometryShader | P10-E |
| `inheritedQueries` | not implemented | P20 |
| `sparse*`, `protectedMemory`, `variableMultisampleRate`, `shaderStorageImageMultisample`, `shaderResource*`, `samplerFilterMinmax` | not investigated | P20 |
| other `extendedDynamicState3*` members | not investigated | P19, P20 |

## 2. Work item list

State values: DONE (pending final checks), PARTIAL, PENDING, PARKED. The order follows `PENDING-NEXT-SESSION.md`
section E first, then the roadmap order.

### 2.1 Close and package what exists

| ID | Item | State | Next action | Validation |
|---|---|---|---|---|
| P15 | Polygon mode LINE/POINT with culling | DONE and installed (patch 0026, Mesa `8783ec9cc6f`) | none; open sub-items: depth bias in line/point mode, `polygonModePointSize`, `FRONT_AND_BACK` (P22) | FACT: `rasterization.*` plus indirect/restart/secondary draw groups, 22 602 cases, no regressions, the 4 `rasterization.culling.*_line` cases Fail -> Pass |
| P0 | Package a733.18 (0024-0027) | DONE and installed 2026-12-09 together with kernel `#20` and `a733-powervr-modules 1.2.0` | the full CTS stays for the end | FACT: reboot, owner saw the picture from the logo to the desktop; `xtest-xorg-zink.sh` Xorg alive, 59.9 FPS, 0 SIGSEGV; library md5 `f64954d8...` equals the build; no `PVR_TEST_SMALL_TYPES`, `PVR_TRACE_P`, `PVR_DUMP_FRAG` in the library; `verify-a733.sh`: 0 failures |
| P0b | Package a733.19 (0001-0041: tessellation draw chain not advertised, `vertexPipelineStoresAndAtomics`, robust store rule, `variablePointers*`) | Installed 2026-12-10; `a733-mesa-open` a733.19, library md5 `1ba7f80e23feb9e325d21de367c79792`, built from the clean worktree `mesa-rebase/mesa-a18` branch `pkg/a733.19` (= `a733-on-fork` at `d25a8c65bac`), no `PVR_TEST_*` strings | Board rebooted by the owner; `verify-a733.sh` as non-root: all kernel, package and userspace checks pass, `vulkaninfo` shows BXM-4-64 MC1 with the session environment, 0 firmware resets. `verify-a733.sh` as root: all checks pass (the library hash in the run was the old one, script updated); owner confirmed the picture after the reboot. Still open: `xtest-xorg-zink.sh` (stops gdm, owner to run) |
| P0c | Package a733.20 (0001-0050) and modules 1.2.2 (kernel patches 0001-0003) | DONE and installed 2026-12-10 night; Mesa library md5 `5f219babe510dcb25e963d63bed4e35e` from `mesa-a18` branch `pkg/a733.20`, no `PVR_*` test strings | tessellation stays off; the owner confirms the picture on the TV | FACT: reboot, `verify-a733.sh` 0 failures, `xtest-xorg-zink.sh` Xorg alive, glxgears 59.7 FPS, 0 SIGSEGV, 0 FW resets, 0 `unknown FWCCB` since the boot |

P15 details (2026-12-09, details and evidence in `gpu-polygon-mode-culling.md`):

- The ISP draws LINE/POINT_FILLED triangles only when they are clockwise and the PPP does not cull them, so the
  kept-clockwise case leaked. The cause inside the ISP/TA is still UNKNOWN; the workaround is complete: reverse the
  vertex order of each triangle and flip the front face, so the kept-clockwise case takes the exact kept-CCW path.
- Non-indexed draws (direct and indirect): the vertex PDS program maps the vertex index (`PVR_PDS_VERTEX_FLAGS_REVERSE_*`);
  no memory, no size limit.
- Indexed draws and primitive restart: a compute kernel (`cs_reverse_indirect_common`) rewrites the commands and
  writes remapped indices to scratch memory; draws are split in windows/groups, each drawn by its own render, when
  the scratch would exceed 256 MiB; `gl_DrawID` is kept by the new PDS entry `DRAW_ID_BASE`.
- FACT (board): culled triangle 26 px -> 0, kept triangle unchanged, in all draw paths; hundreds of direct-versus-
  rewritten comparisons without difference, also with the scratch forced to one triangle per window.
- Reusable pieces for other items: the `DRAW_ID_BASE` PDS constant (P5 `draw_indirect_count`, `multi_draw`), the
  precompute compute pass before a render (`pvr_add_precompute_pass`), and the mid-render split with barrier.

### 2.2 Roadmap items (CLAUDE.md), in order

| ID | Item | Size (CTS cases) | State | Notes |
|---|---|---|---|---|
| P1 | Small types: `shaderInt8/16`, `storageBuffer8/16BitAccess`, `shaderFloat16` | 4 643 (float16 group) | PARTIAL | stores/loads and 16-bit ALU lowering work in the working tree behind the TEMP gate `PVR_TEST_SMALL_TYPES` (never commit, never package); run `spirv_assembly` 8/16-bit, `shader_int16/int8`, `storage_buffer`, `shader_float16`, `zero_initialize_workgroup_memory`; then remove the gate and advertise. PDS `LIMM` is a 16-bit sign-extended immediate (found on 2026-12-09). The compiler part (8/16-bit ALU, loads, stores, `b2i8`/`b2i16`) is committed as series patch 0028; only the feature gate is local and uncommitted |
| P2 | `VK_EXT_legacy_vertex_attributes` | about 4 080 | PENDING | extend the existing vertex input path (variants compile formats into the shader); compare RADV and ANV |
| P3 | `vertexPipelineStoresAndAtomics` | about 1 622 | DONE and installed (series 0038-0041, package a733.19); final regression 5 529 Pass, 0 Fail, 0 crash, 0 firmware resets | was false only because upstream never turned it on; see section 2.2.0 P3 |
| P4 | Compute-only queue family | about 1 332 | PENDING | DDK has an independent compute context (`RGXFWIF_FWCOMPUTECTX`, DM_CDM); check the winsys and the kernel |
| P5 | `memory_priority`, `draw_indirect_count`, `multi_draw`, `maintenance8/9/10` | small | PENDING | in that order; do not enable an extension because another driver enables it cheaply |
| P6 | Kernel: job timeout leaves the fence unsignalled | `max_workgroups` | DONE on the board 2026-12-10 (kernel patch 0002, module `a733-powervr-modules 1.2.1`) | FACT: cause = `drm_sched_start(sched, false)` in `pvr_queue.c`; the vendor 6.6 scheduler then neither re-adds the completion callback nor re-arms the timeout, so the finished fence of a job longer than 500 ms never signalled. Fix: `true`. A minimal compute + draw test (`mesa-rebase/syncgap`): 4e6, 5e6, 2e7 loop jobs (0.7-2.9 s) never signalled before, all complete after; `compute.pipeline...max_workgroups.{x,y,z}` Pass (3 of the 9 `max_workgroups` cases; the 6 `shader_object_binary/spirv` ones are NotSupported because `VK_EXT_shader_object` is not implemented, see P19, and were not fixed by this); no FW reset. "Job timeout" is still logged once per long job (log only). The CTS skip entry on the board was removed; the full CTS stays for the end |
| P7 | `maxInlineUniformTotalSize` reports 0 (minimum 256) | 1 | PENDING | `api.info.vulkan1p3_limits_validation.max_inline_uniform_total_size` |
| P8 | BC1-BC7 black output | n/a | PENDING | compare against working ETC2 texture state; each BC format separately |
| P9 | DXVK blockers | n/a | MIXED, one row per sub-item below | A `multiViewport`: CLOSED (section 1.2). B `vulkanMemoryModel`: PENDING. C `robustBufferAccess2`: PENDING. D `descriptorIndexing`: off on purpose until complete. E `geometryShader`: analysis written, no code (section 2.2.0 P9-E), the largest item |
| P17 | `tessellationShader` | 1 098 cases (CTS `tessellation.*`) | IMPLEMENTED behind the test gate, installed but OFF (series 0029-0049 are in a733.20) | CTS 340 Pass, 0 Fail, 774 NotSupported (cases not run). Blocked from advertising by T3-T5 (section 0): several interactions untested or missing, only part of the other CTS groups run with it on. T1 (large draws) and T2 (dynamic state) are done; known limits in `docs/gpu-tessellation-limitations.md` |
| P10 | CTS correctness: A 64-bit subgroup arithmetic, B attachment without location, C transform feedback with primitive restart, D shared binary semaphore, E queries, F depth/fragment ops, G intermittent timestamp, H long-run crashes and DEVICE_LOST | n/a | PENDING | one minimal case each |
| P11 | WSI assertion, power-of-two and STRIDE layouts | n/a | PENDING | cause unknown; minimal program first |
| P12 | Game performance (Terraria world pass, blend/fill rate) | n/a | PENDING | measure first |
| P13 | Reproducible Cedar image (no files copied from a running board) | n/a | PENDING | `vendor/` and `tools/` dependencies |
| P14 | Port the patches to official Mesa (`mesa-official`, `a733-on-official`) | n/a | PENDING, after P1 | PDS programs moved to `pdsc`, `args.buffer[...]`; the new PDS entries and draw-indirect variants of P15 must be ported too |

### 2.2.0 Small-types CTS sample, final result (2026-12-09, gate PVR_TEST_SMALL_TYPES on)

26 994 unique cases: **4 075 Pass, 0 Fail, 5 HANG (i64/u64, see P10-A/H), 22 914 NotSupported**. NotSupported by reason: Tessellation 8 946, Geometry 4 473,
vertexPipelineStoresAndAtomics 3 307, longVector 3 429 (2 310 + 1 119), maintenance9 2 436 (1 236 + 1 200), shaderFloat16 (80+80+48+48 = 256),
VK_KHR_shader_untyped_pointers 66, VK_KHR_variable_pointers 1. None of them is a small-types failure; the only P1 item left in this list is shaderFloat16.

### 2.2.0 P9-A multiViewport: investigation of 2026-12-10 (not solved)

- FACT, hardware definitions (`ppp.xml`, `cr.xml`): `view_port_count` is a 4-bit field (count minus 1), `pres_viewport` announces the transform words, `vpt_tgt_pres`
  announces a viewport target in the vertex, `CR_PPP_CTRL.vpt_scissor` ("when 0 the PPP inserts state updates on a change of VPT ID"). The limit of 1 viewport
  (`PVR_MAX_VIEWPORTS`) is software.
- FACT, what already works: a vertex shader writing `gl_ViewportIndex` compiles and sets `vpt_tgt_pres` in the Output Select (`06040000` becomes `070c0000`);
  the viewport words of N viewports are emitted (6 words each, centre and scale correct in the dump).
- Experiment (`packages/gpu-tools/multiviewport/`, 2x2 viewports chosen by `gl_ViewportIndex`, reference from lavapipe; diff kept out of the tree in
  `mesa-rebase/out/mvp-experiment.diff`): limit 16, `multiViewport` and `shaderOutputViewportIndex` on, region clip as the union of the viewport/scissor
  rectangles, and the PPP state buffer enlarged (it overflowed: 31 words fixed for one viewport, which crashed the draw recording).
- FACT: with 1 viewport the draw works (with or without the viewport index written). With 2 or more viewports the geometry data master locks up
  (`FW context reset`, reason 1, `dm=2`) and nothing is rendered, even when the shader does not write the index. Setting `vpt_scissor` did not change it.
- Hypothesis tested and refuted: one scissor-table entry per viewport (consecutive, the state word pointing at the first) does not stop the hang.
- FACT, cause of the hang found (2026-12-10): the PPP state update was 32 dwords with 2 viewports. The driver's own comment says the largest valid PPP
  state update is 31 dwords (1 viewport). Emitting the viewport words (header with only `pres_viewport` and `view_port_count`, then the words) as a **separate
  PPP state update** removes the hang: 0 firmware resets with 1, 2 and 4 viewports, with and without the viewport index written. So the limit is on the size
  of one update, not on the viewport count. (It is a test patch in `mesa-rebase/out/mvp-experiment.diff`, gated by `PVR_TEST_SPLITVP`.)
- NOT solved: with 2 or 4 viewports the image is wrong. Only the first two tile rows (32 lines) hold the clear colour, the rest of the frame is zero, with no
  kernel message. The 1-viewport image is correct (bottom-right quadrant, 8-pixel scissor cut). UNKNOWN: why the render stops after two tile rows; not yet
  examined: the region clip (here the union of the rectangles), the state the PPP inserts when the viewport id changes, the parameter buffer.
- The region clip of the whole draw cannot express per-viewport scissors; the closed driver's behaviour is the missing reference.
- Further FACTs (2026-12-10, all with the PPP state split in two updates, 0 firmware resets):
  - The 3D job runs (its clear colour appears, and follows the colour set for that run) but with 2 or more viewports it covers only the first 32 lines at
    256x256 and 320x320 and nothing at 96, 128, 192 and 512; with 1 viewport every size is complete. No primitive is drawn at all, also with small
    triangles that need no clipping.
  - The same picture with: region clip from viewport 0 only; header count 0 in the main update; scissor table with 1 or N entries; `vpt_scissor` on; scissors
    as large as the framebuffer; identical viewports (then nothing is drawn, not even the 32 lines). So none of these decides it.
  - The split update itself is harmless: forcing it with 1 viewport gives the correct image.
  - The decoded control stream (`PVR_DEBUG=cs`) shows the expected sequence (viewport update, state update, VDM state, `INDEX_LIST`, terminate).
- UNKNOWN: what else the geometry hardware needs when `view_port_count` is above 0 (the TA seems to produce no primitive data). No public source found
  (Mesa upstream keeps `PVR_MAX_VIEWPORTS` at 1; web search found nothing). Next reference to get: the closed driver's control stream for 2 viewports.
- Round 3 (still not solved). FACT: a factorial of 64 combinations with 2 viewports (vpt_scissor, scissor table with 1 or N entries, region clip, header count, identical viewports, index written or not) draws no primitive in any of them; only "identical viewport words" changes the covered area. FACT: the vertex does carry the viewport target (OUTPUT_SEL has vpt_tgt_pres=1 and vtxsize 7 when the shader writes gl_ViewportIndex; the order position, varyings, point size, viewport matches ppp.xml "last thing in the vertex"). FACT: the PPP consumes a single region-clip pair (two pairs hang the firmware; unlike AGX, where one is pushed per viewport), so the Asahi layout does not apply. FACT: the Native SDK, its examples (only GL_OVR_multiview, a different feature), perfdoc and the manuals say nothing about viewport arrays. FACT: the external apercel project reports the same symptom (2 viewports rasterise nothing, 4 crash) and leaves the feature off. UNKNOWN: what else the TA needs when view_port_count>0. Candidates left: a capture of the closed driver stream for 2 viewports; sweeping the content of the viewport words (a0/m0 of viewport 1). Experiment saved outside the tree (out/mvp-experiment.diff).

- Closed driver and firmware check (2026-12-10). FACT (earlier board test of libVK_IMG 24.2 on pvrsrvkm, recorded in the handoff notes): the vendor Vulkan reports multiViewport=false, so it never emits a control stream with view_port_count>0; there is nothing to capture. FACT: the DDK 1.18 feature list (rgx_bvnc_defs_km.h) has no viewport feature; it does have TESSELLATION, GS_RTA_SUPPORT and VDM_DRAWINDIRECT. FACT: the strings of rgx.fw/rgx.sh 36.56.104.183 contain no viewport or VPT text. INFERENCE: the vendor never exposing it is evidence (not proof) that this part does not support multiple viewports; the PPP fields exist in the common Rogue layout.

- Sweep of the viewport words (2026-12-10), view_port_count=1 (2 viewports), noidx and index-writing shaders. FACT: with the PPP state carrying only the 6 words of ONE viewport transform (header count still 1) the TA draws, and draws that viewport correctly (the quadrant of viewport 0 in the right place); primitives whose index selects viewport 1 or higher are dropped. FACT: with 12 words (two transforms, per-viewport or word-interleaved), 5, 4 or 2 words per viewport, or a zeroed second viewport, nothing is drawn or the firmware resets (2 words); 3 words per viewport is just 6 words in total and behaves like the one-transform case. FACT: the firmware does not hang with one transform. INFERENCE: the PPP state update accepts a single viewport transform; there is no evidence of storage for a second one, which together with the closed driver (multiViewport=false), the DDK feature list and the free firmware (no viewport feature) points to one viewport on this part. UNKNOWN (open, no official source): whether other viewports are fed some other way (e.g. the ISP object type VIEWPORT_OBJECT in ppp.xml, never tested). Decision: P9-A closed as "not implemented, strong indication of a one-viewport hardware limit, no official document"; PVR_MAX_VIEWPORTS stays 1 and multiViewport stays off. The experiment is kept in out/mvp-experiment.diff.

### 2.2.0 P9-E geometryShader: analysis of 2026-12-10 (before any code)

- Current state (FACT): `geometryShader = false` (`pvr_physical_device.c`); pipeline creation hits `UNREACHABLE("Unsupported stage.")` for the geometry stage
  (`pvr_arch_pipeline.c`). Hardware (FACT, DDK 1.18 BVNC list): `GS_RTA_SUPPORT` and `VDM_DRAWINDIRECT` exist; there is no geometry shader block in the Rogue
  configs, so the stage is a lowering to compute, like tessellation.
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
- multiViewport (FACT, section 2.2.0 P9-A above): closed, PPP takes one viewport transform. A GS that writes `gl_ViewportIndex` therefore cannot be honoured
  for indices above 0; `gl_Layer` is a separate matter (`GS_RTA_SUPPORT`, to be checked). The CTS cases that need `multiViewport` stay NotSupported.
- Milestones (same discipline as tessellation; image proof against an independent reference at every step):
  M0 compile the GS kernels of `geometry.cl` (`poly_pre_gs`, setup indirect, prefix sum) through the PCO OpenCL path and add the missing system values;
  M1 one GS that copies a triangle (points, lines, triangles in; triangle strip out), direct non-indexed draw, compared with lavapipe;
  M2 `EndPrimitive`, `max_vertices` above the input, `invocations`, instancing, `gl_PrimitiveID`, indexed and restart draws;
  M3 adjacency topologies and `gl_Layer`; M4 indirect draws, transform feedback and the GS queries (count GS, prefix sum, pre-GS);
  M5 CTS `geometry.*` and the cases of other groups that need the stage (`tessellation` with GS, `clipping`), then advertise `geometryShader`.
- Next action: M0.

### 2.2.0 P3 vertexPipelineStoresAndAtomics and the buffer robustness fix (2026-12-10)

- FACT: `false` since the upstream split of pvr_physical_device.c; no comment, no hardware reason in the code, DDK, firmware or the closed driver notes.
- FACT (minimal test, tessimg/vsst): vertex shader with an SSBO store, atomicAdd and atomicMax over 8 point vertices, with and without rasterizerDiscard: cnt=8, max=7, v[i]=0xA0+i, 0 FW resets. The compiler and the hardware already did this; only the advertising was missing.
- FACT (CTS, gate on, board): `shader_access.*.storage_buffer.vertex*` 640/640 Pass; `shader_access.*.storage_image.vertex*` 3 408/3 408 Pass; `clipping.*` 99 Pass (the rest NotSupported: geometry/adjacency); `robustness.buffer_access.*vertex*` 126 Pass, 3 Fail (see below); 0 FW resets during the runs. `conditional_rendering` (1 030) is all NotSupported because VK_EXT_conditional_rendering is not advertised (separate item).
- Decision: `.vertexPipelineStoresAndAtomics = true` (patch 0038). Tessellation stages (TCS in compute, TES as hardware vertex shader) go through the same paths; still to be checked with the tessellation CTS when it is advertised.
- Robustness bug found by the 3 Fail (the same case failed in the compute and fragment stages too, so it was never a vertex issue): `robustness.buffer_access.*.vec4_copy.r32_*.oob_storage_write.range_32_bytes`. FACT: the early vectorizer merged four vec4 stores into one 64-byte store; nir_lower_robust_access discards a partly out-of-bounds access whole, so the two vec4 inside the 32-byte range were dropped. CTS granularity is one vec4. Fix (patch 0039): with robustBufferAccess, UBO/SSBO accesses are not merged beyond 16 bytes. FACT: `robustness.buffer_access.*` 1 212 cases: 387 Pass, 0 Fail, 825 NotSupported (before the fix: 3 Fail in vertex alone and the same Fail in fragment and compute).
- New pending items found by those NotSupported (all unimplemented, none a hardware claim): `variablePointersStorageBuffer` capability (600 cases in this group alone), `VK_EXT_shader_image_atomic_int64` (198), storage texel buffer with A2B10G10R10 (18).


- NotSupported sweep of the P3 slices (2026-12-10). FACT, by reason: VariablePointersStorageBuffer 200 (600 with the through_pointers group), VK_EXT_conditional_rendering 1 030, tessellation 128+8, geometry 63+15+4, image_atomic_int64 66 (198 in the group), subgroup support in graphics stages 7, A2B10G10R10 storage texel buffer 6 (18), `out_of_alloc` 9 (CTS precondition: the buffer memory requirement is page sized because buffers are bound with page alignment, so the test cannot reach past the allocation; not a missing feature, a design property, owner to decide).
- Variable pointers done (branch varptr, series 0041; clean build without test gates re-run: 5 529 Pass, 0 Fail): `variablePointers` and `variablePointersStorageBuffer` advertised. Enabling them exposed a compiler crash (24 `*_two_buffers` cases): the translator needs the buffer descriptor at compile time and a select/phi of pointers makes it a runtime value. A new pass specializes the access per candidate descriptor (one copy per candidate, chosen by comparing the runtime descriptor). FACT: spirv_assembly variable_pointers plus robustness through_pointers 1 094 Pass, 0 Fail, 0 crash. The 3 965 NotSupported of that group are other extensions: VK_NV_raw_access_chains 2 800, VK_KHR_shader_untyped_pointers 528, shader64BitIndexing 159, tessellation 318, geometry 159.
- Robustness rule corrected (series 0040, supersedes 0039): stores are never merged under robustBufferAccess, loads are merged up to one vec4. The earlier 16 byte cap was not enough for scalar stores widened into a vec4 (through_pointers writes 4B_in_memory_with_scalar_*).
- New pending items from this sweep: VK_EXT_conditional_rendering (1 030 cases here), `VK_KHR_shader_untyped_pointers` (528), `VK_NV_raw_access_chains` (2 800), `shader64BitIndexing` (159), subgroup operations in vertex/fragment stages (the whole subgroups group is 48 705 cases; `subgroupSupportedStages` is compute only), VK_EXT_shader_image_atomic_int64 (198), storage texel buffer formats: `shaderStorageImageExtendedFormats` is true but pvr_formats.c marks storage texel buffer only for a few formats (A2B10G10R10 and others of the extended set are missing).

- P17 M5, first CTS round (2026-12-10, tessellation advertised only through the test gate `PVR_TEST_TESS`, series 0042-0045). FACT: `dEQP-VK.tessellation.*` 1 098 cases (without the 16 `*indirect*` cases, which the watchdog skip list hid until the end of the round): **324 Pass, 0 Fail, 0 crash, 0 hang, 774 NotSupported**. The 774 are not tessellation: 576 need `multiViewport` (tess_io.max_in_out, level_io) and the rest need `geometryShader` (invariance.*, geometry_interaction.*).
- P17 M5, indirect draws (2026-12-10, series 0046). FACT: `vkCmdDrawIndirect` and `vkCmdDrawIndexedIndirect` with a tessellation pipeline run a GPU kernel (`cs_tess_indirect_prepare`, `usclib/tess.cl`) that reads the draw command and writes the vertex and tessellator parameters plus three dispatch records; the vertex, control and tessellator passes run as indirect dispatches (the private compute passes gained an `indirect` address). One chain of passes per draw of a multi-draw call. Limit: buffers are sized for a draw of at most 64K vertices (`PVR_TESS_INDIRECT_MAX_VERTICES`); a larger draw is dropped. FACT: the 16 `tessellation.*indirect*` cases went from 16 Fail to 16 Pass; the images of DRAW/INDIRECT and INDEXED/INDEXED_INDIRECT are byte-identical (md5) for 1 and 3 instances; full `tessellation.*` regression: **340 Pass, 0 Fail, 774 NotSupported** (same NotSupported causes). The 16 `robustness.index_access.*tess*` cases are NotSupported (VK_EXT_pipeline_robustness / VK_KHR_draw_indirect_count missing). `misc_draw.tess_factor_barrier_bug` logs about 170 kernel `Job timeout` messages while passing, with no FW context reset. Investigated 2026-12-10: FACT, the case draws 524 288 instances of a 4-point patch (2M vertices) and every vertex runs up to 160 `atomicAdd` on the same SSBO word, about 180M same-address atomics. FACT, a plain compute microbenchmark (no tessellation; `atomicAdd(v, i)` 160 times per thread, 16 384 threads and up) sustains a constant 10 Mops/s, gives the exact expected sum, and the same loop without atomics runs at about 1 000 Mops/s; 180M / 10M = 18 s against the 21 s measured for the CTS case. FACT, `trans_atomic_buffer` (`pco_trans_nir.c`) emits a single `pco_atomic` instruction, no mutex or emulation. FACT, `pvr_queue_timedout_job` (kernel, carries a `FIXME`) only stops and restarts the scheduler and does not cancel the job, so a legitimately long job prints one message per 500 ms and then completes. Conclusion: the timeouts of this case are a long job, not a tessellation hang and not a lost fence; they do not block advertising. The timeout count is the number of queues with a job in flight: the messages come in bursts of 4 every 512 ms (within 1.2 ms), and in the microbenchmark one compute queue gives 1 per burst while adding a dependent `vkCmdCopyBuffer` (transfer queue) gives 2, so a job that only waits on a dependency also times out (FACT for the 1 to 2 step; that the 4 of the CTS case are compute, geometry, fragment and transfer is INFERENCE). Atomic throughput, measured with `atomic-contention.c` (FACT): same address 10 Mops/s; 16 words in one 64 B line 13 Mops/s; one 64 B line per thread saturates at 26.7 Mops/s from 1024 threads up (time linear in work, so throughput-bound and not latency-bound). An earlier figure of 104 Mops/s was wrong (out-of-bounds indices in the test buffer) and is retracted. The generated code has a `wdf drc0` after every `atomic.add`; whether removing it would help is UNKNOWN (the saturation suggests not). UNKNOWN: whether about 27 Mops/s is the hardware limit; no document we have gives it. The real P6 problem (a job that never finishes leaving its fence unsignaled) is separate and still open.
- P17 M5, indirect draw edge cases (2026-12-10, `tessdraw-counts.c`, FACT): for count 0, instances 0, count 2 (less than the patch size), count 9 and count 11 the images of DRAW/INDIRECT and INDEXED/INDEXED_INDIRECT are byte-identical (md5), the empty ones equal the cleared image, and there is no FW context reset. An indirect draw above 64K vertices is dropped without reset. Tessellator output sizing (2026-12-10, series 0047, FACT): the fixed 512K-index buffer and 8 MB heap are gone. The first idea, a host read-back between passes, does not work as described because a command buffer is recorded before the counts exist. Instead the draw reserves device address ranges at record time (the general heap has 128 GiB of address space; a reservation costs no memory) sized for the most the draw can make, up to 64M indices per draw (`PVR_TESS_MAX_INDICES_PER_DRAW`), and `vkQueueSubmit` (`pvr_arch_queue.c`) waits for the prefix-sum compute job, reads the total from the draw descriptor and maps memory of the exact size into the ranges (`pvr_tess_fixup_apply`) before the passes that fill them. No address already recorded in the PDS programs or constant buffers changes. The heap size is the total indices times 8 bytes (a point is 8 bytes; INFERENCE that a patch never makes more points than indices, supported by the CTS and the tests below) plus 48 bytes per patch. A draw above 64M indices is dropped with a `mesa_loge` message and its second tessellator pass is skipped (before this, a dropped draw still let that pass write far past the buffer and reset the firmware: the old driver with 100 level-64 patches shows this, 1 FW reset and a blank image). The heap is also reset on every submission. Tests on the board (`tessdraw-large.c`, level-64 tesc `tesc-level64.tesc`, a grid of small triangles, one draw vs the same patches split in several draws; images compared by md5): 100 patches (1.8M indices) one draw = 4 draws = old driver with 4 draws (`57b076855c`), the old driver with one draw is blank; 1000 patches (18M indices) one draw = 20 draws; level 16, 20000 patches (23M indices) one draw = 7 draws = 40 draws; 4000 and 6000 patches (73M, 110M) dropped with the message and no FW reset; `tessellation.*` CTS: 340 Pass, 0 Fail, 774 NotSupported, no FW reset; direct, indirect and edge-case images unchanged. Follow-up (2026-12-10, series 0048, FACT unless marked): the partial image of a single large level-64 draw was the parameter buffer, not the tessellator. It happens only in polygon mode line (a 1800-patch draw makes about 11M line triangles, drawn twice with cull none); polygon mode fill of 46M indices, and the same draw with cull back or front, is complete. With the global free list limit (`PVR_GLOBAL_FREE_LIST_MAX_SIZE`) raised from 256 MiB to 1 GiB the 1800- and 1600-patch draws are byte-identical to the split ones (md5 `c7fdc15a3a`); the primitives after the buffer is full are lost. The limit is now a sixth of the RAM between 256 MiB and 1 GiB (only page entries are allocated up front). The kernel still logs `Received unknown FWCCB command 2abc006b` (a flood in long runs) and `Job timeout`; not understood yet (UNKNOWN: the kernel `process_fwccb_command` has no case for it), explained on 2026-12-10 (FACT, firmware trace `fw_trace_mask=0x542` through `/sys/kernel/debug/dri/1/pvr_params`, trace in `pvr_fw/trace_0`): `0x2abc006b` is `ROGUE_FWIF_FWCCB_CMD_UPDATE_STATS` (107), the firmware updating its out-of-memory and store counters; the driver ignores it. The 1800-patch line draw made 228 `Out of memory!` events, each pausing the tile accelerator (`PM pause TA ALLOC`), a `FREELIST_GROW` request of 256 pages (1 MiB) and a resume; the free list reached about 298 MiB, above the old 256 MiB limit. Series 0049 grows it in 16 MiB steps: FWCCB commands 301 to 25, same image (`c7fdc15a3a`), but the time (1.9 s) and the `Job timeout` count do not change, so `Job timeout` is a job running longer than the 500 ms of `drm_sched_init` (`pvr_queue_timedout_job` only prints and restarts the scheduler; it is not caused by the grow cycles). Kernel change prepared and compiled in `ktree-clean` (not installed): `process_fwccb_command` accepts `UPDATE_STATS` silently. The submit still waits for the compute job of each tessellated draw, but the DRM winsys now enables threaded submit (`supports_threaded_submit`), so the wait is in the submit thread and not in `vkQueueSubmit` of the application. A command buffer submitted again (3 times in sequence) or with simultaneous use (2 and 4 submits) renders the same image with no FW reset: the queue waits for the earlier use of the buffers before replacing them (`pvr_tess_wait_previous_use`). Limit that remains: the buffers of a draw are shared by all submissions of the command buffer, so simultaneous submissions of it are serialised, not concurrent. Regression: `synchronization.basic`, `command_buffers`, `signal_order.binary_semaphore` identical to the previous driver (24/55/771 Pass); `tessellation.*` 340 Pass, 0 Fail, 774 NotSupported; indirect edge cases identical; no new FW reset. `api.fence.*` returned no results with either driver (filter to check).
  Four causes fixed: (1) the evaluation shader runs as the vertex stage but its descriptor sets are visible to `TESS_EVALUATION`, so its binding data was never built (segfault in `pco_nir_lower_vk`; fractional_spacing, invariance isolines); (2) the mode declared only in the control shader was not given to the evaluation shader, which lost `gl_TessCoord.z` (tesscoord.*_execution_mode_in_tesc); (3) `ccw` and the lower-left domain origin had no effect outside the tess+geometry path, now the front face is reversed for the draw as the Asahi driver does (24 winding.* cases); (4) the compute vertex shader did not add firstInstance to the instance index (misc_draw.non_zero_vertex_instance).
  FACT, still open: the 16 `*indirect*` cases FAIL, because `vkCmdDrawIndirect`/`DrawIndexedIndirect` with a tessellation pipeline does not take the tessellation path (M4, indirect part). FACT: `misc_draw.tess_factor_barrier_bug` passes but raises about 159 kernel `Job timeout` per run (its vertex shader runs 160 atomics per vertex, as compute, past the 500 ms job limit): it is the P6 behaviour, not a tessellation error. `tessellationShader` therefore stays `false`; to advertise it the indirect draws must pass and the timeout case must be understood.

### 2.2.1 P17 tessellation (and P9-E geometry shader): analysis of 2026-12-09

- Current state (FACT): `tessellationShader = false` (`pvr_physical_device.c:262`); the pipeline creation hits `UNREACHABLE("Unsupported stage.")` for
  tessellation and geometry stages (`pvr_arch_pipeline.c:4592`). 7 188 of the 18 228 NotSupported cases of the small-types CTS sample are tessellation.
- Contract: VS -> TCS (per output control point, with barriers) -> fixed tessellator (isolines, triangles, quads; spacing, ordering, level up to 64)
  -> TES per generated vertex -> rasterization of the generated primitives; `patch_list` input of up to 32 control points.
- Hardware (FACT, DDK 1.18): `RGX_FEATURE_TESSELLATION` is defined only in Volcanic configs (27, 30, 35); none of the 33 Rogue configs defines it, and
  `rgxconfig_km_36.V.104.183.h` lists `COMPUTE`, `COMPUTE_OVERLAP`, 1 cluster. The VDM does take patches as input: `PATCH_LIST` topology and a 5-bit
  `patch_count` (1..32 indices) in `csbgen/rogue/vdm.xml`, which matches `maxTessellationPatchSize` 32. So the feature is not a hardware block of this
  BVNC; it must be implemented by lowering to compute. That is a design, not a hardware limit.
- Reference (FACT, in the local tree): `src/poly` is a generic compute lowering library: `cl/tessellator.h` (the tessellator), `cl/tessellation.cl`,
  `nir/poly_nir_lower_tess.c` (TCS to compute, TES to vertex shader), `nir/poly_nir_lower_gs.c` and `cl/geometry.cl` (geometry shader), `cl/restart.h`,
  `prim.h`. Asahi (`src/asahi/libagx`) uses it. The same library covers the geometry shader (P9-E), so P17 and P9-E share one framework.
- What the driver already has that this needs (FACT, from the culling work): the compute pass inserted before a render (`pvr_add_precompute_pass`),
  indirect indexed draw rewriting, bounded scratch memory in windows, a mid-render split with a barrier, an OpenCL kernel path in `pco/usclib`.
- `libpoly` is hardware neutral: besides Asahi it is used by KosmicKrisp (Vulkan on Metal). It is built only when `with_poly` is true
  (`meson.build:1047`: Asahi, `with_asahi_vk`, KosmicKrisp); `with_imagination_vk` is not in that list, so the first change is one line there.
  PCO already builds an OpenCL library through `mesa_clc` (`pco/usclib/meson.build`); the NIR lowerings of `libpoly_nir` call `libpoly` functions
  (`poly_tcs_out_address`, `poly_load_tess_coord`, ...) that some drivers must provide for their own addressing.
- Milestones: M0 build `poly` for Imagination and compile `tessellator.h` through the PCO OpenCL path; M1 one triangle patch (level 4) as a compute dispatch
  on the board against a CPU reference; M2 TCS and VS as compute; M3 TES as vertex shader with the generated index buffer as an indirect indexed draw
  (reusing the culling infrastructure); M4 pipeline and command buffer plumbing for five stages and `patch_list`; M5 CTS `tessellation.*` and advertise.
- M0 result (FACT, 2026-12-09): `with_poly` now includes `with_imagination_vk` (`meson.build`), `usclib/tess.cl` has the three kernels
  (`cs_tess_isoline_common`, `cs_tess_tri_common`, `cs_tess_quad_common`, each with a `WITH_COUNTS` variant) and `pco_clc` compiles them in about a second.
  Reaching that needed three compiler changes (patch 0029): `nir_lower_bit_size` must not lower `b2i8`/`b2i16` (the optimiser folded the conversion
  back on every iteration, the loop never converged and `pco_clc` ran until the OOM killer: that was the earlier "28 GB in ninja"); 64-bit global
  loads, stores and atomics from the OpenCL path are lowered to the `2x32` forms the translation knows; `printf_abort` is dropped.
- M1 result (FACT, 2026-12-09, board BXM-4-64, one triangle patch, outer and inner level 4, integer partitioning): the compute dispatch generates
  **19 points and 72 indices (24 triangles)**, every index below 19, every point used, and the triangles cover exactly 1.000000 of the patch area.
  The expected "15 points, 48 indices" written earlier was wrong: the D3D11 tessellator builds rings of 12, 6 and 1 points. 8 repeated runs gave the
  same result with 0 `FW context reset` in the kernel log. Image evidence: the generated geometry, drawn by the board's GPU with an indexed draw,
  against real Vulkan tessellation of the same patch on lavapipe, Intel and NVIDIA: `docs/images/tessellation-m1-board-vs-reference.png`; filled
  triangle 6 of 65 536 pixels differ from each reference (edges), the wireframe is within 32 pixels of Intel (the references differ from each other
  by up to 194). Reproduction: `docs/gpu-tessellation-kit/`.
- Private memory for precompiled kernels (FACT, patch 0030). The cause of every M1 failure was one line: `pco_clc` set `scratch_info` only when
  `data->common.scratch` was already non-zero, but the size is gathered later in `pco_postprocess_nir`. `scratch_info` stayed `{0,0}`, so the PCO took
  the scratch base and block size from shared registers 0..2, which hold the kernel arguments (the pointer `p`). A zero-initialised private struct
  then overwrote the parameters and the pointers. Found by a marker written through scratch: it landed at `p+4`, and the scratch buffer had none.
  Now `scratch_info` (registers 24..26) and `spill_info` (27..29) are always set; `pco_precomp_data` carries scratch qwords and spill dwords per
  instance (the struct grew from 8 to 12 bytes); the driver allocates one buffer for both (scratch first) and passes address and block size in the
  constant buffer. Also in 0029/0030: 64-bit `load_preamble` is split into two 32-bit loads (the translation only handles 32-bit preamble registers;
  before, the high word came back equal to the low one), and 8/16/64-bit scratch accesses become 32-bit read-modify-write.
- Refuted hypotheses (FACT, so they are not tried again): CPU/GPU cache coherency of the parameter buffer (uncached flag and `no_dma_cache` changed
  nothing, and the small kernel read the same buffer correctly); lanes other than 0 running logic (only lane 0 active: same result); register spill
  (`spill_dwords` is 0 for the triangle kernel). `usc_unified_size` was changed once on the hypothesis that shared registers live there; the
  hardware definition (`csbgen/rogue/cdm.xml`) says it is the Unified Store of temporaries (shared registers are the Common Store,
  `usc_common_size`, already computed from `const_shared_regs_count`), and the M1 result is identical with the original value 8. Reverted.
- Open (UNKNOWN): one `FW context reset` (`dm=4`, `fault_addr=0`) was seen once, in an instrumented build with extra probes, right after the first
  working run. It did not reproduce in 8 runs of the clean self-test or in the two draw runs. Cause not found; watch the kernel log in every M2+ test.
- Not done yet for P17: M2 (VS and TCS as compute), M3 (TES as vertex shader, indirect indexed draw), M4 (pipeline and command buffer, five stages,
  `patch_list`), M5 (CTS `tessellation.*`, then advertise `tessellationShader`). The M1 self-test is a temporary patch, not part of the driver.
- Design for M2-M4 (decided 2026-12-09, from reading the code; nothing of it is implemented yet):
  - FACT, vertex input today: the PDS fetches attributes by DMA and the shader reads them with `load_vtxin_pco`; `pco_nir_pvi` (`pco_nir_pvfio.c`)
    turns the raw dwords into values with `unpack_from_format`. A compute shader has no PDS vertex fetch.
  - Software vertex shader (VS as compute): reuse `pco_nir_pvi` with one change, the raw dwords come from a global load at
    `vertex_buffer_address + stride * index + offset` (the index goes through `poly_nir_load_vertex_id`, as `poly_nir_lower_sw_vs` does), instead of
    `load_vtxin_pco`. The format conversion is not rewritten. The vertex buffer table (address, stride, per binding) is part of the parameters.
  - TCS as compute: `poly_nir_lower_tcs` (one workgroup per patch, `tcs_vertices_out` invocations); inputs through the software VS output buffer.
  - Both shaders are built as internal compute pipelines with the user's pipeline layout, through the existing `pvr_compute_pipeline_compile` path
    (NIR instead of a SPIR-V stage), so descriptors and push constants work as in a normal compute shader. The tessellator kernel is already done (M1).
  - Open (UNKNOWN until read): how the addresses behind `load_tess_param_buffer_poly` and `load_vertex_param_buffer_poly` reach a compute shader
    (candidates: a reserved push constant range after the user range, or shared registers like the precompiled kernels' arguments); the vertex buffer
    unaligned 32-bit load for 16-bit attribute offsets; `patch_list` in the draw path; indirect indexed draw of the TES (reuse of the culling rewrite).
  - Rejected alternative: VS in hardware with transform feedback into memory. It reuses the vertex fetch, but the existing xfb path is a PDS stream-out
    tied to the render and would need a render split before the TCS; the software VS needs only the compute pre-pass that already exists.
- Image evidence rule (owner, 2026-12-09): every vertex/triangle/tessellation change must be shown as an image, compared with an independent reference
  (lavapipe on the development machine; Intel/NVIDIA hardware tessellation for P17), not only as pixel counts or the gate `glxgears`. Done for culling and
  polygon mode: `docs/images/culling-reference-lavapipe.png` and `docs/images/culling-board-a733.18.png`, 18 cases, 0 differing pixels
  (board library md5 f64954d8..., the packaged one). Done as an image since: the triangle patch of M1 (an indexed draw of 72 indices, also drawn in line polygon mode).
  Still to be done as images: strip/fan winding, primitive restart, indirect draws, and the other tessellation scenes (quad to circle by level, isolines,
  the three partitionings; the reference images of 14 scenes exist in `reference/` of the kit and in the lavapipe, Intel and NVIDIA runs).
- Open (UNKNOWN until tested): whether PCO compiles `poly` OpenCL (`tessellator.h` uses float math, loops, structs) and the NIR lowerings; how the five
  pipeline stages and their inter-stage buffers map onto the PVR pipeline objects and descriptors.

### 2.3 Gaps found in the documents that CLAUDE.md does not list

Owner decision (2026-12-09): nothing is out of scope. These items are part of the work, with the same method and
validation as P0-P15; their omission from `CLAUDE.md` was a gap of its draft, and `CLAUDE.md` should receive them as
P16-P22. Sizes are from the 476/1 350-case samples, so they are lower bounds.

| ID | Item | Evidence |
|---|---|---|
| P16 | Report Vulkan 1.3 | the driver reports 1.2.363; DXVK 3.2 needs 1.3; the reason was never investigated. Check which 1.3 features are missing |
| P17 | `tessellationShader` (63 cases), `meshShader` (16) | not implemented |
| P18 | `depthBounds` (174 cases), `depth_range_unrestricted`, `depth_clamp_control`, `depth_clip_control` | not implemented |
| P19 | Pipeline extensions: `shader_module_identifier` (304), `graphics_pipeline_library` (67), `shader_object` (26), `pipeline_library`, `pipeline_robustness` | not exposed |
| P20 | `conditional_rendering`, `pipelineStatisticsQuery`, `inheritedQueries`, `sampler minmax`, `protectedMemory`, `shaderFloat64`, sparse features, most `extendedDynamicState3*` members | false/absent |
| P21 | Formats: blending on some formats (179 cases), `D16_UNORM_S8_UINT` (32), 3-component 16-bit vertex formats (17) | check against the documents before any hardware claim |
| P22 | Runtime defects: first pipeline compile is synchronous; `rmmod powervr` hangs; timestamps in secondary command buffers use the CPU clock and transfer jobs carry no slots; depth bias is not applied in line/point mode, `polygonModePointSize` and `FRONT_AND_BACK` are open | inventory section 5, culling doc |

Found on 2026-12-09 in the NotSupported reasons of the small-types CTS groups (27 k cases; reasons recorded by the runner,
counted per unique case), not listed in `CLAUDE.md`:

| ID | Item | Cases in that sample |
|---|---|---|
| P23 | `longVector` (shader long vector extension) | 2 286 |
| P24 | `VK_KHR_shader_untyped_pointers` | 66 |
| P25 | `VK_KHR_variable_pointers` | 1 |

Same sample, by blocker: Tessellation 7 188, Geometry 3 594, `vertexPipelineStoresAndAtomics` 2 813, `maintenance9` 2 024,
`shaderFloat16` 160, `shaderFloat64` 96. With the small types gate on, Int8/Int16/storage groups gave Pass and 0 Fail.

### 2.4 Administrative and board items (not driver work)

- Armbian PRs (checked 2026-12-11 with `gh`): #11729, #11731, #11750 and #11792 are MERGED and approved; #11740 ("board defaults and NVMe recovery in the image") is OPEN,
  review required (reviewer EvilOlaf, last comments 2026-12-07; author and CodeRabbit replied through 2026-12-10). Nothing left to do on our side until a maintainer answers.
- Imagination forum: the first question (face culling of LINE/POINT_FILLED) is posted; the owner has not given the thread
  URL. Questions Q2-Q15 are drafted in `notes/FORUM-QUESTIONS-DRAFT.md` and are posted by the owner.
- Board, headers: RESOLVED, the item was stale. The installed `linux-headers-vendor-sun60iw2` (27.02.0-trunk) has a `Module.symvers` byte-identical to the one of the running
  kernel (`#20`, built 2026-12-09 11:55), so the headers belong to the current kernel.
- Board, PackageKit burst after login: explained (FACT, journal of the boot of 2026-12-11): `gnome-software` of the logged-in user starts about 45 s after the session
  (10:07:49), asks PackageKit to refresh the cache (cancelled by priority) and then issues 13 `resolve` transactions of about 1.3 s each, ending with `get-updates` at 10:08:22; `armbian-apt-updates`
  runs from cron at the same minute. It is GNOME Software's start-up work, not the driver or the kernel. No change made on the board (turning it off is a board setting;
  the owner decides). Cold starts on the new kernel are still not counted.
- Repository: the local edits of `docs/armbian-upstream.md` and `docs/gpu-polygon-mode-culling.md` were already committed (8c19a47, 33e8c26); the tree is clean and
  `main` was pushed to `origin` on 2026-12-11 (4 commits, up to 3ac9752).

### 2.4.1 Why the extensions that the CTS reports NotSupported are absent (checked 2026-12-11; code + `bxm-4-64.h` + DDK 1.18 headers)

Rule applied: "not implemented yet" unless official BVNC documentation says the hardware cannot do it. Neither the DDK `rgxcore_km_36.56.104.183.h` (errata and enhancements only) nor `rgx_bvnc_table_km.h`
nor `bxm-4-64.h` lists a feature that rules any of these out; the absence of a feature flag in that table is not a statement that the hardware lacks the capability.

| Feature (NotSupported cases in `t3a`) | State in the driver (FACT) | Hardware | Verdict |
|---|---|---|---|
| `VK_EXT_primitives_generated_query` (107 866) | not implemented; XFB itself works | the BVNC has `has_transform_feedback_query_bits` (counter width used by `pvr_xfb.h`); a counter for primitives generated is UNKNOWN | NOT IMPLEMENTED; pieces exist (stream query below) |
| `transformFeedbackQueries` (flag false) | `VK_QUERY_TYPE_TRANSFORM_FEEDBACK_STREAM_EXT` exists in `pvr_query.c` (create, begin/end, results) and `pvr_arch_xfb.c` adds each segment's primitive counts to the active stream query | counters read through `transform_feedback_query_bits` | IMPLEMENTED, NOT VALIDATED nor ADVERTISED: run the CTS queries, then flip the flag |
| `pipelineStatisticsQuery` (18 767) | implemented 2026-12-11 | no hardware counter table in the DDK headers; every bit has a software source (section 2.4.2) | DONE, advertised; CTS 6 100 Pass, 0 Fail; 12 675 NotSupported need geometryShader (11 054) or `inheritedQueries` (1 616) |
| `VK_EXT_graphics_pipeline_library` (15 778), `VK_EXT_shader_object` (the 243 853-case group) | not implemented | none: it is how the driver splits compile and link of pipelines | NOT IMPLEMENTED; independent of the hardware |
| `geometryShader` (2 927) and `transformFeedbackRasterizationStreamSelect` (5 645) | not implemented (analysis and milestones M0-M5 in section 2.2.0 P9-E); stream select needs geometry streams | the table shows no geometry-stage feature, only `has_gs_rta_support` (render target array index from the geometry path) | NOT IMPLEMENTED; the route is lowering to compute, which the tessellation work proves viable |
| `shaderFloat64` (362) | flag false | no FP64 feature in the table; the Imagination documents were not checked for it (UNKNOWN) | NOT IMPLEMENTED; NIR can lower doubles to integer operations (what Mesa drivers without FP64 hardware do), at a cost in speed |
| `VK_KHR_maintenance9` (48), `VK_EXT_conditional_rendering`, `inheritedQueries` | not implemented | none: runtime/driver logic | NOT IMPLEMENTED |

Nothing above is a proven hardware limit. Three items to look at first because they are cheap or unblock many cases: the XFB stream query validation, then `primitives_generated_query`, then the
`pipelineStatisticsQuery` counters that need no hardware.

### 2.4.2 Query work accepted by the owner on 2026-12-11 (full implementation, in this order)

1. `transformFeedbackQueries`. FACT from the code: the stream query exists (`pvr_query.c`, `pvr_arch_xfb.c`, PDS programs `pdsc_xfb_query_{begin,end}`, GPU copy kernel `cs_query_copy_common` writes 2 reports per query) but
   `vkGetQueryPoolResults` summed the two counters (written + needed) into one value; the specification returns both (written, needed) and the availability after them. Fixed in `pvr_query.c`
   (`pvr_xfb_query_pool_get_result`, GetQueryPoolResults). The flag stays false in the commit until the CTS passes on the board (library `lib6`, flag true, run `t3b`).
2. `primitivesGeneratedQuery`. Reach measured on the CTS list: 139 309 cases, but the geometry-shader variants (`geom`) are about 97% of them, so only vertex (about 3 000) and tessellation-evaluation (about 600)
   variants are testable before geometryShader exists. Plan: count in software from the draw parameters (known when recording for direct draws), with a PDS add-constant program emitted in the control
   stream like the XFB query programs; indexed draws with primitive restart, indirect draws and tessellated draws need the count on the GPU (index scan, draw command read, tessellator count buffer).
3. `pipelineStatisticsQuery`. Counters with a defensible source: input assembly vertices and primitives (draw parameters), vertex shader invocations, compute shader invocations (dispatch size),
   tessellation control patches and evaluation invocations (our own passes). No source is known for fragment shader invocations and clipping invocations/primitives: the DDK 1.18 headers have no counter
   table for Rogue (the `rgx_hwperf` blocks are not named per counter), so they stay UNKNOWN; the feature is advertised only when every bit has a correct source (the specification has no partial support).

#### Outcome of items 1 and 2 (2026-12-11, Mesa commits `56f12873d41` and `c8163e12732` on branch `tess-m5`)

FACT, measured on the board with library `lib6` (CTS runs `t3h`, `t3i`, `t3j`; interaction tests `xfbq`, `pgqx` in `docs/gpu-tessellation-kit/interactions/`):

- `transformFeedbackQueries` and `VK_EXT_primitives_generated_query` (`primitivesGeneratedQuery`, `primitivesGeneratedQueryWithRasterizerDiscard`; non-zero streams false) are advertised.
- CTS `transform_feedback.primitives_generated_query.*` plus `transform_feedback.simple.*` (115 765 cases, before the transform feedback fixes below): 10 015 Pass, 105 738 NotSupported (the geometry-shader variants), 6 Fail and 6 Crash,
  all in `simple.*` and fixed afterwards (see below).
- Vertex and tessellation-evaluation PGQ/XFB-query cases: all Pass (8 052/8 052 in the focused vertex cut, 1 674 `tese` Pass in `t3j`).
- Design (FACT from the code): the count of a draw is known at record time for direct draws without primitive restart (a PDS `pgq_add` program adds a constant). Indirect draws, indexed draws with
  primitive restart and tessellated draws use the kernel `cs_pgq_count_common` (usclib, one invocation) that runs before the geometry job and writes two pairs of words (16-byte aligned: the PDS 64-bit
  load ignores bit 3 of the address); `pgq_add` loads the pair and adds it to result words 0 (PGQ, or XFB written) and 1 (XFB needed).
- Two hardware/driver facts found on the way: (1) a PDS program run in the middle of a transform feedback capture clears the stream-out counters, so query updates are held back until the capture ends
  (`pgq_pending`); (2) the stream-out counter counts every primitive processed, so the written count is clamped to what the capture buffers hold (patch `PRIM_CAPACITY` in the xfb end/query programs).
- Not covered by the CTS and checked by `pgqx` (all OK): list indirect draws, tessellated indirect draw, strip with primitive restart (direct, indirect, two instances).
- `vkCmdDrawIndirectByteCountEXT` draws are counted (the count kernel reads the command generated by the vertex-count PDS program, complete after the barrier event that the path already inserts); checked by `bcnt` (4 primitives, counter 48).
  Queries begun and ended inside secondary command buffers work (`pgqs`: plain, tessellated and two draws in one query). The CTS variants of both (`concurrent.pgq_secondary_cmd_buffers`, `pipeline_statistics_*`,
  `two_xfbq_inside_pgq`) are NotSupported only because they need geometryShader, so they stay unmeasured. A query begun in a primary and drawn in a secondary command buffer is not covered.
- The "UNKNOWN effect" items are closed: a PGQ or transform feedback stream query active in the primary while `vkCmdExecuteCommands` runs is invalid usage
  (`VUID-vkCmdExecuteCommands-commandBuffer-07594`: no queries other than occlusion and pipeline statistics may be active), so there is nothing to count; queries inside a secondary work (`pgqs`).
- Transform feedback defects found by the CTS and fixed (Mesa commit `d4de3861444`; FACT, each with a minimal reproduction or the CTS case):
  1. `simple.draw_indirect[_multiview]_counter_buffer_offset_*` (6 Fail). The numbers 16, 244, 508 in the names are the vertex stride; the test uses `counterBufferOffset = 4` and no capture. The
     PDS 64-bit load is 16-byte aligned (the driver already knew this for the resume path), so `pdsc_xfb_vertex_count` read the wrong dword for a counter not at a multiple of 16.
     Reproduced with `bcnt <offset>` (offsets 8, 244, 508 failed, 0 and 16 passed); fixed by loading 16 aligned bytes and selecting the dword (patch `COUNTER_DWORD_SELECT`); `bcnt` passes for 0, 4, 8, 16, 244, 508.
  2. `simple.resume_*_null_*` (6 CRASH). `vkCmdBegin/EndTransformFeedbackEXT` read `pCounterBuffers[j]` with `pCounterBuffers == NULL` and `counterBufferCount > 0`, which the specification allows.
  3. `primitive_restart.{static,dynamic}_primitive_restart_dynamic_primitive_topology` (2 Fail). The primitive type of the stream-out unit (`primtype` in the SRC3 ptemp, 1, 2 or 3 vertices) is set when the capture
     starts, from the dynamic topology of that moment; the test calls `vkCmdSetPrimitiveTopology` after `vkCmdBeginTransformFeedbackEXT`, so the first draw ran with the default POINT_LIST (1 vertex per primitive).
     Measured with a temporary print (begin saw topology 0, the draw 4). The capture is now started again at the first draw when the vertices per primitive differ (the init program is idempotent before any draw).
  After the three fixes the whole group `dEQP-VK.transform_feedback.*` (133 719 cases, run `t3p`, 127 s) gives 10 414 Pass, 123 305 NotSupported, 0 Fail, 0 Crash. The NotSupported cases need
  geometryShader (stage variants), `transformFeedbackRasterizationStreamSelect` or non-zero streams; they are not defects of the implemented features and are measured only after those exist.
- Item 3 (`pipelineStatisticsQuery`) is the next query item. Analysis of 2026-12-11 (before any code):
  - Contract (Vulkan refpage `VkQueryPipelineStatisticFlagBits`, CTS `vktQueryPoolStatisticsTests.cpp`): 11 bits, one 32/64-bit word per enabled bit in bit order, then availability; the CTS checks every graphics
    counter with a LOWER BOUND only (vertex, IA, clipping, fragment, tessellation) and compute invocations with EXACT equality; the specification says "various device architectures will count these values differently",
    clipping primitives is "implementation-dependent" with only two conditions (one or more when a vertex is inside the clip volume and a sample is inside the primitive, zero or more otherwise), and
    `COMPUTE_SHADER_INVOCATIONS` is the only bit with an explicit "may skip/execute additional" allowance. The geometry/tessellation bits are not feature-gated by the specification (the CTS gates them per test).
  - Sources, one per bit (FACT = code/spec; INFERENCE marked):
    IA vertices / IA primitives / VS invocations: draw parameters (constants for direct draws; GPU-known for indirect, restart-indexed and ByteCount draws, handled by the existing counting kernel). VS invocations are
    the logical count (one per index); that the VDM does not reuse vertices is an INFERENCE, to be tested against an instrumented vertex shader (an atomic add per invocation) before advertising.
    Clipping invocations and clipping primitives: the primitives that leave the last pre-rasterization stage, which is what the primitives generated query already counts (same kernels); every input primitive counted once
    satisfies both conditions of the specification for clipping primitives.
    Tessellation control patches / evaluation invocations: our own compute passes know patch count and domain point count.
    Compute invocations: workgroup count x workgroup size (direct), a kernel for indirect dispatch.
    Fragment shader invocations: the DDK 1.18 HWPerf has blocks (ISP, TPU, USC, PBE, no per-counter table), read through the firmware, not through a query; no documented register. Source chosen: the fragment shader
    itself, instrumented with an atomic add (`fragmentStoresAndAtomics` is already true), compiled in only when the device was created with `pipelineStatisticsQuery`; the counter is folded into the query by a
    query sub-command that runs after the render job (the occlusion query path already closes that way), so availability is set only after the fragment job.
  - Machinery: the PDS `pgq_add` program updates 2 result words only, so statistics queries use compute kernels: begin zeroes the result words and availability, constants of direct draws are summed in the command
    buffer state and applied once at end, GPU-known counts are added by kernels, end sets availability. Not advertised until every bit has a validated source; gate `PVR_TEST_STATS` in the working copy only.
  - Not covered by the first iteration (stays documented, not hidden): `inheritedQueries` (a secondary executed inside an active statistics query needs the query known at secondary record time).

#### Outcome of item 3 (2026-12-11, Mesa commits `5013e815ad7`, `bd134dd9e25`, `2ced53ecb26`, `5be8ec9a53e`, `015293b5ad1` on `tess-m5`)
- Implemented as designed: constants of direct draws and dispatches are summed in the command buffer state; GPU-known counts (indirect, primitive restart, ByteCount, tessellated draws, indirect dispatch) come
  from the extended counting kernel and a `cs_stats_apply` kernel; clipping counts every primitive that leaves the last pre-rasterization stage. Fragment shader invocations: the fragment shader adds one per
  non-helper invocation to a counter whose address is the third entry of the poly parameter buffer (4 to 6 dwords), only when the device has `pipelineStatisticsQuery` enabled; a query sub command after the render
  job adds the counter to the query and sets availability. Queries that end in a secondary command buffer are finished by the primary after its render job.
- Evidence (FACT): test `docs/gpu-tessellation-kit/interactions/pstat.c` (direct, indexed, restart, indirect, compute direct/indirect, tessellated direct/instanced/indirect, fragments against an occlusion query,
  64-bit copy with availability) prints `RESULT pstat OK`. CTS `dEQP-VK.query_pool.statistics_query.*` (18 775 cases, run `ps3`): 6 100 Pass, 12 675 NotSupported, 0 Fail, 0 Crash. NotSupported: geometry
  shader 11 054 (geometry bits and variants, measured after M5), inherited queries 1 616 (`inheritedQueries` is false), device-address commands 5, geometryShader core feature 8.
- Failures found and fixed on the way: 24 Fails in `host_query_reset...fragment_shader_invocations.secondary.*cmdcopyquerypoolresults` (availability never set, the pending finish stayed in the secondary);
  fragment counts that included helper invocations (336 against 244 covered pixels).
- Regressions after the advertised feature (FACT, 2026-12-11, library with `pipelineStatisticsQuery` true, no `PVR_TEST_STATS`): `query_pool.*` (19 276 cases): 6 511 Pass, 12 764 NotSupported, 1 Fail =
  `concurrent_queries.secondary_command_buffer`. Cause: the timestamp written in the secondary was kept in the list of slots of the secondary's render sub command, which is dropped when the primary
  merges it (the occlusion and statistics results of the test were correct, 272 and 528); fixed in Mesa commit `61aefb13493` (the lists are moved to the primary's job), the group `concurrent_queries.*` passes
  (2 Pass). This is the Fail that section 2.3 T3 listed as present without gate. Then `occlusion_query.*` (386 Pass, 55 NotSupported), `timestamp*`, `*primitives_generated*`, `transform_feedback.*` and
  `tessellation.*`, all in one run (`reg2`, 135 274 cases): 11 140 Pass, 124 134 NotSupported, 0 Fail, 0 Crash, 0 hang. The kernel log shows 39 `Job timeout` lines while the tessellation group runs
  (counter 334 to 373, measured with that group alone): the message only means a job ran longer than 500 ms (P6, see the table in section 2.2), no test fails.
- Still INFERENCE: VS invocations equal the logical count (the CTS only checks a lower bound). Not done: `inheritedQueries`; a statistics query that spans several subpasses of a render pass is finished after
  the first render job (queries in a single subpass are what the CTS covers).


### 2.5 What is missing for Vulkan conformance (measured 2026-12-11, installed a733.20, no test gates)

Method (FACT): CTS groups `api.info.*`, `api.version_check.*`, `info.*` run on the board with `~/ctsrun/go_native.sh` (installed library, no
`PVR_TEST_*`), once at the native version and once with `MESA_VK_VERSION_OVERRIDE=1.3` (`go_native13.sh`). Results in `~/ctsrun/conf_info` and
`~/ctsrun/conf_info13` on the board.

- At the native version (the driver reports 1.2.363): 10 516 cases, 6 896 Pass, 3 619 NotSupported, 1 Fail. `info.device_mandatory_features` PASSES, so the
  Vulkan 1.2 feature requirements are met. All `vulkan1p3.*` and `vulkan1p4.*` cases are NotSupported only because the version is 1.2.
- With the 1.3 override, the three Fails are the whole list of what blocks a 1.3 claim in these groups:
  1. `info.device_mandatory_features`: `vulkanMemoryModel` and `vulkanMemoryModelDeviceScope` are not supported. They are the only mandatory 1.3 features
     missing. This is P9-B (`nir_lower_memory_model`); it is also the reason the driver stays at 1.2 (P16).
  2. `api.info.vulkan1p3_limits_validation.max_inline_uniform_total_size` Fail: `maxInlineUniformTotalSize` is 0 (P7).
  3. `info.device_extension_dependencies` Fail (also at 1.2): `VK_KHR_swapchain_maintenance1` is advertised but `VK_KHR_surface_maintenance1` is not
     in the instance extension list of the board (only `VK_EXT_surface_maintenance1`), although `pvr_instance.c` sets `.KHR_surface_maintenance1`.
     UNKNOWN why the instance does not list it (not yet read: the common WSI gating). A conformance defect that is not in any earlier list.
- Not measured here, and needed before any claim: the full CTS run (all groups, one run at the end). The correctness items of P10 (64-bit subgroup
  arithmetic, attachment without location, transform feedback with primitive restart, shared binary semaphore, queries, depth/fragment ops,
  intermittent timestamp, DEVICE_LOST/crashes, the 5 `i64/u64` HANG cases) fail or hang on features the driver ALREADY advertises, so they block
  conformance at any version. Features that are not advertised only produce NotSupported and do not block it.
- Next action: fix 3 (small, independent), then P7, then P9-B; then the P10 cases one by one with a minimal program each.

## 3. Rules that apply to every item

1. Before changing the driver: contract (Vulkan spec), hardware documents for this BVNC, code path, other drivers,
   hypothesis marked as INFERENCE, smallest experiment (`CLAUDE.md` section 3).
2. Minimal Vulkan program before the CTS; one layer at a time; do not advertise early; record Pass, Fail,
   NotSupported, Crash, Timeout and Device Lost separately.
3. Before every test: commit, working tree, absolute library path in the ICD JSON, library hash, environment, kernel
   and module version.
4. Package gate: install, reboot, graphical login on the TV, `xtest-xorg-zink.sh`, `verify-a733.sh`.
5. The driver is the only suspect; hardware claims need official documents; gaps are "not implemented yet".
6. A Wi-Fi drop of the laptop is not a board hang: run long tests detached and check progress periodically.

## 4. Lessons of 2026-12-10

- A test that reads a rendered image needs a barrier (`COLOR_ATTACHMENT_OUTPUT` to `TRANSFER`) before `vkCmdCopyImageToBuffer`; the implicit end-of-render-pass
  dependency does not order a later transfer read. The "blank tessellation scenes" were this missing barrier in the test program (copy before render with long
  compute kernels), not a driver or kernel defect; a CPU wait added as a workaround was removed. Check the test's own synchronisation before suspecting the driver's.
- A kernel timeout is a minimal-test candidate: a loop count sweep (`mesa-rebase/syncgap`) found the 500 ms boundary in three runs.

## 4.1 Lessons of 2026-12-09 that change how to work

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
