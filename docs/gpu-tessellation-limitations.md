# Tessellation: known limitations and how they are reported

Status: written 2026-12-11, for the tessellation lowering of the PowerVR Vulkan driver
(series 0029-0056 and 0066 of `packages/mesa/`). `tessellationShader` has been advertised since
package a733.21 (the test gate `PVR_TEST_TESS` was replaced by fixed values; see
`docs/gpu-driver-consolidated-pending.md`, section 1). This file
lists what the implementation does **not** do, what an application sees when it hits
one of those limits, and why the report goes through the channels it does.

## How the implementation uses memory (FACT, code in `pvr_arch_tess.c`)

There is no tessellator in hardware for this GPU (BVNC 36.56.104.183). A tessellated draw
is lowered to compute (vertex shader and control shader in software, then a tessellator
that counts, sums and generates) followed by a hardware draw whose vertex shader is the
evaluation shader.

The sizes of the buffers that this chain produces are only known at run time (they depend
on the tessellation levels the control shader writes). The driver therefore reserves
*address space* when the command buffer is recorded and backs it with memory of the exact
size at `vkQueueSubmit`, after the pass that sums the counts has run:

| Draw | Reserved at record time | Backed at submit, after |
|---|---|---|
| direct | index buffer and heap, up to 1G indices (address space only) | the prefix sum pass |
| indirect | the four work buffers (VS output, TCS output, coordinates, counts), up to 8M vertices each, plus the index buffer and heap | the setup pass (it reads the draw command) and then the prefix sum pass |

The address space of one call is a 48 GiB budget divided by the draw count of the call
(floor 64K vertices and 4M indices per draw).

## Limitations

| # | Limitation | When it triggers | What the application sees |
|---|---|---|---|
| L1 | A draw whose buffers do not fit in memory fails. | the memory needed (`indices * 12 + patches * 48` bytes for a direct draw, the sum of the work buffers for an indirect one) exceeds 3/4 of the free system memory (`MemAvailable`; memory is unified, there is no GPU carve-out). About 4 GiB on the 6 GiB board: 20000 patches at level 64 (368M indices) already fail. | `vkQueueSubmit` fails (see "Reporting" below); the cause is printed. Nothing is drawn wrongly. |
| L2 | A draw is never split into windows that reuse the buffers. | same as L1. Splitting needs an offset for `gl_PrimitiveID` and `gl_InstanceID` per window in the poly kernels (`src/poly`, `tess.cl`). | same as L1. Splitting the draw in the application gives the same image (proved: 4000 and 6000 level-64 patches draw byte-identical to the same patches in 20 and 30 draws). |
| L3 | An indirect draw may ask for at most `max_vertices` vertices. | the vertex count read from the draw command exceeds the range reserved at record time: 48 GiB / draw count / 2 / bytes per vertex, clamped to 64K..8M vertices. A call with many draws gets a smaller share. | `vkQueueSubmit` fails, the message says how many vertices were asked for and how many were reserved. |
| L4 | One draw generates at most 1G indices. | the count of generated indices exceeds the reserved range (address space, not memory). | as L3. |
| L5 | `patches * instances` must fit in 26 bits (`UINT32_MAX / 64`). | known when the draw is recorded. | `vkEndCommandBuffer` returns `VK_ERROR_OUT_OF_DEVICE_MEMORY` (the command buffer is in the error state), and the cause is printed. |
| L6 | The prefix sum runs in one invocation over all patches. | no failure, a cost. Time for millions of patches is UNKNOWN (not measured). | slow, not wrong. |
| L7 | `tessdraw-large INDEXED_INDIRECT` with more indices than its 12-entry buffer resets the firmware, on the old and the new library alike. | a defect of the test tool (it reads indices out of range), not a driver result. | n/a: it means a large valid indexed indirect draw has no proof yet. |

Not limitations of this implementation but still open items of the tessellation work:
T3 (interactions never exercised: point size, transform feedback, queries, multiview,
secondary command buffers, conditional rendering), T4 (CTS groups run with the gate on)
and T5 (package and package gate). They are tracked in the consolidated document.

## Reporting: what was considered

The goal is that an application, a debugger or a person reading a log can tell *why* a
tessellated draw failed, without making the driver inconsistent with the Vulkan
specification or with the other Mesa drivers.

