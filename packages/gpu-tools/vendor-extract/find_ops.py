#!/usr/bin/env python3
"""Lists offsets in captured buffers where a single group decodes to one of the wanted ops.
Usage: find_ops.py <dir> <substring>[,<substring>...]"""
import os, sys
import pco_disasm as D
import scan_decode as S

want = sys.argv[2].split(",")
for f in sorted(os.listdir(sys.argv[1])):
    b = open(os.path.join(sys.argv[1], f), "rb").read()
    if not any(b):
        continue
    for off in range(0, len(b) - 8, 2):
        if not S.plausible(b, off):
            continue
        sols, total = D.decode_group(b, off)
        if not sols or not total:
            continue
        names = [nm for sec, nm, _ in sols[0] if sec.startswith("phase")]
        hit = [n for n in names if any(w in n for w in want)]
        if hit:
            print(f"{f} {off:#06x} len={total} {hit}", flush=True)
