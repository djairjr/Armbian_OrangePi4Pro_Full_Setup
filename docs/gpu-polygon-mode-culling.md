# Polygon mode LINE/POINT with culling: consolidated measurements and documentation

Status: **open defect**, cause not found. Last updated 2026-12-06. This page gathers every measurement, every probe that
failed and every public document consulted, so the work can resume without the original session.
Labels: **FACT** = measured on the board or read in a file; **INFERENCE** = derived, not tested; **UNKNOWN** = no source.

Related: [gpu-open-driver.md](gpu-open-driver.md) (driver status), [testing.md](testing.md) (CTS results).

## 1. The defect

`fillModeNonSolid` is implemented (series patch 0022). Four CTS cases fail:
`rasterization.culling.{back_triangle_fan_reverse,back_triangle_strip_reverse,front_triangle_fan,front_triangle_strip}_line`.
They draw a few extra pixels. All four are the case where culling **keeps the clockwise (CW) face** in line mode.

## 2. How polygon mode is done (driver design)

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
- INFERENCE (untested): the fix, if one exists, acts where culling is decided for these object types, not in the PB.

## 7. Reproduction and open work

- Kit: [gpu-polygon-mode-culling-kit/](gpu-polygon-mode-culling-kit/) holds `poly.c` (the test program), the PB
  scripts `pbrun*.py`, the debug kernel patch `0001-powervr-log-free-list-pages-DEBUG.patch`, the module swap scripts,
  the console output of each batch and a README with the batch results. The raw captured pages (about 1 MB per batch)
  and the built debug module are not published; the scripts regenerate them. Needs root on the board, and the debug
  module is currently installed there (original kept as `powervr.ko.orig-pbdebug`).
- Open: analyse `s20_B_cw`; find a documented or measurable way to make the TA cull these object types; ask the
  Imagination developer forum a question built only from the facts above (not posted yet).
- Not part of this page: diagnostic `PVR_*` environment hooks in the working tree must never be packaged.
