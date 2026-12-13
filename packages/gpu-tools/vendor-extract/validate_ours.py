#!/usr/bin/env python3
"""Validates pco_disasm against a shader our compiler printed (PCO_DEBUG_PRINT=cs,binary): the IR lines of the final
listing give the ops each group must contain, the binary dump gives the bytes. Usage: validate_ours.py <printed log>"""
import re, sys
sys.argv, log = sys.argv[:1], sys.argv[1]
sys.path.insert(0, ".")
import pco_disasm as D

t = open(log).read()
lines = [l for l in t.splitlines() if re.match(r"^\s+\d{4}: (\(ignorepe\) )?\{", l)]
idx = [k for k, l in enumerate(lines) if l.strip().startswith("0000:")][-1]
ir = lines[idx:]
b = bytearray()
for l in t[t.index("shader binary after encoding"):].splitlines():
    m = re.match(r"^([0-9A-F]{6})  ((?:[0-9A-F]{2} ?)+)$", l)
    if m:
        b += bytes.fromhex(m.group(2))
b = bytes(b)

ALIAS = {"cndst": "cnd", "cndend": "cnd", "cndef": "cnd", "br": "branch", "mbyp": "sngl", "mbyp0": "sngl"}


def names_for(op):
    base = op.split(".")[0]
    out = set()
    for key in (op, base, ALIAS.get(base, base)):
        for k in (key, "pco_" + key.replace(".", "_")):
            if k in D.ENCODE_MAPS:
                out |= {v[0].lower() for v in D.ENCODE_MAPS[k].variants}
    return out


off, i, agree, amb, amb_res, bad = 0, 0, 0, 0, 0, []
opchk = [0, 0]
opbad = []
while off < len(b) and i < len(ir):
    sols, total = D.decode_group(b, off)
    ops = re.findall(r"(?:p0|p1|p2|p2_pck|p2_tst|p2_mov|backend|ctrl): ([a-z0-9_.]+)", ir[i])
    exp = set().union(*(names_for(o) for o in ops)) if ops else set()
    good = [s for s in sols if all(n in exp for sec, n, f in s if sec.startswith("phase"))]
    if len(sols) > 1:
        amb += 1
        amb_res += len(good) == 1
    first = sols[0] if sols else []
    got = {}
    for sec, name, f in first:
        for k, val in f.items():
            m = re.fullmatch(r"(?:sb|db)(\w+)", k)
            if m and (("s" + m.group(1)) in f or ("d" + m.group(1)) in f):
                idx = f.get("s" + m.group(1), f.get("d" + m.group(1)))
                got[("s" if k.startswith("sb") else "w") + m.group(1)] = (val, idx)
    for m in re.finditer(r"\b([sw])([0-5]) = (r|vi|cf|sh|sc)(\d+)", ir[i]):
        kind, n, cls, num = m.group(1), m.group(2), m.group(3), int(m.group(4))
        key = kind + n
        want = {"r": "temp", "vi": "vtxin", "cf": "coeff", "sh": "shared", "sc": "special"}[cls]
        if kind == "w" and n == "0" and "w0" not in got:
            key = "wN" if "wN" in got else key
        if key in got:
            opchk[1] += 1
            if got[key][0] == want and (cls == "sc" or got[key][1] == num):
                opchk[0] += 1
            elif len(opbad) < 6:
                opbad.append((i, m.group(0), got[key]))
    if good:
        agree += 1
    else:
        bad.append((i, ops, [[n for sec, n, f in s if sec.startswith("phase")] for s in sols][:2]))
    off += total
    i += 1
print(f"groups {i} of {len(ir)} IR lines, bytes {off}/{len(b)}")
print(f"decoded phases are consistent with the IR ops in {agree} groups; ambiguous {amb}, resolved to one by the IR {amb_res}")
print(f"register operands (bank and index) equal to the IR: {opchk[0]} of {opchk[1]} compared")
for x in opbad: print("OPERAND", x)
for x in bad[:12]:
    print("MISMATCH", x)
