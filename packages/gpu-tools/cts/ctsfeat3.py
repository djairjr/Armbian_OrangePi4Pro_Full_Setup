#!/usr/bin/env python3
# CTS runner with a watchdog. A test that shows no progress for STALL seconds is killed and recorded as HANG; the run continues.
# Output dir (CTS_OUT): summary.txt (one line per list), failures.tsv (every non-pass), events.log (hangs/crashes, appended as they happen), progress.txt (updated every 5 s).
import os, re, subprocess, sys, time, signal
CTS_USER=os.environ.get("CTS_USER","user")
M=os.environ.get("CTS_OUT","/var/tmp/cts/feat-run3"); os.makedirs(M,exist_ok=True); subprocess.run(["chown",CTS_USER,M])
CH=int(os.environ.get("CTS_CHUNK","3000")); STALL=int(os.environ.get("CTS_STALL","90"))   # safety net only; the CTS watchdog (30 s per iteration, 300 s per test) is enabled below
EXTRA=os.environ.get("CTS_ENV","")
WDI=os.environ.get("CTS_WD_INTERVAL","30"); WDT=os.environ.get("CTS_WD_TOTAL","120")
ENV="env XDG_RUNTIME_DIR=/run/user/1000 WAYLAND_DISPLAY=wayland-0 PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 PVR_IGNORE_FINISHME_WARNINGS=1"
if os.environ.get("CTS_NO_WAYLAND"): ENV="env -u WAYLAND_DISPLAY PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 PVR_IGNORE_FINISHME_WARNINGS=1"
if True:
    ven=subprocess.run(["runuser","-u",CTS_USER,"--","env","XDG_RUNTIME_DIR=/run/user/1000","systemctl","--user","show-environment"],capture_output=True,text=True).stdout
    for l in ven.splitlines():
        if re.match(r"^(LD_LIBRARY_PATH|VK_ICD_FILENAMES)=",l): ENV+=" "+l
    ENV+=" "+EXTRA   # CTS_ENV last: it must override the session values (fixed 2026-12-02; before it was overridden)
def resets(): return int(subprocess.run("dmesg | grep -c 'FW context reset'",shell=True,capture_output=True,text=True).stdout.strip() or 0)
summ=open(M+"/summary.txt","a"); fails=open(M+"/failures.tsv","a"); ev=open(M+"/events.log","a")
BAD=("Fail","InternalError","Crash","Timeout","ResourceError","CompatibilityWarning","QualityWarning")
def note(s): ev.write(time.strftime("%H:%M:%S ")+s+"\n"); ev.flush()
for src in sys.argv[1].split(","):
    g=os.path.basename(src)
    todo=[l for l in open(src).read().splitlines() if l.strip()]
    total=len(todo); cnt={"Pass":0,"NotSupported":0,"bad":0,"hang":0,"crash":0}; t0=time.time(); r0=resets(); done_total=0
    while todo:
        chunk=todo[:CH]; cl=f"{M}/cur.list"; out=f"{M}/cur.out"
        open(cl,"w").write("\n".join(chunk)+"\n"); subprocess.run(["chown",CTS_USER,cl])
        open(out,"w").close(); subprocess.run(["chown",CTS_USER,out])
        cmd=f"cd /opt/a733-cts && {ENV} ./deqp-vk --deqp-watchdog=enable --deqp-watchdog-interval-time-limit={WDI} --deqp-watchdog-total-time-limit={WDT} --deqp-crashhandler=enable --deqp-caselist-file={cl} --deqp-log-filename=/dev/null --deqp-log-images=disable --deqp-log-shader-sources=disable --deqp-surface-type=window > {out} 2>&1"
        p=subprocess.Popen(["runuser","-u",CTS_USER,"--","sh","-c",cmd],preexec_fn=os.setsid)
        last_size=-1; last_move=time.time(); status=None
        while p.poll() is None:
            time.sleep(5)
            try: sz=os.path.getsize(out)
            except OSError: sz=0
            if sz!=last_size: last_size=sz; last_move=time.time()
            started=open(out,errors="ignore").read().count("Test case '")
            open(M+"/progress.txt","w").write(f"{g} chunk-done {started}/{len(chunk)} list-done {done_total+started}/{total} stalled-for {int(time.time()-last_move)}s elapsed {int(time.time()-t0)}s\n")
            if time.time()-last_move>STALL:
                status="HANG"; os.killpg(os.getpgid(p.pid),signal.SIGKILL); p.wait(); break
        rc=p.returncode
        cur=None; seen=0; text=open(out,errors="ignore").read()
        for l in text.splitlines():
            a=re.match(r"Test case '(.*)'\.\.",l)
            if a: cur=a.group(1); seen+=1; continue
            r=re.match(r"  (\w+) \((.*)\)",l)
            if r and cur:
                st=r.group(1)
                if st=="Pass": cnt["Pass"]+=1
                elif st=="NotSupported": cnt["NotSupported"]+=1
                else: cnt["bad"]+=1; fails.write(f"{g}\t{st}\t{cur}\t{r.group(2)[:220]}\n"); note(f"FAIL {cur}")
                cur=None
        if cur is not None:
            kind="HANG" if status=="HANG" else f"CRASH(rc={rc})"
            cnt["hang" if status=="HANG" else "crash"]+=1; fails.write(f"{g}\t{kind}\t{cur}\tprocess ended inside this test\n"); note(f"{kind} {cur}")
        fails.flush()
        if seen==0:
            note(f"RUNNER-ERROR no test started in the chunk (rc={rc}); first lines of the output: "+text[:200].replace("\n"," | "))
            open(M+"/ERROR","w").write("runner error\n"); sys.exit(2)
        done_total+=max(seen,1); todo=todo[max(seen,1):]
    summ.write(f"{g}: {total} tests | pass {cnt['Pass']} notsupported {cnt['NotSupported']} FAIL {cnt['bad']} HANG {cnt['hang']} CRASH {cnt['crash']} | {time.time()-t0:.0f}s\n"); summ.flush()
    note(f"LIST-DONE {g}")
open(M+"/DONE","w").write("done\n"); note("ALL-DONE")
