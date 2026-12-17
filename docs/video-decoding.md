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
