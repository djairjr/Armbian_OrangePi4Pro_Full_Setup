# Open PowerVR Vulkan driver: evidence log of finished and closed work (2026-12-02 to 2026-12-11)

This file holds the detailed narrative of work that is DONE or CLOSED, moved verbatim from `docs/gpu-driver-consolidated-pending.md` on 2026-12-11 so that the pending
document lists only what is still open. Nothing here is a to-do list. Labels: FACT (measured or read in code), INFERENCE, UNKNOWN. Section numbers of the original are
kept in the titles so that older references still resolve.

## E1. Tessellation work items T1-T5 (original section 0, queue item 1)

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

## E2. Install history of packages a733.17-a733.20 (original sections 1.1 and 2.1 table rows P0, P0b, P0c)

## 1.1 Previous install (2026-12-10 night, a733.20, FACT)

Kernel `6.6.98-vendor-sun60iw2 #20`, `a733-powervr-modules 1.2.2` (patches 0001-0003), `a733-mesa-open a733.20` (series 0001-0050, library md5
`5f219babe510dcb25e963d63bed4e35e`, built from the clean worktree `mesa-a18` branch `pkg/a733.20`, no `PVR_*` test strings). Installed with
`sudo bash ~/inst20.sh` (owner types the password in a Terminal tab), which rebooted the board. After the reboot (FACT): `verify-a733.sh` 0 failures
(kernel, module, firmware, packages and holds, library md5, gnome-shell with the open stack, `vulkaninfo`); `xtest-xorg-zink.sh`: Xorg alive, glxgears
59.7 FPS, 0 SIGSEGV, gdm active; 0 firmware context resets and 0 `unknown FWCCB` messages in the journal since the boot. NOT yet confirmed: the owner
seeing the picture on the TV after this reboot (physical output counts only when the owner confirms it).

Original table rows:

| P0 | Package a733.18 (0024-0027) | DONE and installed 2026-12-09 together with kernel `#20` and `a733-powervr-modules 1.2.0` | the full CTS stays for the end | FACT: reboot, owner saw the picture from the logo to the desktop; `xtest-xorg-zink.sh` Xorg alive, 59.9 FPS, 0 SIGSEGV; library md5 `f64954d8...` equals the build; no `PVR_TEST_SMALL_TYPES`, `PVR_TRACE_P`, `PVR_DUMP_FRAG` in the library; `verify-a733.sh`: 0 failures |
| P0b | Package a733.19 (0001-0041: tessellation draw chain not advertised, `vertexPipelineStoresAndAtomics`, robust store rule, `variablePointers*`) | Installed 2026-12-10; `a733-mesa-open` a733.19, library md5 `1ba7f80e23feb9e325d21de367c79792`, built from the clean worktree `mesa-rebase/mesa-a18` branch `pkg/a733.19` (= `a733-on-fork` at `d25a8c65bac`), no `PVR_TEST_*` strings | Board rebooted by the owner; `verify-a733.sh` as non-root: all kernel, package and userspace checks pass, `vulkaninfo` shows BXM-4-64 MC1 with the session environment, 0 firmware resets. `verify-a733.sh` as root: all checks pass (the library hash in the run was the old one, script updated); owner confirmed the picture after the reboot. Still open: `xtest-xorg-zink.sh` (stops gdm, owner to run) |
| P0c | Package a733.20 (0001-0050) and modules 1.2.2 (kernel patches 0001-0003) | DONE and installed 2026-12-10 night; Mesa library md5 `5f219babe510dcb25e963d63bed4e35e` from `mesa-a18` branch `pkg/a733.20`, no `PVR_*` test strings | tessellation stays off; the owner confirms the picture on the TV | FACT: reboot, `verify-a733.sh` 0 failures, `xtest-xorg-zink.sh` Xorg alive, glxgears 59.7 FPS, 0 SIGSEGV, 0 FW resets, 0 `unknown FWCCB` since the boot |

## E3. P15 polygon mode LINE/POINT with culling: details (original section 2.1)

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

## E4. Small-types CTS sample (original section 2.2.0)

26 994 unique cases: **4 075 Pass, 0 Fail, 5 HANG (i64/u64, see P10-A/H), 22 914 NotSupported**. NotSupported by reason: Tessellation 8 946, Geometry 4 473,
vertexPipelineStoresAndAtomics 3 307, longVector 3 429 (2 310 + 1 119), maintenance9 2 436 (1 236 + 1 200), shaderFloat16 (80+80+48+48 = 256),
VK_KHR_shader_untyped_pointers 66, VK_KHR_variable_pointers 1. None of them is a small-types failure; the only P1 item left in this list is shaderFloat16.

