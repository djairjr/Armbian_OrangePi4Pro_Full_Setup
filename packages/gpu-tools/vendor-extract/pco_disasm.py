#!/usr/bin/env python3
"""PCO instruction-group disassembler generated from the ISA definitions of a Mesa tree (pco_isa.py, pco_map.py).

Usage: pco_disasm.py <file> <offset> [max groups]      decode a chain of groups until the one with the end flag
       PCO_DIR=<mesa>/src/imagination/pco overrides the ISA definitions used.

Group layout (pco_binary.c): header, instruction phases from the highest to the lowest, lower sources, upper sources,
ISS, destinations, then 0xff padding. The section sizes depend on the chosen variants, so every section is decoded by
depth-first search over the variants whose fixed bits match; a decode is valid only if it consumes exactly the
length declared in the header. The result is raw ISA fields (names come from the ISA definitions); nothing here
interprets operand semantics."""
import sys
from pco_load import pco_isa as ISA, GM_LOG, ENCODE_MAPS, C

DEC = {  # field types whose decoded value differs from the encoded one
    "uint2_pos_inc": lambda v: v + 1,
    "uint4_pos_wrap": lambda v: 16 if v == 0 else v,
    "offset31": lambda v: v << 1,
    "uint6mul4": lambda v: v << 2,
}


def raw_field(field, b, off):
    v = 0
    for p in field.pieces:
        v = (v << p.num_bits) | ((b[off + p.byte] >> p.lo_bit) & ((1 << p.num_bits) - 1))
    return v


def enum_name(ftype, v):
    e = ftype.enum
    while e.elems is None:
        e = e.parent.enum if hasattr(e.parent, "enum") else e.parent
    for n, el in e.elems.items():
        if el.value == v:
            return n
    return None


def decode_value(field, v):
    t = field.field_type
    if t.base_type == C.BaseType.bool:
        return bool(v)
    if t.base_type == C.BaseType.enum:
        if t.enum.is_bitset:
            return v
        n = enum_name(t, v)
        return n if n is not None else f"?{v}"
    return DEC.get(t.tname, lambda x: x)(v)


def fixed_raw(field, fixed):
    t = field.field_type
    if isinstance(fixed, str):
        e = t.enum
        while e.elems is None:
            e = e.parent.enum if hasattr(e.parent, "enum") else e.parent
        return e.elems[fixed].value
    return int(fixed)


_cache = {}


def struct_fields(bs):
    """[(struct_field, field, fixed_or_None)] resolved against the bit set."""
    if bs.name in _cache:
        return _cache[bs.name]
    out = []
    for m in bs.mappings:
        if isinstance(m, str):
            sf, fk, fx = m, m, None
        else:
            sf, fk, *r = m
            fx = r[0] if r else None
        out.append((sf, bs.bit_set.fields[fk], fx))
    _cache[bs.name] = out
    return out


class RawBitwisePhase0(object):
    """Not in pco_isa.py: the vendor driver emits a bitwise phase-0 byte with bit 7 set (seen as 0x80 and 0x8c); every
    phase-0 variant of the ISA definitions requires that bit to be 0. Decoded as the raw byte only."""
    name = "UNKNOWN_bitwise_phase0_bit7"
    bsname = "UNKNOWN_bitwise_phase0_bit7"
    num_bytes = 1


class F16Sop(object):
    """Phase 0 `sngl` family, sngl_op = f16sop (0b0100): not defined in pco_isa.py (`# F16SOP`, `# TODO`).
    Layout taken from the vendor assembler (libusc.so FUN_0026ace0, `case 0xbb`, USEASM opcode `f16sop.ext`; the
    short `case 0xb7` form is a prefix of it): 6 bytes, or 11 bytes when bit 7 of byte 5 is set (all vendor samples).
    Eight 5-bit selectors: sel0..3 are in bytes 6-7 (low nibbles), sel4..7 in bytes 1-2, bit 4 of every selector in
    byte 10. The remaining fields are positional; their meaning is tracked in the small-types README."""
    name = "pco_main_f16sop"
    bsname = "f16sop"
    num_bytes = 6

    @staticmethod
    def size_at(b, off):
        return 11 if off + 6 <= len(b) and b[off + 5] & 0x80 else 6


