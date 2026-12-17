# Hardware video decoding

The A733 has the Allwinner "Cedar" video engine. Decoding runs through the vendor library `libcedarc`, wrapped for
ffmpeg and mpv by our packages. The decoded frames stay in memory as dma-buf and go to the Wayland compositor
without a copy.

## Supported formats

Hardware decoders (vendor documentation): MJPEG, MPEG-1/2/4, XVID, H.263, VP8, VP9, H.264 (8-bit), H.265
(Main and Main10), AVS, AVS2. Not supported: AV1, WMV, DivX 3/4/5. Verified on this board: H.264 1080p, and HEVC 1080p in 8 and 10 bit (the 10-bit
output matched software decoding at 52 dB PSNR; mpv played 1080p HEVC with Cedar decoding).

## Packages (`packages/` of the project repository)

The packages are not part of the Armbian pull requests. Sources and build scripts are in the project repository
(https://github.com/djairjr/Armbian_OrangePi4Pro_Full_Setup): `packages/ffmpeg-cedar/` (the Cedar decoder patch and the `mpv-cedar` launcher) and
`packages/build-scripts/` (`build-a733-cedar-ffmpeg-deb.sh`, `build-a733-mpv-deb.sh`, `build-a733-media-config-deb.sh`).
The Allwinner `libcedarc` binaries come from the Orange Pi packages and are not in any repository.

**Fresh image: not reproducible yet.** The Cedar ffmpeg script still copies the `vendor/` links and the `tools/`
(ffmpeg, ffprobe) from a board that already runs the decoder, over SSH, and nothing has been run end to end on a clean
machine and a freshly flashed image. Until that is done, a fresh image cannot get `mpv-cedar` from this repository alone.

| Package | Content |
|---|---|
| `libcedarc-dev-2.0.0-arm64` | Vendor `libcedarc` 1.0.7 headers and libraries (Allwinner binaries, not redistributed here). |
| `a733-cedar-ffmpeg` | ffmpeg 7.1.3 with Cedar decoders; the library is installed in `/usr/local/lib/a733-cedar`. |
| `a733-media-config` | `/etc/mpv/mpv.conf`, the service `a733-cpu-performance` (CPU at maximum frequency to avoid dropped frames), a kernel hook that runs `depmod`. |
| mpv build | mpv linked against the Cedar ffmpeg; the wrapper `mpv-cedar`. |

## Playing a file

```bash
mpv-cedar --profile=a733-cedar FILE
```

The profile sets `vo=dmabuf-wayland` and `hwdec=drm_prime`. Measured with an H.264 1920x816 24 fps episode:
24 fps, 0 dropped frames, about 7% CPU without audio and 16% with audio. The GPU does no conversion in mpv.
The picture was confirmed by eye on the TV.

## Rules of the Cedar decoder

- Use one decoder session at a time. Rapid or concurrent sessions crash the `sunxi_ve` driver; a cancelled remote
  test can leave the decoder busy until reboot.
- Each decoded picture has a dma-buf file descriptor. With libcedarc 1.0.7 the library allocates the picture buffers itself
  for HEVC, including the extra area for the low two bits of 10-bit streams. If client-provided buffers are used instead
  (`-client_buffers 1`), a 10-bit buffer must include that area; one that is too small overruns and hangs the engine until reboot.
- **Decoder registration order (ffmpeg `+a733cedar2`).** The `*_cedar` wrappers must be registered AFTER every native
  decoder in `libavcodec/allcodecs.c`. With a Cedar wrapper first, `avcodec_find_decoder()` returns it, and mpv, which
  opens the first decoder of a codec, retried `avcodec_open2` forever on a stream Cedar cannot open (H.264 High 10:
  158,062 "Could not open codec" lines in 25 s, mpv never played). Measured 2026-12-17 on the board with ten 1080p
  clips through libmpv (`hwdec=drm_prime,auto-copy`): after the fix H.264 High 10 plays in software (`hwdec=no`);
  H.264 8-bit, HEVC 8/10-bit, VP9 8/10-bit and VP8 use Cedar (`hwdec=drm_prime`); AV1, MPEG-2 and MPEG-4 play in
  software. Cedar is still reachable explicitly (`-c:v hevc_cedar`) and through mpv's hwdec wrapper list.
- **libcedarc version trap.** The package `libcedarc-dev-2.0.0-arm64` exists in two builds that differ only in the library
  version: the Armbian `sun60iw2_packages` cache ships 1.0.4, whose `libfbm.so` (md5 `97ddeb6d8ed8ac403b47ae369fd0273e`) is
  defective and makes HEVC decoding abort or segfault in the first seconds (`malloc(): unaligned tcache chunk detected`,
  SIGSEGV in unrelated libraries). The 1.0.7 build (`libfbm.so` md5 `40369966854aef9645688626eb30cd0a`) decodes HEVC 8 and
  10 bit. H.264 is not affected, so a test with H.264 alone does not reveal the wrong library. Check the md5 of the installed
  `libfbm.so` before testing any Cedar HEVC problem. Measured 2026-12-17 with a 10-bit 1080p file: `hevc_cedar` in ffmpeg and in
  libmpv failed in every run with 1.0.4 and passed 6 of 6 runs with 1.0.7.
- The compositor (Mutter) accepts NV12 only with the "invalid" DRM modifier. The exporter uses it.
- mpv's `dmabuf-wayland` output identifies a buffer by the number of its file descriptor, so each picture buffer keeps
  one stable descriptor number.
- Mesa needed a fix to honor the plane offset of explicit-modifier imports; without it the chroma plane reads from
  the luma plane (green or magenta picture). Our Mesa patch set includes it.

## Players on the board

Reported by the maintainer while watching the TV (2026-12-02 and 2026-12-04):

- mpv through `mpv-cedar --profile=a733-cedar`: local videos play with no dropped frames.
- Showtime (the GNOME video player): local videos play with no dropped frames. Which decoder it uses was not checked.
- Kodi works, and so does the Stremio add-on inside Kodi.
- Stremio (the native shell) is the only player that still drops some frames, and it already shows the picture very well.

## Stremio

The Stremio shell embeds libmpv in a GTK OpenGL area, which needs an OpenGL 3.x context. On the first open stack
(Mesa 26.0.x) Zink offered only GL 2.1 and the video did nothing. Mesa 26.3.1 (which adds transform feedback to the
`powervr` driver) solved that: the native shell package `stremio 1.3.0-a733trixie.6` plays the streams chosen in the
Stremio interface, in the Stremio window, with the web interface on top. The shell's patch makes `hwdec=drm_prime`
the default and runs the GL renderer (`GSK_RENDERER=ngl`).

Verified on the board on 2026-12-04 with the maintainer watching a stream play: the shell process has `/dev/cedar_dev`
open, the Cedar `libvdecoder`, `libVE`, `libMemAdapter` and the Cedar `libavcodec` mapped, and dma-buf handles open;
the whole system is about 92% idle (the `stremio` process uses about 31% of one core, WebKit about 18%).

Dropped frames in Stremio: the only figure measured is from 2026-11-27 with an earlier Mesa build (about 36% at 1080p
H.264, 24 fps). The maintainer reports on 2026-12-02 that Stremio still drops some frames, and on 2026-12-04 that it
is the only player that does. The current rate has not been measured. To measure it, start the shell with
`STREMIO_MPV_STATUS=1`; it prints the dropped-frame counter and the decoder in use on the terminal.

## Dropped frames: where they are lost (measured 2026-12-17)

Measured on the board with mpv's own counters (`frame-drop-count`, `decoder-frame-drop-count`, `vo-delayed-frame-count`,
`estimated-vf-fps`), HEVC 1920x800 24 fps, 30 s per run, Mesa 26.3.1 + A733 patches (zink on the PowerVR Vulkan driver):

