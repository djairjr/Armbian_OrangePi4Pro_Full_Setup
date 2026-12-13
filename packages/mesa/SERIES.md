# Series of the open PowerVR driver (a733.21)

The patches are `git format-patch` of `e737139f66e..pkg/a733.21` (66 commits), the branch in the clean worktree `mesa-a18` that the
package `a733-mesa-open a733.21` was built from. Applying them in order on the base commit (see `BASE-COMMIT.txt`) reproduces that
tree exactly: the tree hash after `git am` equals the hash of the branch (checked 2026-12-11).

## Renumbering

Before a733.21 the series in this folder (0001-0056) did not apply from 0042 on: it carried 0037, a squash ("tessellation draw fixes
found by the CTS") that the later patches 0042-0045 had already replaced, and 0027/0030 were in a different order from the commits
that were packaged. The series was regenerated from the commits; documents written before 2026-12-11 refer to the old numbers.

| Old | New | Subject |
|---|---|---|
| 0001 | 0001 | A733: open PowerVR driver patch set (stage A, on 26.3.1) |
| 0002 | 0002 | pvr: do not advertise VK_EXT_descriptor_indexing until it is complete |
| 0003 | 0003 | pvr: honour VkPipelineCreateFlags2CreateInfo when creating pipelines |
| 0004 | 0004 | pco: split 64-bit buffer and global accesses into 32-bit accesses |
| 0005 | 0005 | pvr: map imported dma-buf BOs through the exporter's dma-buf |
| 0006 | 0006 | pvr: advertise textureCompressionASTC_LDR and lay out block-compressed twiddled images in blocks |
| 0007 | 0007 | pvr: enable dualSrcBlend; pco: use FRAG_RESULT_DUAL_SRC_BLEND for dual-source outputs |
| 0008 | 0008 | pvr: implement depthClamp by clamping the fragment depth to the viewport range |
| 0009 | 0009 | pvr: cut CPU cost of vkCmdBeginRendering and per-draw uploads |
| 0010 | 0010 | pvr: share per-instance spill/scratch memory across draws |
| 0011 | 0011 | pvr/winsys: GPU timestamp buffers and per-job timestamp slots |
| 0012 | 0012 | pvr: GPU timestamp queries (VK_QUERY_TYPE_TIMESTAMP) and calibrated timestamps |
| 0013 | 0013 | pvr: sum multiview occlusion query results over the views |
| 0014 | 0014 | pvr: compiled shader pipeline cache and VK_EXT_pipeline_creation_cache_control |
| 0015 | 0015 | pvr: keep timestamp slots ordered with the GPU jobs that reset them |
| 0016 | 0016 | pvr: VK_EXT_vertex_input_dynamic_state through vertex shader variants |
| 0017 | 0017 | pco: keep the sources of asynchronous requests live until their wdf |
| 0018 | 0018 | pvr: take the base vertex data of dynamic vertex input pipelines after the preprocess and give every variant its own heap blocks |
| 0019 | 0019 | pvr: zero-initialize the winsys submit info before filling it in |
| 0020 | 0020 | pco, pvr: split 64-bit shared memory accesses and expose shaderZeroInitializeWorkgroupMemory |
| 0021 | 0021 | pco, pvr: return zero for out-of-range image accesses and expose robustImageAccess |
| 0022 | 0022 | pvr: implement polygon mode LINE and POINT and expose fillModeNonSolid |
| 0023 | 0023 | pvr: expose VK_KHR_maintenance6 |
| 0024 | 0024 | pco: renumber instructions after preproc_vecs inserts copies |
| 0025 | 0025 | pco: spill vectors in register allocation and fail the shader instead of aborting |
| 0026 | 0026 | pvr: draw polygon mode LINE and POINT with the kept face clockwise exactly |
| 0028 | 0027 | pco: 8 and 16-bit integer lowering (ALU, loads, stores, b2i8/b2i16) |
| 0029 | 0028 | pco: compile the generic tessellator (src/poly) as a usclib compute kernel |
| 0030 | 0029 | pvr: run precompiled compute kernels with private memory (scratch, spill) |
| 0027 | 0030 | pvr: remove the PVR_TRACE_P and PVR_DUMP_FRAG diagnostic hooks |
| 0031 | 0031 | pvr: pass the poly vertex and tessellation parameter buffer addresses to shaders |
| 0032 | 0032 | pvr: split the NIR half out of pvr_compute_pipeline_compile |
| 0033 | 0033 | pco: software vertex shader (vertex shader as compute for tessellation) |
| 0034 | 0034 | pvr: build the stages of a tessellation pipeline (VS and TCS as compute, TES as hardware vertex shader) |
| 0035 | 0035 | pvr: draw with tessellation shaders as a chain of compute work and an indexed draw |
| 0036 | 0036 | pvr: fix tessellation chain (64-bit sysvals, host index buffer) |
| 0038 | 0037 | pvr: advertise vertexPipelineStoresAndAtomics |
| 0039 | 0038 | pco: do not merge robust UBO/SSBO accesses beyond one vec4 |
| 0040 | 0039 | pco: never merge robust SSBO stores, cap merged loads at one vec4 |
| 0041 | 0040 | pvr: advertise variablePointers and variablePointersStorageBuffer |
| 0042 | 0041 | pvr: build the descriptor data of a tessellation evaluation shader |
| 0043 | 0042 | pvr: give both tessellation shaders the merged tessellation mode |
| 0044 | 0043 | pvr: reverse the front face of tessellated draws that ask for the other winding |
| 0045 | 0044 | pco: add firstInstance to the instance index of a compute vertex shader |
| 0046 | 0045 | pvr: support indirect draws with tessellation shaders |
| 0047 | 0046 | pvr: size the output of tessellated draws by what they generate |
| 0048 | 0047 | pvr: size the parameter buffer by memory, wait per use of tessellated draws |
| 0049 | 0048 | pvr: grow the global free list in steps of 16 MiB |
| 0050 | 0049 | pvr: record in the code why multiViewport stays off |
| 0051 | 0050 | pvr: tessellated draws are limited by free memory, never dropped silently |
| 0052 | 0051 | pvr: indirect tessellated draws are sized by the draw, not dropped above 64K vertices |
| 0053 | 0052 | pvr: patch control points and tessellation domain origin are dynamic state |
| 0054 | 0053 | pvr: tessellation out-of-memory causes go to the debug messengers as well as stderr |
| 0055 | 0054 | pvr: descriptor set limits count the tessellation stages |
| 0056 | 0055 | pvr: tessellation evaluation inputs are lowered without indirect array indexing |
| (new) | 0056 | pvr: primitives generated query and transform feedback query counters |
| (new) | 0057 | pvr: advertise VK_EXT_primitives_generated_query and transformFeedbackQueries |
| (new) | 0058 | pvr: count vkCmdDrawIndirectByteCountEXT draws in primitives generated and transform feedback queries |
| (new) | 0059 | pvr: transform feedback fixes found by the CTS |
| (new) | 0060 | pvr: pipeline statistics query pools, begin/end and results (not advertised yet) |
| (new) | 0061 | pvr: pipeline statistics from indirect, restart-indexed and indirect dispatch commands |
| (new) | 0062 | pvr: pipeline statistics of tessellated draws (patches, control and evaluation shader counts) |
| (new) | 0063 | pvr: fragment shader invocations in pipeline statistics queries |
| (new) | 0064 | pvr: advertise pipelineStatisticsQuery |
| (new) | 0065 | pvr: keep the timestamps written in a secondary command buffer |
| (new) | 0066 | pvr: advertise tessellationShader |
| (new) | 0067 | pvr: report maxInlineUniformTotalSize |
| (new) | 0068 | pvr: return zero for size, level, sample-count and LOD queries of a null image view |
| (new) | 0069 | pvr: accept a null vertex buffer binding |
| (new) | 0070 | pvr: handle a null vertex buffer per draw instead of bounding every vertex fetch |
| (new) | 0071 | pco: make pco_shrink_vecs and pco_opt_comp_only_vecs linear |
| (new) | 0072 | pvr: lower only the indirect compact input derefs of the tessellation evaluation shader |
| (new) | 0073 | pco: do not claim control flow metadata after adding blocks |
| (new) | 0074 | pvr: VK_EXT_depth_clip_control and dynamic depth clamp/clip enable |
| (new) | 0075 | pvr: list VK_KHR_variable_pointers and VK_KHR_zero_initialize_workgroup_memory |
| (new) | 0076 | pco: float16 arithmetic and conversions in 32 bits; fsign of -0.0 |
| (new) | 0077 | pco: 16-bit shader inputs and outputs in 32 bits (storageInputOutput16) |
| (new) | 0078 | pvr: advertise float16, int8, int16 and 8/16-bit storage |
| (new) | 0079 | pco: f16sop for float16 add, sub, mul and mad (off by default, `PVR_F16SOP=1`) |

Removed from the series (superseded, not part of any package): 0037 pvr: tessellation draw fixes found by the CTS (descriptors of the TES, winding, base instance).
