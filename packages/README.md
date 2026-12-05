# Packages

Software that the Armbian framework does not carry. Each folder has the patches; `build-scripts/` has the scripts that
build the `.deb` files. Debian trixie arm64 is the target; builds run in Docker on an x86_64 host.

| Folder | Content | Upstream |
|---|---|---|
| `mesa/` | 18 patches for the `powervr` Vulkan driver, in order | Not sent. Base: commit `e737139f66e` of https://gitlab.freedesktop.org/mojyack/mesa (Mesa 27.0.0-devel), see `mesa/BASE-COMMIT.txt`. |
| `powervr-kernel-module/` | The `drm/imagination` driver ported to the 6.6.98 vendor kernel: complete patch against the 6.18 files, helper modules, build scripts | Not sent. |
| `gpu-tools/` | `a733-gpu-select` (switch between the open and the vendor GPU driver, needs a reboot), the health check `verify-a733.sh`, `driver-inventory.sh`, the isolated Xorg and Zink test, and the Vulkan CTS runner scripts (`cts/`, set `CTS_USER` to the desktop user) | Not sent. |
| `ffmpeg-cedar/` | Cedar decoders for ffmpeg | Not sent. |
| `sc-controller/` | Two fixes for the Debian `sc-controller` package, Dockerfile and build script | Not sent. |
| `stremio/` | Patch for the Stremio shell (GL render and hwdec options) | Not sent. |
| `terraria-arm64/` | Runs the GOG Linux build of Terraria on the board: `libFNA3D` and `libFAudio` (SDL3) built for aarch64, the `terraria-arm64` launcher, and the Lutris 7-Zip fix. Dockerfile and `build-debs.sh` | Not sent. |
| `build-scripts/` | `.deb` build scripts: Cedar ffmpeg, mpv, media config, Mesa, Stremio | |

## Using the build scripts

The scripts expect the sources and the build output under one directory. Set it before you run them:

```bash
export WORK_DIR=$HOME/orangepi4pro-work
```

Each script lists the inputs it needs at the top (for example, a Mesa clone with the patches applied, the Allwinner
`libcedarc` sysroot, a cross toolchain). The Allwinner binaries (`libcedarc`) come from the Orange Pi packages
and are not in this repository.

## Known gaps

- The scripts were written for one development machine and still assume a directory layout under `WORK_DIR`;
  they need a clean-room check on another machine.
- The kernel modules are packaged by `powervr-kernel-module/build-a733-powervr-modules-deb.sh` (modules, firmware,
  blacklist of the vendor driver). The package is tied to kernel 6.6.98-vendor-sun60iw2: a kernel update needs the
  modules rebuilt (`build-helpers.sh`, `build-powervr.sh`). There is no DKMS entry. The `.deb` has been built and
  inspected but not yet installed on a freshly flashed image.
- The `powervr.ko` on the development board is traceable to this repository: Linux v6.18.64 `drm/imagination` plus
  `0001-powervr-complete-orig-to-current.patch` (checked 2026-12-04; see `powervr-kernel-module/BASE.txt`). A
  rebuild gives identical code; only debug information differs.
- The BBR congestion control used on the board needs `CONFIG_TCP_CONG_ADVANCED=y` in the kernel; the clean image
  config does not enable it yet (it was dropped from the proposed config to keep it equal to the running kernel's).
- `build-a733-media-config-deb.sh` copies two desktop launchers from a board over SSH (`BOARD=user@host`). Make
  them part of the package sources.