| Player / video output | Decoder | Dropped of ~720 |
|---|---|---|
| mpv, `vo=gpu` (OpenGL on zink) | Cedar `drm_prime` | 595 (83%) |
| mpv, `vo=gpu` (OpenGL on zink) | software | 603 (84%) |
| mpv, `vo=dmabuf-wayland` (no GL) | Cedar `drm_prime` | **0** (owner confirmed smooth on the TV) |
| stremio-native (Slint/Skia + libmpv render API on zink) | Cedar `drm_prime` | ~21 of 24 per second; `decoder_drops=0` |

- The decoder never drops a frame; the loss is in the OpenGL render/present path on zink, whatever the decoder.
- In stremio-native, while playing, `render()` is called only 4 times per second and each call takes 30-37 ms (10 calls
  per second, about 1 us each, when idle). The remaining ~870 ms per second is outside `render()`. UNKNOWN: what takes
  that time inside the driver stack.
- `vo=gpu` over native Vulkan (`--gpu-api=vulkan`) fails with `Failed (re)creating swapchain!` and is not a valid
  measurement (open question).
- Method: a patched stremio-native logs these counters once per second (`A733 playback stats`, `A733 render timing`).

### Follow-up measurements, same day (2026-12-17)

- Wayland protocol trace (`WAYLAND_DEBUG=1`): the client waits for the compositor's frame callback before each commit.
  `es2gears_wayland` (tiny window) commits every 60 ms (16.5 FPS); mpv `vo=gpu` 1080p commits every 280 ms (3.6 Hz).