def f16sop_fields(b, off):
    n = F16Sop.size_at(b, off)
    if off + n > len(b) or b[off] != 0x94 or not (b[off + 5] & 0x40):
        return None
    f = {"sel4": b[off + 1] & 15, "sel5": b[off + 1] >> 4, "sel6": b[off + 2] & 15, "sel7": b[off + 2] >> 4,
         "byp_flags": b[off + 3] & 15, "jcode": (b[off + 3] >> 4) & 3, "kcode": b[off + 3] >> 6,
         "b4_m0": b[off + 4] & 7, "b4_m1": (b[off + 4] >> 3) & 7, "b4_m2": b[off + 4] >> 6,
         "flags5": b[off + 5] & 0x3f}
    if n == 11:
        sels = [b[off + 6] & 15, b[off + 6] >> 4, b[off + 7] & 15, b[off + 7] >> 4, f["sel4"], f["sel5"], f["sel6"], f["sel7"]]
        hi = b[off + 10]
        for i in range(8):
            f[f"sel{i}"] = sels[i] | (((hi >> i) & 1) << 4)
        f.update({"neg_flags": b[off + 8] & 15, "b8_f4": (b[off + 8] >> 4) & 1, "b8_f5": (b[off + 8] >> 5) & 1,
                  "b8_hi": b[off + 8] >> 6, "flags9": b[off + 9]})
    return f


RELAX_PH0 = {"phase0_src", "phase0_imm16", "phase0_imm32"}


def try_struct(bs, b, off):
    """Returns the decoded fields if the bit struct matches at b[off:], else None."""
    if isinstance(bs, F16Sop):
        return f16sop_fields(b, off)
    if isinstance(bs, RawBitwisePhase0):
        return {"raw": f"{b[off]:#04x}"} if off < len(b) and b[off] & 0x80 else None
    n = bs.num_bytes
    if off + n > len(b):
        return None
    res = {}
    for sf, field, fx in struct_fields(bs):
        v = raw_field(field, b, off)
        if fx is not None:
            if v != fixed_raw(field, fx):
                # The vendor compiler sets bit 7 (`ph0`) of every bitwise phase-0 byte; our ISA definitions fix it to 0.
                # Hardware accepts both (our own shaders run), so the bit is reported, not required.
                if sf == "ph0" and bs.bsname in RELAX_PH0:
                    res["ph0_bit7"] = v
                    continue
                return None
        elif field.reserved is not None:
            if v != field.reserved:
                return None
        else:
            res[sf] = decode_value(field, v)
    return res


def structs(bit_set):
    return list(bit_set.bit_structs.values())


HDR = {s.bsname: s for s in structs(ISA.I_IGRP_HDR)}
SRCS = structs(ISA.I_SRC)
DSTS = structs(ISA.I_DST)
ISS = structs(ISA.I__ISS)

PHASE_ORDER = ["backend", "2_mov", "2_tst", "2_pck", "2", "1", "0", "ctrl"]  # encoding order (high to low)
OPORG_PHASES = {"p0": {"0"}, "p2": {"2"}, "be": {"backend"}, "p0_p1": {"0", "1"}, "p0_p2": {"0", "2"},
                "p0_p1_p2": {"0", "1", "2"}, "p0_p2_be": {"0", "2", "backend"}, "p0_p1_p2_be": {"0", "1", "2", "backend"}}
OPCNT_PHASES = {1: {"0"}, 2: {"1"}, 4: {"2"}}


def phase_class(label):
    return "2" if label.startswith("2") else label


