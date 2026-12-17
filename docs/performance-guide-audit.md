# Audit of the open Vulkan driver against the PowerVR Performance Recommendations

Sources: `PowerVR.Performance Recommendations.pdf` (chapter 7, Vulkan-specific optimisations) and `PowerVR Performance
Recommendations.The Golden Rules.pdf`, both Imagination revision 1.0 of 2020-02-11, in
`/srv/OrangePi4Pro/ref/powervr-sdk/powervr-graphics.github.io/Documentation/Architecture Guides/`.
Code: `/srv/OrangePi4Pro/scratch-ts-mesa` (Mesa 26.3.1, the tree behind the library installed on the Ubuntu board), `src/imagination/vulkan/`.
Method: static reading of the code only. Nothing here was measured at run time; "present" means the code path exists, not that it
is effective.

Scope note: most of the guide addresses application developers (alpha blending, depth pre-pass, LoD, grouping draws, CPU threads,
discard, mipmaps, texture assets). Those are not driver obligations. The table lists only the recommendations that the driver itself
must honour or provide.

| Guide item (chapter 7 unless noted) | Driver state | Evidence | Status |
|---|---|---|---|
| Load op DONT_CARE / CLEAR means no load from memory | The hardware pass setup treats `DONT_CARE` as "no init op" and only loads for `LOAD` | `pvr_arch_pass.c:71`, `pvr_arch_cmd_buffer.c:4463-4474` | present, effect not measured |
| Store op DONT_CARE means no store | Store handled per attachment in the hw pass setup | `pvr_arch_hw_pass.c:1020`, `:2632` | present, effect not measured |
| Sub-passes collapsed so attachments stay on chip | `pvr_merge_subpass` merges subpasses when allocation and dependencies allow | `pvr_arch_hw_pass.c:1920` | present |
| Pipeline barriers free when nothing to wait for | `CmdPipelineBarrier2` keeps per-stage `barriers_needed` and skips geometry-to-fragment and same-stage fragment barriers; code comment says "just enough ... TODO: Complete?" | `pvr_arch_cmd_buffer.c:10447-10520` | partly present, self-declared incomplete |
| Pipeline cache | Uses the common `vk_pipeline_cache` object | `pvr_arch_pipeline.c:995,1247` | present (runtime provided) |
| Push constants in fast on-chip constant storage | Push constants are copied to a driver-side buffer and marked dirty; where they end up in hardware was not traced | `pvr_arch_cmd_buffer.c:3335-3368` | UNKNOWN |
| Lazily allocated memory and transient attachments (MSAA, deferred) | No `LAZILY_ALLOCATED` memory type and no handling of `TRANSIENT_ATTACHMENT` anywhere in the driver | grep: zero matches | NOT IMPLEMENTED |
| Host-cached memory type for CPU readback and dma-buf import | One memory type only: device local, host visible, host coherent. A FIXME in `pvr_GetMemoryFdPropertiesKHR` says dma-buf imports should use a cached type | `pvr_physical_device.c:1254`, `pvr_device.c:361` | NOT IMPLEMENTED |
| Queue family with two queues | `queueCount = PVR_MAX_QUEUES` | `pvr_physical_device.c:1352` | present, value not checked |
| Pooled descriptor sets without fragmentation | No use of `FREE_DESCRIPTOR_SET_BIT` in the driver; pooling behaviour comes from the common runtime | grep: zero matches | UNKNOWN |
| Derivative pipelines | Guide says the vendor driver does not use them either | n/a | not required |
| Blending known at pipeline creation so shaders are built without draw-time patching | The driver folds blend state into the fragment shader; `VK_EXT_color_write_enable` forces the framebuffer-fetch path (documented deviation, `notes/GPU-PERF-PLAN.md`) | project notes | present, with a known cost |
| FP16 (`mediump`) as real 16-bit arithmetic (Golden Rules, "Prefer Lower Data Precision") | Open item P1 (small types and Float16) | `CLAUDE.md` P1 | open |
| Sync rule: do not force CPU-GPU synchronisation (Golden Rules) | Not a driver obligation, but each frame the GL path waits on syncobjs for about 0.9 s per second | `docs/video-decoding.md` | open, see measurements |