## E5. P9-A multiViewport: investigation of 2026-12-10, CLOSED (original section 2.2.0)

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

## E6. P3 vertexPipelineStoresAndAtomics and the buffer robustness fix (original section 2.2.0)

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

## E7. P17 tessellation, M5 rounds and follow-ups of 2026-12-10 (original section 2.2.0)

- P17 M5, first CTS round (2026-12-10, tessellation advertised only through the test gate `PVR_TEST_TESS`, series 0042-0045). FACT: `dEQP-VK.tessellation.*` 1 098 cases (without the 16 `*indirect*` cases, which the watchdog skip list hid until the end of the round): **324 Pass, 0 Fail, 0 crash, 0 hang, 774 NotSupported**. The 774 are not tessellation: 576 need `multiViewport` (tess_io.max_in_out, level_io) and the rest need `geometryShader` (invariance.*, geometry_interaction.*).
- P17 M5, indirect draws (2026-12-10, series 0046). FACT: `vkCmdDrawIndirect` and `vkCmdDrawIndexedIndirect` with a tessellation pipeline run a GPU kernel (`cs_tess_indirect_prepare`, `usclib/tess.cl`) that reads the draw command and writes the vertex and tessellator parameters plus three dispatch records; the vertex, control and tessellator passes run as indirect dispatches (the private compute passes gained an `indirect` address). One chain of passes per draw of a multi-draw call. Limit: buffers are sized for a draw of at most 64K vertices (`PVR_TESS_INDIRECT_MAX_VERTICES`); a larger draw is dropped. FACT: the 16 `tessellation.*indirect*` cases went from 16 Fail to 16 Pass; the images of DRAW/INDIRECT and INDEXED/INDEXED_INDIRECT are byte-identical (md5) for 1 and 3 instances; full `tessellation.*` regression: **340 Pass, 0 Fail, 774 NotSupported** (same NotSupported causes). The 16 `robustness.index_access.*tess*` cases are NotSupported (VK_EXT_pipeline_robustness / VK_KHR_draw_indirect_count missing). `misc_draw.tess_factor_barrier_bug` logs about 170 kernel `Job timeout` messages while passing, with no FW context reset. Investigated 2026-12-10: FACT, the case draws 524 288 instances of a 4-point patch (2M vertices) and every vertex runs up to 160 `atomicAdd` on the same SSBO word, about 180M same-address atomics. FACT, a plain compute microbenchmark (no tessellation; `atomicAdd(v, i)` 160 times per thread, 16 384 threads and up) sustains a constant 10 Mops/s, gives the exact expected sum, and the same loop without atomics runs at about 1 000 Mops/s; 180M / 10M = 18 s against the 21 s measured for the CTS case. FACT, `trans_atomic_buffer` (`pco_trans_nir.c`) emits a single `pco_atomic` instruction, no mutex or emulation. FACT, `pvr_queue_timedout_job` (kernel, carries a `FIXME`) only stops and restarts the scheduler and does not cancel the job, so a legitimately long job prints one message per 500 ms and then completes. Conclusion: the timeouts of this case are a long job, not a tessellation hang and not a lost fence; they do not block advertising. The timeout count is the number of queues with a job in flight: the messages come in bursts of 4 every 512 ms (within 1.2 ms), and in the microbenchmark one compute queue gives 1 per burst while adding a dependent `vkCmdCopyBuffer` (transfer queue) gives 2, so a job that only waits on a dependency also times out (FACT for the 1 to 2 step; that the 4 of the CTS case are compute, geometry, fragment and transfer is INFERENCE). Atomic throughput, measured with `atomic-contention.c` (FACT): same address 10 Mops/s; 16 words in one 64 B line 13 Mops/s; one 64 B line per thread saturates at 26.7 Mops/s from 1024 threads up (time linear in work, so throughput-bound and not latency-bound). An earlier figure of 104 Mops/s was wrong (out-of-bounds indices in the test buffer) and is retracted. The generated code has a `wdf drc0` after every `atomic.add`; whether removing it would help is UNKNOWN (the saturation suggests not). UNKNOWN: whether about 27 Mops/s is the hardware limit; no document we have gives it. The real P6 problem (a job that never finishes leaving its fence unsignaled) is separate and still open.
- P17 M5, indirect draw edge cases (2026-12-10, `tessdraw-counts.c`, FACT): for count 0, instances 0, count 2 (less than the patch size), count 9 and count 11 the images of DRAW/INDIRECT and INDEXED/INDEXED_INDIRECT are byte-identical (md5), the empty ones equal the cleared image, and there is no FW context reset. An indirect draw above 64K vertices is dropped without reset. Tessellator output sizing (2026-12-10, series 0047, FACT): the fixed 512K-index buffer and 8 MB heap are gone. The first idea, a host read-back between passes, does not work as described because a command buffer is recorded before the counts exist. Instead the draw reserves device address ranges at record time (the general heap has 128 GiB of address space; a reservation costs no memory) sized for the most the draw can make, up to 64M indices per draw (`PVR_TESS_MAX_INDICES_PER_DRAW`), and `vkQueueSubmit` (`pvr_arch_queue.c`) waits for the prefix-sum compute job, reads the total from the draw descriptor and maps memory of the exact size into the ranges (`pvr_tess_fixup_apply`) before the passes that fill them. No address already recorded in the PDS programs or constant buffers changes. The heap size is the total indices times 8 bytes (a point is 8 bytes; INFERENCE that a patch never makes more points than indices, supported by the CTS and the tests below) plus 48 bytes per patch. A draw above 64M indices is dropped with a `mesa_loge` message and its second tessellator pass is skipped (before this, a dropped draw still let that pass write far past the buffer and reset the firmware: the old driver with 100 level-64 patches shows this, 1 FW reset and a blank image). The heap is also reset on every submission. Tests on the board (`tessdraw-large.c`, level-64 tesc `tesc-level64.tesc`, a grid of small triangles, one draw vs the same patches split in several draws; images compared by md5): 100 patches (1.8M indices) one draw = 4 draws = old driver with 4 draws (`57b076855c`), the old driver with one draw is blank; 1000 patches (18M indices) one draw = 20 draws; level 16, 20000 patches (23M indices) one draw = 7 draws = 40 draws; 4000 and 6000 patches (73M, 110M) dropped with the message and no FW reset; `tessellation.*` CTS: 340 Pass, 0 Fail, 774 NotSupported, no FW reset; direct, indirect and edge-case images unchanged. Follow-up (2026-12-10, series 0048, FACT unless marked): the partial image of a single large level-64 draw was the parameter buffer, not the tessellator. It happens only in polygon mode line (a 1800-patch draw makes about 11M line triangles, drawn twice with cull none); polygon mode fill of 46M indices, and the same draw with cull back or front, is complete. With the global free list limit (`PVR_GLOBAL_FREE_LIST_MAX_SIZE`) raised from 256 MiB to 1 GiB the 1800- and 1600-patch draws are byte-identical to the split ones (md5 `c7fdc15a3a`); the primitives after the buffer is full are lost. The limit is now a sixth of the RAM between 256 MiB and 1 GiB (only page entries are allocated up front). The kernel still logs `Received unknown FWCCB command 2abc006b` (a flood in long runs) and `Job timeout`; not understood yet (UNKNOWN: the kernel `process_fwccb_command` has no case for it), explained on 2026-12-10 (FACT, firmware trace `fw_trace_mask=0x542` through `/sys/kernel/debug/dri/1/pvr_params`, trace in `pvr_fw/trace_0`): `0x2abc006b` is `ROGUE_FWIF_FWCCB_CMD_UPDATE_STATS` (107), the firmware updating its out-of-memory and store counters; the driver ignores it. The 1800-patch line draw made 228 `Out of memory!` events, each pausing the tile accelerator (`PM pause TA ALLOC`), a `FREELIST_GROW` request of 256 pages (1 MiB) and a resume; the free list reached about 298 MiB, above the old 256 MiB limit. Series 0049 grows it in 16 MiB steps: FWCCB commands 301 to 25, same image (`c7fdc15a3a`), but the time (1.9 s) and the `Job timeout` count do not change, so `Job timeout` is a job running longer than the 500 ms of `drm_sched_init` (`pvr_queue_timedout_job` only prints and restarts the scheduler; it is not caused by the grow cycles). Kernel change prepared and compiled in `ktree-clean` (not installed): `process_fwccb_command` accepts `UPDATE_STATS` silently. The submit still waits for the compute job of each tessellated draw, but the DRM winsys now enables threaded submit (`supports_threaded_submit`), so the wait is in the submit thread and not in `vkQueueSubmit` of the application. A command buffer submitted again (3 times in sequence) or with simultaneous use (2 and 4 submits) renders the same image with no FW reset: the queue waits for the earlier use of the buffers before replacing them (`pvr_tess_wait_previous_use`). Limit that remains: the buffers of a draw are shared by all submissions of the command buffer, so simultaneous submissions of it are serialised, not concurrent. Regression: `synchronization.basic`, `command_buffers`, `signal_order.binary_semaphore` identical to the previous driver (24/55/771 Pass); `tessellation.*` 340 Pass, 0 Fail, 774 NotSupported; indirect edge cases identical; no new FW reset. `api.fence.*` returned no results with either driver (filter to check).
  Four causes fixed: (1) the evaluation shader runs as the vertex stage but its descriptor sets are visible to `TESS_EVALUATION`, so its binding data was never built (segfault in `pco_nir_lower_vk`; fractional_spacing, invariance isolines); (2) the mode declared only in the control shader was not given to the evaluation shader, which lost `gl_TessCoord.z` (tesscoord.*_execution_mode_in_tesc); (3) `ccw` and the lower-left domain origin had no effect outside the tess+geometry path, now the front face is reversed for the draw as the Asahi driver does (24 winding.* cases); (4) the compute vertex shader did not add firstInstance to the instance index (misc_draw.non_zero_vertex_instance).
  FACT, still open: the 16 `*indirect*` cases FAIL, because `vkCmdDrawIndirect`/`DrawIndexedIndirect` with a tessellation pipeline does not take the tessellation path (M4, indirect part). FACT: `misc_draw.tess_factor_barrier_bug` passes but raises about 159 kernel `Job timeout` per run (its vertex shader runs 160 atomics per vertex, as compute, past the 500 ms job limit): it is the P6 behaviour, not a tessellation error. `tessellationShader` therefore stays `false`; to advertise it the indirect draws must pass and the timeout case must be understood.

