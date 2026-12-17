# Why each Mesa patch exists, and which ones the board runs

Series: `git format-patch e737139f66e..pkg/a733.21` (79 patches in this folder; see `SERIES.md` for the renumbering).
The text under *Why* is the first paragraph of each commit message. *In the installed library* is a measured check made on
2026-12-17: `git apply --check -R` of the patch against `scratch-ts-mesa` (branch `dualsrc-gl33`), the tree the library on the board
(`libvulkan_powervr_mesa.so`, sha256 prefix `87e19d6d0e4a7cc6`) was built from. `yes` means the whole patch is present; `no` means it
is not fully present (absent, partial or in a modified form).

Fact: **6 of 79** are fully present in the installed library: 0004, 0007, 0011, 0015, 0020, 0065. The installed tree is Mesa 26.3.1 plus
the 8 patches of the reference project (`by-ai-for-ai/linux-a733/mesa`, 6 of them applied cleanly-reversible, 0003 and 0004 present in
modified form) plus those 6 of ours.

## Base and gating (0001-0002)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0001 | A733: open PowerVR driver patch set (stage A, on 26.3.1) | (no commit message body; see the subject) | no |
| 0002 | pvr: do not advertise VK_EXT_descriptor_indexing until it is complete | (no commit message body; see the subject) | no |

## Conformance and correctness fixes (0003-0006)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0003 | pvr: honour VkPipelineCreateFlags2CreateInfo when creating pipelines | The driver advertises VK_KHR_maintenance5 but read only VkPipelineCreateInfo::flags. A pipeline created with the flags2 structure never captured statistics, and vkGetPipelineExecutableStatisticsKHR dereferenced a null pointer. Use the runtime helpers vk_graphics_pipeline_create_flags and vk_compute_pipeline_create_flags, and skip statistics that were not captured. | no |
| 0004 | pco: split 64-bit buffer and global accesses into 32-bit accesses | The translation to PCO handles only 32-bit data and asserted so, but the asserts are compiled out in release builds. A uint64_t read from a UBO, an SSBO or global memory, for example a buffer device address stored in a buffer, loaded only one word and the high half was garbage. The GPU then faulted and the firmware reset the context. Run nir_lower_mem_access_bit_sizes for UBO, SSBO and global, and split the... | yes |
| 0005 | pvr: map imported dma-buf BOs through the exporter's dma-buf | The powervr kernel module refuses to mmap GEM objects that do not carry DRM_PVR_BO_ALLOW_CPU_USERSPACE_ACCESS, which is never set on a BO imported from a dma-buf: DRM_IOCTL_PVR_GET_BO_MMAP_OFFSET succeeds but mmap() on the render node fails with EINVAL, so vkMapMemory returned VK_ERROR_MEMORY_MAP_FAILED for memory imported from a dma-heap. | no |
| 0006 | pvr: advertise textureCompressionASTC_LDR and lay out block-compressed twiddled images in blocks | The BXM-4-64 device info sets has_astc and the texture state defines the 14 ASTC block sizes: add the ASTC LDR formats (UNORM and sRGB) to the format table and the border colour table and turn the feature on. | no |

## Features and CPU cost found with Zink (0007-0010)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0007 | pvr: enable dualSrcBlend; pco: use FRAG_RESULT_DUAL_SRC_BLEND for dual-source outputs | PCO runs nir_opt_vectorize_io on fragment outputs, which groups stores by (location, component). A Vulkan dual-source output (Location N, Index 1) is lowered by nir_lower_io to the same location as the primary output with dual_source_blend_index = 1, so the vectorizer treated both as the same output and the later store replaced the earlier one: the colour output was lost and only the src1 store (consumed by... | yes |
| 0008 | pvr: implement depthClamp by clamping the fragment depth to the viewport range | The ISP stores float depth (ZLS F32Z, 31-bit IEEE float) without saturating it, so with the clip volume disabled a D32_SFLOAT biased depth could be stored outside [minDepth, maxDepth] (CTS draw.depth_clamp.*depth_bias_clamp_input_ positive stored 11921.6 instead of 1.0). | no |
| 0009 | pvr: cut CPU cost of vkCmdBeginRendering and per-draw uploads | Profiling Luanti (Zink on this driver) showed the Zink driver thread at 100% CPU inside our driver: with dynamic rendering a render state is built on every vkCmdBeginRendering and each one | no |
| 0010 | pvr: share per-instance spill/scratch memory across draws | Every draw whose PDS program had a SPILL_INFO or SCRATCH_INFO special buffer allocated a fresh area of spill_block_size * total_instance_count bytes (32 KiB even for a shader that spills nothing, as block size is 4 bytes and there are 8192 instances). With 128 KiB suballocator blocks that is one new kernel buffer (create, vm map, mmap, later unmap and destroy) per four draws: recording a draw cost about 80 us,... | no |

