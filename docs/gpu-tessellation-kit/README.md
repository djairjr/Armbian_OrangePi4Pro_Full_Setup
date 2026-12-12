# Tessellation kit: image test of the compute tessellator

What this kit proves: the fixed-function tessellator of the generic Mesa `poly` library, compiled by the PCO
compiler and run as a compute dispatch on the PowerVR BXM-4-64 (BVNC 36.56.104.183, no tessellation unit), produces
the same geometry as the hardware tessellators of other GPUs. The proof is an **image**: the geometry generated on
the board is drawn by the board's GPU and compared with real Vulkan tessellation on lavapipe, Intel and NVIDIA.

Result (2026-12-09): `docs/images/tessellation-m1-board-vs-reference.png`. One triangle patch, integer
(`equal_spacing`) level 4 on all edges and inside. The board image differs from each of the three references in
6 of 65 536 pixels for the filled triangle (edge pixels). For the wireframe, the board image is within 32 pixels
of Intel, while the three references already differ from each other by up to 194 pixels (line rasterisation rules).

## Files

| File | Purpose |
|---|---|
| `tess-selftest-m1.patch` | Temporary patch for the Mesa tree (not part of the driver series). Adds a self-test that fills `struct poly_tess_params` for one triangle patch, runs the tessellator kernel through `pvr_add_precompute_pass`, checks the result in C and, with `PVR_TESS_DUMP=<file>`, writes the generated points and indices. Enabled by `PVR_TESS_SELFTEST=1` and any `vkCmdDraw`. Applies on branch `tess` of the development tree after commit `pvr: run precompiled compute kernels with private memory`; remove with `patch -R -p1`. |
| `tessdraw.c`, `d.vert`, `d.frag`, `build.sh` | Draws a geometry file (points in 16.16 barycentric `u v`, triangles as indices) with an indexed draw, using the same patch corners, 256x256 target, clear colour and colour ramp as the reference tool. Output is a PPM. |
| `m1-geometry-generated-on-board.txt` | The geometry the board's GPU generated in the 2026-12-09 run (19 points, 24 triangles), so the image can be redrawn without running the tessellator. |
| `reference/` | The tool that produced the reference images: `tess.c` draws a patch with real tessellation shaders (`t.tesc`, `t.tese`), `mk.sh` compiles them, `scenes.txt` lists the 14 scenes (triangle, quad, disk, isolines; the three spacings). |

## Reproduce

1. Build the driver with the patch applied (cross build in the `a733-mesa-build:trixie` container, see
   `docs/building-the-image.md` for the container), copy the library to the board.
2. On the board, run any Vulkan program that issues one draw with the self-test enabled and the dump path set
   (a systemd user unit, so that the DRM device is accessible):
   `PVR_TESS_SELFTEST=1 PVR_TESS_DUMP=geom.txt`. The driver prints one line to stderr:
   `TESS_M1 points=19 indices=72 triangles=24 indices_valid=1 area_ratio=1.000000`.
3. Draw it: `tessdraw fill geom.txt fill.ppm` and `tessdraw line geom.txt line.ppm` with
   `VK_ICD_FILENAMES` pointing at the library and `SPV` at the directory of the compiled `dvert.spv`/`dfrag.spv`.
4. Reference images: `reference/tess TRI equal fill 4 4 4 4 4 0 out.ppm` (and `line`) on a machine with real
   tessellation (the `tessellationShader` feature).
5. Compare pixel by pixel; keep any script that reads sizes from the board bounded (see the lessons in
   `docs/gpu-driver-consolidated-pending.md`, section 8).

## Expected values and why they are not 15 and 48

For a triangle with outer and inner level 4 and integer partitioning the D3D11 tessellator builds concentric rings:
12 points on the outer ring, 6 on the next ring and 1 in the centre, 19 points; the triangles between the rings
are 12 + 6 (outer to inner ring) and 6 (inner ring to centre), 24 triangles, 72 indices. The covered area is
checked independently: the triangles of the 19 points cover 1.000000 of the patch triangle.

## Test gate

`tess-test-gate.diff` is the local, never-committed gate (`PVR_TEST_TESS`) that advertises `tessellationShader` and its limits for testing. The boards
tests of series 0042-0049 and the CTS runs (`tessellation.*`: 340 Pass, 0 Fail, 774 NotSupported) were made with it. `tessdraw-large.c` is the big-draw
tool (options: `G` patches, `SPLIT`, `RPS`, `FILL`, `CULLBACK`, `CULLFRONT`, `SIM`, `SUBMITS`).