## E8. P17 tessellation and geometry shader: analysis and M0-M3 of 2026-12-09 (original section 2.2.1)

Correction of 2026-12-11: the sentence below "So the feature is not a hardware block of this BVNC" is stronger than the sources. What is FACT: the DDK defines `RGX_FEATURE_TESSELLATION`
only for Volcanic configs; the closed driver does not expose tessellation here; the Imagination ISA reference lists `TESSW` ("Tessellator data write"). No official document says
this part cannot tessellate; whether a usable hardware path exists is UNKNOWN. The lowering to compute was chosen because no hardware path is known.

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

## E9. Why the CTS NotSupported extensions are absent (original section 2.4.1, checked 2026-12-11)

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

## E10. Query work of 2026-12-11 (original section 2.4.2)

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

## E11. Administrative items resolved (original section 2.4)

- Board, headers: RESOLVED, the item was stale. The installed `linux-headers-vendor-sun60iw2` (27.02.0-trunk) has a `Module.symvers` byte-identical to the one of the running
  kernel (`#20`, built 2026-12-09 11:55), so the headers belong to the current kernel.
- Board, PackageKit burst after login: explained (FACT, journal of the boot of 2026-12-11): `gnome-software` of the logged-in user starts about 45 s after the session
  (10:07:49), asks PackageKit to refresh the cache (cancelled by priority) and then issues 13 `resolve` transactions of about 1.3 s each, ending with `get-updates` at 10:08:22; `armbian-apt-updates`
  runs from cron at the same minute. It is GNOME Software's start-up work, not the driver or the kernel. No change made on the board (turning it off is a board setting;
  the owner decides). Cold starts on the new kernel are still not counted.
