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

(superseded by the next section)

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


## f16sop layout, from the vendor assembler (FACT unless marked)

Source: the group assembler of `libusc.so` (Ghidra address `0x0026ace0`, called from `0x001c0984`; `compiler/usc/rogue/asm.c`),
`case 0xb7`. 0xb7 = 183 is the position of `f16sop` in the assembler's opcode name table (`sopj` 0xb8, `sopk` 0xb9,
`sopmov` 0xba, the `.ext` forms next, then `sopmad0..3`, `sopu8mad*`). No decompiled vendor code is stored here, only
the layout derived from it. Instruction bytes (phase 0, `main_op = sngl`, `sngl_op = 0b0100`):

| byte | content |
|---|---|
| 0 | `0x94` (`main_op=100`, `ext0=1`, `sngl_op=0100`) |
| 1, 2 | four 4-bit source selectors: byte 1 low = sel0, byte 1 high = sel1, byte 2 low = sel2, byte 2 high = sel3. Values seen in the vendor code path: `0xe`/`0xf` family, `9`, or the result of a register-class mapping routine |
| 3 | bits 0-3: one flag per source (taken from bit 31 of each source descriptor); bits 4-5: 2-bit code (`0x10`, `0x20`, `0x30`, else 0); bits 6-7: 2-bit code (`0x40`, `0x80`, `0xc0`, else 0) |
| 4 | bits 0-2 and 3-5: two 3-bit codes mapped from a 4-entry table; bits 6 and 7: flags |
| 5 | bits 0-5: flags; bit 6: flag; **bit 7: extended form** |
| 6-9 (extended only) | byte 6 and 7: two 4-bit codes each; byte 8: bits 0-3 flags, bits 4-7 a 3-bit code; byte 9: 6 flag bits |

Size: 6 bytes, or 10 bytes when bit 7 of byte 5 is set. All 6 sample groups are 10 bytes. This is what the decoder
(`pco_disasm.py`, class `F16Sop`) implements. The names of the fields are positional (`sel0..sel3`, `b3_flags`, ...): the
assembler does not name them and the meaning of each code is not established.

Effect on the decoder: the six groups that did not decode now decode uniquely (`f16sop` + lower source `1lo_1b6i` +
upper source block + ISS + 1-byte destination). The upper block holds the operands: 2 sources for `add`, 3 for `mul` and
`mad`, 2 (3b11i+2b8i) for `abs`, `cvt` and `sat`. All eleven vendor kernels decode up to the end flag with no undecoded group (`f16-ops/*.vendor-disasm.txt`). `neg` and `cmp`
needed a re-capture of every snapshot region (the first capture only kept the heap region that the other nine used) and one
decoder fix: the vendor sets bit 7 (`ph0`) of every bitwise phase-0 byte, our ISA definitions fix it to 0 (hardware accepts
both, our shaders run); the decoder now reports it as `ph0_bit7` instead of rejecting it. The `cmp` group it unlocked is
`and imm16 0xffff` (mask to 16 bits).

How the vendor builds each float16 operation (FACT, from the decoded kernels):

| operation | vendor code |
|---|---|
| add, mul, mad, abs, cvt, sat | one `f16sop` group (plus load/store/address groups) |
| neg, min, cmp, rcp | `upck` f16 to f32, the f32 operation (`sngl`, `tst`), `pck` back to f16 |
| copy | no float16 group, 16-bit load/store only |

INFERENCE (not proven): `sel0..sel3` choose the SOP unit's inputs (the vendor IR has `A`/`B` selectors and `J`/`K`
outputs), and `b3_flags`/`x_flags8` are the per-source `abs`/`neg`/`clamp`/`complement` modifiers of `asSopSrcMod`.

## Next

* Map each field to its meaning by comparing the same operation with one change at a time (swap operand order, add
  `neg`, change the constant); the samples so far differ in several things at once.
* Re-capture `neg` and `cmp` with all snapshot regions.
* Then write the encoder for `f16sop` in PCO (`pco_isa.py` struct, `pco_map.py` mapping, lowering of 16-bit float ALU ops).
