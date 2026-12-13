#!/usr/bin/env python3
"""Prints, for every vendor disassembly in a directory, the f16sop group fields next to its source operands, so the
effect of each shader change on each field can be read off. Usage: f16sop_table.py <dir> [name-prefix]"""
import os, re, sys
d = sys.argv[1]; pre = sys.argv[2] if len(sys.argv) > 2 else ""
KEYS = ["sel0","sel1","sel2","sel3","sel4","sel5","sel6","sel7","byp_flags","jcode","kcode","b4_m0","b4_m1","b4_m2","flags5","neg_flags","b8_f4","b8_f5","b8_hi","flags9"]
for f in sorted(os.listdir(d)):
    if not f.endswith(".txt") or not f.startswith(pre):
        continue
    L = open(os.path.join(d, f)).read().splitlines()
    for i, l in enumerate(L):
        if "main_f16sop" in l:
            kv = dict(re.findall(r"(\w+)=(-?\w+)", l.split("main_f16sop")[1]))
            src = " ".join(x.split(None, 1)[1][:60] for x in L[i+1:i+4] if x.split()[0] in ("lsrc", "usrc", "dst"))
            print(f"{f[:-4]:24s}", " ".join(f"{k}={kv.get(k,'?')}" for k in KEYS), "|", re.sub(r"\s+", " ", src))