- Repository: the local edits of `docs/armbian-upstream.md` and `docs/gpu-polygon-mode-culling.md` were already committed (8c19a47, 33e8c26); the tree is clean and
  `main` was pushed to `origin` on 2026-12-11 (4 commits, up to 3ac9752).

## E12. Vulkan conformance measurements of the info groups (original section 2.5, measured on a733.20)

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

## E13. nullDescriptor (A4), measured 2026-12-11

Group `dEQP-VK.robustness.robustness2.*null_descriptor*`, 30 356 cases, run on the board with `wd.py` (watchdog, 90 s stall limit).

- Before (a733.22): 8 748 Pass, 19 628 NotSupported, 1 944 Fail, 36 CRASH.
- After (library md5 2eb06523…, branch `pkg/a733.23` of the package tree): 10 728 Pass, 19 628 NotSupported, 0 Fail, 0 CRASH, 0 HANG. The 1 980 former Fail/CRASH cases are exactly the new Pass; NotSupported did not move. No `FW context reset` in the journal during the run.
- Cause 1 (all 1 944 Fail, `sampled_image`, every stage and dimension): a null image view is written as a valid non-zero 1x1 texture state, so sampling needs no run-time test; the null-descriptor test only recognizes all-zero dwords, hence `textureSize` of a null view was 1x1 (minimal program: `size(0)=1 1`, `size(-1)=1 1`, `size(MAX)=1 1`; fetch/texture/lod/grad and `textureQueryLevels` already returned 0). The fragment-only `textureQueryLod` of the 1D and 1D-array cases failed for the same reason. Fix: bit 9 of `pck_info` marks the null state (`PVR_PCK_INFO_NULL_BIT`); the four queries return 0 when it is set (`pco_nir_tex.c`; the driver sets it in `pvr_init_null_tex_state`).
- Cause 2 (36 CRASH, `vertex_attribute_fetch`): `vkCmdBindVertexBuffers2` read `buffer->vk` of a NULL buffer. Fix: a null buffer has range 0 and the vertex-fetch PDS is generated in the bounded mode whenever `nullDescriptor` is enabled (`pvr_vertex_fetch_is_robust`), so the fetch reads the robustness buffer; the PDS entry handlers for the DDMADT size and the max index accept a null buffer.
- A2 (same session): `info.device_extension_dependencies` is a loader limitation (trixie loader 1.4.309 drops `VK_KHR_surface_maintenance1`); with loader 1.4.341 the case passes.
- Cost of the bounded vertex fetch (FACT, microbenchmark `mesa-rebase/vtxbench`: 20 draws of 600 000 offscreen vertices, 2 attributes of a 20-byte vertex, 5 repetitions, two rounds, interleaved): `nullDescriptor` off 133.7 Mvert/s on both a733.22 and the new library (no regression for applications that do not enable it); `nullDescriptor` on 86.7 Mvert/s, 35% lower. It is the worst case (nothing but vertex fetch); the effect on a real application is NOT measured. That Zink enables `nullDescriptor` is INFERENCE (not checked in the Zink source here).
- Per-draw null binding (owner decision): the bounded program is selected again only by `robustBufferAccess`; a null vertex buffer writes the zero page as address and a stride of zero in the per-draw PDS constants. Microbenchmark on the same test: `nullDescriptor` on 133.7 Mvert/s, off 133.7 Mvert/s (FACT; the 35% cost is gone). CTS group result: see the next line when the run ends.
- Not yet measured: other groups. By construction only devices with `nullDescriptor` enabled change; the CTS groups do not enable it outside `robustness2`.