Open questions this audit cannot answer without measurement: whether load/store ops are really skipped on the render targets that
zink submits for the mpv GL path; where push constants land; how large the cost of the single non-cached memory type is for the
software-decoding upload path (2 transfer jobs per video frame).

## Second pass: the whole guide against the running GL path (2026-12-17)

All 59 pages were read (geometry, textures, shaders, techniques, OpenGL ES, Vulkan). The question is whether the stack that runs on
the board (mpv, zink, our driver) follows what the guide recommends. Measured with `packages/mesa-ubuntu/diag/vklayer.c` (a Vulkan
layer that counts entry points once per second; load it with `VK_LAYER_PATH` and `VK_LOADER_LAYERS_ENABLE=VK_LAYER_A733_count`)
and `packages/mesa-ubuntu/diag/ioshim.c`. `mpv --vo=gpu --hwdec=no`, 1080p 24 fps, library `6e92dd03`.

| Guide recommendation | What the stack does | Status |
|---|---|---|
| Use `mediump`/FP16: dedicated FP16 SOP pipeline, about twice the throughput, fewer registers (shaders, register pressure, Golden Rules) | The driver reports `shaderFloat16`, `shaderInt16`, `storageBuffer16BitAccess` all false (`pvr_physical_device.c:289,305,321`, confirmed by `vulkaninfo` on the board). mpv runs desktop GL 3.3 core where `mediump` does not exist, so every shader is FP32 | NOT FOLLOWED by any layer; matches open item P1 |
| No unnecessary synchronisation, no readback mid-frame | mpv waits on syncobjs about 0.9 s per second; part of the submissions come from mpv's own GPU timers (below) | not followed |
| Performance counters and timers must stay out of the hot path (Golden Rules: profile, but do not force sync) | With GL 3.3 visible, mpv issues per second 56-70 `vkCmdWriteTimestamp`, 56-70 `vkCmdResetQueryPool`, 36-45 `vkCmdCopyQueryPoolResults`, 28-35 `vkCmdCopyBuffer` and about 35-40 `vkQueueSubmit`. With `MESA_GL_VERSION_OVERRIDE=3.2` (hides GL 3.3 timer queries) all of those disappear: queries 0, `CopyBuffer` 0, submits 6, `PipelineBarrier` 12 instead of 70 | FACT: mpv's timers cost about 100 compute jobs and 30 submits per second |
| ...but is that the bottleneck? | Same clip, 15 s, 360 frames: 292 dropped with timers, 289 without | FACT: NO. Removing the timers does not change the drops |
| Few, cheap barriers | In mpv about 7 barriers per render (`PipelineBarrier` + `PipelineBarrier2`); `es2gears` has 6 per frame | not shown to matter |
| Render in series to FBOs, clear at the start (load op CLEAR/DONT_CARE) | One `vkCmdBeginRendering` and about one draw per video frame in mpv, so the pass structure is minimal; the load/store ops themselves were not captured | partly checked |
| Upload through transfer tasks | 12-15 `CopyBufferToImage` per second (video planes) | as the guide describes |
| Warm-up of uploaded textures | not examined | UNKNOWN |

Result: the stack ignores the guide's biggest shader recommendation (FP16), and mpv adds avoidable timer work, but the measured
drop count does not move when the timers are removed. The cost model of `notes/GPU-PERF-PLAN.md` (ALU groups per shader) is the
remaining candidate; FP16 is the guide's own answer to it.

## FP16 feasibility for the mpv GL path (2026-12-17)

- FACT: the 79-patch series of the earlier Armbian image already contains float16 work: `0076` (float16 arithmetic through 32 bits),
  `0077` (16-bit I/O), `0078` (advertises `shaderFloat16`, `shaderInt8`, `shaderInt16`, 8/16-bit storage; CTS 7066 Pass, 0 Fail in
  the float16/int8/int16/storage groups) and `0079` (real `f16sop` group for add, sub, mul, mad behind `PVR_F16SOP=1`; 46 of 50
  shaders bit-identical to the 32-bit path, 4 differ by one ulp). None of them is in the tree behind the Ubuntu board's library.
  Open problem recorded in `0078`: 114 kernel job timeouts in the graphics float16 arithmetic fragment tests, cause not established.
- FACT: `0076` computes float16 through 32 bits, so it brings the feature but no speed. Only `0079` uses the FP16 pipeline the guide
  talks about, and only for four operations.
