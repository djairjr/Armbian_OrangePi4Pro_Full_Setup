#!/usr/bin/env python3
"""Scans captured buffers for chains of PCO groups that decode completely and end with the end flag.
Usage: scan_decode.py <dir> [min groups]   (a chain is reported when it has at least that many groups)"""
import os, sys
import pco_disasm as D


def plausible(b, o):
    if o + 3 > len(b) or b[o] == 0 and b[o + 1] == 0:
        return False
    if b[o + 1] >> 7 and ((b[o + 2] >> 5) & 3) == 1:
        return False
    return True


def chain(b, off, limit=400):
    o, n = off, 0
    while o + 3 <= len(b) and n < limit:
        if not plausible(b, o):
            return -1, o
        sols, total = D.decode_group(b, o)
        if not sols or total == 0:
            return -1, o
        n += 1
        o += total
        if sols[0][0][2].get("end"):
            return n, o
    return -1, o


if __name__ == "__main__":
    d, ming = sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 3
    for f in sorted(os.listdir(d)):
        b = open(os.path.join(d, f), "rb").read()
        if not any(b):
            continue
        off = 0
        while off < len(b) - 8:
            if plausible(b, off):
                n, o = chain(b, off)
                if n >= ming:
                    print(f"{f} off={off:#x} groups={n} bytes={o-off}", flush=True)
                    off = o
                    continue
            off += 2
