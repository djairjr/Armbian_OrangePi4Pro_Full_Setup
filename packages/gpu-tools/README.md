# GPU tools

- `a733-gpu-select open|vendor|status`: chooses which kernel driver owns the PowerVR GPU at the next boot
  (open `drm/imagination` or the vendor `pvrsrvkm`). It expects the modules and firmware under
  `/opt/a733/powervr-port/stage`; the `a733-powervr-modules` package (see `../powervr-kernel-module`) is the
  maintained way to install the open driver, so this helper is only needed to go back and forth during tests.
- `cts/runcts.sh <name> <case-pattern>` and `cts/ctsfeat3.py <list,list,...>`: run the Vulkan CTS (`deqp-vk` in
  `/opt/a733-cts`) inside the desktop user's Wayland session. Set `CTS_USER` to that user. `ctsfeat3.py` adds a
  watchdog that records hangs and crashes and continues with the next test.
