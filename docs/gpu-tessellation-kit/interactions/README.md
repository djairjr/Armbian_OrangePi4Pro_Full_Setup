# Tessellation: interactions with other features (T3)

`tess-interactions.c` checks, on the board, how the compute lowering of tessellation behaves together with
features that observe or capture what the draw produces. Each scenario computes its expected result independently.

| Scenario | What it does | Pass criterion |
|---|---|---|
| `xfb` | Transform feedback of the evaluation shader output, one patch, level 4 | 72 records (24 triangles), 19 distinct tessellation coordinates, every captured position equals the barycentric interpolation of the three patch vertices |
| `xfb2` | Two draws (levels 4 and 2, two patches) in one capture session | 90 records in draw order, no hole, the second draw continues where the first ended, values correct for each patch |
| `occ` | Precise occlusion queries around a tessellated draw, the same triangle drawn without tessellation, a patch with level 0, and two tessellated draws in one query | tessellated = plain (> 0), level 0 = 0, two draws = 2x |
| `sec` | The tessellated draw recorded in a secondary command buffer | image identical to the primary recording, and not empty |
| `sec2` | Two secondary command buffers, one patch each, executed in one primary | image identical to both patches drawn inline |

Level 4, equal spacing, triangle: the tessellator makes concentric rings of 4, 2 and 0 segments per side, so
3*4 + 3*2 + 1 = 19 points; the bands between rings hold 18 triangles and the innermost ring 6: 24 triangles.

Build (cross, in the container, as everything for the board):

```
glslangValidator -V t.vert -o spv/t.vert.spv     # and t.tesc, t.tese, t.frag
glslangValidator -V -S vert t.xvert -o spv/t.xvert.spv   # vertex shader with transform feedback (bcnt)
aarch64-linux-gnu-gcc -O1 -Wall -I<mesa>/include -o tess-interactions tess-interactions.c -ldl -lm
```

Run: `SPV=<dir with the .spv> tess-interactions xfb|xfb2|xfbq|occ|sec|sec2|pgqx|pgqs|bcnt` (with the library under test selected by
`VK_ICD_FILENAMES`). Exit code 0 and a `RESULT <name> OK` line mean pass.

Query modes: `xfbq` (transform feedback stream query, get and copy), `pgqx` (primitives generated query over indirect, tessellated
indirect and primitive-restart draws), `pgqs` (queries begun and ended inside secondary command buffers), `bcnt`
(`vkCmdDrawIndirectByteCountEXT` inside a primitives generated query).

Usage note found while writing it: `vkCmdBeginTransformFeedbackEXT` needs a graphics pipeline bound (the specification
requires it when shader objects are not used); the driver dereferences the bound pipeline there, so an application that
begins the capture before binding any pipeline is using the API incorrectly and crashes the driver.