## GPU timestamps (0011-0015)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0011 | pvr/winsys: GPU timestamp buffers and per-job timestamp slots | Mirror of the kernel timestamp UAPI (drm-uapi/pvr_drm.h): DRM_IOCTL_PVR_CREATE_ TIMESTAMP_BO / DESTROY_TIMESTAMP_BO, the DRM_PVR_SUBMIT_JOB_TIMESTAMP_PRE/POST job flags and the drm_pvr_job ts_handle/ts_pre_slots/ts_post_slots fields. | yes |
| 0012 | pvr: GPU timestamp queries (VK_QUERY_TYPE_TIMESTAMP) and calibrated timestamps | Uses the firmware PRE/POST_TIMESTAMP support through the new kernel interface (see the winsys commit). The device owns one timestamp buffer (64-bit slots, CPU mapped and mapped in the GPU VM); each timestamp query pool takes a range of slots. vkCmdWriteTimestamp2 attaches the slot to a job: TOP_OF_PIPE to the start of the job being recorded or of the next one, other stages to the end of the job being recorded or... | no |
| 0013 | pvr: sum multiview occlusion query results over the views | With multiview each view is its own render job, and all of them wrote their visibility count to the same query slot, so the last view overwrote the others (result 16 instead of 48 for three views). | no |
| 0014 | pvr: compiled shader pipeline cache and VK_EXT_pipeline_creation_cache_control | Shaders are stored in the vk_pipeline_cache keyed by the lowered NIR and the final pco_data inputs, so identical shaders are not recompiled and vkGetPipelineCacheData round-trips. FAIL_ON_PIPELINE_COMPILE_REQUIRED returns VK_PIPELINE_COMPILE_REQUIRED on a miss; EARLY_RETURN_ON_FAILURE stops the batch. | no |
| 0015 | pvr: keep timestamp slots ordered with the GPU jobs that reset them | TOP_OF_PIPE timestamps with no following job were written by the CPU at submit, and the GPU query-reset job that runs later zeroed them again, so vkGetQueryPoolResults(WAIT) ended in VK_ERROR_DEVICE_LOST. They now attach to the end of the last job of the command buffer; with no job at all the CPU write waits for the jobs already submitted. | yes |

## Dynamic vertex input, robustness, shared memory (0016-0021)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0016 | pvr: VK_EXT_vertex_input_dynamic_state through vertex shader variants | The attribute formats are compiled into the vertex shader and the PDS attribute programs hold offsets, strides and rates, so a pipeline created with dynamic vertex input keeps its vertex shader NIR and builds one variant per distinct vertex input state it is drawn with (compiled-shader cache applies). Command buffers now provide the storage the common runtime needs for vkCmdSetVertexInputEXT. | no |
| 0017 | pco: keep the sources of asynchronous requests live until their wdf | The hardware reads the sources of an smp (coordinates, write data) after the instruction has issued, while the scheduler defers the wdf of up to three pending smp. The register allocator reused those registers for later instructions, giving wrong texel reads (storage images with 2 and 4 integer components, shadow comparison). Registers read by any instruction with a data return counter operand now stay live until... | no |
| 0018 | pvr: take the base vertex data of dynamic vertex input pipelines after the preprocess and give every variant its own heap blocks | vs_data_base was copied before pvr_preprocess_shader_data() built the descriptor bindings, so pvr_vs_variant_build() lowered the shader with desc_sets[].bindings NULL: should_vectorize_mem_early_cb() -> is_inline_ubo() dereferenced NULL for a vertex shader loading a UBO under robustness (Xorg glamor on zink: SIGSEGV at the first draw). The copy also shared the bindings and xfb_info blocks that each variant... | no |
| 0019 | pvr: zero-initialize the winsys submit info before filling it in | pvr_ts_slots_to_winsys() only writes the timestamp info when the job has timestamp slots and leaves it untouched otherwise. The render, compute and transfer submit paths declared the winsys submit info without an initializer, so a job without timestamp slots handed uninitialized stack data to the winsys, which then read it as a timestamp buffer. This crashed full-screen applications with a SIGSEGV. | no |
| 0020 | pco, pvr: split 64-bit shared memory accesses and expose shaderZeroInitializeWorkgroupMemory | Shared memory is backed by 32-bit registers or a 32-bit buffer, and trans_load_common_store() and trans_store_common_store() assert that the access is 32-bit. The assert is compiled out in release builds, so a 64-bit load_shared or store_shared (an int64_t or i64vec2 workgroup variable) was translated as a single 32-bit access and returned wrong data. Run nir_lower_mem_access_bit_sizes on nir_var_mem_shared, with... | yes |
| 0021 | pco, pvr: return zero for out-of-range image accesses and expose robustImageAccess | With robustImageAccess an out-of-range access to an image must return zero (or the documented value) and must not touch memory outside the image. | no |