- `MESA_VK_WSI_DEBUG=nowlts` (disables the Wayland commit-timing path described in the earlier WSI notes): no effect
  (mpv 240 of 288 dropped in both runs; `es2gears` 16.5 vs 16.6 FPS). `MESA_VK_WSI_PRESENT_MODE=immediate|mailbox`,
  `vblank_mode=0`: no effect (301 of 360 dropped in every variant).
- Kernel log in the test windows: no `Job timeout` (the A1 resets are a separate, open problem and did not coincide).
- mpv shader weight, 360 frames: default 301 dropped, `profile=fast` 260, `profile=fast` with Cedar 242. Even the lightest
  profile shows only ~7-8 frames/s, so a per-frame floor of the GL-on-zink Wayland path remains (UNKNOWN origin).
- Earlier project measurements (`notes/GPU-PERF-PLAN.md` 13.13-13.15, `notes/GPU-STACK-DIAGNOSIS.md`) already put the
  cost of mpv GL on zink in the shader ALU groups and a ~40 ms gnome-shell job per frame; the fbfetch removal documented
  there (dropped 170 -> 156) is not present in `scratch-ts-mesa` or `mesa-a18` and is a documented deviation from the
  spec, so it was not re-applied without the owner's decision.
- Native Vulkan (`--vo=gpu --gpu-api=vulkan`) fails today with `Failed (re)creating swapchain!`; the same symptom is in
  `notes/GPU-PERF-PLAN.md` (`CreateSwapchainKHR = VK_ERROR_OUT_OF_HOST_MEMORY`, works with `MESA_VK_WSI_DEBUG=buffer`).

### Where the GL path waits and what it submits (2026-12-17, library `6e92dd03`)

Method: per-thread `/proc/PID/task/*/syscall` sampling at about 30 Hz for 8 s, and an `LD_PRELOAD` ioctl counter
(`packages/mesa-ubuntu/diag/ioshim.c`, cross-built with `aarch64-linux-gnu-gcc -shared -fPIC`) that counts DRM ioctls, kernel job types and
buffer objects once per second. `mpv --vo=gpu --hwdec=no`, 1080p 24 fps; counters only.

- FACT, sampling: the `mpv` render thread (`vo`) is 82% in `futex`; the zink flush-queue thread (`mpv:zfq0`) is 75% in the DRM
  syncobj wait ioctl. The decoder threads are about 85% idle. `es2gears_wayland` main thread is 86% in `ppoll` (waiting for the
  compositor) with 10% CPU. Nothing is CPU bound; the client waits for the GPU or for the compositor.
- FACT, counter: in `mpv`, about 25 geometry jobs per second (one render pass per video frame), each followed by 2 fragment jobs.
  The extra one is the partial-render job, which the winsys submits on every render
  (`pvr_drm_job_render.c`: "only runs when the parameter buffer overflows"); it is a submission, not proven extra GPU work.
  `es2gears` shows the same 1 geometry : 2 fragment ratio.
- FACT, counter: besides the render, `mpv` submits about 4 compute jobs and 2 transfer jobs per video frame (all small command
  streams: 44 and 176 bytes), about 1 buffer-object creation per frame (0.2-0.5 MB per second) and about 35 syncobj waits per second
  totalling about 0.93 s of wall time per second (mean 22 ms each).
- UNKNOWN: which Vulkan commands produce those compute and transfer jobs, and how much GPU time each job takes. Counting
  submissions does not show doubled work yet.

## GL path (mpv `vo=gpu` on zink): the cost scales with window area (2026-12-17)

All runs: board `6.18.65-a733`, Mesa library `6e92dd032d359cd8` (base of `packages/mesa-ubuntu/PCO-PERF.md`),
`mpv --vd=hevc_cedar --hwdec=drm_prime --profile=fast --framedrop=no`, 8 s, HEVC 1920x800 23.976 fps.
`avsync` is the lag of the video behind the audio; a growth of 1.0 s per second means the VO presents at half the
needed rate. Single runs.

| Setup | avsync growth (s per s) | Implied time per frame |
|---|---|---|
| `vo=gpu`, window 640x268 or 1100x459 | 0 | under 41.7 ms |
| `vo=gpu`, window 1280x534 (0.68 Mpx) | 0.09 | 45 ms |
| `vo=gpu`, window 1366x570 (0.78 Mpx) | 0.25 | 52 ms |
| `vo=gpu`, `--fs` 1920x1080 (video 1.54 Mpx) | 1.3 | 96 ms |
| `vo=dmabuf-wayland`, window 1700x710 or `--fs` | 0 | under 41.7 ms |

