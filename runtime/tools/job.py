#!/usr/bin/env python3
"""tools/job.py — a helper's builds and pictures as one job that waits for the machines by itself.
  run NAME 'commands'   start it apart from the caller and wait for its end (call it in the background: returns the moment it ends, or parks after 50 minutes)
  wait NAME             wait on
  parked                (main) block until a job that a helper left behind has ended, then name it
Exit 0: ended well; 1: ended with an error; 9: still going, wait again; 7: long wait, the job is parked: write your note and end, main starts someone on the result."""
import os, subprocess, sys, time
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../build/live/jobs"); os.makedirs(D, exist_ok=True)
SLICE_S = 3000     # under the 1 hour a helper's history stays cached (subagentPromptCacheTtl)
MOST_WAITS = 1     # then it is parked
TAIL = 12
def p(n, e): return os.path.join(D, n + "." + e)
def rd(f, d=""): return open(f, errors="replace").read() if os.path.exists(f) else d
def alive(n):
    try: os.kill(int(rd(p(n, "pid"), "0") or 0) or 10**8, 0); return True
    except (OSError, OverflowError): return False
def end(n):
    c = rd(p(n, "end")).strip()
    if not c and not alive(n): time.sleep(1); c = rd(p(n, "end")).strip() or "killed"
    return c
def tail(n): return "\n".join(l[:200] for l in rd(p(n, "log")).splitlines()[-TAIL:])
def wait(n):
    t = time.time()
    while time.time() - t < SLICE_S:
        c = end(n)
        if c: print(f"job {n} ended ({c}) after {int(time.time() - os.path.getmtime(p(n, 'sh')))} s\n{tail(n)}"); return 0 if c == "0" else 1
        time.sleep(2)
    k = int(rd(p(n, "waits"), "0")) + 1; open(p(n, "waits"), "w").write(str(k)); print((tail(n).splitlines() or [""])[-1])
    if k < MOST_WAITS: print(f"job {n}: still going"); return 9
    open(p(n, "parked"), "w").write(""); print(f"job {n} is parked: write your note (what its pictures should show) and end now"); return 7
def main(a):
    if a[:1] == ["run"] and len(a) == 3:
        n = a[1]
        if os.path.exists(p(n, "pid")) and not end(n): print(f"job {n} is still going: wait for it or take another name"); return 2
        for e in ("log", "end", "waits", "parked", "pid"):
            if os.path.exists(p(n, e)): os.remove(p(n, e))
        open(p(n, "sh"), "w").write(a[2] + "\n")
        w = 'bash "$0" > "$1" 2>&1 < /dev/null; echo $? > "$2"'
        q = subprocess.Popen(["bash", "-c", w, p(n, "sh"), p(n, "log"), p(n, "end")], start_new_session=True, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        open(p(n, "pid"), "w").write(str(q.pid)); q.returncode = 0; return wait(n)
    if a[:1] == ["wait"] and len(a) == 2: return wait(a[1])
    if a == ["parked"]:
        while True:
            for f in sorted(os.listdir(D)):
                n = f[:-7]
                if f.endswith(".parked") and end(n): os.remove(p(n, "parked")); print(f"parked job {n} ended ({end(n)})\n{tail(n)}"); return 0
            time.sleep(5)
    print(__doc__); return 2
sys.exit(main(sys.argv[1:]))
