# Polygon mode LINE/POINT with culling: consolidated measurements and documentation

Status: **fixed in the driver** on 2026-12-09 by reversing the winding (Mesa `8783ec9cc6f`, series patch 0026, section 8):
the 4 failing CTS cases pass, with no regression in 22 602 cases. **Still unknown**: why culling does not apply to
`LINE_FILLED_TRIANGLE` / `POINT_FILLED_TRIANGLE` objects in the front word, and how the hardware reads the
`TRI_LIST_EDGE` edge flags. Last updated 2026-12-26. Sections 1 to 7 describe the driver before the fix, except where noted.
This page gathers every measurement, every probe that failed and every public document consulted, so the work can resume
without the original session.
Labels: **FACT** = measured on the board or read in a file; **INFERENCE** = derived, not tested; **UNKNOWN** = no source.

Related: [gpu-open-driver.md](gpu-open-driver.md) (driver status), [testing.md](testing.md) (CTS results).

Need to Check: The Navigation Rendering Techniques Whitepaper document contains an explanation about vertices and triangles. Check in `Documentation/Whitepapers/` of the `powervr-graphics.github.io` repository, points 3.1.1 and 3.1.2

## 1. The defect

`fillModeNonSolid` is implemented (series patch 0022). With that patch alone, four CTS cases failed (they pass since patch 0026):
`rasterization.culling.{back_triangle_fan_reverse,back_triangle_strip_reverse,front_triangle_fan,front_triangle_strip}_line`.
They drew a few extra pixels. All four are the case where culling **keeps the clockwise (CW) face** in line mode.

## 2. How polygon mode is done (driver design)

This is the design of patch 0022. Since patch 0026 the clockwise case is drawn with reversed winding through the
counter clockwise path (section 8), so the leaking path in the table is no longer used.

The ISP draws a triangle as lines/points itself through the object types `LINE_FILLED_TRIANGLE` and
`POINT_FILLED_TRIANGLE` in the ISP state word (`ispa`), so there is no index translation.

| Kept face | What the driver emits | Culling done by |
|---|---|---|
| counter clockwise (CCW) | kept state in the **back** words, front word solid, two-sided on | PPP culls the solid CW triangles (exact, CTS passes) |
| clockwise (CW) | state unchanged (front word keeps the LINE/POINT object type) | nobody reliably: **this is the leaking path** |
| none | two draws, one per winding (disjoint triangle sets) | n/a (exact) |

## 3. Measurements (all FACT, board, open driver, stand-alone program `poly.c`)

1. Line/point object types in a single-sided front word draw only screen-space CW triangles, whatever `front_face` and
   `cull_mode` say. Fill mode draws both windings and culls correctly.
2. Two-sided state (word B present) with front solid draws the CCW triangle through the back word; PPP cull CW then
   removes the solid CW. All 8 combinations (cull back/front, front_face cw/ccw, line and point) are exact on the CCW path.
3. Kept-CW path leak: the stray pixels are identical with `PVR_NOCULL`, forced cull CW or CCW, and forced two-sided
   (L,L) and (L,S). A lone CCW triangle with cull back / front_face CW draws pieces of its outline inside some 16x16
   tiles; other CCW triangles draw 0 pixels.
4. The leaked pixels are always on the true outline of the triangle, never outside, a whole tile is all-or-nothing, and a
   tile leaks when all three edges cross it. Topology (list, strip, fan) is not the cause.
5. The face flag the ISP gives the fragment shader for leaked pixels says **front** (36 red, 0 green on a lone CCW
   triangle; the real CW triangle gives 230 red). A shader `discard` on `gl_FrontFacing` cannot remove them.
6. Leak size scales with the ISPA `pointlinewidth` field. The back-word depth compare mode (`dcmpmode` NEVER) does not
   change it.
