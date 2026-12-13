#!/usr/bin/env python3
"""Lists decoded chains in captured buffers that contain memory ops (backend ld/st) - candidates for a compute shader.
Usage: find_shader.py <dir>"""
import os, sys
import pco_disasm as D
import scan_decode as S

for f in sorted(os.listdir(sys.argv[1])):
    b = open(os.path.join(sys.argv[1], f), "rb").read()
    if not any(b):
        continue
    off = 0
    while off < len(b) - 8:
        if S.plausible(b, off):
            n, o = S.chain(b, off)
            if n >= 3:
                names = []
                p = off
                while p < o:
                    sols, total = D.decode_group(b, p)
                    names += [nm for sec, nm, _ in sols[0] if sec.startswith("phase")]
                    p += total
                mem = [x for x in names if "_ld_" in x or "_st_" in x or "atomic" in x]
                if mem:
                    print(f"{f} off={off:#x} groups={n} bytes={o-off} mem={sorted(set(mem))}", flush=True)
                off = o
                continue
        off += 2
