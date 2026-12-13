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

Source: the group assembler of `libusc.so` (Ghidra address `0x0026ace0`, called from `0x001c0984`; `compiler/usc/rogue/asm.c`).
Its opcode name table has `f16sop` at 183 (`case 0xb7`, short form) and `f16sop.ext` at 187 (`case 0xbb`, the form every
vendor sample uses); `sopj`, `sopk`, `sopmov`, `sopmad0..3`, `sopu8mad*` follow. The strings `SOPADD`, `SOPSUB`, `SOPMAX`
and `SOPMIN` are the hardware operations the vendor compiler converts min/max/add/sub into. No decompiled code is stored
here, only the layout derived from it and checked against 28 captured vendor groups.

`f16sop.ext`, phase 0 (`main_op = sngl`, `sngl_op = 0100`), 11 bytes. **There is no ISS byte after it** (the common tail of
the assembler writes only the sources and destination); an earlier version of this file read 10 bytes plus an ISS and
mis-parsed the operands.

| byte | content |
|---|---|
| 0 | `0x94` |
| 1 | bits 3:0 = selector 4, bits 7:4 = selector 5 |
| 2 | bits 3:0 = selector 6, bits 7:4 = selector 7 |
| 3 | bits 3:0 = four per-source flags (bit 31 of the compiler's source-argument flags); bits 5:4 = `jcode` (2-bit code from the J output flags); bits 7:6 = `kcode` (2-bit code from the K output flags) |
| 4 | bits 2:0 and 5:3 = two 3-bit codes, bits 7:6 = 2-bit code (all three from small lookup tables of the argument kinds) |
| 5 | bits 5:0 = six flags (the six source-modifier "complement" bits), bit 6 = 1, bit 7 = 1 for the extended form (11 bytes; without it the instruction is 6 bytes and bytes 6-10 do not exist) |
| 6 | bits 3:0 = selector 0, bits 7:4 = selector 1 |
| 7 | bits 3:0 = selector 2, bits 7:4 = selector 3 |
| 8 | bits 3:0 = four per-term flags; bits 5:4 = two more flags; bits 7:6 = the two top bits of the byte-5 flag accumulator |
| 9 | six flags (bit 30 of the six source-argument flag words) |
| 10 | bit *n* = bit 4 of selector *n* (selectors are 5 bits wide) |

In the short form the assembler requires selectors 0, 1 = `0x12` and 2, 3 = `0x14` (and the other fields at their defaults); any
other value forces the extended form.

After the 11 bytes come the usual blocks: lower sources, upper sources, destination. All vendor samples have three lower
sources (`3lo_2b7i_2b7i_2b6i_2m` or `3lo_3b8i...`) and one upper source, or fewer; the destination is always the special
register 36, which a following `pck f16f16` group packs into the output register.

### What the controlled variants prove (`f16-variants/`, one source change at a time, vendor driver)

| change | effect on the group | meaning |
|---|---|---|
| `a + c`, `c + a` | identical bytes | commutative, compiler canonicalizes |
| `a - c`, `-a + c`, `c - a`, `a + (-c)` | byte 8 = `01`, nothing else | bit 0 of byte 8 negates the **second lower source** (sources are in slot order; `negadd` and `rsub` swap the sources instead of changing the flag) |
| `-a * c`, `-(a*c) + d`, `a * (-c) + d` | byte 8 = `01` | same flag, on the source the compiler places second |
| `abs(a) + c` | byte 9 = `02` | byte 9 bit *n* = absolute value of an operand; the bit depends on the operand's slot in the template (`mul_abs` sets bit 4) |
| `clamp(a + c, 0, 1)` | byte 3 = `b3` instead of `a7` | the 2-bit code in byte 3 bits 5:4 goes from `10` to `11`: saturate on the result |
| `a + 0.5`, `a * 0.5`, `a*c + 0.5` | one source is the special constant `75` (0.5 in half precision) instead of a register; selectors 0-3 change to `0x12` | constants are ordinary sources |
| `a * c` vs `a + c` | selectors 4-7 `a,9,9,9` vs `9,9,9,9`; selectors 0-3 `0,19,19,19` vs `0,10,0,0`; byte 4 low code 1 vs 0 | the multiply template, not a different opcode |
| `a * c + d` | selectors 4-7 `a,9,a,9`; selectors 0-3 `0,3,0,3` | the multiply-add template |

Everything above is what each variant's bytes show; it is not a full model of the unit. UNKNOWN: the meaning of each selector
value (`0x9`, `0xa`, `0x12`, `0x13`, `0x14`, ...), of `jcode`/`kcode`, and of the three byte-4 codes. The hardware performs a
sum of products (the vendor names are `SOPADD/SUB/MAX/MIN` with J/K outputs) but the multiplier-select table is not in any
local document or DDK header.

### How the vendor builds each float16 operation (FACT, from the decoded kernels)

| operation | vendor code |
|---|---|
| add, sub, mul, mad, abs/neg modifiers, sat | one `f16sop` group followed by `pck f16f16` |
| neg, min, cmp, rcp | `upck` f16 to f32, the f32 operation, `pck` back to f16 |
| `abs(a)`, `clamp(a)` in some forms | `f16sop` as a conversion step plus f32 operations |
| copy | no float16 group, 16-bit load/store only |

## Open driver after patch 0076 (FACT, measured 2026-12-13)

`packages/mesa/0076`: float16 arithmetic, comparisons and conversions run in 32 bits (`f2f32`, operation, `f2f16`), the way
the vendor compiler does it for neg, min, cmp and rcp; `fsign(-0.0)` returns the input. With a local test gate that
enables `shaderFloat16`, `storageBuffer16BitAccess` and `uniformAndStorageBuffer16BitAccess` (never committed):

| test | result |
|---|---|
| 11-operation test (`sm` + `f16_*.spv`) | 11 of 11 equal the CPU and the vendor driver (2 of 11 before) |
| CTS `spirv_assembly.instruction.compute.float16*` + `compute.16bit_storage.*` (961) | 917 Pass, 44 NotSupported, 0 Fail |
| CTS `graphics.float16*`, `graphics.16bit_storage.*`, `ssbo.layout.*16bit*` (5193) | 2611 Pass, 2582 NotSupported, 0 Fail |

Bugs found by the CTS and fixed on the way: `i2f16` without translation (crash in `frexp` tests), `f2i32` with a half
source reading the raw bits (`ldexp`), `fsign(-0.0) = -1` (not specific to float16).

The NotSupported cases are features not implemented yet, to be done because the vendor driver advertises them:
`storageInputOutput16` (642 cases), `shaderInt16` (324), `storagePushConstant16` (112 + 13), and the geometry stage (912).
`shaderFloat64` (571) is not advertised by the vendor. `shaderFloat16` and the 16-bit storage features are still not
advertised by the open driver: only the gate enables them.

### Second batch: operand kinds and expression shapes (`f16-variants/w_*`, 47 captured of 52, vendor driver, 2026-12-13)

`gen_variants2.py` varies the operand kind (register, constant, push constant, shared memory) and the expression shape;
`f16sop_table.py` prints every group's fields next to its source operands. 64 `f16sop` groups in 62 kernels; checked against all
of them (FACT, zero exceptions):

| field | values seen | meaning |
|---|---|---|
| `jcode` | 2 (59 groups), 3 (5) | 3 if and only if the result is saturated (`clamp(x, 0, 1)`); 2 otherwise |
| `kcode` | 2 in all 64 | no effect seen; the K output is not used by these shaders |
| `flags5`, `b8_f4`, `b8_f5`, `b8_hi` | 0 in all 64 | never set by any variant tried |
| `neg_flags` | 1, 2 | bit 0 negates lower source 1, bit 1 negates lower source 2 (`a*c - d` sets bit 1; `a - c`, `c - a`, `-(a*c) + d` set bit 0) |
| `flags9` | 0x02, 0x10, 0x50 | absolute value of an operand; which bit depends on the operand's slot (`abs(a) + c` 0x02, `abs(a) * c` 0x10, `abs(a) * c + d` 0x50) |
| selector `0x12` / `0x13` | appear exactly when lower source 0 / 2 is the special constant bank | the "constant" form of selector 0 / 3 (`0` and `3` with a register) |
| special source values | `64` = 1.0, `65` = 2.0, `75` = 0.5, `76` = 0.25, `88` = 2^-14; other constants go to shared memory | operand encoding, not an `f16sop` field |

When the vendor does **not** use `f16sop` for the arithmetic (FACT, the whole kernel decodes): `a + push_constant`,
`a * push_constant`, `a * push0 + push1`, `fma()`, `a * -1`, `a * 0`, `a * 1`, `a + 0`, `a*a + a` and `abs(a)` / `-abs(a)` alone use
`upck f16 -> f32`, an f32 instruction and `pck`.

A second form of the group appears in the chains (`(a+c)+d`, `a*c*d`), in `mad_push1/2`, in the `abs`/`neg` of every operand of a
mad, and as the first group of `mad_k_reg` and `mix`: **two destinations** (`2_3b8i_3b8i`), `byp_flags` = 15, the three byte-4
codes all 2, selectors `0,0,10,10 | 9,9,9,9`. It is not a plain add or mad (the chain kernels contain no other f16 arithmetic
instruction either). Its purpose is UNKNOWN; do not reuse the single-result model below for it.

Selector model (INFERENCE, not yet proven): the eight 5-bit selectors read as `J = sel0*sel4 + sel1*sel5` (and
`K = sel2*sel6 + sel3*sel7`), with `9` = the constant 1, `0`/`0x12` = lower source 0, `10` = lower source 1, `3`/`0x13` = lower
source 2. It reproduces `a + c`, `a * c`, `a * c + d`, `a + 0.5`, `a*c + 0.5` and `a + a` (as `2.0 * a`), but not `a * 0.5`,
`sat` or `clamp(a*c)`, whose two terms are identical; for those the operation code in byte 4 (`b4_m0` = 2) must select a
different combiner (`SOPMAX`/`SOPMIN` are in the vendor strings). To prove it, the next step is a symbolic evaluator over the
decoded group and the preceding loads, checked against every variant's expected expression.

Capture note: about one capture in five has the snapshot taken before the kernel is in the heap. The capture must be validated at
once (decode, retry up to five times), not in a batch afterwards. `mad_shared1` never produced a decodable heap in five tries.

### The f16sop group as one model (2026-12-13)

Sources, in the order the project rule requires: (1) Imagination's PowerVR Instruction Set Reference (docs.imgtec.com: pages
F16SOP, Main Instruction Group, Instruction Modifiers, Types of Registers) and the "FP16 SOP/MAD Operation" guide, which give the
semantics but not the bits; Mesa's `pco_isa.py` has `# F16SOP` as a `TODO`; (2) the vendor assembler in `libusc.so`
(`FUN_0026ace0`, `case 0xbb`, with `FUN_0027e004` for the a..d operands and `FUN_0027dc14` for the e..h operands), which gives the
encoding; (3) 110 captured vendor kernels, used to check it.

