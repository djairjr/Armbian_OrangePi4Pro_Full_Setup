# Tests and results

Each line says what was run, the result, and who or what observed it. "By eye" means a person watched the TV.
Hardware tests ran on one Orange Pi 4 Pro (A733, NVMe SSD 15b7:5019, a 2017 Samsung TV that prefers 1366x768).

## 1. Reproducible build (no local patches)

An image was built from `armbian/series/` applied on `armbian/build` only, without any `userpatches`
(Docker, `BOARD=orangepi4pro BRANCH=vendor RELEASE=trixie BUILD_MINIMAL=yes`). The build ran twice.
The image was then compared with the board that runs the same configuration.

| Check | Result |
|---|---|
| Image build | Pass, both runs (about ten minutes with cached sources). |
| Kernel config | Pass: 6433 options, 0 differences from the board's `/boot/config-6.6.98-vendor-sun60iw2`. |
| Kernel patches | Pass. |
| `armbianEnv.txt` | Same values. Intended differences: root UUID of each system, `cfg80211.ieee80211_regdom=BR` (country setting, not proposed), `user_overlays=hdmi-1080p` on the board versus `overlays=hdmi-1080p` in the image (the same overlay; the image loads the kernel-provided one). The first version of the image left it out and the first boot on a 1366x768 TV showed a corrupted console; it is now on by default. |
| `initramfs.conf`, console font, console log level, HDMI udev rule, `boot.cmd`, `armbian-ramlog` | Identical to the board. |
| `a733-hdmi-reenable` script | Identical. |
| `a733-hdmi-reenable.service`, NVMe initramfs script | Same except one comment line each. |
| U-Boot `boot0` | Identical (SHA-256 `7f0babc2...`). |
| U-Boot `boot_package` | All bytes identical to the validated package except 139: 128 random bytes that the vendor U-Boot generates at every build, 8 checksum bytes that cover them, and a 3-byte patch-set tag ([details](boot-and-storage.md#flashing-u-boot-to-spi)). Not flashed. |
| Boot of the new image on hardware (microSD) | The images built from the pull request branches booted from the microSD card and reached the Armbian first-boot screen; the picture on the maintainer's TV was wrong until the U-Boot HDMI PLL was calculated (see the U-Boot row below). |
| Third build (2026-12-04): `a733-hdmi-reenable` with the DPMS read-back (series 0009) | Image checked offline: SHA matches and the script with the fix is in the root filesystem. The same kernel and bsp files were installed on the NVMe-booted board and it was rebooted twice: root on NVMe, `select vic 16`, GNOME display manager active, `HDMI-A-1` connected, the re-enable service had nothing to do. |
| Note on the three rows above that name `a733-hdmi-reenable` | They record the images of 2026-12-04, which still had the script. It was removed afterwards (see [hdmi-and-cec.md](hdmi-and-cec.md)). |
| Fourth build (2026-12-05) | Image checked offline: SHA-256 `0bc655ca…3390` matches the `.sha` file. Written to a microSD card and booted on the board (maintainer, 2026-12-05): it booted with a picture at every stage. Not yet covered: NVMe install from this image, GPU and video stack. |
| U-Boot HDMI PHY PLL calculation (series 0012), 2026-12-05 | Linux BSP driver on the board: 1366x768 on the TV, `[top phy] ref clk 26M, lock, cal clock 85500 KHz, pll 0xE819AA02`, the value the patch uses for 85.5 MHz. U-Boot with the patch (package `66f1fd7a…ec22`) flashed to SPI (read back identical, `boot0` unchanged). Serial log of the boot: `drm hdmi get mode: 1366x768@60Hz`, `detailed mode clock 85500 kHz`, `tcon hdmi set rate: 85500000Hz`, no error, then the kernel. The maintainer confirmed the picture on the TV from the logo to the desktop login, with a readable console. The old table used the 74.25 MHz entry for this clock, which the TV rejected. U-Boot does not print the PLL value it wrote, so `0xE819AA02` itself was not read there. |

## 2. Boot and storage (on the board)

| Test | Result |
|---|---|
| Six warm reboots with root on NVMe, with the PCIe reset patch | 6 of 6 found the SSD. |
| Cold starts with NVMe root | Not counted. |
| Console and graphical session from power-on, SPI U-Boot with the 1080p patch | Pass, by eye. |
| Same board with an unpatched SPI U-Boot | No picture until the graphical session starts, by eye. This is how the missing patch was found. |

## 3. HDMI and CEC

| Test | Result |
|---|---|
| TV with preferred mode 1366x768 | Picture works from the logo, by eye (maintainer). |
| `/dev/cec0` exists with `hdmi_cec_enable=1` | Pass. |
| `cec-ctl` with the TV | The TV answers. |
| Picture after the TV drops the link | The re-enable script was removed (the calculated PLL made it unnecessary); no test of a TV switched off and on is recorded. |

## 4. Game controllers

| Test | Result |
|---|---|
| PS4 pad (054c:09cc) paired over Bluetooth, `scc-daemon` | Buttons and sticks work, by hand. |
| Kernel with `HIDRAW=y`, `UHID`, `HID_*` drivers booted | Pass. |
| Other pad drivers | Built, not tested with hardware. |

## 5. Video

| Test | Result |
|---|---|
| mpv, H.264 1920x816 24 fps, `vo=dmabuf-wayland`, `hwdec=drm_prime` | 24 fps, 0 dropped, 7% CPU without audio, 16% with audio; confirmed by eye. |
| Showtime, local videos | No dropped frames (owner, 2026-12-04). Decoder not checked. |
| Kodi, and the Stremio add-on inside Kodi | Work (owner, 2026-12-02). |
| Chroma correctness of the dma-buf path | Fixed after a synthetic counter clip and a scanout read-back found wrong chroma and frame order. |
| Stremio playback of a stream chosen in its interface | Plays with Cedar hardware decoding (package `1.3.0-a733trixie.6`). 2026-12-04: video playing, `/dev/cedar_dev` and Cedar libraries in use, system about 92% idle. Drops some frames; it is the only player that does (owner, 2026-12-04). Rate not measured with the current driver (2026-11-27, earlier build: about 36%). |
| HEVC 8 and 10 bit through Cedar | Decoded with Cedar; the 10-bit output (high 8 bits) matched software decoding at 52 dB PSNR over 120 frames of 1080p (2026-11-20). mpv played 1080p HEVC with Cedar, 150 frames at 30 fps, 0 dropped through the Vulkan output (2026-12-02). Not repeated with the current packages. |

## 6. Open GPU driver (Vulkan)

Vulkan CTS groups run on the board (counts from the driver inventory of 2026-12-02 and 2026-12-03; some are from earlier runs that used a runner that did not count every status). The suite was run in samples, never in full.

| Group | Result |
|---|---|
| ASTC and ETC2 | 1992 tests: 700 pass, 0 fail. |
| Dual-source blending | 700 sampled: 444 pass, 0 fail, 256 not supported. |
| Depth clamp, clip, range | 2587 tests: 135 pass, 0 fail, 2452 not supported. |
| Timestamps | 419 tests: 366 pass, 53 not supported, 0 fail. |
| Multiview and occlusion | 1237 tests: 1057 pass, 0 fail, 175 not supported. |
| Pipeline cache | 1350 sampled: 521 pass, 828 not supported, 0 fail. |
| Vertex input dynamic state | 476 cases: 130 pass, 346 not supported, 0 fail. |
| Workgroup memory zero-initialization (2026-12-06) | `compute.pipeline.zero_initialize_workgroup_memory`: 444 pass, 0 fail; `max_workgroups` not passing (kernel 500 ms job timeout); the 64-bit `types` cases failed before series patch 0020. `compute.pipeline.basic` 72 pass, 0 fail, 9 not supported; `builtin_var` 11 pass. Measured on a test build; the installed package a733.16 contains the fix (series patches 0019 and 0020). |
| Long-job fence signalling, P6 (2026-12-10) | `packages/gpu-tools/syncgap` (compute loop, barrier, draw that reads the marker, `V=0 B=1`) on the board: with module 1.2.0, 4e6/5e6/2e7 loops never signalled the fence (`wait` timeout after 20 s, 4x "Job timeout" in the kernel log); with kernel patch 0002 (module `a733-powervr-modules 1.2.1`, md5 `1a2f1b28...`, after a reboot) all three complete (0.7, 0.85, 2.9 s) and the draw sees the result; `compute.pipeline.zero_initialize_workgroup_memory.max_workgroups.{x,y,z}`: 3 Pass (the 6 `shader_object_*` variants of the same name: NotSupported, `VK_EXT_shader_object` absent); no FW context reset. Boundary found by sweep: 3e6 loops (0.44 s of compute) passed, 4e6 did not. Owner confirmed after the reboot that the boot shows the picture up to the X session. |
| Robust image access (2026-12-06, installed package a733.16) | `robustness.image_robustness.*`: 11880 cases, 2664 pass, 0 fail, 9216 not supported (before series patch 0021: 1200 pass, 1424 fail). Run detached with the hang watchdog, 408 s, no `Job timeout` in the kernel log. |
| Polygon mode LINE and POINT (2026-12-06, installed package a733.16) | `rasterization.culling.*`, `line_continuity.*`, `polygon_as_*`: 55 cases, 40 pass, 11 not supported, 4 fail (`culling.{front,back}_triangle_{strip,fan}[_reverse]_line`: stray pixels when culling keeps the clockwise face, fixed on 2026-12-09 by series patch 0026, see [gpu-polygon-mode-culling.md](gpu-polygon-mode-culling.md)). |
| Health check on a733.16 (2026-12-06, after reboot) | `verify-a733.sh`: all Mesa checks pass. The four boot-configuration checks that failed expected the old 1080p workaround (overlay `hdmi-1080p`, the 1080p-patched `boot_package`, a 240x67 console). The SPI was read back: its `boot_package` has SHA-256 `66f1fd7a…ec22`, the one with the calculated HDMI PHY PLL, and the kernel framebuffer follows the TV's preferred mode (1366x768, no overlay). The script now checks that state. The `a733-hdmi-reenable` script was removed from the image and from the checks (it had been disabled since 2026-12-05; the maintainer confirmed it is not needed). |
| Isolated Xorg plus Zink on a733.16 (2026-12-06) | `xtest-xorg-zink.sh`: Xorg alive after 8 s and after the client, `glxgears` 59.9 FPS (frame-rate limited), 0 SIGSEGV; GDM and gnome-shell came back with no `Session never registered`. |
| VK_KHR_maintenance6 (2026-12-06, candidate a733.17) | `memory.binding.maintenance6.*`, `api.maintenance6_check` and `draw.*maintenance6*`: 2645 cases, 1484 pass, 1161 not supported (features not implemented yet in the driver, such as `VK_EXT_multi_draw`), 0 fail. The first run, before `vkCmdBindIndexBuffer2` accepted `VK_NULL_HANDLE`, had 74 crashes in the indexed draw cases. |
| Regression sample on the a733.17 candidate (2026-12-06) | `robustness.image_robustness.*`, `rasterization.culling.*`, `line_continuity.*`, `polygon_as_*`, `api.info.*`, `api.device_init.*`, `memory.allocation.basic.*`: 22 779 cases, 9930 pass, 12 844 not supported, 5 fail, no crash, no hang, no `Job timeout`. The five failures are the four known `culling.*_line` cases and `api.info.vulkan1p3_limits_validation.max_inline_uniform_total_size` (`maxInlineUniformTotalSize` is 0; it fails the same on a733.16). |
| Health check and Xorg plus Zink on a733.17 (2026-12-06, after reboot) | Installed `a733-mesa-open ...+a733.17`, rebooted, graphical login on the TV worked (owner-observed, no `Session never registered` in gdm). `verify-a733.sh`: failures 0, ICD stamp `git-5420edaf70`. `xtest-xorg-zink.sh`: Xorg alive after 8 s and after the client, `glxgears` 59.8 FPS (frame-rate limited), 0 SIGSEGV. |
| Kernel and image content of the cleaned Armbian branches (2026-12-07) | Built `prep/orangepi4pro-clean` (3 commits on armbian/build `main` `aa20496d0`: PCIe NVMe reset 0014, board defaults and NVMe recovery, game controller config) with the clean-room Docker build (640 s, `BRANCH=vendor`, trixie, minimal). Kernel and DTB `.deb` installed on the board with `dpkg -i` (backup of `/boot` first). After the reboot (owner-observed: the picture was there from boot to desktop; the first logo is still the manufacturer's): kernel `6.6.98-vendor-sun60iw2` with `CONFIG_JOYSTICK_XPAD=m` and no `CONFIG_LOGO`; the boot log shows the cold-start sequence of patch 0014 ("link still reports up with PERST# asserted", "pcie link up success"); the NVMe (`0000:01:00.0`) is the root device; the NVMe recovery script is inside the initramfs; `gdm` active, session on `seat0`, no `Session never registered`, `powervr` module loaded (CORRECTION 2026-12-07: loaded is not bound; on this kernel the open driver failed with `probe of 1800000.gpu failed with error -2`, there was no `/dev/dri/renderD128`, and `gnome-shell` rendered on llvmpipe; this row did not check it). One boot only: the series of warm reboots on this base was not run yet. |
| Five warm reboots on the cleaned-branch kernel (2026-12-07) | `systemctl reboot` five times in a row on kernel `6.6.98-vendor-sun60iw2 #18` (the cleaned-branch build), one at a time, checking after each: kernel build, root device, `gdm`, `powervr`, kernel log. Result: 5 of 5 boots reach the NVMe root (`nvme0n1p1`, WD Green SN350 at `01:00.0`), `gdm` active, `powervr` module loaded but NOT bound to the GPU (UART: `powervr: probe of 1800000.gpu failed with error -2` on every boot from 09:44; no `/dev/dri/renderD128`; the desktop pointer lags during compositor animations; the owner reports hardware acceleration is off), no oops/panic in `dmesg`; the Logitech receiver (046d:c52b) and K400 Plus bind normally, also on another USB port. One earlier unplanned reboot happened right after the `dpkg -i` of the kernel debs: the UART log shows an Oops in `hid_logitech_dj` (`hid_add_device`, NULL dereference) on the OLD running kernel `#14` when the receiver was plugged in, then `panic=5`. Cause not proven; INFERENCE: modules of the same version string were replaced on disk while `#14` was still running. Not seen on `#18`. A reboot attempt was once refused by systemd because PackageKit held an update inhibitor shortly after boot; retrying after it ended worked. Owner-observed picture on the TV during these reboots was not asked for. |
| Open GPU driver rebuilt for the cleaned-branch kernel (2026-12-07) | Cause of the lost acceleration: after the kernel `.deb` install the out-of-tree modules in `/lib/modules/.../extra/` (built 2026-12-06 for the previous kernel build) were still used; the kernel logged `Kernel module BTF mismatch` and `powervr: probe of 1800000.gpu failed with error -2` on every boot, no `renderD128` existed and the desktop ran on llvmpipe (pointer lag during compositor animations). INFERENCE: the mismatch caused the probe failure; the exact failing step was not traced. Fix: rebuilt `powervr`, `drm_exec`, `gpu-sched`, `drm_shmem_helper` in docker `a733-kernel-build:trixie` against the kernel worktree of the SAME clean Armbian build (`.config` md5 identical to the board's `/boot/config`; `vermagic` `6.6.98-vendor-sun60iw2 SMP preempt mod_unload aarch64`; all 312 undefined symbols resolve in `Module.symvers` + helpers; `KBUILD_MODPOST_WARN=1` hides unresolved symbols, so this was checked by hand), packaged with `build-a733-powervr-modules-deb.sh` as `a733-powervr-modules 1.1.0` (sha256 `4eef8c80...2c167`, installs under `updates/a733-powervr/`), installed with `dpkg -i`, then rebooted. After the reboot: UART shows `A733 platform glue enabled`, firmware `rogue_36.56.104.183_v1.fw` loaded, `[drm] Initialized powervr 1.0.0 ... on minor 1`; `/dev/dri/card1` and `renderD128` exist; `gnome-shell` logs zink (GPU) messages. Owner-observed: the board works much better and the pointer problem is gone. Not measured: frame rate or CPU numbers before/after. |
| Polygon mode LINE/POINT culling fix, wide regression (2026-12-09) | Series patch 0026 (Mesa `8783ec9cc6f`): culled triangle 26 px -> 0 and kept triangle unchanged in direct, indirect, indexed, primitive restart and secondary command buffer draws; direct versus rewritten draw comparisons without difference (also with the scratch memory forced to one triangle per window); a 1.5 M triangle indirect draw equals the direct one; `gl_DrawID` correct across groups. CTS `rasterization.*` plus the indirect, restart and secondary draw groups, 22 602 cases, test library versus installed a733.17: 2957 Pass / 19 645 NotSupported / 0 Fail against 2953 Pass / 19 645 NotSupported / 4 Fail; the only differences are the 4 `rasterization.culling.*_line` cases, Fail -> Pass. The cause inside the ISP/Tiler stays unknown; the leak is avoided by reversing the vertex order. |
| Kernel `#20` with userspace options, modules and Mesa a733.18 installed together (2026-12-09) | Kernel config adds `TMPFS_POSIX_ACL`, `FHANDLE`, `PSI`, `UNIX_DIAG`, `PACKET_DIAG`, `CRYPTO_USER_API_HASH`, `INPUT_MISC`, `INPUT_UINPUT=m` (the BSP config leaves them off; checked in the built `.config` and in `/proc/config.gz` after the boot). Before: `systemd-logind` "Failed to apply ACLs: Operation not supported", `/dev/rfkill` root-only, `gsd-rfkill` "Could not open rfkill device", GNOME "connect a dongle" with `hci0` up and powered. After the reboot: `/dev/rfkill` has `user:djairguilherme:rw-`, Bluetooth works (owner confirmed). `a733-powervr-modules 1.2.0` rebuilt for the kernel, `a733-mesa-open a733.18` built from a clean worktree (patches 0001-0027, library md5 `f64954d8...`, no `PVR_TEST_SMALL_TYPES`, `PVR_TRACE_P`, `PVR_DUMP_FRAG` strings). `/boot` backed up before the install. Owner confirmed the picture from the logo to the desktop on that boot. `xtest-xorg-zink.sh`: Xorg alive before and after the client, glxgears 59.9 FPS, 0 SIGSEGV. `dpkg -i` removed the apt hold of linux-image and linux-dtb; restored with `apt-mark hold`. `verify-a733.sh` (maintained copy, modules in `updates/`, Mesa by md5): 0 failures. `linux-headers` and `linux-libc-dev` of the same build installed afterwards (header tools compile in the postinst), all four kernel packages held. |
| Multi-range draws in Luanti (2026-12-06) | Temporary counter in Zink (`zink_draw_vbo`, removed afterwards): 24 000 draw calls, 0 with more than one range, 0 indirect. Owner: the game ran fluently, also with two copies at once. |
| Common paths changed by a733.17 (2026-12-06, installed package) | `memory.binding.*` (memory bind), `memory.allocation.*`, `draw.renderpass.indexed_draw.*` and `draw.dynamic_rendering.primary_cmd_buff.indexed_draw.*` (real index buffers), `api.buffer.*`, `api.buffer_view.*`, `pipeline.monolithic.vertex_input.*`: 18 277 cases, 5408 pass, 12 869 not supported, 0 fail, no `Job timeout`, no context reset. SuperTuxKart (OpenGL through Zink on a733.17) was running on the board during this run, so the owner's note of some lag does not count as a validation of the package. |
| Compute tessellator, one triangle patch (2026-12-09, development tree, not packaged) | The generic Mesa tessellator compiled by PCO runs as a compute dispatch on the BXM-4-64: outer and inner level 4, integer partitioning gives 19 points and 72 indices (24 triangles), all indices valid, triangles cover 1.000000 of the patch area; 8 runs, 0 `FW context reset`. As an image: the generated geometry drawn by the board's GPU (indexed draw, filled and line polygon mode) against real tessellation on lavapipe, Intel and NVIDIA ([image](images/tessellation-m1-board-vs-reference.png)): 6 of 65 536 pixels differ for the filled triangle on every reference; the wireframe is within 32 pixels of Intel (the references differ from each other by up to 194). Reproduction and the self-test patch: [gpu-tessellation-kit](gpu-tessellation-kit/README.md). Not yet done: VS/TCS as compute, TES as vertex shader, pipeline plumbing, CTS `tessellation.*`; `tessellationShader` is not advertised. |
| Per-draw CPU cost | 20 000 draws: 1621 ms before, 46 ms after (synthetic). |
| Desktop on the open stack | GNOME Wayland session works after build a733.15. Builds a733.13 and a733.14 broke the graphical login; the fix is in a733.15. On 2026-12-04 the board was running a733.15 with the desktop and Stremio while the maintainer watched. On 2026-12-06 build a733.16 was installed, the board rebooted and the maintainer confirmed the graphical session came up. |
| Known failures (2026-12-03) | Three tests crash only inside long runs and pass alone; `rasterization.depth_bias`, several `multiview.*`, `renderpasses.*remaining_array_layers`, `memory.binding.regular`, three `graphicsfuzz` cases and 64-bit `subgroups.arithmetic` crash or hang; `api.fragment_shader_output.attachment_no_location` gives wrong results; BC1 to BC7 texture compression gives black output (cause unknown, so `textureCompressionBC` stays off). |

Not run: the complete CTS. The driver is not conformant.

## 7. Kernel and packages

| Test | Result |
|---|---|
| Kernel `6.6.98` with game controller options and a boot of the board | Pass. Held with `apt-mark hold`. |
| Verification script after install | 0 failures. |