7. **Parameter Buffer (PB) dump, batches 1-3 (24 + earlier cases).** The TA writes the PB in the free list; we log the
   free-list pages in a debug kernel module and read them from `/dev/mem`.
   - A **visible kept** triangle (A, cw) and the **leaking** culled triangle (B, cw, line) write structurally
     **identical** PB pages: 12 pages, the same control-stream pairs (`xxxxxxxx 80000000` / `xxxxxxxx 84000000`), the
     same extra page (`00000086 00030100`), the same primitive block (header `00000008 00468a40 00050000 502e0f00`);
     only the vertex words differ. Multi-triangle draws (1 to 3 leakers, 1 to 3 kept, mixes) grow identically.
   - Triangles culled correctly in fill mode write 0 pages.
   - Consequence: for the leaking triangle the TA did **not** cull the primitive; it reached the PB like a visible one.
   - Refuted: an earlier inference that leaking triangles carry two primitive references. The pair is the normal
     layout of any surviving triangle.
   - Decoded primitive block (`ipf.xml`): word pair 0-1 is `VERTEX_FORMAT_WORD_SIPF2` (`vf_isp_state_size` 4 words in the
     single-sided state, 6 in the two-sided state), followed by the ISP state words **stored inside the PB**: control word
     (`00050000` single-sided, `000d0000` two-sided, bit 19 = `two_sided`), ISPA with the object type (`502e0f00` =
     line-filled, `002e0f00` = solid) and ISPB. In the two-sided (CCW-kept) path the front word is solid and the back
     word is line-filled, as the driver intends. So the ISP takes its object type per primitive block from the PB, not
     from a register at draw time.
   - Same triangle B, same cull mode and front face (cw): object type TRIANGLE (fill) writes **0 pages** and 0 pixels;
     object type LINE_FILLED writes 12 pages and 28 pixels. So the only input that changes the TA result is the object
     type: the TA culling is conditioned on it (FACT as a comparison; the reason is INFERENCE).
   - UNKNOWN: case `s20_B_cw` line (0 pixels, 8 pages, only one reference pair) was not analysed.
   - Data and tools: the kit in section 7 (console output of each batch is included).

## 4. Probes that did NOT fix it (all negative, FACT)

- Single-bit XOR of every bit of `PPP_CTRL`, `ISPCTL`, ISPA/ISPB front and back words, `CTL`, BA, FB, BB: nothing makes a
  CCW triangle draw or stop leaking, except the ISPA object type itself.
- `CR_PPP_CTRL` XOR (written by userspace, `pvr_arch_job_render.c`); caveat: no positive control that the XOR reaches
  the hardware for bits without a visible effect.
- Cull mode flip / none; `pds_tri_merge_disable`; PBE `y_flip` (image byte-identical, INFERENCE: not implemented on
  BXM-4-64).
- `TRI_LIST_EDGE` topology (draws nothing for any index flag bit, 16 or 32 bit): the VDM edge-flag input format is
  undocumented.
- Fragment `discard` on face flag (item 5 above).
- Retracted: earlier "negative viewport culling defect" and "kernel-owned `CR_PPP_CTRL`" were my own test and note errors.

## 5. What the documentation says

Found and read:

| Source | What it gives |
|---|---|
| `vendor-docs/PVRTune.Counter List and Description.pdf`, counter 2.50 | Triangles (sub-pixel, back-face, off-screen) are culled **before data is written to the Parameter Buffer**; the "triangles written to PB" counters are measured after that culling. |
| `vendor-docs/Introduction_to_PowerVR_for_Developers.pdf`, `PowerVR Hardware.Architecture Overview for Developers.pdf` | The Tiler does vertex processing, clip/project/cull, then tiling; per-tile lists hold primitive lists with pointers to transformed vertex data; both live in the PB. Typical tile 32x32 (the board leaks per 16x16 tile; nothing is claimed about the difference). |
| docs.imgtec.com performance guide: *triangle size*, *the parameter buffer*, *advantages of face culling* | The TA writes a list of vertex pointers that says which tile each vertex lies in; face culling reduces TA binning and ISP rasterization; sub-pixel triangles are discarded by hardware. |
| Mesa `src/imagination/csbgen/rogue/ipf.xml` | Primitive block format: per triangle `ix_edge_flag_ab/bc/ca` (edge visibility) and `ix_bf_flag` ("triangle N is back face"). So the TA decides back-face per triangle and hands edge flags to the ISP. |
| Mesa `ppp.xml` | `pointlinewidth` is used by "lines, point-filled and line-filled triangles" (the objects exist in the hardware description). |
| azhirnov/cpu-gpu-arch `gpu/PowerVR_Guide.md` | Summary of per-tile steps only; nothing on culling. |

Not found anywhere (UNKNOWN):