Semantics (manual): `j = (a*e) jop (b*f)`, `k = (c*g) kop (d*h)`; `a..d` are sources S0..S5 with `.NEG` and `.ABS`; `e..h` are
sources S0..S5, the constant `0` with `.ONEMINUS`, or `z = min(s1, 1 - s0)`; S0-S2 are the lower sources of the instruction, S3-S5
the upper ones; F32 inputs are converted to F16 first.

Encoding (assembler; the bytes are those the decoder names `selN`, `byp_flags`, `neg_flags`, `flags9`):

| bytes | content | origin |
|---|---|---|
| 0 | `0x94` | assembler |
| 1, 2, 6, 7 | the low 4 bits of the selectors: byte 6 = a,b; byte 7 = c,d; byte 1 = e,f; byte 2 = g,h (`sel0..3` = a..d, `sel4..7` = e..h) | assembler |
| 10 | bit n = bit 4 of selector n, in the order a,b,c,d,e,f,g,h | assembler |
| 3 bits 3:0 | bit 31 of the argument flag word of e,f,g,h = `.ONEMINUS` on that operand (`byp_flags`) | assembler; consistent with the data (see below), not separately proven |
| 3 bits 5:4 / 7:6 | output codes (`jcode`, `kcode`); `jcode` = 3 exactly when the result is saturated (5 of 5 groups) | assembler + measured |
| 4 | bits 2:0 = `jop`, bits 5:3 = `kop`, bits 7:6 = `rfmt` (2 in every group followed by `pck f16f16`: the result is converted to F32) | assembler (field order); values add=0, sub=1, max=3 measured, min=2 appears with identical terms; the assembler maps the operator index 0..4 to the code with the table `DAT_002bbb10` = `[0, 1, 2, 3, 5]` (read from `libusc.so` at file offset `0x1bbb10`; code 4 is never produced from it). Indices 0, 1 and 3 give the measured add, sub, max; index 2 gives 2 (min, by the identity of the table, not yet seen emitted for distinct terms); index 4 gives 5 (the manual's remaining operator, rsub or mad: the operator enum order was not read) |
| 5 | bits 5:0 flags, bit 6 = 1, bit 7 = extended form (bytes 6-10 present) | assembler |
| 8 | bits 3:0 = `.NEG` of a,b,c,d (bit 0 of their flag words); bits 4,5 = the flags of the z term; bits 7:6 | assembler; `a*c - d` sets bit 1 |
| 9 | bits 3:0 = `.ABS` of a,b,c,d; bits 4,5,6,7 = the flags of e,f,g,h | assembler |

Selector values (assembler, both functions; the operand is a source Sn plus an element selector):

| source | no element (whole 32-bit register, read as F32) | `.E0` | `.E1` |
|---|---|---|---|
| S0 | 18 | 0 | 1 |
| S1 | 2 | 10 | 11 |
| S2 | 19 | 3 | 4 |
| S3 | 20 | 5 | 6 |
| S4 | 7 | 12 | 13 |
| S5 | 8 | 16 | 17 |

Only for `e..h`: the constant `0` = 9 (with the `.ONEMINUS` bit it is 1.0, without it 0.0); `z` = 21 (no element), 14 (`.E0`), 15 (`.E1`);
byte elements `.E0..E3` = 24..27 for S0 and 28..31 for z.

Checked against every captured group: all 712 selector uses of the training groups and all 96 of the held-out groups are in this
table and name a source the group has. This replaces three earlier readings that were wrong: `18/19/20` are **not** a bank class
(they are S0/S2/S3 read whole, as F32), `2` is **not** `z` (it is S1 whole; `z` was never emitted), and `.E1` does exist
(values 1, 4, 6, 11, 13, 17) but the vendor compiler never used it in these kernels: it extracts each half with separate
instructions and gives the SOP the `.E0` half.

How the model reads three kernels (the constant 9 and its `.ONEMINUS` bit decide whether a term is 1 or 0): `a + c`: selectors
a=S0, b=S1, e=f=9 with bits 0 and 1 set, so `S0*1 + S1*1`; `a * c`: a=S0, e=S1, b=S2, f=9 with its bit clear, so `S0*S1 + S2*0`;
`a * c + d`: e=S1, f=9 with its bit set, so `S0*S1 + S2*1`.

Still open: which operator is index 2 and index 4 of that table (min is expected at 2, rsub or mad at 5) and the code 4; the meaning of bits 7:6 of byte 8 and the
flags in byte 5 (only `flags5 = 14` was ever nonzero, with a `clamp` inside a z term); whether `.ONEMINUS` on a source is ever
emitted (the vendor rewrites `p*(1-q)` as `-S0*S1 + S1`); and the exact `abs(q)` bits (0x0d), which this model assigns to the e..h flags.

## f16sop in the open driver (2026-12-13, patch 0079, off by default)

Implementation: `pco_isa.py` (the 11-byte group), `pco_ops.py`/`pco_map.py` (op, encode map, group map), `pco_trans_nir.c`
(`try_trans_f16sop`: `f2f16(op(f2f32 a, f2f32 b ...))` becomes one `f16sop` group plus `pck f16f16`). Enabled with `PVR_F16SOP=1`.

* FACT: the group round-trips through `pco_disasm.py` as emitted. Round trip (encode, then decode, compare to the intent) was the check
  that found the defect; comparing raw bytes against the vendor group did not.
* FACT, defect found and fixed in our code: `pco_igrp_iss_variant` reserved a 1-byte ISS section for every `main` group; none of the 103
  captured vendor `f16sop` groups has one. The extra byte shifted the destination, so `pck` converted a register nobody had written
  (garbage, identical for add and mul). Two earlier statements in the working notes were wrong and are withdrawn: "no vendor group uses
  `2lo_1b6i_1b5i`" (16 do) and "`is0` is always present" (it is not).
* FACT, board (open driver, 50 float16 shaders that emit `f16sop`): 46 are bit-identical to the 32-bit path (add, sub, rsub, negadd, addneg,
  mul, saturation, mad, mad with a constant addend, element selects); 4 are `mad` with negation (`f16_v_mad_negc`, `_nmul`, `_sub`,
  `f16_w_mad_negall`) and differ by one ulp in a few elements.
* FACT, CTS float16 list (`go_fin.sh`, 14 466 cases) with `PVR_F16SOP=1`: 7066 Pass, 0 Fail, 7400 NotSupported = the baseline.
* Not done: the manual (docs.imgtec.com F16SOP) also allows `rfmt` packed-f16 output without `pck`; not tried. Operators other than add, sub,
  mul, mad (min, max, `j`/`k` pairs) are not emitted by the translator.

### The 114 `float16.arithmetic_*_frag` job timeouts are NOT explained by float16 (registered 2026-12-13)

* FACT: with float16 in 32 bits (baseline) and with native `f16sop`, the float16 CTS list shows the same 114 `Job timeout` lines (journal, run window
  08:23-08:40); the native instruction changed nothing.
* FACT: `Job timeout` lines also occur with no float16 at all (`glxgears`, item A1 of `docs/gpu-driver-consolidated-pending.md`, about 41 per run).
* INFERENCE (the hypothesis "float16 arithmetic causes the timeouts" is probably wrong): the cause is something that persists in both
  float16 paths, most likely common to the fragment jobs that time out, not to the arithmetic. Not shown yet: whether the 114 timeouts belong to
  the same cases in both runs, and which property those fragment shaders share (nothing here identifies it).
* FACT (per-case run on the board, default path without `f16sop`, 2026-12-13, `~/ctsrun/percase*` on the board): the 114 timeouts are
  57 fragment cases x 2. Every `float16.arithmetic_1.*_frag` case (scalar `float16_t`, 57 of 57) gets 2 or 4 `Job timeout` lines and still
  passes; `arithmetic_2/3/4` (`f16vec2/3/4`) and the plain `arithmetic` group give 0 for the same operators. The same scalar group in the
  vertex, tessellation control and tessellation evaluation stages gives 0. The operation does not matter (`opfadd`, `ldexp`, `fma`, `step`...).
* FACT: the scalar fragment shader differs from the vector one by an `atomic.and` on the storage buffer inside the per-element loop (checked
  in the PCO IR of `opfadd_frag` for arithmetic_1 (has it), 2, 3 and 4 (none)). It comes from the CTS SPIR-V (`storeScalarF16AsUint` in
  `vktSpvAsmInstructionTests.cpp` uses `OpAtomicAnd`, the output buffer is pre-set to all ones), not from our lowering. The vector cases store
  with plain stores.
* FACT (control, 2026-12-13): `dEQP-VK.glsl.atomic_operations.*` in the fragment, vertex and compute stages (52 cases each, 16 Pass, 36
  NotSupported each) give 0 `Job timeout`. A storage-buffer atomic in a fragment shader is NOT sufficient to cause the timeouts; the
  inference that they follow fragment-stage atomics is REFUTED.
* FACT (control, 2026-12-13): `spirv_assembly.instruction.compute.float16.arithmetic_1.*` (57 cases) uses the same `storeScalarF16AsUint`
  (`OpAtomicAnd`, `vktSpvAsmInstructionTests.cpp` line 19387, shared by the compute and graphics sets) and gives 0 `Job timeout`. Neither
  scalar float16, nor the atomic, nor the element loop is sufficient alone; the timeouts need this shader in the FRAGMENT stage.
* FACT (CTS source, `vktSpvAsmGraphicsShaderTestUtil.cpp` line 3269 and `vktSpvAsmInstructionTests.cpp` line 19408): the graphics test draws a
  256x256 target (65 536 fragments) and each fragment runs a loop of `1024 / components` iterations: 1024 for scalar, 512 for f16vec2,
  341 for f16vec3, 256 for f16vec4. The timeouts follow that order (57 of 57, 1 of 59, 0, 0).
* FACT (kernel, `pvr_queue_timedout_job`, `powervr-port/powervr/pvr_queue.c`): the handler does not abort the job ("FIXME: We don't do anything
  here to unblock the situation, we just stop+start the scheduler"). A `Job timeout` line means only that the job ran longer than the 500 ms
  scheduler timeout; the job keeps running and finishes.
* FACT (per-case wall time, board): median 1516 ms for the scalar group against 678-686 ms for every other group, so the scalar fragment job
  adds about 830 ms; 2 timeouts per case is a job of 1 s to 1.5 s, and the cases with 4 are the heavier operations.
* CONCLUSION (FACT for the cause of these 114; INFERENCE that it is the whole story): the 114 timeouts are fragment jobs that legitimately last
  more than 500 ms (65 536 fragments x 1024 iterations), not hangs and not related to float16 arithmetic or to the `f16sop` instruction.
  They are not failures: every case passes. A1 (`glxgears`) is NOT shown to be the same thing and stays open.
* Open, and the only real question left here: why 1024 iterations take that long. Each iteration loads two 16-bit values (a 32-bit `ld` and then
  `ubfe` plus `bcsel`), converts, computes, rebuilds the half word (`bfi`, `bcsel`) and does one `atomic.and`; the cost per iteration and per
  fragment has not been measured, so whether the generated code is slower than necessary is UNKNOWN.

## Next

* Implement float16 in PCO. Two routes, both vendor-equivalent: (1) `upck f16 -> f32`, the existing f32 instruction, `pck f32 -> f16`
  for every operation (what the vendor does for neg, min, cmp, rcp; needs only encodings PCO already has);
  (2) the `f16sop` templates above for add/sub/mul/mad with the neg, abs and sat flags, validated on the board with
  the 11-operation test.
* Map the selector values by changing one operand kind at a time (register vs constant vs shared, 2-source vs 3-source).