def op_structs(opname):
    """ISA bit structs that can encode a hardware op."""
    for key in (opname, "pco_" + opname.replace(".", "_"), opname.replace(".", "_")):
        if key in ENCODE_MAPS:
            names = [v[0].lower() for v in ENCODE_MAPS[key].variants]
            return [bs for bs in sum((structs(s) for s in (ISA.I_MAIN, ISA.I_BACKEND, ISA.I_BITWISE, ISA.I_CTRL)), [])
                    if bs.name in names]
    return []


# Candidate structs per (alutype, phase label), taken from every group_map and encode_map of the ISA definitions.
LABEL_CANDS = {}
for opname, hdrname, hdrfields, enc_ops in GM_LOG:
    for e in enc_ops:
        t = LABEL_CANDS.setdefault((hdrname, e[0]), {})
        for bs in op_structs(e[1] if isinstance(e[1], str) else e[1].name):
            t[bs.name] = bs

# ISA structs that no group_map emits (our compiler never produces them) are still valid candidates when decoding
# vendor code: main structs may sit in phase 0 or 1, the others go to their only phase.
_mapped = {n for c in LABEL_CANDS.values() for n in c}
for _bs in structs(ISA.I_MAIN):
    if _bs.name not in _mapped:
        for _l in ("0", "1"):
            LABEL_CANDS[("main", _l)][_bs.name] = _bs
for _bs in structs(ISA.I_BACKEND):
    if _bs.name not in _mapped:
        LABEL_CANDS[("main", "backend")][_bs.name] = _bs
for _bs in structs(ISA.I_BITWISE):
    if _bs.name not in _mapped:
        LABEL_CANDS[("bitwise", "0")][_bs.name] = _bs
pass  # RawBitwisePhase0 superseded by RELAX_PH0
for _l in ("0", "1"):
    LABEL_CANDS[("main", _l)][F16Sop.name] = F16Sop()
for _bs in structs(ISA.I_CTRL):
    if _bs.name not in _mapped:
        LABEL_CANDS[("control", "ctrl")][_bs.name] = _bs
UNMAPPED = {n for c in (structs(ISA.I_MAIN) + structs(ISA.I_BACKEND) + structs(ISA.I_BITWISE) + structs(ISA.I_CTRL))
            for n in [c.name] if n not in _mapped}

SUB2 = ["2_mov", "2_tst", "2_pck"]


def label_tuples(want):
    """All ordered label tuples whose phase classes equal `want` (phase 2 may hold several sub-instructions)."""
    import itertools
    per = []
    for cls in sorted(want, key=lambda c: PHASE_ORDER.index(c)):
        if cls == "2":
            opts = [("2",)]
            for r in (1, 2, 3):
                opts += list(itertools.combinations(SUB2, r))
            per.append(opts)
        else:
            per.append([(cls,)])
    for combo in itertools.product(*per):
        yield tuple(l for part in combo for l in part)


def hdr_info(b, off):
    ext = b[off + 1] >> 7
    if not ext:
        name = "main_brief"
    else:
        name = {0: "main", 2: "bitwise", 3: "control"}.get((b[off + 2] >> 5) & 3)
        if name is None:
            return None
    bs = HDR[name]
    f = try_struct(bs, b, off)
    return (name, bs, f) if f is not None else None