- Where the TA applies culling for the `LINE_FILLED_TRIANGLE` / `POINT_FILLED_TRIANGLE` object types.
- The control-stream / tile-list bit format and the meaning of `00000086 00030100`.
- How the VDM reads `TRI_LIST_EDGE` edge flags.
- Any other open driver that uses these object types: RADV, NVK, anv, Turnip, v3dv set one rasterizer-level polygon mode
  for both faces; gallium `u_unfilled` converts to lines/points on the CPU; the closed PowerVR Vulkan driver reports
  `fillModeNonSolid = false`.
- Patent US 2011/0304608 (display list control stream grouping) is the only lead on region headers.

## 6. How the measurements and the documentation fit

- FACT + documentation: back-face culling happens in the Tiler before the PB write (PVRTune 2.50), and our
  correctly culled triangles write 0 pages. Consistent.
- FACT: the leaking triangle is in the PB exactly like a visible one, so the Tiler did not cull it.
- INFERENCE (untested): the TA culling decision does not apply to the LINE/POINT object types when they are in the
  front word, so the ISP then rejects the CCW triangle's pixels itself and misclassifies some tiles. Nothing public
  confirms or contradicts this.
- INFERENCE (untested): a fix in the hardware state, if one exists, acts where culling is decided for these object types, not in the PB.

## 7. Reproduction and open work

- Kit: [gpu-polygon-mode-culling-kit/](gpu-polygon-mode-culling-kit/) holds `poly.c` (the test program), the PB
  scripts `pbrun*.py`, the debug kernel patch `0001-powervr-log-free-list-pages-DEBUG.patch`, the module swap scripts,
  the console output of each batch and a README with the batch results. The raw captured pages (about 1 MB per batch)
  and the built debug module are not published; the scripts regenerate them. Needs root on the board, and the debug
  module is currently installed there (original kept as `powervr.ko.orig-pbdebug`).
- Open: analyse `s20_B_cw`; find a documented or measurable way to make the TA cull these object types; find the input
  format of the `TRI_LIST_EDGE` edge flags.
