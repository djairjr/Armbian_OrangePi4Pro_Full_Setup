# Packages

Software that the Armbian framework does not carry. Each folder has the patches; `build-scripts/` has the scripts that
build the `.deb` files. Debian trixie arm64 is the target; builds run in Docker on an x86_64 host.

| Folder | Content | Upstream |
|---|---|---|
| `mesa/` | 18 patches on Mesa 26.3.1 for the `powervr` Vulkan driver | Not sent. Base: Mesa 26.3.1 (the patches are in order). |
| `powervr-kernel-module/` | The `drm/imagination` driver ported to the 6.6.98 vendor kernel: complete patch against the 6.18 files, helper modules, build scripts | Not sent. |
| `ffmpeg-cedar/` | Cedar decoders for ffmpeg | Not sent. |
| `sc-controller/` | Two fixes for the Debian `sc-controller` package, Dockerfile and build script | Not sent. |
| `stremio/` | Patch for the Stremio shell (GL render and hwdec options) | Not sent. |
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
- The kernel module is installed by copying `powervr.ko` into `/lib/modules/<version>/extra/` and running
  `depmod`. There is no package or DKMS entry for it yet, so a kernel update needs a rebuild of the module.
- The `a733-gpu-select` helper and the CTS runner scripts exist only on the development board; their sources are not
  in this repository yet.
- `build-a733-media-config-deb.sh` copies two desktop launchers from a board over SSH (`BOARD=user@host`). Make
  them part of the package sources.
