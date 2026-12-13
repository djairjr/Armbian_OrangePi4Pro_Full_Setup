#!/usr/bin/env python3
"""For every f16sop group of the NON-held-out variants: how many lower (nl) and upper (nu) sources it has, and the
selector values used per position. A selector can only name a source the group has, which bounds the table."""
import os, re, sys, collections
holdout = {l.strip() for l in open("../../../docs/vendor-reference/small-types/f16sop-holdout.txt") if l.strip() and not l.startswith("#")}
dirs = [("/tmp/vx/w_dis", "f16_w_", "w_"), ("/tmp/vx/x_dis", "f16_x_", "x_"), ("/tmp/vx/y_dis", "f16_y_", "y_")]
rows = []
def groups(path):
    L = open(path).read().splitlines()
    for i, l in enumerate(L):
        if "main_f16sop" in l:
            kv = {k: int(v) for k, v in re.findall(r"(\w+)=(-?\d+)", l.split("main_f16sop")[1])}
            nl = nu = 0
            for x in L[i+1:i+4]:
                m = re.match(r"\s+lsrc\s+(\d)lo", x)
                if m: nl = int(m.group(1))
                m = re.match(r"\s+usrc\s+(\d)up", x)
                if m: nu = int(m.group(1))
            yield kv, nl, nu
for d, pre, tag in dirs:
    for f in sorted(os.listdir(d)):
        if f.endswith(".txt") and f.startswith(pre):
            n = tag + f[len(pre):-4]
            if n in holdout: continue
            for kv, nl, nu in groups(os.path.join(d, f)):
                rows.append((n, nl, nu, kv))
print(len(rows), "groups (hold-out excluded)")
by = collections.defaultdict(lambda: [set() for _ in range(8)])
for n, nl, nu, kv in rows:
    for p in range(8):
        by[(nl, nu)][p].add(kv[f"sel{p}"])
for k in sorted(by):
    print(f"nl={k[0]} nu={k[1]}  a..d: " + " ".join(f"{sorted(by[k][p])}" for p in range(4)) + "   e..h: " + " ".join(f"{sorted(by[k][p])}" for p in range(4, 8)))
