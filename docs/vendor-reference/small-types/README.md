# Small types: what the vendor driver emits (int16, int8, float16)

Tools: `packages/gpu-tools/vendor-extract/` (`pco_disasm.py` decoder, `validate_ours.py`, `extract_kernel.py`,
`find_ops.py`). The decoder is generated from the Mesa ISA definitions (`pco_isa.py`, `pco_map.py`); it does not
interpret operand semantics, it prints ISA fields.

## Decoder validation (FACT)

Shader `i16.comp` compiled by our own driver (`PCO_DEBUG_PRINT=cs,binary`, a733.25 payload): 68 instruction groups,
808 bytes. The decoder consumes exactly the 808 bytes in 68 groups, with 0 ambiguous groups; the decoded instruction
phases agree with the IR ops in 68 of 68 groups, and the register operands (bank and index) equal the IR in 198 of 198
compared cases. Reproduce with `validate_ours.py <printed log>`.

Two rules learned from the encoder and applied: main and bitwise groups always carry a lower and an upper source block
(`pco_igrp_src_variant`), and the control opcode is in the header (`ctrlop`).

## Vendor results (FACT)

The vendor driver (24.2, kernel `pvrsrvkm`) runs the three shaders and returns the values in `expected-*.txt`, checked by
hand. With the open driver (a733.25 payload, `shaderInt16=shaderInt8=shaderFloat16=0` advertised) the same program
gives the **same output for int16 and int8**, and a **different, meaningless output for float16**
(`9020 0000 b021 0000 ...` instead of `4580 4644 ...`). This is one access pattern (128-element buffer, multiply-add and
shift/xor), not a conformance result.

## What the vendor code contains (FACT, from `vendor-disasm-*.txt`)

Kernels were located in the process-memory snapshot by anchoring on non-tiled backend `ld_immbl`/`st_immbl` groups and
walking back to the group start; the files list the decoded groups. That these chains are the shaders of the test is
supported by their instructions (`ld_immbl`, `st_immbl`, bounds `tst` and branches) but not otherwise verified.

* int16 and int8: the vendor uses the native `main_int8_16` instruction (`pco_isa.py` defines `int8_16`,
  `int8_16_ext`, `int8_16_ext_sel`). No `group_map` in `pco_map.py` emits it: our compiler never produces it and
  emulates 8/16-bit arithmetic with 32-bit operations, masks and shifts.
* The vendor emits a bitwise phase-0 byte with bit 7 set (`0x80`, `0x8c`). Every phase-0 variant in `pco_isa.py`
  requires that bit to be 0. The decoder prints it raw (`UNKNOWN_bitwise_phase0_bit7`). Meaning: UNKNOWN.
* float16: the vendor kernel stops decoding at group `2a 03 94 9a 9a aa 80 c0 ...` (main, phase 0, `main_op = 4`,
  the `sngl` family). The bytes differ from `sngl` (`ext0` = 1) and from `sngl_ext` (reserved field `rsvd1` = 19,
  expected 0). INFERENCE: these are the bits that select 16-bit floating-point operation; not proven.

## Not done

* Operand meaning, source/destination typing and how the vendor addresses 16-bit values in `int8_16`.
* The float16 group layout (needs more samples: vary the operation and the operand modifiers and compare the bytes).
* Whether other ISA structs absent from every `group_map` (`gcmp`, `gexp`, `fadd_lp`, `fmul_lp`, `lapc`, `itrsmp`,
  `phas_*`, `movmsk*`) are used by the vendor: the decoder accepts them, no scan was run for them.

## float16 operation samples (2026-12-13)

Eleven one-operation shaders (`packages/gpu-tools/vendor-extract/f16_*.comp`, program `sm`) run with the vendor driver
and with the open driver (a733.25 payload) on the same board. The 32 first outputs of each (elements that do not race
with the writes of the test) were compared with a half-precision CPU computation. Files: `f16-ops/<op>.vendor.out`,
`<op>.ours.out`, `<op>.vendor-disasm.txt`, `<op>.vendor-kernel.bin`.

| op | vendor | open driver |
|---|---|---|
| copy, cvt (`float16_t(float(a)*3.0)`) | 32/32 | 32/32 |
| add, mul, mad, neg, abs, rcp | 32/32 | 0-1 of 32 |
| min, cmp, sat | 32/32 | 16/32 (half, by coincidence) |

FACT: the vendor driver is correct on all eleven; the open driver, which does not advertise `shaderFloat16`, is wrong
on nine (the test enables the feature in the device create info regardless).

FACT: in the vendor kernels of add, mul, mad, abs, cvt and sat the group that does not decode starts with byte `0x94`,
that is `main_op = sngl`, `ext0 = 1`, `sngl_op = 0b0100 = f16sop` in the `pco_isa.py` enum. `pco_isa.py` has
`# F16SOP` followed by `# TODO`: the family is named but its encoding is not defined. `copy`, `min` and `rcp` kernels decode
completely (they carry no such group). The group bytes are in the `*.vendor-disasm.txt` files (`UNDECODED` line).

FACT: the abs and sat kernels have byte-identical `f16sop` groups although the operations differ, so that group is not
the operation itself (INFERENCE: a conversion between 16 and 32 bits; the arithmetic is in other groups).

UNKNOWN: the field layout of `f16sop`. A search over instruction sizes 1-8 bytes with the existing source, ISS and
destination variants found no tiling of these groups, so the group does not follow the layout assumed by the decoder.
Next: compare the bytes across operations bit by bit and extend the decoder.

## What the vendor compiler calls this family (FACT: strings of `closed-probe/umd/libusc.so`)

* Opcode names in the instruction table: `f16sop`, `sopj`, `sopk`, `sopmov`, each with `.ext`; `sopmad0..3`,
  `f16sop.mad`; `sopu8mad0..3`, `sopu8madmov`, `f16sop.u8mad`, `f16sop.u8`, `sopmov.u8`, `sopj.u8`, `sopk.u8`; also
  `pck.f16f16`, `unpck.f16f16`.
* Internal form: an `ISOPEXPR` instruction with `psSopExpr` fields `bExtSop`, `eSopDestFormat` (checked against
  `UF_REGFORMAT_F16`), `eJout`/`eKout` (`JOUTJ`, `JOUTJC`, `KOUTK`, `KOUTKC`) and per-source modifiers
  `asSopSrcMod[].bAbsolute/bClamp/bComplement/bNegate`.
* INFERENCE: the 16-bit floating-point arithmetic of the vendor driver is built on the hardware sum-of-products (SOP)
  unit, driven as an expression with J and K outputs, not on separate 16-bit ALU instructions. The kernels of the
  samples (single `f16sop` group per operation, the same group for `abs` and `sat`) are consistent with this; it is not
  proven.

## Documentation search (done before deciding the next step)

The local Imagination SDK documentation and the Rogue DDK 1.18 (`/srv/OrangePi4Pro/ref`) have no description of the
`f16sop` encoding: no file matches `f16sop`, `SOPJ`, `SOPK`, `JOUT` or `KOUT` outside unrelated names. The Mesa ISA lists it
as `# F16SOP`, `# TODO`. The only source of the bit layout available here is the vendor compiler itself.

Next: find the `ISOPEXPR`/`f16sop` encoder in `libusc.so` (Ghidra) and read the fields it writes, using the sample
kernels in `f16-ops/` to check each field.
