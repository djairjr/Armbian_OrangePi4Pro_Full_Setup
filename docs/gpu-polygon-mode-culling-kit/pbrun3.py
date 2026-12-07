#!/usr/bin/env python3
# root. Batch 3: baseline (visible) triangles and multi-triangle draws. Every case is instrumented (PB snapshot before submit / after fence).
import os, re, subprocess, time, json, struct
USER = "djairguilherme"; HOME = "/home/" + USER
OUT = "/tmp/pb4"; os.makedirs(OUT, exist_ok=True); os.chmod(OUT, 0o777)
ENV = dict(PVR_I_WANT_A_BROKEN_VULKAN_DRIVER="1", LD_LIBRARY_PATH="/opt/a733-mesa/lib", MESA_VK_VERSION_OVERRIDE="1.3",
           PVR_TEST_SMALL_TYPES="1", VK_ICD_FILENAMES=HOME + "/icd-test/small4.json", HOME=HOME, POLY_W="64", POLY_FACE="1")
mem = os.open("/dev/mem", os.O_RDONLY); kmsg = open("/dev/kmsg", "w")
def ranges_since(mark):
    d = subprocess.run(["dmesg"], capture_output=True, text=True).stdout.splitlines()
    i = max(k for k, l in enumerate(d) if mark in l); out = []
    for l in d[i:]:
        m = re.search(r"pvrfl: fl=(\S+) run=([0-9a-f]+) n=(\d+)", l)
        if m: out.append((m.group(1), int(m.group(2), 16), int(m.group(3))))
    return out
def snap(rs):
    pages = {}
    for fl, a, n in rs:
        for k in range(n):
            addr = a + k * 4096
            try: pages[addr] = os.pread(mem, 4096, addr)
            except OSError: pages[addr] = None
    return pages
def px(text):
    m = re.search(r"left\(A,CCW\)=(\d+) right\(B,CW\)=(\d+)", text)
    return int(m.group(1)) + int(m.group(2)) if m else -1
def tri(s, orient, cx, cy):
    b = [(cx - s, cy - 0.6 * s), (cx + s, cy - 0.3 * s), (cx + 0.2 * s, cy + s)]
    p = b if orient == "A" else [b[0], b[2], b[1]]
    return ",".join("%.3f,%.3f" % q for q in p)
cases = []
for s in (6, 20):
    for orient in "AB":
        for cfg in ("ccw", "cw"):
            for pm in ("fill", "line"):
                cases.append(("k_%s_s%d_%s_%s" % (pm, s, orient, cfg), pm, cfg, tri(s, orient, 24, 24)))
C = [(8, 8), (40, 24), (24, 56)]
cases += [
 ("m_leak1", "line", "cw", tri(4, "B", *C[0])),
 ("m_leak2", "line", "cw", ",".join(tri(4, "B", *c) for c in C[:2])),
 ("m_leak3", "line", "cw", ",".join(tri(4, "B", *c) for c in C)),
 ("m_kept1", "line", "cw", tri(4, "A", *C[0])),
 ("m_kept2", "line", "cw", ",".join(tri(4, "A", *c) for c in C[:2])),
 ("m_kept3", "line", "cw", ",".join(tri(4, "A", *c) for c in C)),
 ("m_mix_BA", "line", "cw", tri(4, "B", *C[0]) + "," + tri(4, "A", *C[1])),
 ("m_mix_ABA", "line", "cw", tri(4, "A", *C[0]) + "," + tri(4, "B", *C[1]) + "," + tri(4, "A", *C[2])),
]
index = []
for tag, pm, cfg, v in cases:
    mark = "PBMARK " + tag; kmsg.write(mark + "\n"); kmsg.flush(); time.sleep(0.3)
    pre = "%s/%s" % (OUT, tag)
    for x in ("r1", "g1", "r2", "g2"):
        try: os.remove("%s.%s" % (pre, x))
        except FileNotFoundError: pass
    e = dict(ENV, POLY_V=v, POLY_SYNC=pre)
    p = subprocess.Popen(["runuser", "-u", USER, "--", "env"] + [k + "=" + x for k, x in e.items()] + [HOME + "/poly8", "R", pm, "back", cfg],
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, cwd=HOME)
    def wait(ext):
        for _ in range(300):
            if os.path.exists("%s.%s" % (pre, ext)): return True
            time.sleep(0.1)
        return False
    ok1 = wait("r1"); r1 = ranges_since(mark) if ok1 else []; s1 = snap(r1)
    open(pre + ".g1", "w").close()
    ok2 = wait("r2"); r2 = ranges_since(mark) if ok2 else []; s2 = snap(r2)
    open(pre + ".g2", "w").close()
    lo = p.communicate(timeout=60)[0]
    n = 0
    with open(pre + ".pages", "wb") as fo:
        for addr, d2 in s2.items():
            d1 = s1.get(addr)
            if d2 is not None and any(d2) and d1 != d2:
                fo.write(struct.pack("<Q", addr)); fo.write(d2); n += 1
    rec = dict(tag=tag, pm=pm, cfg=cfg, px=px(lo), changed_pages=n, ok=(ok1, ok2))
    print(json.dumps(rec), flush=True); index.append(rec)
json.dump(index, open(OUT + "/index.json", "w"))
for fn in os.listdir(OUT): os.chmod(OUT + "/" + fn, 0o644)
print("done")
