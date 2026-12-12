# Extracting what the vendor driver does

Run with the board booted on the vendor kernel driver (`a733-gpu-select vendor`).

1. `build.sh` (container): compiles `sm.c` and the shaders `f16`, `i16`, `i8` (`dlopen` of `libvulkan.so.1`, no Vulkan link).
2. `./sm <shader>.spv <element bytes>` runs a 128-element storage buffer through the shader. The vendor results are the
   reference in `docs/vendor-reference/small-types/expected-*.txt` (checked by hand: `1*33+7=40`, `(1>>2)^33=33`,
   `5.0+0.5` = `0x4580`).
3. `LD_PRELOAD=spy.so SPY_SNAP=129:9 ./sm ...` (`closed-probe/spy.c`; bridge 129 is RGXCMP and function 9 is the compute
   kick) writes the process memory at the kick and the input buffers of every bridge call.
4. `scan_chains.py <dir>` finds chains of PCO instruction groups that end with the end flag, in any captured buffer.

State: steps 1 to 3 work; the vendor runs int8, int16 and float16 correctly. Step 4 finds candidate chains in the `ptr_*`
buffers; which chain is the shader is not yet verified, and there is no PCO disassembler (`pco_isa.py` only generates the
encoder), so the instruction semantics are not decoded yet. Region numbers of the full memory snapshot change between runs:
do not use them to locate the code.