def decode_group(b, off):
    """Returns (list of solutions, total length). A solution is a list of (section, struct name, fields)."""
    h = hdr_info(b, off)
    if not h:
        return [], 0
    hname, hbs, hf = h
    total = hf["length"] * 2
    if off + total > len(b):
        return [], total
    body_end = off + total
    # Trailing padding: 0xff word padding and/or an align marker 0xf0|n followed by 0xff.
    while body_end > off and b[body_end - 1] == 0xff:
        body_end -= 1
    if body_end > off and (b[body_end - 1] & 0xf0) == 0xf0:
        body_end -= 1
        while body_end > off and b[body_end - 1] == 0xff:
            body_end -= 1
    pad_lo = body_end
    pad_hi = off + total

    alutype = "main" if hname == "main_brief" else hname
    if hname == "main_brief":
        want = OPORG_PHASES[hf["oporg"]]
    elif hname == "main":
        want = OPORG_PHASES[hf["oporg"]]
    elif hname == "bitwise":
        want = set().union(*(OPCNT_PHASES[bit] for bit in (1, 2, 4) if hf["opcnt"] & bit)) if isinstance(hf["opcnt"], int) \
            else {"0"}
    else:
        want = {"ctrl"}
    w0p, w1p = hf["w0p"], hf["w1p"]

    sols = []
    tname = "main" if hname in ("main", "main_brief") else hname
    for labels in label_tuples(want):
        cands = {l: LABEL_CANDS.get((tname, l), {}) for l in labels}
        if tname == "control":
            want_name = "pco_ctrl_" + ("branch" if hf["ctrlop"] == "b" else hf["ctrlop"])
            cands = {l: {n: bs for n, bs in c.items() if n == want_name} for l, c in cands.items()}
        if any(not c for c in cands.values()):
            continue

        def dfs(pos, steps, sections):
            if sections == []:
                if pad_lo <= pos <= pad_hi:
                    sols.append(list(steps))
                return
            sec, opts = sections[0]
            if sec == "iss" and any(n == F16Sop.name for _, n, _ in steps):
                # The vendor assembler writes no ISS byte after f16sop (asm.c, case f16sop.ext).
                opts = [("none", None)]
            for name, bs in opts:
                if bs is None:
                    dfs(pos, steps + [(sec, "none", {})], sections[1:])
                    continue
                f = try_struct(bs, b, pos)
                if f is not None:
                    dfs(pos + (F16Sop.size_at(b, pos) if isinstance(bs, F16Sop) else bs.num_bytes), steps + [(sec, name, f)], sections[1:])

        sections = []
        for l in labels:
            sections.append((f"phase {l}", sorted(cands[l].items())))
        # pco_igrp_src_variant only returns "none" for control groups without sources: main and bitwise groups always
        # carry a lower and an upper source block (at least one byte each).
        nonopt = [("none", None)] if tname == "control" else []
        sections.append(("lsrc", nonopt + [(s.bsname, s) for s in SRCS if not s.data.is_upper]))
        sections.append(("usrc", nonopt + [(s.bsname, s) for s in SRCS if s.data.is_upper]))
        sections.append(("iss", [(s.bsname, s) for s in ISS] if alutype == "main" else [("none", None)]))
        dopts = [(s.bsname, s) for s in DSTS if s.data.dual_dsts == (bool(w0p and w1p))] if (w0p or w1p) else [("none", None)]
        sections.append(("dst", dopts))
        dfs(off + hbs.num_bytes, [("hdr", hname, hf)], sections)
    uniq = []
    for s in sols:
        if s not in uniq:
            uniq.append(s)

    def pref(sol):
        d = {sec: name for sec, name, _ in sol}
        return (d.get("lsrc", "none") == "none" and d.get("usrc", "none") != "none",  # upper-only sources last
                d.get("usrc", "none") != "none")
    uniq.sort(key=pref)
    return uniq, total


def fmt(fields):
    return " ".join(f"{k}={v}" for k, v in fields.items())


def main():
    path, start = sys.argv[1], int(sys.argv[2], 0)
    maxg = int(sys.argv[3]) if len(sys.argv) > 3 else 200
    b = open(path, "rb").read()
    off = start
    for i in range(maxg):
        if off + 3 > len(b):
            break
        sols, total = decode_group(b, off)
        print(f"{off:06x} len={total:2d} {b[off:off+total].hex(' ')}")
        if not sols:
            print("   UNDECODED")
            break
        if len(sols) > 1:
            print(f"   AMBIGUOUS: {len(sols)} decodes; first shown")
        for sec, name, f in sols[0]:
            if name != "none":
                print(f"   {sec:9s} {name:22s} {fmt(f)}")
        end = sols[0][0][2].get("end") or False
        off += total
        if end:
            break


if __name__ == "__main__":
    main()
