# Vendor Vulkan driver reference (captured, not simulated)

Captured on the board booted with the vendor kernel driver (`pvrsrvkm`, `a733-gpu-select vendor`), vendor Vulkan
`PowerVR B-Series Vulkan Driver` 24.2 (Vulkan 1.3.277), 2026-12-12.

| File | Content |
|---|---|
| `vulkaninfo.txt` | full `vulkaninfo` text: extensions, features, properties, limits, formats, queue families, memory |
| `vulkan-profile.json` | the same device as a Vulkan Profiles JSON |
| `dev_ext.txt` | the 114 device extensions the vendor driver really advertises |
| `summary.txt`, `env.txt` | summary and kernel/driver state of the capture |

## Facts that corrected earlier assumptions

- `VK_EXT_pci_bus_info` is **not** in the vendor device extension list (114 extensions). The name only exists as a string
  in `libVK_IMG.so`. Nothing to implement and no value to copy.
- The vendor driver does **not** support `fillModeNonSolid` (`vkCreateDevice` fails with `VK_ERROR_FEATURE_NOT_PRESENT`):
  there is no vendor oracle for polygon mode LINE/POINT (0026).
- Queue families (measured): the vendor driver exposes **one** family (graphics, compute, transfer and sparse binding,
  2 queues, 64 timestamp bits). This only says what the vendor advertises; it does not say that hardware or our driver
  cannot expose a separate compute family. Pending item P4 stays open and has no vendor reference.
- `textureCompressionBC` is **false** in the vendor driver (ETC2 and ASTC LDR are true). This does not show that the
  hardware cannot decode BC; pending item P8 stays open (compare the ETC2 and BC texture state, `texstate.xml`).
- `geometryShader`, `tessellationShader`, `multiViewport` and `descriptorIndexing` are **false** in the vendor driver.
- `maxInlineUniformTotalSize` is 1024 and `timestampPeriod` is 512 in the vendor driver.

## Features true in the vendor driver and not true in ours (46)

Taken from `vulkaninfo.txt` against the feature table of `pvr_physical_device.c` (a733.25 tree). Each row is an open task;
a feature is only advertised after the implementation passes its CTS group.

| Feature | Ours |
|---|---|
| `advancedBlendCoherentOperations` | (not set) |
| `advancedBlendIndependentBlend` | (not set) |
| `attachmentFeedbackLoopDynamicState` | (not set) |
| `attachmentFeedbackLoopLayout` | (not set) |
| `bufferDeviceAddressCaptureReplay` | false |
| `conditionalRendering` | (not set) |
| `extendedDynamicState3LineRasterizationMode` | false |
| `extendedDynamicState3ProvokingVertexMode` | false |
| `frameBoundary` | (not set) |
| `hasRender` | (not set) |
| `imageCompressionControl` | (not set) |
| `pipelineProtectedAccess` | (not set) |
| `pipelineRobustness` | (not set) |
| `presentId` | PVR_USE_WSI_PLATFORM |
| `presentWait` | PVR_USE_WSI_PLATFORM |
| `primitiveTopologyPatchListRestart` | (not set) |
| `protectedNoFault` | false |
| `reportAddressBinding` | (not set) |
| `shaderFloat16` | false |
| `shaderInt16` | false |
| `shaderInt8` | false |
| `shaderMaximalReconvergence` | (not set) |
| `shaderRoundingModeRTEFloat16` | usc_alu_roundingmode_rne |
| `shaderRoundingModeRTEFloat32` | usc_alu_roundingmode_rne |
| `shaderRoundingModeRTEFloat64` | usc_alu_roundingmode_rne |
| `shaderTileImageCoherentReadAccelerated` | (not set) |
| `shaderTileImageColorReadAccess` | (not set) |
| `sparseBinding` | false |
| `sparseResidency2Samples` | false |
| `sparseResidency4Samples` | false |
| `sparseResidency8Samples` | false |
| `sparseResidencyBuffer` | false |
| `sparseResidencyImage2D` | false |
| `sparseResidencyImage3D` | false |
| `storageBuffer16BitAccess` | false |
| `storageBuffer8BitAccess` | false |
| `storageInputOutput16` | false |
| `storagePushConstant16` | false |
| `storagePushConstant8` | false |
| `subpassMergeFeedback` | (not set) |
| `timestampComputeAndGraphics` | pdevice->ws->features.supports_timestamps |
| `uniformAndStorageBuffer16BitAccess` | false |
| `uniformAndStorageBuffer8BitAccess` | false |
| `vulkanMemoryModel` | false |
| `vulkanMemoryModelAvailabilityVisibilityChains` | false |
| `vulkanMemoryModelDeviceScope` | false |
