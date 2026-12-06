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
- Each decoded picture has a dma-buf file descriptor. HEVC needs client-provided buffers; 10-bit streams need an extra
  buffer for the low two bits. Buffers that are too small overrun and hang the engine until reboot.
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
