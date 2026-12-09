# PB dump experiment (2026-12-06) - culling stray pixels

Goal: see what the TA writes into the Parameter Buffer when a LINE-mode triangle that must be culled leaks pixels.

Pieces
- `0001-powervr-log-free-list-pages-DEBUG.patch`: kernel module debug patch (logs `pvrfl: fl=%p run=<phys hex> n=<pages>` for every page run given to a free list). Apply to `/srv/OrangePi4Pro/powervr-port/powervr/pvr_free_list.c`. Build in `ktree-clean` (see PENDING-NEXT-SESSION.md "WHICH TREE BUILDS THE BOARD MODULE"). Built module: `powervr-pbdebug.ko` (md5 ae406960...). The free-list BO cannot be read from userspace (kernel rejects it), hence the kernel log + `/dev/mem`.
- `poly.c`: test program; `POLY_SYNC=<prefix>` makes it write `<prefix>.r1` before the submit and `.r2` after the fence and wait for `<prefix>.g1` / `.g2`.
- `t.vert`/`t.frag` (front facing red, back facing green) and `t2.vert`/`t2.frag` (`POLY_DRAWID=1`: `gl_DrawID` selects red/blue) are the shaders of `poly.c`; compile them with `glslangValidator -V --vn vs_spv -o vs.h t.vert` (and `fs_spv`/`fs.h`, `vs2_spv`/`vs2.h`, `fs2_spv`/`fs2.h` with `--target-env vulkan1.1`), then cross-compile `poly.c` for the board.
- `poly.c` environment (reversed winding tests, 2026-12-09): `POLY_INDIRECT`, `POLY_INDEXED`, `POLY_I16`, `POLY_FI` (firstIndex), `POLY_FV` (firstVertex), `POLY_INST`, `POLY_NDRAW`, `POLY_RS=1|2` (primitive restart list / restart-free reference), `POLY_SEC` (secondary command buffer), `POLY_TOPO=s|f|l`, `POLY_SEL=<vertex ids>`, `POLY_N`, `POLY_BIG=<K>` (K identical triangles, huge indirect draw), `POLY_DRAWID`, `POLY_DUMP`. The scratch cap of the driver is changed with `PVR_REVERSE_SCRATCH_KB` (0 = one triangle per window).
- `pbrun.py` (batch 1: sizes 6,10,14,20, both orientations/configs), `pbrun2.py` (batch 2: orientation B, config cw, sizes 1.5..28): run as root on the board (`sudo python3 ~/pbrun.py`), they snapshot all free-list pages before and after and save the pages that changed (`<tag>.pages`: records of u64 phys addr + 4096 bytes).
- `pbmod-install.sh` / `pbmod-restore.sh`: swap the board module (keeps `powervr.ko.orig-pbdebug`), reboot.
- `ub.py`: Radxa U-Boot helper (`break`, `send`), for boot loops.
- `batch1/`, `batch2/`: the captured pages and `index.json`; `pbrun.out`, `pbrun2.out`: the console output.

Results (FACT unless marked)
- Case = triangle orientation B, front_face cw, cull back (fill is culled), polygon mode line. Leak = pixels drawn in line mode.
- Leaks (1.5, 2, 3, 4, 5, 6, 8, 10, 12, 14, 16: 7, 8, 12, 19, 23, 28, 37, 35, 31, 26, 20 px): the TA wrote 12 changed pages. No leak (20, 24, 28): 8 changed pages. The kept-CCW path (A, ccw: PPP culls): 0 changed pages (nothing reaches the PB).
- Primitive block size does NOT separate the cases: 15 words (leak at 1.5..6, 10; no leak at 20) and 17 words (leak at 4, 8, 12..16; no leak at 24, 28).
- What separates them: the leaking cases have a second pair in the control-stream page (`00000001 84000000` after `xxxxxxxx 80000000`) and one extra page (`00000086 00030100`).
- INFERENCE (not proven): with `ipf.xml` (`CS_TYPE` PRIM=0, LINK=2, TERM=3; `PRIMITIVE_FORMAT` type bits 30-31, base offset bits 0-15) `00000033`/`00000001` read as primitive references and `80000000`/`84000000` as links, i.e. leaking triangles get two primitive references. UNKNOWN: what the second reference is, and what `00000086 00030100` is.
- Missing documentation: the control-stream/tile-list format is not in the `csbgen` XML and not in the PDFs in `vendor-docs/`; the public Imagination page on the Parameter Buffer has two sentences. Patent family "Display List Control Stream Grouping In Tile Based 3D Computer Graphics System" (US 2011/0304608) describes region headers and is the best lead found.

Batch 3 (2026-12-06, `pbrun3.py`, `batch3/`, `pbrun3.out`) - FACT
- A visible kept triangle (A, cw) and the leaking culled triangle (B, cw, line mode) produce structurally identical PB pages (12 pages, same control-stream pairs `...80000000 / ...84000000`, same extra page, same primitive block; only vertex words differ). Multi-triangle draws (leak x1..3, kept x1..3, mixes) grow identically.
- Correctly culled fill triangles write 0 pages.
- So the earlier inference "leaking = two primitive references" is refuted: two reference/link pairs are the normal layout of a surviving triangle. The TA did not cull the leaking primitive; the PB shows no leak-specific signature.
- UNKNOWN: `k_line_s20_B_cw` (0 px, 8 pages, one pair only).

Documentation checked (2026-12-06)
- Found: PVRTune counter 2.50 (triangles are culled - sub-pixel, back-face, off-screen - before data is written to the PB); Introduction to PowerVR / Hardware Architecture Overview (Tiler = vertex processing, clip/project/cull, then tiling; per-tile lists point to transformed vertices; both in the PB); docs.imgtec.com performance guide pages (triangle size, the parameter buffer, advantages of face culling). `azhirnov/cpu-gpu-arch` PowerVR_Guide.md has nothing on culling.
- Not found: culling of LINE/POINT object types; control-stream / tile-list bit format. UNKNOWN.
- Open route: ask on the Imagination developer forum (not posted; needs the owner's OK and wording).
