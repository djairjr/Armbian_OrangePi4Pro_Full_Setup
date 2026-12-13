#!/usr/bin/env python3
"""Selector table of the F16SOP operands, transcribed from the vendor assembler (libusc.so, FUN_0027e004 for the a..d
operands and FUN_0027dc14 for the e..h operands, called from `case 0xbb` of FUN_0026ace0), and checked against every
captured group: a selector must name a source slot that the group has.
Operand = S0..S5 with an element selector (none = the whole 32-bit register read as F32, .E0 / .E1 = a 16-bit half),
or, for e..h only, the constant `0` with .ONEMINUS (value 9) and the z term."""
import os, re, sys, collections
NOELEM = {0: 0x12, 1: 2, 2: 0x13, 3: 0x14, 4: 7, 5: 8}
E0 = {0: 0, 1: 10, 2: 3, 3: 5, 4: 12, 5: 16}
E1 = {0: 1, 1: 11, 2: 4, 3: 6, 4: 13, 5: 17}
Z = {"none": 0x15, "E0": 0xe, "E1": 0xf}
ONE = 9                      # constant 0 with .ONEMINUS
DECODE = {}
for k in range(6):
    DECODE[NOELEM[k]] = (k, "F32"); DECODE[E0[k]] = (k, "E0"); DECODE[E1[k]] = (k, "E1")
for k, v in ((0, 0x18), (0, 0x19), (0, 0x1a), (0, 0x1b)):
    DECODE[v] = (0, f"byte{v-0x18}")                      # S0 byte elements (a..d)
DECODE.update({ONE: ("1", ""), 0x15: ("z", "F32"), 0xe: ("z", "E0"), 0xf: ("z", "E1")})
for i in range(4): DECODE[0x1c + i] = ("z", f"byte{i}")

hold = {l.strip() for l in open("../../../docs/vendor-reference/small-types/f16sop-holdout.txt") if l.strip() and not l.startswith("#")}
dirs = [("/tmp/vx/w_dis", "f16_w_", "w_"), ("/tmp/vx/x_dis", "f16_x_", "x_"), ("/tmp/vx/y_dis", "f16_y_", "y_"), ("/tmp/vx/z_dis", "f16_z_", "z_")]
stat = {"train": collections.Counter(), "hold": collections.Counter()}
bad = []; used = collections.Counter()
for d, pre, tag in dirs:
    for f in sorted(os.listdir(d)):
        if not (f.endswith(".txt") and f.startswith(pre)): continue
        n = tag + f[len(pre):-4]; part = "hold" if n in hold else "train"
        L = open(os.path.join(d, f)).read().splitlines()
        for i, l in enumerate(L):
            if "main_f16sop" not in l: continue
            kv = {k: int(v) for k, v in re.findall(r"(\w+)=(-?\d+)", l.split("main_f16sop")[1])}
            nl = nu = 0
            for x in L[i+1:i+4]:
                m = re.match(r"\s+lsrc\s+(\d)lo", x); nl = int(m.group(1)) if m else nl
                m = re.match(r"\s+usrc\s+(\d)up", x); nu = int(m.group(1)) if m else nu
            have = set(range(nl)) | {3 + j for j in range(nu)}
            for p in range(8):
                v = kv[f"sel{p}"]
                if v not in DECODE: stat[part]["value not in table"] += 1; bad.append((n, p, v, "not in table")); continue
                k, el = DECODE[v]
                if p < 4 and k in ("1", "z"): stat[part]["a..d with const/z"] += 1; bad.append((n, p, v, "const/z in a..d")); continue
                used[(k, el)] += 1
                if isinstance(k, int) and k not in have:
                    stat[part]["names an absent source"] += 1; bad.append((n, p, v, f"S{k} absent (nl={nl} nu={nu})")); continue
                stat[part]["ok"] += 1
print({k: dict(v) for k, v in stat.items()})
for b in bad[:20]: print("  ", b)
print("operands used:", dict(sorted(used.items(), key=lambda x: str(x[0]))))