## E14 — geometryShader: G0 hardware-path check and comparison with other drivers (2026-12-12)

- BVNC 36.56.104.183 declares `GS_RTA_SUPPORT` (config `rgxconfig_km_36.V.104.183.h:69`; bit 13 of the table mask is set). FACT. It says the GS can select the render-target layer; that a general GS works is INFERENCE.
- Hardware description we have: `vdm.xml` `VDM_STATE0.gs_enable/gs_present`, `ppp.xml` `GS_OUTPUT_TOPOLOGY` (point list, line strip, tri strip), ISA `uvsw.emit`. FACT.
- Not documented anywhere local (vdm.xml, DDK 1.18, PowerVR SDK docs, vendor-docs): the payload of the "GS info" block in the VDM stream (GS PDS data/code addresses, output size) and how the GS gets vertex counts. `VDM_STATE2..5` describe only the VS. UNKNOWN.
- Other drivers (Mesa tree `mesa-tess`): v3dv (GS in hardware, two variants, binning and render), Turnip (GS in hardware, input primitive/vertex strides in constants, `VARYING_SLOT_GS_VERTEX_FLAGS_IR3` for emits), NVK (hardware GS stage), PanVK (`geometryShader = false`), Asahi (compute lowering through `poly_nir_lower_gs` in `src/poly`: count shader, pre-GS and rasterization draw). None gives the PowerVR layout; they give the contract (strides, emit tracking, topology).
- Consequence: the native path needs the unknown GS info layout first; the `src/poly` path already shares the tessellation infrastructure.

## E15 — Closed vendor stack as an oracle (2026-12-12; a733.22 board booted with `pvrsrvkm` + `libVK_IMG 24.2`)

Method: board switched with `a733-gpu-select vendor`, desktop left running, CTS `deqp-vk` with `VK_ICD_FILENAMES=img_icd.json`, `WAYLAND_DISPLAY`/`DISPLAY` unset (with them set the vendor ICD hangs inside deqp). The vendor result says what the hardware can do through the closed driver; it is evidence, not a specification. Raw results: `closed-probe/results/vendor-cts-*.tsv` (outside the repository). The same patterns have NOT yet been run on our driver on the same day, so no "ours" column is claimed here.