FACTS:
- The Cedar DRM_PRIME frames import into zink (`--hwdec=drm_prime`: `hwdec driver 'drmprime'`, `hw=drm_prime`,
  EGL exposes `EGL_EXT_image_dma_buf_import(_modifiers)` and `GL_OES_EGL_image(_external)`). With the default
  `--hwdec=auto` mpv never asks the decoder for DRM_PRIME: it takes NV12 in system memory and uploads it. The
  hwdec name is `drm_prime` (not `drmprime`). The import does not remove the drops (285 of about 360).
- The time per frame is linear in the window area, about 62 ms per Mpx, and does not change with: FBO format
  (`rgba16f`, `rgba8`, `rgb10_a2`), dither, bilinear instead of the default scalers, swap interval 0, swapchain
  depth 1 or 8, or the 16 percent cut in static shader groups of the PCO patches.
- The compositor is not the cost: `vo=dmabuf-wayland` in a 1700x710 window is composited as well, with no lag.

UNKNOWN: which part of the per-pixel cost it is. Candidates not yet separated: the partial-render job the winsys
submits (1 geometry : 2 fragment jobs per render), the load/store of the render target between passes, a final
blit or copy at the swapchain. Next experiment: a minimal program (decoder to EGLImage to textured quad, no mpv)
that times each stage.

### glpass: the GL cost per full-screen pass, without mpv (2026-12-17)

`packages/mesa-ubuntu/diag/glpass/` (EGL/GLES3 on Wayland, fullscreen 1920x1080, vsync on, zink on the PowerVR
driver `6e92dd03`, one run each). It draws nothing but the listed work per frame.

| Mode | ms per frame |
|---|---|
| `clear` (clear the window buffer and swap) | 30.9 |
| `quad` (one textured full-window quad) | 51.3 |
| `fbo8` (quad into an RGBA8 target, then that target to the window) | 71.6 |
| `fbo16` (the same with RGBA16F) | 72.7 |
| `fbo16x3` (three FBO passes, then the window pass) | 118.1 |
| no vsync: `clear` / `quad` / `fbo16` | 29.8 / 47.1 / 69.7 |

FACTS: swapping a cleared fullscreen window already costs about 30 ms; every further full-screen pass with a
trivial shader adds about 20 ms (roughly 10 ms per Mpx, a small fraction of what the GPU should do); vsync does
not matter. mpv `vo=gpu` fullscreen does at least the window pass plus the FBO passes, which matches its 96 ms
per frame. A frame budget of 41.7 ms fits only about one full-screen pass on this stack today.
UNKNOWN: why a trivial pass costs 20 ms. Candidates: load/store of the whole target per render, the
partial-render job, or the layout of the window buffer. Next: vary the pass (no load, scissor, smaller target) in
glpass, and read the jobs the driver emits for it.

## Stremio Native (Rust) with an external mpv (2026-12-17)

The Stremio in use on the board is `stremio-native` (Rust, Slint, libmpv), packaged in `packages/stremio-native/`
(README there has the patches, the build and the measurements). The earlier "Stremio" section above describes the
GTK/WebKit `stremio-linux-shell`, which is no longer installed.

FACTS (measured on the board, kernel 6.18.65-a733):

* The built-in player renders through the libmpv OpenGL render API into the Skia OpenGL window. It loses about 22
  of 24 frames per second (three different binaries: 21.9, 21.7 and about 22 `vo_drops` per second;
  `decoder_drops=0`), the same loss as `mpv vo=gpu` on zink.
* An external mpv with `--vo=dmabuf-wayland --hwdec=drm_prime` shows `avsync` 0.0001 s and 0 dropped frames
  (output, decoder and delayed), at 23.976 fps, fullscreen 1920x1080. The board has no `~/.config/mpv/mpv.conf`, so
  the app passes these options itself.
* Stremio now hands the stream to that mpv (or VLC) from the in-player button or from Play when the profile's
  "Play in external player" is VLC or MPV. Position, pause and end of file reach the Stremio core through mpv's IPC
  socket: the library item is rewritten at the moment mpv exits, with the last position.
* Handing over has to stop the built-in libmpv for good. Its automatic recovery reloads "the same source" one second
  after a `Stop`; without clearing the source the built-in player kept decoding behind the external window
  (`vo_drops` still rising about 26 per second, a second Cedar user, 30-44% CPU).
* Wayland has no "unminimize" request, so minimizing the Stremio window at the hand-over leaves it stuck in the dock;
  the fullscreen player covers the window instead.
* A GNOME remote desktop (RDP) session distorts any measurement: the same mpv playback used 30-41% total CPU and
  about 210 GPU interrupts per second with an RDP client connected, and 8-15% and about 55 without.

UNKNOWN / not done: the VLC path on this board (no DRM_PRIME output), addon subtitles through `--sub-file`, and
running the Stremio window without OpenGL (the app requires `NativeOpenGL`; libmpv's render API in the app is
OpenGL only).
