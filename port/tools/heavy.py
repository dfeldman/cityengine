#!/usr/bin/env python3
"""heavy.py [N] CMD…: runs CMD holding N (default 2) of the machine's compile places (tools/cc.py), so that a big render or test and the compilers take turns with the memory."""
import fcntl, os, subprocess, sys, time
a = sys.argv[1:]; n = int(a.pop(0)) if a and a[0].isdigit() else 2
C = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'build/cc'); os.makedirs(C, exist_ok=True); held = []
while len(held) < n:
    for k in range(4):
        h = open(f'{C}/slot{k}', 'w')
        try: fcntl.flock(h, fcntl.LOCK_EX | fcntl.LOCK_NB); held.append(h)
        except OSError: h.close()
        if len(held) == n: break
    else:
        for h in held: h.close()     # all or nothing: two of these must not wait for each other
        held = []; time.sleep(1)
sys.exit(subprocess.run(a).returncode)
