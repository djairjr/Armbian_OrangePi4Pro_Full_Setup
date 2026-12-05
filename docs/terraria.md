# Terraria (GOG Linux build)

The GOG Linux installer of Terraria 1.4.6 is a MonoKickstart package: the game itself (`Terraria.exe`) is managed code on FNA, but the bundled launcher and native libraries are x86_64. This board is aarch64, so the game runs on the system Mono 6.12 with aarch64 native libraries.

## What the packages do

Two packages, built by `packages/terraria-arm64/build-debs.sh` (Docker, Debian trixie arm64):

- `libfna3d0`: `libFNA3D.so.0` (FNA3D 26.12) built against the board's SDL3 (3.2.10).
- `terraria-arm64`: the `terraria-arm64` command and `lutris-use-system-7z`, plus a `libFAudio` (FAudio 26.12) built against SDL3 in `/usr/lib/terraria-arm64/`. The Debian `libfaudio0` is built against SDL2, and with it the game reported "No audio hardware found"; the cause was not isolated further than the two SDL versions in one process.

`terraria-arm64` runs the game from a directory of links that leaves out the bundled Mono class libraries (`mscorlib.dll`, `System*.dll`, ...): mixed with the system Mono they fail with `Method not found` in `System.Net.IPAddress`. It keeps the `LD_LIBRARY_PATH` of the session, because the session selects the open GPU driver through it ([gpu-open-driver.md](gpu-open-driver.md)); started without it the game runs on `llvmpipe` (software) and is very slow.

## Install

```bash
sudo apt install ./libfna3d0_26.12-1_arm64.deb ./terraria-arm64_<version>_arm64.deb
lutris-use-system-7z      # as the user that runs Lutris, once
```

In Lutris choose the GOG **Linux** installer ("Linux GOG", offline installer). Lutris ships an x86_64 `7z`; `lutris-use-system-7z` points it to the system 7-Zip, without which the install stops with `Exec format error`.

Lutris starts `start.sh`, which is x86_64 and does not run here. Point the game to the launcher in `~/.local/share/lutris/games/terraria-gog-*.yml`:

```yaml
game:
  exe: /usr/bin/terraria-arm64
  working_dir: /home/<user>/Games/gog/terraria/game
system:
  disable_runtime: true
  prefer_system_libs: true
```

`disable_runtime` matters: the Lutris runtime libraries are x86_64.

## Tested (2026-12-05, Orange Pi 4 Pro, GNOME on Wayland, open GPU driver)

- The game starts, shows the menu, creates a world, plays music through PipeWire (`SDL Audio Driver: pipewire`). Performance was "reasonable" by the maintainer's report; no frame rate was measured.
- FNA3D picks the SDL_GPU Vulkan driver on the PowerVR (`Vulkan Device: PowerVR B-Series BXM-4-64 MC1`). `FNA3D_FORCE_DRIVER=OpenGL` uses Zink on the same GPU. The two were not compared for speed.
- Not tested: GOG cloud saves, controllers in game, multiplayer, the dedicated server.