## Polygon mode LINE/POINT (0022-0026)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0022 | pvr: implement polygon mode LINE and POINT and expose fillModeNonSolid | The ISP can draw a triangle as lines or points itself through the object types LINE_FILLED_TRIANGLE and POINT_FILLED_TRIANGLE in the TA ISPA state word. Select them for the triangle topologies when the polygon mode is LINE or POINT and make the ISP face state depend on the polygon mode, the cull mode and the front face (they were not part of the dirty state of the ISP faces). | no |
| 0023 | pvr: expose VK_KHR_maintenance6 | Turn on the maintenance6 feature and properties and implement what it requires of the driver: | no |
| 0024 | pco: renumber instructions after preproc_vecs inserts copies | preproc_vecs inserts an mbyp copy before the use of a vector source when the source has to be copied, but only asked for a reindex in the branch that merges vectors. The copy kept an index taken from the end of the function (258..261 in a 3-level array shader) while sitting right before the vec it feeds. | no |
| 0025 | pco: spill vectors in register allocation and fail the shader instead of aborting | Shaders whose live values need more than the 248 temporaries aborted the process ("Failed to get best spill node"): only scalars were spill candidates and the spill cost counted scalar uses only, so a shader with many vec2 address pairs had no candidate. | no |
| 0026 | pvr: draw polygon mode LINE and POINT with the kept face clockwise exactly | The ISP draws LINE_FILLED and POINT_FILLED triangles only when they are clockwise on screen and the PPP does not cull them, so with front or back culling and the kept face clockwise, culled triangles leaked pixels (4 CTS cases rasterization.culling.*_line). The facing is computed in window space, so only the vertex order can change: reverse the order of every triangle and flip the front face, which takes the... | no |

## 8 and 16-bit integers (0027-0027)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0027 | pco: 8 and 16-bit integer lowering (ALU, loads, stores, b2i8/b2i16) | Compiler support only. The Vulkan features stay off; the test gate in pvr_physical_device.c is not part of this commit. | no |

