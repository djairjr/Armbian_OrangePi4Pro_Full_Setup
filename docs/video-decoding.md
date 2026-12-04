# Hardware video decoding

The A733 has the Allwinner "Cedar" video engine. Decoding runs through the vendor library `libcedarc`, wrapped for
ffmpeg and mpv by our packages. The decoded frames stay in memory as dma-buf and go to the Wayland compositor
without a copy.

## Supported formats

Hardware decoders (vendor documentation): MJPEG, MPEG-1/2/4, XVID, H.263, VP8, VP9, H.264 (8-bit), H.265
(Main and Main10), AVS, AVS2. Not supported: AV1, WMV, DivX 3/4/5. Verified on this board: H.264 1080p. HEVC is
supported by the decoder and was tested less.

## Packages (`packages/`)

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
- Each decoded picture has a dma-buf file descriptor. HEVC needs client-provided buffers; 10-bit streams need an extra
  buffer for the low two bits. Buffers that are too small overrun and hang the engine until reboot.
- The compositor (Mutter) accepts NV12 only with the "invalid" DRM modifier. The exporter uses it.
- mpv's `dmabuf-wayland` output identifies a buffer by the number of its file descriptor, so each picture buffer keeps
  one stable descriptor number.
- Mesa needed a fix to honor the plane offset of explicit-modifier imports; without it the chroma plane reads from
  the luma plane (green or magenta picture). Our Mesa patch set includes it.

## Stremio

The Stremio shell embeds libmpv in a GTK OpenGL area, which needs an OpenGL 3.x context. On the first open stack
(Mesa 26.0.x) Zink offered only GL 2.1 and the video did nothing. Mesa 26.3.1 (which adds transform feedback to the
`powervr` driver) solved that: the native shell package `stremio 1.3.0-a733trixie.6` plays the streams chosen in the
Stremio interface, in the Stremio window, with the web interface on top. The shell's patch makes `hwdec=drm_prime`
the default and runs the GL renderer (`GSK_RENDERER=ngl`).

Verified on the board on 2026-12-04 with the maintainer watching a stream play: the shell process has `/dev/cedar_dev`
open, the Cedar `libvdecoder`, `libVE`, `libMemAdapter` and the Cedar `libavcodec` mapped, and dma-buf handles open;
the whole system is about 92% idle (the `stremio` process uses about 31% of one core, WebKit about 18%).

Frame drops: on 2026-11-27, with an earlier Mesa build, 1080p H.264 at 24 fps dropped about 36% of the frames through
the GL path (standalone mpv with `vo=gpu` through Zink showed the same floor; mpv's `dmabuf-wayland` output dropped none).
That figure has not been measured again with the current driver. To measure it, start the shell with
`STREMIO_MPV_STATUS=1`; it prints the dropped-frame counter and the decoder in use on the terminal.`dmabuf-wayland` output dropped none.
