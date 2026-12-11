# Mesa build trees and their host tools

The Vulkan driver is built by cross compilation (aarch64) inside docker, but the build also needs **native (x86_64) host tools**
generated from the *same source tree*: `mesa_clc`, `pco_clc`, `vtn_bindgen2`, `pdsc_precomp`. Each source tree has its own set.
Using the tools of another tree is a silent error: the build succeeds or fails far from the cause, and a stale `pco_clc`
needed more than 14 GB of RAM on the usclib step, where the matching one needs less than 6 GB (it exhausted the 32 GB
development machine once).

| Source tree (`/srv/OrangePi4Pro/mesa-rebase/`) | Branch | Host tools (mounted as `/host`) | Host build dir | Cross build dir | Script |
|---|---|---|---|---|---|
| `mesa` | `a733-on-fork` | `out/host-install` | `out/host-build` | `out/tfull-build` (install `out/tfull-install`) | `run-rebuild.sh`, `run-dbg.sh` |
| `mesa-a18` (package line) | `pkg/a733.NN` | `out/host-a19-install`, `out/host-a20-install` (one per package) | `out/host-aNN-build` | `out/aNN-build` | `run-a19.sh`, `run-a20.sh`, `build-host-aNN.sh` |
| `mesa-tess` (tessellation, queries) | `tess-m5` | `out/host-tess-install` | `out/host-tess-build` | `out/tess-build` | `build-tess-drv.sh`, `build-host-tess.sh` |

Rules (each one comes from a real failure):

1. Mount the host tools that belong to the tree being built. Never mount `host-install` on `mesa-tess`.
2. When a file that a host tool compiles in changes (for example `src/imagination/pdsc/pdsc_precomp.c` or a new program under
   `pdsc/programs/`), rebuild that tool in the tree's host build dir (`ninja src/imagination/pdsc/pdsc_precomp` inside the container),
   copy it to that tree's host-install `bin/`, and only then build the driver. The output of generators (`pco_uscgen_programs.c`,
   `pdsc_precomp_programs.c`) depends on them.
3. Run `ninja` only inside the container image (`a733-mesa-build:trixie`). A different ninja on the host recreates `.ninja_log`
   ("build log version is too old; starting over"), every command line becomes unknown, and the whole tree is rebuilt, including
   generators that need many gigabytes (`pco_nir_algebraic.py` also exceeded 8 GB).
4. Every container gets a memory limit (`--memory=8g --memory-swap=8g`, `build-tess-drv.sh` does it) and jobs run with `-j2` or less.
   A step that hits the limit is a symptom to explain (wrong tools, wrong tree, lost log), not a reason to raise the limit.
5. A container killed in the middle of a step can leave a **truncated output** (the `pco_uscgen_programs.c` of 80 KiB found on 2026-12-11);
   never back up or reuse a generated file produced by a killed run. Check that it ends with `};` and compare with the size of another build.
6. Before deleting any tools directory, grep the scripts for it (`grep -l host-install *.sh`): the old ones still belong to the older trees.

Typical use for the tessellation tree:

```
cd /srv/OrangePi4Pro/mesa-rebase && ./build-tess-drv.sh        # library at out/tess-build/src/imagination/vulkan/libvulkan_powervr_mesa.so
```

Board tests copy that library to `~/tessm1/libN/` and select it with `~/icd-test/tessN.json` (absolute path in the ICD JSON);
the gates `PVR_TEST_TESS` and `PVR_TEST_PGQ` exist only in the working copy of `pvr_physical_device.c` and are never committed.
