# stremio-native for the Orange Pi 4 Pro (A733)

Debian package of [stremio-native](https://github.com/stremio-native/stremio-native) (Rust, Slint, libmpv),
upstream commit `bfe52e9` (`app/Cargo.toml` version 1.0.6), cross-compiled for Ubuntu 26.04 arm64 with three
patches. This is the Rust client. It is **not** `stremio-linux-shell` (the GTK/WebKit `stremio` package).

## Patches (`patches/`, applied in order on `bfe52e9`)

| Patch | What it does |
|---|---|
| `0001-a733-playback-diagnostics-drm-prime-no-zthreads.patch` | `hwdec=drm_prime,auto-copy` on Linux (Cedar exports DRM_PRIME); logs `A733 playback stats` (frame drops) and render timing; no `-Zthreads` in `.cargo/config.toml` |
| `0002-xdg-app-id.patch` | Sets the Wayland `app_id` to `stremio-native` (after `BackendSelector::select()`, which returns `NoPlatform` before) so the dock shows the icon |
| `0003-external-player-vlc-mpv.patch` | Hands the stream to an external mpv or VLC; see below |

Checked: `bfe52e9` + 0001 + 0002 + 0003 reproduces, byte for byte, the six files that built the packaged binary.

## External player (patch 0003)

`stremio-core` builds an external-player link for "VLC"/"MPV" only on iOS, Android and macOS; on Linux the setting
did nothing and the in-player "external player" button opened a web browser. Now:

* The player is the profile's "Play in external player" choice (`VLC` or `MPV`); with none chosen, mpv, else VLC,
  whichever is on `PATH`. It starts in fullscreen.
* mpv defaults to `--vo=dmabuf-wayland --hwdec=drm_prime`: the Cedar frames go straight to the compositor and mpv
  does no GL pass. A plain mpv renders through GL on zink and loses most frames (see `docs/video-decoding.md`).
  `STREMIO_MPV_ARGS` (space separated) replaces these defaults.
* The profile's audio and subtitle languages (`--alang`, `--slang`), the addon subtitle files (`--sub-file`) and the
  resume position (`--start`) are passed on.
* mpv's JSON IPC socket (`--input-ipc-server`, in `$XDG_RUNTIME_DIR`) feeds position, pause and end of file to the
  Stremio core (`ActionPlayer::TimeChanged`, `PausedChanged`, `Ended`), so "continue watching" can follow the
  external player. VLC has no such socket in a default install, so it reports nothing.
* The built-in libmpv is stopped at the hand-over. The app's automatic recovery would reload the same source one
  second after that `Stop` (it treats it as an unexpected end), so the source is cleared first and the built-in
  player is not synchronised while the external one runs (`EXTERNAL_PLAYER_ACTIVE`).
* The player is started through `setpriv --pdeathsig TERM`: closing Stremio (or a crash) ends it. Hence the
  `util-linux` dependency.
* The Stremio window is **not** minimized: Wayland has no "unminimize" request (winit logs `Unminimizing is ignored
  on Wayland`), so a minimized window could not come back. The fullscreen player covers it; closing the player
  shows Stremio again.

## Build

```bash
packages/stremio-native/build-deb.sh          # cross-compiles in docker, then packages
NO_BUILD=1 packages/stremio-native/build-deb.sh   # package an existing binary
```

The build container needs `--memory=18g`: `rustc` peaks above 14 GB on the generated `app.rs` (69 MB, from about
0.96 MB of `.slint`, `opt-level=3`, thin LTO, 16 codegen units); 8 GB and 14 GB caps were killed with SIGKILL. A full
build takes about 9 minutes. The script stages `/usr/bin/stremio-native`, the desktop entry, the icon and the
copyright file, reads the version from `app/Cargo.toml` and adds the `a733.N` revision.

Install on the board: `sudo apt install ./stremio-native_1.0.6-a733.2_arm64.deb` (replaces the old `stremio`).

## Measurements on the board (2026-12-17, kernel 6.18.65-a733, our Vulkan driver)

| Path | Result |
|---|---|
| Built-in player (libmpv render API into the Skia OpenGL window), three different binaries | about 22 of 24 frames per second lost (`vo_drops` 21.9, 21.7, about 22 per second); `decoder_drops=0` |
| External mpv, `dmabuf-wayland` + `drm_prime` | `avsync` 0.0001 s, `frame-drop-count` 0, `decoder-frame-drop-count` 0, `vo-delayed-frame-count` 0, 23.976 fps |
| External mpv window state (`mpvwatch`, 1 s samples) | `fullscreen=True`, 1920x1080, focused |
| Progress into Stremio (build 12) | library item `tt18224594:1:6` rewritten at 13:17:57.600, the instant mpv exited (13:17:57.599), with `time_offset=634` of `duration=3051` s: "continue watching" follows the external mpv |
| After the hand-over (build 12) | no reload of the built-in player; mpv exit status 0; no `mpv` or `setpriv` left |

The board has no `~/.config/mpv/mpv.conf`, so the options above must come from the app (that is why they are
passed explicitly). A remote desktop session (GNOME RDP) changes the numbers: the same mpv playback showed 30-41%
total CPU and about 210 GPU interrupts per second with an RDP client connected, and 8-15% and about 55 without.

## Not verified yet

* The VLC path (VLC 3.0.23 has no DRM_PRIME output; an earlier run went through XWayland/GL).
* Addon subtitles through `--sub-file` (the stream tested had 38 embedded tracks and no addon subtitle).
* Subtitle size and colours from the profile are not mapped to mpv options.
* Running without OpenGL: the app requires `GraphicsAPI::NativeOpenGL` (`.require_opengl()`), and libmpv's render
  API in the app is OpenGL only; no software or Vulkan renderer build was tried.