## Tessellation: compiler and chain (0028-0036)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0028 | pco: compile the generic tessellator (src/poly) as a usclib compute kernel | - build libpoly for the imagination driver (with_poly) - usclib/tess.cl: isoline, triangle and quad tessellator entry points - lower 64-bit-address load/store/atomic global (precompiled OpenCL path) to the 2x32 forms the translation knows; drop printf_abort - do not ask nir_lower_bit_size to lower b2i8/b2i16: the optimizer folded the conversion back every iteration and the opt loop never converged | no |
| 0029 | pvr: run precompiled compute kernels with private memory (scratch, spill) | Precompiled usclib kernels had no private memory: the scratch and spill base registers defaulted to shared registers 0..2, which hold the kernel arguments, so a kernel with a private struct overwrote its own parameters. | no |
| 0030 | pvr: remove the PVR_TRACE_P and PVR_DUMP_FRAG diagnostic hooks | Diagnostic output used during the descriptor and render submit investigations; not meant for the packaged driver. | no |
| 0031 | pvr: pass the poly vertex and tessellation parameter buffer addresses to shaders | A new special buffer type (PVR_BUFFER_TYPE_POLY_PARAMS) loads four shared registers (vertex params lo/hi, tess params lo/hi) through the stage's descriptor PDS program, and the load_vertex_param_buffer_poly and load_tess_param_buffer_poly intrinsics read them. Not used by any pipeline yet. | no |
| 0032 | pvr: split the NIR half out of pvr_compute_pipeline_compile | (no commit message body; see the subject) | no |
| 0033 | pco: software vertex shader (vertex shader as compute for tessellation) | Fetches attributes from the vertex buffers with the existing format unpacking, stores outputs to the poly vertex output buffer, and turns the shader into a compute shader run as (vertices, instances). Links libpoly_nir into the PCO compiler. | no |
| 0034 | pvr: build the stages of a tessellation pipeline (VS and TCS as compute, TES as hardware vertex shader) | Tessellation pipelines are accepted at creation; drawing them is not implemented yet. Descriptor sets and push constants of the compute shaders that stand in for a graphics stage are taken from that stage. | no |
| 0035 | pvr: draw with tessellation shaders as a chain of compute work and an indexed draw | VS and TCS run as internal compute pipelines, the tessellator as precompiled kernels (count, serial prefix sum, generate), then an indexed draw of the generated indices with the evaluation shader as the hardware vertex shader. Direct draws only. tessellationShader is still not advertised. | no |
| 0036 | pvr: fix tessellation chain (64-bit sysvals, host index buffer) | - pco: splitting/joining a 64-bit value is a register move; stop lowering it to shifts, which broke opaque 64-bit system values (poly param buffers). Translate unpack_64_2x32_split via comp. - pvr: gather info and lower system values for TCS/TES, route push constants of tessellation stages to the vertex allocation. - tess: the index buffer is a host-allocated buffer (the indirect indexed draw does not handle a... | no |

## Stores/atomics in the vertex stage, robustness merging, variable pointers (0037-0040)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0037 | pvr: advertise vertexPipelineStoresAndAtomics | The vertex stage already compiles and runs buffer stores and atomics: a minimal test (8 point vertices, store plus atomicAdd/atomicMax on an SSBO, with and without rasterizer discard) gives the expected values on the BXM-4-64, and the CTS vertex-stage storage buffer access cases pass. The feature was only never turned on. | no |
| 0038 | pco: do not merge robust UBO/SSBO accesses beyond one vec4 | nir_lower_robust_access treats a load or store as one unit: when the access is partly out of bounds the whole of it is discarded (or reads as zero). The early vectorizer merged four vec4 stores into one 64 byte store, so with a 32 byte buffer range the two vec4 that are in bounds were dropped too. The CTS (robustness.buffer_access.*.vec4_copy.*.oob_storage_write.range_32_bytes) requires a granularity of one vec4.... | no |
| 0039 | pco: never merge robust SSBO stores, cap merged loads at one vec4 | Replaces the 16 byte cap on merged accesses by the exact contract: under robustBufferAccess nir_lower_robust_access drops or zeroes an access as a whole, so the granularity must be the SPIR-V operand. Stores are not merged at all (widening scalar stores into a vector made a store that is partly out of bounds drop the scalars that were in bounds:... | no |
| 0040 | pvr: advertise variablePointers and variablePointersStorageBuffer | Pointer selection (OpSelect, OpPhi, OpCopyObject, function arguments) makes the buffer index of an SSBO access a runtime value, but the PCO translator addresses the buffer through descriptor registers chosen at compile time and crashed. Add a pass that specializes such accesses (load, store, atomics, get_ssbo_size): collect the constant descriptors that can reach the access and emit one copy per candidate,... | no |

## Tessellation: state, limits, memory (0041-0055)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0041 | pvr: build the descriptor data of a tessellation evaluation shader | The evaluation shader is compiled as the hardware vertex stage, but the descriptor sets it uses are those the application made visible to the tessellation evaluation stage. Without a descriptor stage mask for that stage the binding data of those sets was never built and lowering a buffer access in the shader crashed (tessellation.fractional_spacing.*, tessellation.invariance.*isolines*). | no |
| 0042 | pvr: give both tessellation shaders the merged tessellation mode | Either shader may declare the primitive mode, spacing, winding and point mode. The lowerings read them from the shader they lower, so with the mode declared only in the control shader the evaluation shader lost the third barycentric coordinate (tessellation.tesscoord.triangles_*_execution_mode_in_tesc). | no |
| 0043 | pvr: reverse the front face of tessellated draws that ask for the other winding | The tessellator emits one winding and the poly index swap that applies ccw only exists for the tessellation plus geometry path. Reverse the front face the hardware uses when the evaluation shader asks for ccw, or the domain origin is lower left (the same rule as the Asahi driver). Fixes the 24 tessellation.winding.* failures. | no |
| 0044 | pco: add firstInstance to the instance index of a compute vertex shader | The vertex shader of a tessellation pipeline runs as compute and its instance id is the zero based grid coordinate, but Vulkan's instance index includes firstInstance (tessellation.misc_draw.non_zero_vertex_instance). | no |
| 0045 | pvr: support indirect draws with tessellation shaders | A GPU kernel (cs_tess_indirect_prepare) reads the application's draw command and writes the vertex and tessellator parameters and the dispatch sizes of the vertex, control and tessellator passes, which now run as indirect dispatches. The buffers are sized for a draw of at most 64K vertices; a larger draw is dropped. Each draw of a multi-draw call gets its own chain of passes. | no |
| 0046 | pvr: size the output of tessellated draws by what they generate | The index and heap buffers of a tessellated draw were fixed at 2 MiB and 8 MiB: a draw that generated more indices was silently dropped, and one that needed more heap aborted the job. | no |
| 0047 | pvr: size the parameter buffer by memory, wait per use of tessellated draws | A single tessellated draw in polygon mode line can need more than the 256 MiB parameter buffer limit; the primitives that come after the buffer is full are lost. Take the limit from the memory of the machine (a sixth, between 256 MiB and 1 GiB). The draw then renders in full. | no |
| 0048 | pvr: grow the global free list in steps of 16 MiB | A render that needs a large parameter buffer made the firmware report an out-of-memory event for every 1 MiB step, each one pausing the tile accelerator and asking the kernel for pages (228 events for one tessellated draw in polygon mode line). With 16 MiB steps the same draw needs 12 times fewer FWCCB commands (301 to 25) and renders the same image. | no |
| 0049 | pvr: record in the code why multiViewport stays off | Comment only. The investigation that closed it (three rounds, one viewport transform in the PPP) was recorded only in the documents, so nothing in the code told a reader that the flag is a decision and not a missing feature. | no |
| 0050 | pvr: tessellated draws are limited by free memory, never dropped silently | A tessellated draw that generated more than 64M indices was dropped with a log message, so a valid draw could vanish. The cap only sizes address ranges that are reserved when the draw is recorded (no memory behind them), so it can be raised to 1G indices. The memory behind the ranges stays exactly what the draw generated. | no |
| 0051 | pvr: indirect tessellated draws are sized by the draw, not dropped above 64K vertices | An indirect tessellated draw above 64K vertices was turned into an empty draw by the setup kernel, silently, because the work buffers (vertex shader output, control shader output, coordinates, counts) were sized at record time for 64K vertices. | no |
| 0052 | pvr: patch control points and tessellation domain origin are dynamic state | The tessellation lowering already reads both at draw time: the patch size goes to the tessellation parameter buffer (input_patch_size, read by the control shader through gl_PatchVerticesIn) and sizes the work buffers; the domain origin picks the winding of the generated draw. Nothing is baked into the pipeline, so advertise extendedDynamicState2PatchControlPoints and extendedDynamicState3TessellationDomainOrigin. | no |
| 0053 | pvr: tessellation out-of-memory causes go to the debug messengers as well as stderr | A tessellated draw that cannot be backed with memory fails the submission. The Mesa runtime turns any failed driver submit into VK_ERROR_DEVICE_LOST (allowed for vkQueueSubmit), so the application only learns why from the message. Print it on stderr always and report it through vk_errorf, so that VK_EXT_debug_utils and VK_EXT_debug_report messengers receive it. The error known while recording stays an error of... | no |
| 0054 | pvr: descriptor set limits count the tessellation stages | With tessellationShader the Vulkan limits validation of the CTS requires the per-set descriptor limits for five shader stages (samplers 80, uniform buffers 60, storage buffers 20, sampled images 80, storage images 20) instead of the three the driver reported. The limits only bound what a layout may declare; the per-stage limits, which the hardware sets, are unchanged. Found by running api.info.* and info.* with... | no |
| 0055 | pvr: tessellation evaluation inputs are lowered without indirect array indexing | The evaluation shader's inputs are lowered with nir_lower_io before pco_preprocess_nir unrolls its loops (the vertex and control shaders are preprocessed first). An input array indexed by a loop counter, such as gl_in[k].gl_ClipDistance[i], is a compact array and was lowered with a wrong offset: clipping.user_defined.clip_distance_dynamic_index.vert_tess.2..8 and clip_cull_distance_dynamic_index.vert_tess.* (28... | no |

## Queries: primitives generated, transform feedback, pipeline statistics (0056-0064)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0056 | pvr: primitives generated query and transform feedback query counters | Software accounting of primitives generated per draw (PDS add program), transform feedback stream query returns written and needed, written is clamped to what the capture buffers hold, and query updates are deferred until the end of an active capture (a PDS program run in the middle of a capture clears the stream-out counters). | no |
| 0057 | pvr: advertise VK_EXT_primitives_generated_query and transformFeedbackQueries | primitives generated and transform feedback stream queries count direct, indirect, primitive-restart and tessellated draws (software accounting or a GPU count kernel). CTS transform_feedback.primitives_generated_query and transform_feedback.simple: 10015 Pass, 6 Fail and 6 Crash unrelated to queries (draw_indirect counter buffer offset, resume with null counters), the rest NotSupported (geometry shader stage). | no |
| 0058 | pvr: count vkCmdDrawIndirectByteCountEXT draws in primitives generated and transform feedback queries | (no commit message body; see the subject) | no |
| 0059 | pvr: transform feedback fixes found by the CTS | - vkCmdDrawIndirectByteCountEXT read the counter with a 16 byte aligned PDS load, so a counter at a counterBufferOffset that is not 16 byte aligned read the wrong dword; the program now loads 16 aligned bytes and selects the dword. - vkCmdBegin/EndTransformFeedbackEXT dereferenced pCounterBuffers when it is NULL with counterBufferCount > 0, which the specification allows. - The primitive type of the stream out... | no |
| 0060 | pvr: pipeline statistics query pools, begin/end and results (not advertised yet) | A pool holds one 32-bit word per enabled statistic, in bit order. A kernel applies the values (zero, add a block indexed by statistic bit, availability) inside or outside a render pass. Draw and dispatch sizes known at record time are summed in the command buffer state and applied when the query ends. | no |
| 0061 | pvr: pipeline statistics from indirect, restart-indexed and indirect dispatch commands | The primitive counting kernel also writes a block of statistics indexed by statistic bit (input assembly, vertex shader and clipping counts); the apply kernel adds a block, or the invocations of a VkDispatchIndirectCommand. | no |
| 0062 | pvr: pipeline statistics of tessellated draws (patches, control and evaluation shader counts) | (no commit message body; see the subject) | no |
| 0063 | pvr: fragment shader invocations in pipeline statistics queries | The fragment shader adds one per non-helper invocation to a counter whose address the driver provides per draw (the poly parameter buffer grows a third address); the compiler only does it when the device was created with pipelineStatisticsQuery. The query is completed by a query sub command after the fragment job, as the occlusion query is. | no |
| 0064 | pvr: advertise pipelineStatisticsQuery | Statistics queries of draws, dispatches (direct and indirect), tessellation and fragment shader invocations; queries ending in secondary command buffers wait for the render job of the primary. CTS query_pool.statistics_query: 6100 Pass, 0 Fail; the rest is NotSupported for geometry shaders and inherited queries. | no |

## Timestamps in secondaries, null descriptors (0065-0070)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0065 | pvr: keep the timestamps written in a secondary command buffer | The secondary's render sub command is merged into the primary's, and the lists of timestamp slots of its job were dropped with it, so the slot stayed zero (query_pool.concurrent_queries.secondary_command_buffer). | yes |
| 0066 | pvr: advertise tessellationShader | Replaces the local test gate by fixed values: tessellationShader true and the limits the compute kernels support (generation level 64, patch size 32, 64/64 per-vertex components, 120 per-patch, 2048 total, 64/64 evaluation). CTS tessellation.*: 340 Pass, 0 Fail; the interactions and the other groups that touch the stage are recorded in docs/gpu-driver-consolidated-pending.md. | no |
| 0067 | pvr: report maxInlineUniformTotalSize | It was left at zero; the Vulkan minimum is 256. The blocks live in descriptor set memory, so the total follows the existing limits: 4 sets x 4 blocks x 256 bytes. | no |
| 0068 | pvr: return zero for size, level, sample-count and LOD queries of a null image view | With nullDescriptor the driver writes a valid 1x1 zero texture state for a null image view so that sampling needs no run-time test. The null-descriptor test (all descriptor dwords zero) therefore never matched, and textureSize returned 1x1 instead of 0 (robustness2 sampled_image null_descriptor cases). | no |
| 0069 | pvr: accept a null vertex buffer binding | vkCmdBindVertexBuffers2 dereferenced the buffer, so binding VK_NULL_HANDLE (valid with nullDescriptor) crashed the driver. A null buffer now has a bound range of zero, and the vertex fetch is generated in the bounded mode when nullDescriptor is enabled, so the fetch reads from the robustness buffer and returns zero. | no |
| 0070 | pvr: handle a null vertex buffer per draw instead of bounding every vertex fetch | A null binding now sources the zero page with a stride of zero, so the robust fetch program is only used for robustBufferAccess. | no |

## Compiler complexity and metadata (0071-0073)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0071 | pco: make pco_shrink_vecs and pco_opt_comp_only_vecs linear | Both passes scanned every later instruction of the function for each vec, which is quadratic. Record the highest channel read and the component and non-component uses of every SSA value in one scan instead. The tessellation CTS group gives the same status for all 1114 cases; the nine vertex_io_array_size cases drop from 245 s to 125 s. | no |
| 0072 | pvr: lower only the indirect compact input derefs of the tessellation evaluation shader | nir_lower_io computes the offset of a compact array (gl_ClipDistance, gl_CullDistance) correctly only for a constant index (get_io_offset: the caller must lower the indirect dereferences of compact variables first). The previous workaround lowered every indirect input access to if/else trees, which made the evaluation shader 60 times larger (13.5 s of compilation for one CTS case). Lower only the compact... | no |
| 0073 | pco: do not claim control flow metadata after adding blocks | pco_nir_lower_stats_fs inserts an if (nir_push_if) but returned nir_progress(true, impl, nir_metadata_control_flow), so the block indices and dominance of the new graph were treated as valid. For fragment shaders that write memory (image stores), nir_opt_sink then produced NIR that nir_serialize could not read: write_cf_list dereferenced a missing object in pvr_shader_cache_key, a segmentation fault in the 15... | no |

## Depth clip control, extension names (0074-0075)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0074 | pvr: VK_EXT_depth_clip_control and dynamic depth clamp/clip enable | The vendor driver advertises depthClipControl, extendedDynamicState3DepthClipEnable and extendedDynamicState3DepthClampEnable; the driver already had the pieces: the clip mode is chosen per draw from the dynamic depth clip/clamp state, and a pipeline with dynamic depth clamp enable always clamps in the fragment shader. | no |
| 0075 | pvr: list VK_KHR_variable_pointers and VK_KHR_zero_initialize_workgroup_memory | Both features were already advertised (variablePointers, variablePointersStorageBuffer, shaderZeroInitializeWorkgroupMemory) and validated, but the extension names that the vendor driver lists were missing. | no |

## Float16, 16-bit I/O, f16sop (0076-0079)

| # | Subject | Why | In the installed library |
|---|---|---|---|
| 0076 | pco: float16 arithmetic and conversions in 32 bits; fsign of -0.0 | nir_lower_bit_size now also takes the float operations that involve 16-bit values. The translation already converts f2f16/f2f32 with pck/upck, so a 16-bit float operation becomes f2f32, the 32-bit operation, f2f16. The vendor compiler does the same for neg, min, cmp and rcp (decoded from its kernels). Conversions with a fixed 8- or 16-bit side (i2f16, u2f16, b2f16, f2i16, f2u16, f2i8, f2u8) are rewritten through... | no |
| 0077 | pco: 16-bit shader inputs and outputs in 32 bits (storageInputOutput16) | Every 16-bit input or output (vertex attribute, varying, fragment output, tessellation control/evaluation I/O) takes a 32-bit component of its own: the load is done in 32 bits and converted to 16 (f2f16 round to nearest even for floats, u2u for integers), and the store converts to 32 bits first. The pass runs after nir_lower_io in the regular pipeline and in the three tessellation stages built by... | no |
| 0078 | pvr: advertise float16, int8, int16 and 8/16-bit storage | shaderFloat16, shaderInt8, shaderInt16, storageBuffer16BitAccess, uniformAndStorageBuffer16BitAccess, storagePushConstant16, storageInputOutput16, storageBuffer8BitAccess, uniformAndStorageBuffer8BitAccess, storagePushConstant8, and VK_KHR_16bit_storage, VK_KHR_8bit_storage, VK_KHR_shader_float16_int8: the set the vendor driver advertises on this GPU. | no |
| 0079 | pco: f16sop for float16 add, sub, mul and mad (behind PVR_F16SOP=1) | The vendor compiler computes f2f16(op(f2f32(a), f2f32(b), ...)) with one f16sop group followed by a pck f16f16, instead of two unpacks, the 32-bit operation and a pack. This describes the 11-byte f16sop group in the ISA (selector table, jop/kop codes, flags read from the vendor assembler: 808 of 808 selector uses match), adds the f16sop op with its encode and group maps, and emits it for add, sub, rsub, mul and... | no |

## Which patches affect OpenGL through Zink on Wayland (checked 2026-12-17)

Method: the commit message and diff of all 79 patches were searched for zink, wayland, wsi, glamor, mutter, dma-buf; the
Vulkan features that Zink asks for were read from `src/gallium/drivers/zink/zink_device_info.py` of Mesa 26.3.1.

**A. The patch itself says it was made for Zink, Xorg/glamor or WSI (FACT, quoted from the commit):**

| # | Effect | In the installed library |
|---|---|---|
| 0009 | Luanti on Zink: the Zink driver thread at 100% CPU in our driver; reuses the SPM scratch buffer, caches the compiled EOT program, keeps 16 retired suballocator blocks | no |
| 0010 | Luanti on Zink at 2 FPS: a new kernel BO every four draws for spill/scratch memory; synthetic benchmark 20000 draws 1621 ms -> 46 ms per frame | no |
| 0012 | GPU timestamp queries and calibrated timestamps: "Zink now exposes OpenGL 3.3" (timer query) | no (0011, 0015, 0065, the winsys half, are present) |
| 0018 | Xorg glamor on Zink: SIGSEGV at the first draw (null descriptor bindings in a dynamic vertex-input variant) | no |
| 0001 | Common Mesa WSI (`wsi_common.c`, `wsi_common_wayland.c`, `wsi_common_x11.c`, `wsi_common_display.c`) and `pvr_wsi.c`: `no_swapchain_storage`, STORAGE usage is not advertised for swapchain images, because libplacebo (mpv) asks for it and the swapchain creation fails | no |
| 0007 | `dualSrcBlend`: Zink reads it (`zink_screen.c`) and Mesa then enables `GL_ARB_blend_func_extended`, which GL 3.3 requires (measured 2026-12-17: GL 3.2 -> 3.3) | yes |

**B. Features of the series that Zink can consume (FACT that Zink requests them; the effect on speed is not measured):**
0014 (`VK_EXT_pipeline_creation_cache_control`), 0016 (`VK_EXT_vertex_input_dynamic_state`), 0021 and 0068-0070
(`VK_EXT_robustness2` nullDescriptor, robustImageAccess), 0022 (`fillModeNonSolid`), 0056-0059 (`VK_EXT_transform_feedback`,
`VK_EXT_primitives_generated_query`), 0060-0064 (`pipelineStatisticsQuery`), 0074 (`VK_EXT_depth_clip_control`), 0037
(`vertexPipelineStoresAndAtomics`), 0008 (`depthClamp`). None is installed except what is listed under A.

**C. Not related to Zink on Wayland as far as the commit messages and Zink's own requirements show:** the tessellation chain
(0028-0055, 0066: GL 4.0 and above), small types (0027, 0076-0079), 0005 (imports dma-buf BOs; the message does not name a client).