| Group | Cases | Pass | NotSupported | Fail |
|---|---|---|---|---|
| renderpass1 `resolve_into_3d_image` (A6) | 10 | 10 | 0 | 0 |
| dynamic rendering `ignore_ds_aspect` (A5) | 144 | 108 | 36 | 0 |
| `depth_stencil_resolve`, d32_sfloat_s8_uint, 2 and 4 samples (A5) | 2 560 | 420 | 2 116 | **24** (all `depth_zero_*` / `depth_none_stencil_zero`: the vendor fails them too) |
| `low_resolution_z` (A5) | 457 | 364 | 93 | 0 |
| `zero_initialize_workgroup_memory.max_workgroups` (A1) | 9 | 3 | 6 | 0 |
| occlusion queries (A7-E) | 441 | 386 | 55 | 0 |
| all `query_pool.*` | 19 276 | 403 | 18 873 | 0 |
| `*timestamp*` (A7-G) | 1 094 | 369 | 725 | 0 |
| subgroup arithmetic 64-bit (A7-A) | 1 428 | 504 | 924 | 0 |
| `attachment_no_location` (A7-B) | 23 | 23 | 0 | 0 |
| `shared_binary_semaphore` (A7-D) | 5 730 | 0 | 5 730 | 0 (feature not advertised: no oracle) |
| `memory_model.message_passing.core11.u32.coherent` (B1) | 284 | 43 | 241 | 0 |
| 16-bit storage (B3) | 2 970 | 1 210 | 1 760 | 0 |
| 8-bit storage (B3) | 439 | 193 | 246 | 0 |

Vendor Vulkan 1.3.277 (`closed-probe/results/vendor-vulkaninfo.txt`): one queue family (graphics+compute+transfer+sparse, 2 queues); true: `vertexPipelineStoresAndAtomics`, `fragmentStoresAndAtomics`, `vulkanMemoryModel`(+DeviceScope), `shaderFloat16/Int16/Int8/Int64`, `sparseBinding`, `sparseResidencyBuffer/Image2D/Image3D`, `conditionalRendering`, `timelineSemaphore`, `bufferDeviceAddress`, `robustImageAccess`, `subgroupSize=1`, `maxInlineUniformTotalSize=1024`, `timestampPeriod=512`; false: `geometryShader`, `tessellationShader`, `depthBounds`, `multiViewport`, `descriptorIndexing`, `textureCompressionBC`, `pipelineStatisticsQuery`, `shaderBufferInt64Atomics`, `fillModeNonSolid`, `inheritedQueries`.

Vendor GLES 3.2 (build 24.2@6603887), offscreen via `EGL_PLATFORM=surfaceless` (`closed-probe/gles/g.c`): `GL_EXT_geometry_shader` and `GL_EXT_tessellation_shader` are advertised and a minimal GS and a minimal TCS/TES program link and draw correctly; DXT1, DXT5 and RGTC1 uploads give `GL_INVALID_ENUM` (no dxt/s3tc/rgtc/bptc in the extension list); ETC2 and ASTC LDR are present. Capture with `spy.so` (kernel bridge calls of the vendor UMD, logs in `closed-probe/results/spy/log.{nogs,gs,tess}.txt`; bridge ids from `services/include/rgx_bridge.h`: 128 = RGXTQ, 129 = RGXCMP (compute), 130 = RGXTA3D): the draw with a geometry shader, the draw with a tessellation pipeline and the draw with a plain vertex shader each issue exactly ONE `RGXKickTA3D2` (130:12), ZERO compute kicks (no bridge 129 call at all) and the same 3 transfer calls; the GS draw has the identical bridge-call sequence as the plain draw (162 calls each), the tessellation draw only 11 more calls, all memory allocations (bridge 6). FACT: the closed GLES driver does NOT lower geometry or tessellation to a compute dispatch. INFERENCE: both run inside the geometry (TA) pipeline of the single render kick, consistent with the `gs_enable`/`tess_enable`/`gs_present` bits in `VDM_STATE0`, `GS_OUTPUT_TOPOLOGY` and the ISA `UVSW`/`TESSW`; not proven because the VDM control stream was not located (a scan of the render-node mappings for INDEX_LIST/STREAM_TERMINATE words found nothing; the kick input struct of the 24.2 UMD is 146 bytes and differs from the DDK 1.18 layout).

### E15b — Kernel side of the vendor stack (`pvrsrvkm` 24.2 debugfs) does not expose the control stream (2026-12-12)

