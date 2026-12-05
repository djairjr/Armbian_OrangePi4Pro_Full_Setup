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
| Kernel patches | Pass: the build log shows the overlay source file added by the series. |
| `armbianEnv.txt` | Same values. Intended differences: root UUID of each system, `cfg80211.ieee80211_regdom=BR` (country setting, not proposed), `user_overlays=hdmi-1080p` on the board versus `overlays=hdmi-1080p` in the image (the same overlay; the image loads the kernel-provided one). The first version of the image left it out and the first boot on a 1366x768 TV showed a corrupted console; it is now on by default. |
| `initramfs.conf`, console font, console log level, HDMI udev rule, `boot.cmd`, `armbian-ramlog` | Identical to the board. |
| `a733-hdmi-reenable` script | Identical. |
| `a733-hdmi-reenable.service`, NVMe initramfs script | Same except one comment line each. |
| U-Boot `boot0` | Identical (SHA-256 `7f0babc2...`). |
| U-Boot `boot_package` | All bytes identical to the validated package except 139: 128 random bytes that the vendor U-Boot generates at every build, 8 checksum bytes that cover them, and a 3-byte patch-set tag ([details](boot-and-storage.md#flashing-u-boot-to-spi)). Not flashed. |
| Boot of the new image on hardware (microSD, SPI U-Boot not changed) | First build: booted and reached the Armbian first-boot screen, but the console was unreadable (corrupted picture) on the maintainer's TV, because the 1080p overlay was off. The overlay is now on by default (series 0007). Second build (overlay on by default): booted from the microSD card with a picture at every stage, and the first boot was completed (confirmed by the maintainer, 2026-12-04). The rebuilt U-Boot was not flashed. |
| Third build (2026-12-04): kernel with the reviewed HDMI patch (series 0010), `a733-hdmi-reenable` with the DPMS read-back (series 0009) | Image checked offline: SHA matches, the script with the fix and `overlays=hdmi-1080p` are in the root filesystem. The same kernel and bsp files were installed on the NVMe-booted board and it was rebooted twice: root on NVMe, `select vic 16`, GNOME display manager active, `HDMI-A-1` connected, the re-enable service had nothing to do. The picture on the TV was confirmed by the maintainer for the kernel reboot; for the final reboot with the bsp files it is **pending the maintainer's check**. The image itself has **not been booted from microSD yet**: pending the maintainer's confirmation of a complete boot. |
| Display chain investigation (2026-12-05), board on NVMe | Five reboots without any HDMI overlay: EDID read every time, 1366x768 chosen, desktop appeared every time (maintainer: logo right, console wrong resolution, desktop at 1366x768). Three reboots with `a733-hdmi-reenable` disabled: same picture, the third `mode set` of the boot is gone. One reboot with kernel `#14` (series 0011) and `overlays=hdmi-prefer-1080p`: console and desktop at 1920x1080, confirmed by the maintainer; log: `select vic 16`, `mode set: 1920*1080`, framebuffer 1920x2160, HDCP and CEC unchanged. That kernel was built after `rewrite-kernel-config` had normalised the config file in the build tree by mistake (resolved options expected to be equal, not diffed); the fourth image is built with the committed config. |
| Fourth build (2026-12-05), from the committed config, `hdmi-prefer-1080p` default | Image checked offline: SHA-256 `0bc655ca…3390` matches the `.sha` file; the root filesystem has `overlays=hdmi-prefer-1080p`, both overlays `sun60i-a733-hdmi-prefer-1080p.dtbo` and `sun60i-a733-hdmi-1080p.dtbo`, and `a733-hdmi-reenable` with the DPMS read-back. Written to a microSD card and booted on the board (maintainer, 2026-12-05): it booted with a picture at every stage (console and desktop at 1920x1080 with the default overlay). Not yet covered: NVMe install from this image, GPU and video stack. |
| U-Boot PHY PLL patch (series 0012), 2026-12-05 | Linux BSP driver on the board with no overlay: 1366x768 on the TV, `[top phy] ref clk 26M, lock, cal clock 85500 KHz, pll 0xE819AA02`, the value used by the patch for 85.5 MHz. The U-Boot with the patch compiles (`compile.sh uboot`) and `boot_package.fex` contains the new code. Flashed to SPI on 2026-12-05 (`boot_package` of 1392640 bytes, SHA-256 `246df872…f0e7`, read back identical; `boot0` unchanged). The board booted from NVMe with it and the TV showed a picture (maintainer's report); after a second restart the maintainer confirmed a picture without corruption from the logo to the desktop login (X). That boot picked 1920x1080 (148.5 MHz, in the table), so it did not exercise the new calculation. **Second test, same day**: a U-Boot built with the PHY PLL patch and **without** series 0002 (prefer 1080p), package `P03ad`, SHA-256 `66f1fd7a…ec22`, flashed to SPI (readback identical, `boot0` unchanged). Serial log (Radxa capture, boot of 15:53:50): `drm hdmi get mode: 1366x768@60Hz`, `detailed mode clock 85500 kHz`, `tcon hdmi set rate: 85500000Hz`, no `top_phy` error, then `Starting kernel`. The maintainer confirmed the TV showed the picture from the logo to the X login. The unpatched table used the 74.25 MHz entry for this clock, and the maintainer's TV rejected that signal; with the calculated PLL it does not. The U-Boot does not print the PLL value it wrote, so `0xE819AA02` itself was not read in U-Boot. |
| GNOME 1920x1080 without overlay, 2026-12-05 | Mutter `ApplyMonitorsConfig` (temporary) to `1920x1080@60.000` with no overlay: the log shows `select vic 16`, `mode set: 1920*1080`. `~/.config/monitors.xml` was then written on the board. **Not run**: persistence of that file across a reboot and a login, and the GDM login screen copy. |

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
| TV with preferred mode 1366x768, forced 1080p60 overlay | Picture works, by eye. |
| `/dev/cec0` exists with `hdmi_cec_enable=1` | Pass. |
| `cec-ctl` with the TV | The TV answers. |
| Picture after the TV drops the link | The re-enable service is installed and in use. No separate test is recorded. |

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
| Per-draw CPU cost | 20 000 draws: 1621 ms before, 46 ms after (synthetic). |
| Desktop on the open stack | GNOME Wayland session works after build a733.15. Builds a733.13 and a733.14 broke the graphical login; the fix is in a733.15. On 2026-12-04 the board was running a733.15 with the desktop and Stremio while the maintainer watched. |
| Known failures (2026-12-03) | Three tests crash only inside long runs and pass alone; `rasterization.depth_bias`, several `multiview.*`, `renderpasses.*remaining_array_layers`, `memory.binding.regular`, three `graphicsfuzz` cases and 64-bit `subgroups.arithmetic` crash or hang; `api.fragment_shader_output.attachment_no_location` gives wrong results; BC1 to BC7 texture compression gives black output (cause unknown, so `textureCompressionBC` stays off). |

Not run: the complete CTS. The driver is not conformant.

## 7. Kernel and packages

| Test | Result |
|---|---|
| Kernel `6.6.98` with game controller options and a boot of the board | Pass. Held with `apt-mark hold`. |
| Verification script after install | 0 failures. |
