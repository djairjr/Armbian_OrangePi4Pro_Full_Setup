#!/usr/bin/env python3
# root. For triangles whose FILL is culled, run the LINE draw instrumented: snapshot the free-list pages (from the
# kernel "pvrfl:" log) before submit and after the fence; save changed/non-zero pages. Output: /tmp/pb2/
import os, re, subprocess, time, json, struct, sys
USER = "djairguilherme"; HOME = "/home/" + USER
OUT = "/tmp/pb3"; os.makedirs(OUT, exist_ok=True); os.chmod(OUT, 0o777)
ENV = dict(PVR_I_WANT_A_BROKEN_VULKAN_DRIVER="1", LD_LIBRARY_PATH="/opt/a733-mesa/lib", MESA_VK_VERSION_OVERRIDE="1.3",
           PVR_TEST_SMALL_TYPES="1", VK_ICD_FILENAMES=HOME + "/icd-test/small4.json", HOME=HOME, POLY_W="64", POLY_FACE="1")
mem = os.open("/dev/mem", os.O_RDONLY)
kmsg = open("/dev/kmsg", "w")
def ranges_since(mark):
    d = subprocess.run(["dmesg"], capture_output=True, text=True).stdout.splitlines()
    i = max(k for k, l in enumerate(d) if mark in l)
    out = []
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
def run_poly(order_pts, pm, wind, sync=None):
    e = dict(ENV, POLY_V=order_pts)
    if sync: e["POLY_SYNC"] = sync
    args = ["runuser", "-u", USER, "--", "env"] + [k + "=" + v for k, v in e.items()] + [HOME + "/poly7", "R", pm, "back", wind]
    return subprocess.Popen(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, cwd=HOME)
def px(text):
    m = re.search(r"left\(A,CCW\)=(\d+) right\(B,CW\)=(\d+)", text)
    return int(m.group(1)) + int(m.group(2)) if m else -1
def tri(s, orient):
    cx = cy = 24.0
    b = [(cx - s, cy - 0.6 * s), (cx + s, cy - 0.3 * s), (cx + 0.2 * s, cy + s)]
    p = b if orient == "A" else [b[0], b[2], b[1]]
    return ",".join("%.3f,%.3f" % q for q in p)
index = []
for s in (1.5, 2, 3, 4, 5, 8, 12, 16, 24, 28):
    for orient in "B":
        for cfg in ("cw",):
            v = tri(s, orient)
            f = run_poly(v, "fill", cfg); fo = f.communicate(timeout=60)[0]; fpx = px(fo)
            tag = "s%s_%s_%s" % (str(s).replace(".", "p"), orient, cfg)
            rec = dict(tag=tag, s=s, orient=orient, cfg=cfg, fill_px=fpx)
            if fpx == 0:
                mark = "PBMARK " + tag; kmsg.write(mark + "\n"); kmsg.flush(); time.sleep(0.3)
                pre = "%s/%s" % (OUT, tag)
                for x in ("r1", "g1", "r2", "g2"):
                    try: os.remove("%s.%s" % (pre, x))
                    except FileNotFoundError: pass
                p = run_poly(v, "line", cfg, sync=pre)
                def wait(ext):
                    for _ in range(300):
                        if os.path.exists("%s.%s" % (pre, ext)): return True
                        time.sleep(0.1)
                    return False
                ok1 = wait("r1"); r1 = ranges_since(mark) if ok1 else []; s1 = snap(r1)
                open(pre + ".g1", "w").close()
                ok2 = wait("r2"); r2 = ranges_since(mark) if ok2 else []; s2 = snap(r2)
                open(pre + ".g2", "w").close()
                lo = p.communicate(timeout=60)[0]; rec["line_px"] = px(lo)
                with open(pre + ".pages", "wb") as fo2:
                    n = 0
                    for addr, d2 in s2.items():
                        d1 = s1.get(addr)
                        if d2 is not None and any(d2) and d1 != d2:
                            fo2.write(struct.pack("<Q", addr)); fo2.write(d2); n += 1
                rec.update(ranges1=len(r1), ranges2=len(r2), pages1=len(s1), pages2=len(s2), changed_pages=n, ok=(ok1, ok2))
            print(json.dumps(rec), flush=True)
            index.append(rec)
json.dump(index, open(OUT + "/index.json", "w"))
for fn in os.listdir(OUT): os.chmod(OUT + "/" + fn, 0o644)
print("done")
