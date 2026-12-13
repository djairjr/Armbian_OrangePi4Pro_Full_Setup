#!/usr/bin/env python3
"""Finds the compute kernel in a captured snapshot directory and writes its disassembly.
Anchors on non-tiled backend ld/st groups, walks back to the earliest group start that reaches the anchor, then decodes
forward until the end flag or a group that does not decode. Usage: extract_kernel.py <dir> <out.txt>"""
import os, sys
import pco_disasm as D
import scan_decode as S

d, out = sys.argv[1], sys.argv[2]
best = None
for f in sorted(os.listdir(d)):
    b = open(os.path.join(d, f), "rb").read()
    if not any(b):
        continue
    for off in range(0, len(b) - 8, 2):
        if not S.plausible(b, off):
            continue
        sols, total = D.decode_group(b, off)
        if not sols or not total:
            continue
        names = [nm for sec, nm, _ in sols[0] if sec.startswith("phase")]
        if any(n in ("pco_backend_ld_immbl", "pco_backend_st_immbl", "pco_backend_ld_regbl", "pco_backend_st_regbl")
               for n in names):
            best = (f, b, off)
            break
    if best:
        break
if not best:
    sys.exit("no anchor found")
f, b, anchor = best
start = anchor
for s0 in range(max(0, anchor - 400), anchor, 2):
    if not S.plausible(b, s0):
        continue
    o = s0
    while o < anchor:
        sols, total = D.decode_group(b, o)
        if not sols or not total:
            break
        o += total
    if o == anchor:
        start = s0
        break
lines = [f"# {f} anchor {anchor:#x} start {start:#x}"]
o = start
while o < len(b) - 3:
    sols, total = D.decode_group(b, o)
    if not sols or not total:
        lines.append(f"{o:06x} UNDECODED {b[o:o+16].hex(' ')}")
        break
    lines.append(f"{o:06x} len={total:2d} {b[o:o+total].hex(' ')}")
    for sec, name, fl in sols[0]:
        if name != "none":
            lines.append(f"    {sec:9s} {name.replace('pco_', ''):28s} " + " ".join(f"{k}={v}" for k, v in fl.items()))
    o += total
    if sols[0][0][2].get("end"):
        break
open(out, "w").write("\n".join(lines) + "\n")
print(lines[0], "| groups:", sum(1 for l in lines if l[:6].strip().isalnum() and "len=" in l), "|", lines[-1][:60])
