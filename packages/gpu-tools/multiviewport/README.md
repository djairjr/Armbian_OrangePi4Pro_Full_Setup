# multiViewport test

`mvp.c` draws one full-viewport triangle with 4 instances into a 256x256 image. Four viewports form a 2x2 grid (listed in scrambled order) and each has a
scissor that cuts 8 pixels off its right edge. The vertex shader selects the viewport with `gl_ViewportIndex = gl_InstanceIndex`; the fragment shader colours
by viewport index. Environment: `SPV` (directory with `mvp_vert.spv`, `mvp_frag.spv`, `mvp_vert_noidx.spv`), `NV` (viewport count, default 4), `VERT` (vertex
shader module name). The test refuses to run when the device does not report `multiViewport` and `shaderOutputViewportIndex`.

Reference: lavapipe (`VK_ICD_FILENAMES=.../lvp_icd.json`). Result on the A733 as of 2026-12-10: see `docs/gpu-driver-consolidated-pending.md`, section 2.2.0.

## Closed investigation

`mvp-experiment.diff` is the driver experiment (limit 16, `multiViewport` on, split PPP state update, region clip, enlarged PPP buffer) against the
Mesa tree; it is NOT part of the patch series. Outcome (three rounds, 2026-12-10): the firmware hang was the size of one PPP update, but with 2 or more
viewports the TA draws nothing; the PPP accepts one viewport transform; the vendor driver also reports `multiViewport=false`. Decision: not implemented,
`PVR_MAX_VIEWPORTS` stays 1. The only untested lead is the ISP object type `VIEWPORT_OBJECT` in `ppp.xml`.