### Chosen (done, series 0054; the descriptor limits of 0055 are unrelated to reporting)

1. **The cause is always printed on stderr** (`MESA: error: tessellation: ...`, naming the
   amount asked for and the amount available), and is also sent as an error to the
   application's `VK_EXT_debug_utils` / `VK_EXT_debug_report` messengers through
   `vk_errorf` on the device or the command buffer, so the validation layers and
   debuggers collect it. A release build of the Mesa runtime sends nothing to a messenger
   unless one is installed, which is why stderr is kept. Verified on the board with a real
   messenger (`tessdraw-large` with `DBG=1`): it receives the cause as an error (severity
   0x100, the amount asked for and the memory free), then the runtime's "queue::driver_submit
   failed" (`VK_ERROR_DEVICE_LOST`).
2. **Errors that are known while recording are reported while recording** (L5): the
   command buffer goes to the error state and `vkEndCommandBuffer` returns
   `VK_ERROR_OUT_OF_DEVICE_MEMORY`, as the specification allows. Nothing is deferred to
   submit that could be known earlier.
3. **No silent success.** A draw that cannot be done fails; it is never dropped, never
   truncated. (Before series 0051 a draw above 64M indices was dropped without a word;
   that was a conformance bug and is gone.)
4. **This document**, and the same list in the pending-work document.

### Why the failure reaches the application as `VK_ERROR_DEVICE_LOST` (FACT)

`vk_queue.c` of the shared Mesa Vulkan runtime turns any failure of the driver's
`driver_submit` callback into `VK_ERROR_DEVICE_LOST` (lines 713 and 774, message
"queue::driver_submit failed"), whatever the driver returned. The specification lists
`VK_ERROR_DEVICE_LOST` as a valid result of `vkQueueSubmit`, so the behaviour is
conformant, and it is the same for every Mesa driver. The fence wait then returns -4 after
the timeout. This is not changed here: the change would be in common code shared by all
drivers, to turn an allowed outcome into another allowed outcome.

### Considered and rejected

| Idea | Why not |
|---|---|
| Advertise smaller limits (`maxTessellationGenerationLevel`, `maxTessellationPatchSize`) so that no draw can exceed memory | The values are mandatory minimums (64 and 32); the CTS checks them (`api.info.*`). Also, the memory needed depends on the number of patches times the levels, not on a single limit, and the free memory is not a property of the device. |
| Report the budget as a limit of the device | There is no such limit in the API. Memory is unified: the heap size that the driver reports (75% of RAM) is a single number, and what is free changes with the rest of the system. |
| Drop the draw and keep going | Wrong image without a signal: the exact defect series 0051 removed. |
| Return `VK_ERROR_OUT_OF_DEVICE_MEMORY` from submit by changing the runtime | Common code shared by all drivers; both results are allowed by the specification. |
| Print a warning at pipeline creation | The size is only known at draw time; a warning at creation would be false most of the time. |

### Candidates for later (not done, not blockers)

- **`VK_EXT_memory_budget`** (not advertised today): it is the standard way for an
  application to learn how much memory is left, so that it can size draws. It would not
  carry the tessellation need by itself (that is internal), but it would let an application
  stay away from L1. It is a separate item, independent of tessellation.
- **Windows with buffer reuse** (L2): the only change that removes L1 for real; the draw
  would fail only when a single patch cannot be backed. It needs the per-window offsets in
  the poly kernels; it is the largest of the remaining items and is not needed for the
  CTS.
- **`VK_EXT_device_fault`**: could carry the textual cause of a device loss to the
  application. Not implemented; optional.

## Evidence

- Series 0051, 0052: `docs/gpu-driver-evidence-2026-12.md`, section E1, T1.
- Direct and split draws byte-identical, failure message, no firmware reset: board run of
  2026-12-11 with `tessdraw-large` (`docs/gpu-tessellation-kit/tessdraw-large.c`).
- CTS `dEQP-VK.tessellation.*` with series 0051-0055 (gated library, board, 2026-12-11):
  all Pass or NotSupported, no Fail, no firmware reset (`tessellation.*`, `api.info.*` and
  `info.*` together: 7 236 Pass, 4 386 NotSupported, 5 Fail before series 0055 and 3 after
  it; none of the 3 touches tessellation).
- Dynamic patch control points and domain origin (series 0053): 34 cases Pass.