- Asked on the Imagination developer forum on 2026-12-15:
  [topic 4426](https://forums.imgtec.com/t/face-culling-together-with-line-point-filled-triangles-polygon-mode-on-rogue-bxm-4-64/4426).
  As of 2026-12-26 it has two replies, with hypotheses but no documentation or measurements.
- Not part of this page: diagnostic `PVR_*` environment hooks in the working tree must never be packaged.

## 8. CR_PPP_CTRL sweep (2026-12-09)

Method: temporary env hook in `pvr_arch_job_render.c` (`PVR_PPPCTRL_OR/ANDN/PRINT`, never to be committed or packaged)
that modifies the `CR_PPP_CTRL` word (base value 0x202) before it is written to the firmware stream. Board run with
the rebuilt library through a private ICD JSON, `poly8`, W=64, triangle sizes s=6/10/14 (kit geometry).

- FACT (positive control): `OR 0xC0` (`bfcull1_disable` + `bfcull2_disable`) makes a fill triangle that must be culled
  appear (676 px). The register write reaches the hardware, and both back-face cull blocks must be off together to
  change fill culling (each alone changes nothing).
- FACT: the leak reproduces (case B, cw, back, line: 28/35/26 px for s=6/10/14). `bfcull_restrict_clip`, `opengl`,
  `fccull_disable`, `oscull_disable`, `socull_disable`, `bfcull2_disable` and clearing `flush_mode` do not change it.
- FACT: `bfcull1_disable` alone removes the leak (0 px), but it also removes the correctly kept CW triangle in line
  mode (A cw line: 28 -> 0 and 68 -> 0). Fill modes and the ccw configuration are unchanged. So it is not a fix.
- INFERENCE (untested): in the cw configuration the first back-face block participates in how LINE_FILLED objects are
  presented to the ISP (all line primitives vanish without it), i.e. the leak path depends on that block's output.
- Also FACT: the full Native_SDK history (254 commits, all tags) has no example using polygon mode LINE/POINT.

Matrix (2026-12-09, same session): case cw/line/back, s=14, A = kept CW triangle (expected 68 px), B = culled CCW
triangle (expected 0). Second temporary hook `PVR_CULLMODE_OVR` overrides the PPP `cullmode`.

- FACT: with `bfcull1` enabled, A=68 and B=26 for every `cullmode` (NO_CULLING, CULL_CW, CULL_CCW). The PPP cull mode
  has no effect on LINE_FILLED objects in the front word, in either direction. This confirms the code comment that the
  PPP does not cull these objects, and means no PPP knob removes the leak.
- FACT: with `bfcull1` disabled, A=0 and B=0 for every `cullmode`, including NO_CULLING. So `bfcull1` is not acting as
  a cull for these objects; the front-word line path needs it. `bfcull2` has no effect. The ccw configuration (line
  object in the back word) is unaffected by `bfcull1_disable`.
- INFERENCE (untested): leaked pixels are not removed by any PPP stage; the only exact path is the one the driver
  already uses for CCW-kept (line object in the back word, solid front word culled by the PPP).

Winding-reversal experiment (2026-12-09, `poly8`, W=64, triangle sizes 6/10/14/20):
- FACT: the kept-CW case drawn with reversed vertex order and the opposite `frontFace` (so it takes the exact
  kept-CCW path: line object in the back word) produces a pixel-identical image (`cmp` on the PGM) to the current
  kept-CW path (28/48/68/97 px), and the culled triangle in that form gives 0 px (earlier measurements:
  `A ccw line` = 0, `B ccw line` = 28/68). So reversing the winding removes the leak without changing correct output.
- FACT: `ppp.xml`, `ipf.xml`, `cr.xml` and `vdm.xml` have no winding-reverse bit. The VDM topology enum has no
  reversed variants; the only control found is `flatshade_control` (provoking vertex).
- UNKNOWN at this step, solved below: how to reverse the winding of every primitive type in the driver (list, strip,
  fan, indexed, indirect). The viewport mirror does not work because the HW computes the winding in screen space.

Winding reversal in the driver (2026-12-09):
- First step (non-indexed, non-indirect TRIANGLE_LIST/STRIP/FAN draws in polygon mode LINE/POINT with front/back
  culling and the kept face clockwise, drawn from a generated TRI_LIST index list with every triangle reversed and
  the front face flipped, `pvr_emit_reversed_winding_draw`); all draw types are covered below.
- FACT: the 16 quad cases (strip/fan x cull x frontFace): culled = 0 px, kept = 254 px for line (4 for point), same as
  the kept-CCW path. CTS `dEQP-VK.rasterization.*` plus `*front_face*` (15267 cases) on the test library versus the
  installed library: the only differences are the 4 `rasterization.culling.{back_triangle_fan_reverse,
  back_triangle_strip_reverse,front_triangle_fan,front_triangle_strip}_line` cases, Fail -> Pass. No regressions.
- FACT: facing follows the sign of the viewport. With a negative viewport height and unchanged vertices, the kept and
  culled triangles swap (A: 247+33 px -> 0, B: 0 -> 247+33), and the driver does not compensate. Facing is a function
  of window-space positions, so no coordinate transform that keeps the image can reverse the winding; the vertex
  order of each triangle has to change.
- FACT: the generated list needs the vertex count, which direct non-indexed draws have at record time. Indexed draws
  take their indices from a buffer whose content only exists on the GPU (it can be written by an earlier transfer or
  compute command in the same submission), so remapping it needs a GPU pass; indirect draws also take the count
  from a GPU buffer. These two paths are covered by the GPU passes described below.

Reversed winding for every draw type (2026-12-09, working tree). All paths use the same rule: reverse the vertex order
of each triangle (the first vertex is kept, so flat shading is unchanged) and flip the front face, so the kept-CW
case takes the exact kept-CCW path. Reversed order per triangle t: list `(3t, 3t+2, 3t+1)`; strip `(t, t+2, t+1)`
for even t and `(t, t+1, t+2)` for odd t; fan `(t+1, 0, t+2)`.
- Non-indexed draws (direct and indirect, list/strip/fan) are drawn as a reversed triangle list as an indirect draw,
  and the vertex index is mapped by the vertex PDS program (`PVR_PDS_VERTEX_FLAGS_REVERSE_LIST/STRIP/FAN`,
  `pvr_pds_generate_vertex_primary_program`): with `x = index - base`, `q = x / 3` computed as
  `(x * 0xAAAAAAAB) >> 33`, `m = x - 3q`, the mapped index is `base + x'` with `x' = x + m - 3(m>>1)` (list),
  `q + m + (1 - (q&1)) * (m - 3(m>>1))` (strip) or `(q + 1 + (m>>1)) * (1 - (m - 2(m>>1)))` (fan). No memory is
  needed, so there is no size limit. A triangle list keeps the application's commands; strips and fans need a
  16-byte command with `3 * (n - 2)` vertices, written by the GPU kernel for indirect draws and on the CPU for direct
  draws.
- Indexed draws (direct and indirect) and primitive restart: the indices of the application live in a buffer whose
  content only exists on the GPU, and a PDS program cannot chain a fetched index into the attribute DMAs (DMA results
  go to the USC, not to PDS registers), so a compute kernel (`cs_reverse_indirect_common`, `pco/usclib/common.cl`)
  reads the application's commands and writes a `VkDrawIndexedIndirectCommand` array plus a scratch index buffer
  with the reversed triangles. With primitive restart on a strip or fan, one invocation walks the indices of the
  draw (the segments are only known from the data) and writes the valid triangles compactly with the new count.
- The kernel is a compute sub-command inserted before the graphics sub-command (`pvr_add_precompute_pass`,
  `pvr_arch_query_compute.c`); the queue makes it wait for all earlier jobs and the geometry job wait for it
  (`pvr_arch_queue.c`, `wait_on_index_remap`, `wait_on_all_previous`). In a secondary command buffer inside a render
  pass the compute passes and the barrier events are carried to the primary and linked before the primary's
  graphics sub-command (`pvr_execute_graphics_cmd_buffer`).
- Bounded memory: the scratch is `min(draws * region, cap)` with a 256 MiB cap (`PVR_REVERSE_SCRATCH_CAP`; during
  the tests it was lowered to 0 through a temporary environment variable, since removed). When the draws need more, a draw is rewritten in windows of triangles and the draws in groups.
  Every window is drawn by its own render (the existing mid-render split with a store/load of the render,
  `pvr_cmd_buffer_insert_mid_frag_barrier_event`), and the kernel of the next window waits for all earlier jobs, so
  the scratch is reused. The draw index (`gl_DrawID`) of the first draw of a group is added by the vertex PDS
  program (`PVR_PDS_CONST_MAP_ENTRY_TYPE_DRAW_ID_BASE`, `draw_state.draw_id_base`). Restart windows skip the
  triangles before the window while walking.
- A buffer written by an earlier subpass of the same render pass is seen: a dependency between subpasses that is not
  framebuffer-local (any dependency whose destination is `DRAW_INDIRECT` or `VERTEX_INPUT`) sets `flush_on_dep`
  (`pvr_arch_pass.c`) and `pvr_arch_hw_pass.c` does not merge those subpasses into one render, so the kernel of the
  later subpass runs after the earlier one. Writes to such a buffer inside one render do not reach the draws of the
  same render in any case, because the geometry of the whole render runs before its fragments.
- FACT (board): culled triangle B 26 px -> 0 and kept A 52+16 px in all paths (direct, indexed, indirect, indexed
  indirect, secondary command buffer). Direct versus rewritten comparisons on the test harness (`poly.c` in the kit):
  192 indexed-indirect triangle cases (u16/u32, firstIndex 0/2/5, firstVertex 0/3, instances 1/2, drawCount 1/2),
  the strip/fan quads, 144 non-indexed cases (list/strip/fan, cull x frontFace, firstVertex 0/3, instances 1/2,
  drawCount 1/3), primitive restart (strip and fan, cull x frontFace x viewport sign, direct and indirect, primary
  and secondary), no difference. The same set with the scratch cap at 0 (temporary knob) (one triangle per window, one draw per
  group, so every draw is split into its own renders), no difference; `gl_DrawID` with two draws split into separate
  groups: draw 1 reads id 1 (a single draw reads id 0). An indirect draw of 1.5 M triangles (4.5 M vertices, above
  the former 1 M cap) equals the direct draw; 4 M identical triangles time out in the same way with the direct and
  the indirect path (workload, not the remap).
- FACT (CTS, final library, no knob): `rasterization.*` plus the indirect, primitive restart and secondary draw groups,
  22 602 cases on the test library versus the installed one: 2957 Pass / 19 645 NotSupported against 2953 Pass / 4 Fail /
  19 645 NotSupported; the only differences are the 4 culling cases, Fail -> Pass. Committed as Mesa `8783ec9cc6f`, series
  patch 0026.
- The first attempt of the mapping failed for strips and fans only from the second triangle on: `LIMM` is a 16-bit
  immediate that is sign extended, so `0xAAAAAAAB` built as `0xAAAB | 0xAAAA << 16` was wrong and `q` was 0 for
  x >= 3. The constant is now built from 16-bit immediates with bit 15 clear.
