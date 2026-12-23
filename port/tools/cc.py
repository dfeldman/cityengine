#!/usr/bin/env python3
"""cc.py — compile once: a small compiler cache (port/build/cc) shared by every build folder. CMake calls it as the compiler launcher (engine/CMakeLists.txt; CC_CACHE=0 turns it off)."""
import fcntl, hashlib, os, shutil, subprocess, sys
LIMIT = 2 << 30   # bytes kept; the longest unused go first
a = sys.argv[1:]
def plain(): os.execvp(a[0], a)
if '-c' not in a or '-o' not in a or os.environ.get('CC_CACHE') == '0': plain()
C = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'build/cc'); os.makedirs(C, exist_ok=True)
i = a.index('-o'); out = a[i + 1]; rest = a[:i] + a[i + 2:]; clean, skip = [], False; dep = None
for k, x in enumerate(rest):   # the dependency flags name the build folder: not part of the key
    if skip: skip = False; continue
    if x in ('-MF', '-MT', '-MQ'): skip = True; dep = rest[k + 1] if x == '-MF' else dep; continue
    if x in ('-MD', '-MMD'): continue
    clean.append(x)
pp = subprocess.run([x for x in clean if x != '-c'] + ['-E'] + (['-MD', '-MF', dep, '-MT', out] if dep else []), stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
if pp.returncode: plain()
f = os.path.join(C, hashlib.sha1(pp.stdout + '\0'.join(clean).encode()).hexdigest() + '.o')
with open(f + '.lock', 'w') as l:   # someone else may be on the same file: wait for theirs
    fcntl.flock(l, fcntl.LOCK_EX)
    if os.path.exists(f): shutil.copyfile(f, out); os.utime(f); sys.exit(0)
    r = subprocess.run(a).returncode
    if r == 0: shutil.copyfile(out, f + '.t'); os.replace(f + '.t', f)
q = sorted((os.stat(os.path.join(C, n)).st_mtime, os.stat(os.path.join(C, n)).st_size, n) for n in os.listdir(C) if n.endswith('.o')) if r == 0 and hash(f) % 8 == 0 else []
s = sum(x[1] for x in q)
for t, z, n in q:
    if s < LIMIT: break
    s -= z
    try: os.remove(os.path.join(C, n)); os.remove(os.path.join(C, n + '.lock'))
    except OSError: pass
sys.exit(r)