FACT (root capture with a GS draw held alive, `closed-probe/results/debugfs/`): `/sys/kernel/debug/pvr` has `status`, `version`, `gpu00/{debug_dump,firmware_trace,firmware_mappings,power_timing_stats,apphint}` and `buildvar`. The memory-info entries of the DDK source (`gpu_mem_area`, `mem_area`, `devicemem_history`) and `rgxregs` are NOT built into this module, and none of the present entries reads GPU memory. `debug_dump` holds driver state, FW contexts (empty CCBs), sync timelines and the FW trace setting (`Debug log type: none`); it printed "RGX power is down. No registers dumped" (the GPU had already powered off), so it has no VDM register or stream. The GS and plain captures differ only in counters. Also seen: vendor DVFS ran at 800 MHz here. Conclusion: the kernel side gives no way to read the VDM control stream; the stream layout of the GS block must come from elsewhere (disassembly of the vendor UMD `libsrv_um`/`libGLESv2_PVR_MESA`, comparison of the GS code and state regions that exist only in the GS capture, or an experiment on our driver with `gs_enable`).

### E16 — The GS block of the VDM state word, decoded from the closed GLES UMD (2026-12-12)

Method: Ghidra 12.2 headless on the vendor `libGLESv2_PVR_MESA.so` 24.2 (project and decompiled output stay under `/srv/OrangePi4Pro/closed-probe/ghidra/`, not in the repository because the code is closed), starting from the strings `emutess_vdmctl`, `EmuTess_EmitStatePhase2_TEGS`, `Flush TE GS`, `creating dummy GS for FFTess shader`. The function that appends the VDM state update to the control stream is `FUN_001d5f04` (the one named `EmuTess_EmitStatePhase2_TEGS…`; it is also the generic per-draw state emitter, not tessellation-only).

FACT (decompiled code):
- Header word = `0x40000004` (block_type 2 = VDM_STATE_UPDATE, bit 2) | `FUN_001cf4b0()` (cam/flat-shade bits) | presence flags; with a cut index it adds `0x10000020` (bits 28 and 5) and one dword.
- `vs_data_addr_present` (bit 27, `0x8000000`) is followed by ONE dword: `(pds_data_addr >> 4) << 4`.
- `vs_other_present` (bit 26, `0x4000000`) is followed by THREE dwords, in the order of VDM_STATE3..5 (code addr, output size `& 0x3fffffff`, and a sizes word `pds_data | temp<<6 | unified<<10 | common<<16 | max_instances<<25`).
- When the GS flag (`ctx+0x2864`) is set the header gets `|= 0x800008` (`gs_present` bit 23 plus `gs_enable` bit 3) and the GS block is FOUR dwords:
  1. `(gs_pds_data_addr >> 4) << 4`
  2. `(gs_pds_code_addr + size) & ~0xf`
  3. info word: `output_size (bits 0..7 in practice) | (x & 0x3ff) << 8 | (n - 1) << 18 | max << 23`, where `n` is read from the GS program info (`+0x84`) and `max` is `min(0x40 / vertex_stride, work-per-task / …)` (the code limits a task to at most 0x1000 vertex outputs and 31 units).
  4. sizes word with the VDM_STATE5 layout (pds data size, temp size, unified size, common size, and `max_instances` at bits 25..29 computed as `(0x900 / (stride * (outputs + 1 or 5) * 4) + 3) & ~3`, forced to 1 when the program flag `0x200` is set).
- The "dummy GS" for fixed-function tessellation uses the same block with constants (`0x100 | 1 | max << 23`), so a GS stage is also the mechanism the vendor uses to run TE.
- Order inside the stream is: header, cut index, vs data addr, vs other (3), then the GS block (4), then the DS/HS blocks. The `vdm.xml` of Mesa has no struct for the GS, HS and DS blocks, so this is not documented elsewhere.

INFERENCE: the GS block mirrors the VS blocks (data addr, code addr, output size plus extras, STATE5-style sizes). The meaning of the bit ranges of dword 3 (8..17, 18..22, 23..) is not proven; the sources of `x`, `n` and `max` need one more pass over the program-info fields written by the vendor compiler.

NOT PROVEN: that the hardware accepts this block from our driver. The control stream itself was never captured (E15, E15b), so the layout is validated only by reading the code, not by a dump.

Consequence for B2 (geometryShader): the native path needs (a) a GS program generated by PCO with the emit and cut operations of the ISA, (b) a PDS program per GS, (c) this four-dword block and the `gs_enable` bit. Step (a) is the unknown cost, the same one as the compute-lowering alternative (`poly_nir_lower_gs`) trades against.

### E17 — GS instructions: the hardware `uvsw` emit and cut are the compiler's EMIT operations (2026-12-12)