- FACT (measured with `MESA_GLSL=dump` on the board, `mpv --opengl-es=yes`, 4 s): the mpv shaders declare 130 variables `highp` and
  36 `mediump`, and every `mediump` one is a `sampler2D`. mpv does its colour arithmetic in highp on purpose. With the default
  desktop GL 3.3 core context there are no precision qualifiers at all.
- Result (FACT for mpv's shaders, INFERENCE for the consequence): even with FP16 fully implemented, mpv's shader ALU work would
  stay FP32, so FP16 cannot reduce the mpv frame cost. The guide's FP16 advice would help applications that write `mediump` shaders,
  not this player. The remaining lever for mpv is the number of instruction groups our compiler produces for its shaders
  (`notes/GPU-PERF-PLAN.md` 13.13: about 3.7-4 times the vendor compiler).

## Third pass: the compiler (PCO) against `PowerVR Low Level GLSL Optimisation` (2026-12-17)

Source: `Architecture Guides/PowerVR Low Level GLSL Optimisation.pdf` (18 pages, revision 1.0). It describes what the vendor
compiler does with each GLSL construct and how many USC cycles (instruction groups) result. Code read: `src/imagination/pco/` of the
Ubuntu tree (`scratch-ts-mesa`) and of the earlier tree (`mesa-rebase/mesa`, the 79-patch series).

| Guide statement | PCO state | Evidence | Status |
|---|---|---|---|
| Write math in MAD form (one `sop` group instead of two or three) | NIR options ask for fused multiply-add (`float_mul_add32 = has_ffma | fuse`) | `pco_nir.c:46` | followed |
| Division as reciprocal times value (`frcp`) | `lower_fdiv = true` | `pco_nir.c:54` | followed |
| `sqrt` as `frsq` then `frcp`; `pow` as `exp2(log2(x)*y)`; `exp`/`log` as scaled `fexp`/`flog` | `lower_fsqrt`, `lower_fpow` set; `fexp`/`flog` are native | `pco_nir.c:61-62` | followed (same expansion as the guide shows) |
| `abs`/`neg` free on inputs, `saturate` free on outputs | Modifier folding passes exist (`pco_opt_prep_mods`, `pco_opt_lower_mods`) and `fabs`/`fneg`/`fsat` are translated | `pco_opt.c:47,165`, `pco_trans_nir.c:3726-3778` | present, effect on real shaders not measured |
| Several instructions in one cycle: FP mad + test + `mov`/`pck`, `{fmad, mov, pck, tstg, mov}`; two `sop` plus `sopmov`; a complex op plus `mov` | Instruction grouping exists (`pco_schedule`, `pco_group_instrs`, 96-99 group maps). The earlier tree adds `pco_pair_fp` (`pco_end.c:319`, pairs FP ops and `mbyp`; measured -2.7% groups) | earlier tree only | PARTIAL in the earlier tree; ABSENT in the Ubuntu tree (no `pco_pair_fp`) |
| Redundant literal loads avoided | `pco_opt_cse_movi` (earlier series) merges identical literals; measured 183 to 164 groups on the scaler shader | earlier series | ABSENT in the Ubuntu tree |
| FP16 `sop`/`mad` pipeline, free 16 to 32 conversion | `f16sop` for add, sub, mul, mad behind `PVR_F16SOP=1` (patch `0079`); float16 otherwise computed through 32 bits (`0076`), so conversions are not free | earlier series | PARTIAL (earlier series), ABSENT in the Ubuntu tree |
| Trigonometry as `fred`, `fred`, `fsinc` plus a conditional | Not checked | | UNKNOWN |
| Vector times matrix in 8 cycles for 4x4 | Not checked against the real code | | UNKNOWN |

Reading: the guide's expression-level rules (MAD form, reciprocal, `sqrt`, `pow`) are followed. What the guide shows the vendor
compiler doing beyond that is packing several small operations into one cycle; that is exactly the part measured earlier as the
gap (vendor 55 groups against ours 117 for the same math, `notes/GPU-PERF-PLAN.md` 13.15) and it is only partly implemented
even in the earlier tree. The vendor document is external evidence for the mechanism (co-issue), so the explanation moves from
an inference made from names to a documented behaviour; the size of the remaining gap on the Ubuntu library has not been measured.
