# syncgap

Minimal Vulkan test of the compute-to-draw dependency and of long jobs: a one-thread compute kernel loops N times and
then stores a marker; a barrier follows; a draw whose vertex shader reads the marker lights the image only if it saw it.
`./syncgap <loops>` prints `SEEN` or `MISSED` and the marker the CPU reads after the fence. Build the shaders with
`mk.sh` (glslangValidator), the program with any C compiler (`-ldl`), run with `SPV=<dir with *.spv>`.
Variables: `V` (0 = compute-to-vertex barrier, 1 = ALL_COMMANDS, 3 = queue idle between the two), `B=1` adds the
render-pass-to-transfer barrier before the image copy (always set it when the image is read back).

Used on 2026-12-10 to find the 500 ms job timeout boundary (P6): loops of 4e6 and above never signalled the fence
before kernel patch 0002.