Method: Ghidra 12.2 headless on the vendor `libusc.so` 24.2 (the shader compiler), from the assertion strings of `uniform.c`, `inst.c`, `layout.c`, `uvsw.c`.

FACT (compiler assertions):
- The vendor IR has one geometry instruction, `IEMIT` (opcode 0x8e), whose `eOperation` is asserted to be EMIT (1), CUT (2) or EMIT_THEN_CUT (3) in `uniform.c`, plus EMIT_THEN_END_TASK (5) in `inst.c`. Per-stream variants (`EMIT_STREAM`, `CUT_STREAM`, `EMITCUT_STREAM`) exist, bounded by `UF_GS_MAX_STREAM_COUNT`; `USC_MAX_GS_OUTPUTS` bounds the outputs.
- These values are identical to the open ISA field `uvsw_op` in `pco_isa.py` (`emit` 1, `cut` 2, `emit_cut` 3, `endtask` 4, `emit_endtask` 5, `write_emit_endtask` 6). The bit structures `uvsw_cut`, `uvsw_cut_imm`, `uvsw_emit_cut`, `uvsw_emit_cut_imm` already exist in the open ISA. In `pco_ops.py` only `uvsw.write`, `uvsw.emit`, `uvsw.endtask`, `uvsw.emit.endtask` and `uvsw.write.emit.endtask` are defined as operations.
- At the end of a task the compiler rewrites a final EMIT into EMIT_THEN_CUT or EMIT_THEN_END_TASK (`inst.c`), as the open compiler does for the vertex shader.
- The compiler has a shader type GEOMETRY (value 2 in the checks), and a pass that rewrites outputs of the type "vertex output" into `uvsw` writes (`uvsw.c`, applies to every stage that writes the UVS).

Consequence: the instruction side of a native GS is smaller than estimated in E16. Missing in the open driver: the ops `uvsw.cut` and `uvsw.emit.cut` in `pco_ops.py` (the encodings exist), the NIR lowering of `emit_vertex` and `end_primitive` to them, a GS program and PDS program, and the four-dword block of E16.

UNKNOWN, still the main open question: how the GS task receives its INPUT vertices (the VS outputs of the previous stage, `gl_in[]`). The `psVSOut` check in `uvsw.c` concerns outputs only. One path to answer it with data: a board experiment that runs a hand-written GS through the VDM block of E16, or reading the `libusc` functions that assign the GS input registers (`psSAOffsets`, `uDiscardFlagLinkOut`).

### E18 — B2 M0, and a compile-time defect found while checking it (2026-12-12)

M0 (branch `tess-m5`, commit `ed367ddf2cb`): `src/imagination/pco/usclib/geometry.cl` with the kernels `cs_gs_setup_indirect_common` and `cs_gs_prefix_sum_common` (single work item; the workgroup scan of `src/poly` needs local memory) compiles into the PCO library (`pco_usclib` generated, ninja exit 0). The poly parameter block read by shaders grows from 3 to 5 qwords (vertex, tessellation, fragment-statistics, geometry parameter buffer, input topology) with the matching system values in `pco_nir.c`, `pco_trans_nir.c`, `pvr_arch_pipeline.c`, `pvr_arch_cmd_buffer.c`, `pvr_cmd_buffer.h`. The geometry fields are zero until the pipeline plumbing of M1 fills them.

Regression check on the board (open driver, 2026-12-12): CTS `dEQP-VK.tessellation.*` with this build gives 340 Pass and 774 NotSupported, with zero status differences from the final tessellation run of 2026-12-10 (the 774 are the cases that need `geometryShader`).

FACT (found while checking): the run took 310 s against the 60 s recorded for the 2026-12-10 run, and every `per_vertex_block.vertex_io_array_size_*` case alone takes about 27 s of user CPU. Not caused by M0: the same cases take 245 s with the build before M0 and 245 s with the build before the A4 commits, there are no kernel job timeouts during them (0 in the window), and a debugger stack sampled three times shows the time inside the PCO compiler in `pco_shrink_vecs` and `pco_opt_comp_only_vecs`, called from `pvr_graphics_pipeline_compile`. Cause: both passes, for every vec, scanned all later instructions of the function (`pco_foreach_instr_in_func_from`), which is quadratic. Fix: one linear scan that records the highest channel read, and the component and non-component uses, of every SSA value. After the fix the nine cases take 125 s (14 s each). The remaining time is spread over the whole compiler (algebraic optimisation, out-of-SSA, register allocation) for a very large shader; no single hot spot is left. UNKNOWN: why the 2026-12-10 run was fast for the same cases (its `elapsed` may only cover a resumed part of the run).
