# Open PowerVR Vulkan driver: consolidated pending work (2026-12-09)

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

## 1. Where the driver stands

FACT (inventory of 2026-12-02/03, board package a733.17 = patches 0001-0023):

- API version reported 1.2.363; one queue family (graphics + compute + transfer, 2 queues); 114 device extensions;
  131 features advertised true; one 4.28 GiB memory heap. Not conformant: the full CTS has not been run.
- Targeted CTS groups run so far have no failures in any area listed (counts in the inventory): ASTC/ETC2, dual
  source blend, depth clamp, timestamps, occlusion with multiview, pipeline cache, vertex input dynamic state, the
  image group (9 471 cases), memory/`maintenance6` (2 645), `robustImageAccess`, `ssbo.phys.layout` (27/27). The rest
  of each group is NotSupported, that is, features not implemented yet.
- Repository series: 0001-0025. 0024 and 0025 (register allocator fixes) are committed but not packaged.
- Applications: Terraria (Vulkan direct), Stardew (wined3d/Zink) and Luanti run; Stremio plays.

## 1.1 Installed on the board (2026-12-09, FACT)

Kernel `6.6.98-vendor-sun60iw2 #20` (config: ACL on tmpfs, `FHANDLE`, `PSI`, `UNIX_DIAG`, `PACKET_DIAG`, uinput; this fixed GNOME not
seeing the Bluetooth controller), `a733-powervr-modules 1.2.0`, `a733-mesa-open a733.18` (patches 0001-0027, library md5
`f64954d8b9773b9b79410849212fc4f2`). Details, commands and the lessons of the day: `notes/PENDING-NEXT-SESSION.md`, block
"READ FIRST (2026-12-09 noon)"; evidence rows in `docs/testing.md`.

## 2. Work item list

State values: DONE (pending final checks), PARTIAL, PENDING, PARKED. The order follows `PENDING-NEXT-SESSION.md`
section E first, then the roadmap order.

### 2.1 Close and package what exists

| ID | Item | State | Next action | Validation |
|---|---|---|---|---|
| P15 | Polygon mode LINE/POINT with culling | DONE and installed (patch 0026, Mesa `8783ec9cc6f`) | none; open sub-items: depth bias in line/point mode, `polygonModePointSize`, `FRONT_AND_BACK` (P22) | FACT: `rasterization.*` plus indirect/restart/secondary draw groups, 22 602 cases, no regressions, the 4 `rasterization.culling.*_line` cases Fail -> Pass |
| P0 | Package a733.18 (0024-0027) | DONE and installed 2026-12-09 together with kernel `#20` and `a733-powervr-modules 1.2.0` | the full CTS stays for the end | FACT: reboot, owner saw the picture from the logo to the desktop; `xtest-xorg-zink.sh` Xorg alive, 59.9 FPS, 0 SIGSEGV; library md5 `f64954d8...` equals the build; no `PVR_TEST_SMALL_TYPES`, `PVR_TRACE_P`, `PVR_DUMP_FRAG` in the library; `verify-a733.sh`: 0 failures |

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
| P1 | Small types: `shaderInt8/16`, `storageBuffer8/16BitAccess`, `shaderFloat16` | 4 643 (float16 group) | PARTIAL | stores/loads and 16-bit ALU lowering work in the working tree behind the TEMP gate `PVR_TEST_SMALL_TYPES` (never commit, never package); run `spirv_assembly` 8/16-bit, `shader_int16/int8`, `storage_buffer`, `shader_float16`, `zero_initialize_workgroup_memory`; then remove the gate and advertise. PDS `LIMM` is a 16-bit sign-extended immediate (found on 2026-12-09) |
| P2 | `VK_EXT_legacy_vertex_attributes` | about 4 080 | PENDING | extend the existing vertex input path (variants compile formats into the shader); compare RADV and ANV |
| P3 | `vertexPipelineStoresAndAtomics` | about 1 622 | PENDING | first find why it is false; all stages the feature covers, not only compute |
| P4 | Compute-only queue family | about 1 332 | PENDING | DDK has an independent compute context (`RGXFWIF_FWCOMPUTECTX`, DM_CDM); check the winsys and the kernel |
| P5 | `memory_priority`, `draw_indirect_count`, `multi_draw`, `maintenance8/9/10` | small | PENDING | in that order; do not enable an extension because another driver enables it cheaply |
| P6 | Kernel: job timeout leaves the fence unsignalled | `max_workgroups` | PENDING | `pvr_queue.c` (about 500 ms); do not raise the timeout |
| P7 | `maxInlineUniformTotalSize` reports 0 (minimum 256) | 1 | PENDING | `api.info.vulkan1p3_limits_validation.max_inline_uniform_total_size` |
| P8 | BC1-BC7 black output | n/a | PENDING | compare against working ETC2 texture state; each BC format separately |
| P9 | DXVK blockers: `multiViewport`, `vulkanMemoryModel`, `robustBufferAccess2`, `descriptorIndexing`, `geometryShader` | n/a | PENDING | `descriptorIndexing` is off on purpose until complete; `geometryShader` by lowering to compute (Asahi reference) is the largest item |
| P10 | CTS correctness: A 64-bit subgroup arithmetic, B attachment without location, C transform feedback with primitive restart, D shared binary semaphore, E queries, F depth/fragment ops, G intermittent timestamp, H long-run crashes and DEVICE_LOST | n/a | PENDING | one minimal case each |
| P11 | WSI assertion, power-of-two and STRIDE layouts | n/a | PENDING | cause unknown; minimal program first |
| P12 | Game performance (Terraria world pass, blend/fill rate) | n/a | PENDING | measure first |
| P13 | Reproducible Cedar image (no files copied from a running board) | n/a | PENDING | `vendor/` and `tools/` dependencies |
| P14 | Port the patches to official Mesa (`mesa-official`, `a733-on-official`) | n/a | PENDING, after P1 | PDS programs moved to `pdsc`, `args.buffer[...]`; the new PDS entries and draw-indirect variants of P15 must be ported too |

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

### 2.4 Administrative and board items (not driver work)

- Armbian PR #11740 awaits re-review, #11729 awaits a maintainer; #11731 and #11750 await reviews.
- Imagination forum: the first question (face culling of LINE/POINT_FILLED) is posted; the owner has not given the thread
  URL. Questions Q2-Q15 are drafted in `notes/FORUM-QUESTIONS-DRAFT.md` and are posted by the owner.
- Board: the PackageKit CPU burst after login is unexplained; cold starts on the new kernel are not counted; the
  headers installed on the board belong to the old kernel.
- `docs/armbian-upstream.md` and `docs/gpu-polygon-mode-culling.md` have local edits that are not committed.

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

## 4. Lessons of 2026-12-09 that change how to work

- A PDS program cannot chain a fetched value into the attribute DMAs (DMA results go to the USC), so any remap that
  needs data from memory before the vertex fetch needs a compute pass.
- The PDS `LIMM` immediate is 16 bits and sign extended; build 32-bit constants from values with bit 15 clear.
- The PDS 64-bit `MAD` accumulates into its destination: clear it before reuse.
- Subpass dependencies that are not framebuffer-local already force separate renders (`flush_on_dep`), so a
  compute pass placed before a render sees the writes of an earlier subpass.
- A test needs a case that can fail: the first indirect strip/fan tests passed on triangles with `x < 3` and hid a
  wrong constant; the 4-vertex quad with two triangles exposed it.
