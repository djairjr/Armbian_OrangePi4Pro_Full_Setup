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
