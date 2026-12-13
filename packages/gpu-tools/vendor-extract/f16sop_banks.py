#!/usr/bin/env python3
"""Tests: a selector value names a source slot S0..S5 AND the class of the bank it is read from.
REG table: S0=0 S1=10 S2=3 S3=5 S4=12 S5=16 ; NONREG table (special / shared / idx banks): S0=18 S2=19 S3=20 (S1,S4,S5 unseen).
For every group: each selector (except 9 = one, 2 = z) must name a slot the group has, with the matching bank class."""
import os, re, collections, sys
REG = {0: 0, 10: 1, 3: 2, 5: 3, 12: 4, 16: 5}
NONREG = {18: 0, 19: 2, 20: 3}
hold = {l.strip() for l in open("../../../docs/vendor-reference/small-types/f16sop-holdout.txt") if l.strip() and not l.startswith("#")}
dirs = [("/tmp/vx/w_dis", "f16_w_", "w_"), ("/tmp/vx/x_dis", "f16_x_", "x_"), ("/tmp/vx/y_dis", "f16_y_", "y_"), ("/tmp/vx/z_dis", "f16_z_", "z_")]
def groups(path):
    L = open(path).read().splitlines()
    for i, l in enumerate(L):
        if "main_f16sop" not in l: continue
        kv = {k: int(v) for k, v in re.findall(r"(\w+)=(-?\d+)", l.split("main_f16sop")[1])}
        banks = {}
        for x in L[i+1:i+4]:
            if re.match(r"\s+(lsrc|usrc)", x):
                for m in re.finditer(r"sb(\d)=(\w+)", x):
                    banks[int(m.group(1))] = m.group(2)
        yield kv, banks
stat = {"hold": collections.Counter(), "train": collections.Counter()}
bad = []
for d, pre, tag in dirs:
    for f in sorted(os.listdir(d)):
        if not (f.endswith(".txt") and f.startswith(pre)): continue
        n = tag + f[len(pre):-4]; part = "hold" if n in hold else "train"
        for kv, banks in groups(os.path.join(d, f)):
            for p in range(8):
                v = kv[f"sel{p}"]
                if v in (9, 2): stat[part]["one/z"] += 1; continue
                if v in REG: k, cls = REG[v], "reg"
                elif v in NONREG: k, cls = NONREG[v], "nonreg"
                else: stat[part]["unknown value"] += 1; bad.append((n, p, v, "unknown")); continue
                if k not in banks: stat[part]["slot absent"] += 1; bad.append((n, p, v, f"slot S{k} absent")); continue
                real = "reg" if banks[k] in ("temp", "vtxin", "coeff") else "nonreg"
                ok = (real == cls)
                stat[part]["ok" if ok else "BANK MISMATCH"] += 1
                if not ok: bad.append((n, p, v, f"S{k} bank={banks[k]} expected {cls}"))
for part in stat: print(part, dict(stat[part]))
for b in bad[:25]: print("  ", b)
