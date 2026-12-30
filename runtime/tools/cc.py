#!/usr/bin/env python3
"""cc.py — compile once: a small compiler cache (runtime/build/cc) shared by every build folder. CMake calls it as the compiler launcher (engine/CMakeLists.txt; CC_CACHE=0 turns it off)."""
import fcntl, hashlib, os, shutil, subprocess, sys, time
SHARED = os.environ.get('CC_DIR')   # one cache for several copies of the sources (tools/ml1-live.py): their own paths are then not part of the key
JOBS = int(os.environ.get('CC_JOBS', 3))   # compilers at once on this machine, over all the build folders: each takes 1 to 2 GB
ROOM = int(os.environ.get('CC_ROOM', 12 if SHARED else 5))   # GB of memory that must be free before one more compiler starts (the first may always)
def room():
    try: return int(next(l for l in open('/proc/meminfo') if l.startswith('MemAvailable')).split()[1]) >> 20
    except OSError: pass
    try: v = subprocess.run(['vm_stat'], capture_output=True, text=True).stdout; return sum(int(l.split()[-1].rstrip('.')) for l in v.splitlines() if l.startswith(('Pages free', 'Pages inactive', 'Pages speculative'))) * os.sysconf('SC_PAGE_SIZE') >> 30
    except Exception: return 999
LIMIT = int(os.environ.get('CC_KEEP_GB', 8 if SHARED else 2)) << 30   # bytes kept; the longest unused go first
a = sys.argv[1:]
def plain(): os.execvp(a[0], a)
prog = '-c' not in a   # a program made in one go from one source (the tests): the whole program is kept
src = [x for x in a if x.endswith(('.cpp', '.mm', '.c')) and not x.startswith('-')]
if '-o' not in a or '-E' in a or os.environ.get('CC_CACHE') == '0' or (prog and len(src) != 1): plain()
TREE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); C = SHARED or os.path.join(TREE, 'runtime/build/cc'); os.makedirs(C, exist_ok=True)
i = a.index('-o'); out = a[i + 1]; rest = a[:i] + a[i + 2:]; clean, skip = [], False; dep = None
for k, x in enumerate(rest):   # the dependency flags name the build folder: not part of the key
    if skip: skip = False; continue
    if x in ('-MF', '-MT', '-MQ'): skip = True; dep = rest[k + 1] if x == '-MF' else dep; continue
    if x in ('-MD', '-MMD'): continue
    clean.append(x)
libs = [x for x in clean if x.endswith(('.a', '.o'))]
def turn(kind, many):   # one of `many` places on this machine
    while True:
        for k in range(many):
            h = open(os.path.join(C, '%s%d' % (kind, k)), 'w')
            try: fcntl.flock(h, fcntl.LOCK_EX | fcntl.LOCK_NB); return h
            except OSError: h.close()
        time.sleep(0.05)
FAR = os.environ.get('CC_FAR', '').split(); FAR_JOBS = 12; FAR_WAIT = 900   # another machine that takes compiling (tools/far-cc.sh): the ssh command that reaches it, how many files at once, seconds before we give up on it
def far(text, flags, to):
    """compile the preprocessed text there; False: no place there, or it failed: then it is done here, which also shows the real errors"""
    if not FAR or prog or '-march=native' in flags: return False
    down = os.path.join(C, 'far.down')   # it did not answer a short while ago
    if os.path.exists(down) and time.time() - os.path.getmtime(down) < 60: return False
    h = None
    for k in range(FAR_JOBS):
        h = open(os.path.join(C, 'far%d' % k), 'w')
        try: fcntl.flock(h, fcntl.LOCK_EX | fcntl.LOCK_NB); break
        except OSError: h.close(); h = None
    if not h: return None   # every place there is taken just now: ask again
    keep, skip = [], False
    for x in flags[1:]:
        if skip: skip = False; continue
        if x in ('-I', '-isystem', '-include', '-D', '-U', '-iquote'): skip = True; continue
        if x == '-c' or x in src or x.startswith(('-I', '-D', '-U', '-isystem')): continue
        keep.append(x)
    if any(' ' in x or "'" in x or '"' in x for x in keep): return False
    lang = 'cpp-output' if src[0].endswith('.c') else 'c++-cpp-output'
    try: r = subprocess.run(FAR + [os.path.basename(flags[0]), lang] + keep, input=text, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=FAR_WAIT); code, o = r.returncode, r.stdout
    except subprocess.TimeoutExpired: code, o = 255, b''
    h.close()
    if code == 255: open(down, 'w').close()
    if code or o[:4] != b'\x7fELF': return False
    open(to + '.t', 'wb').write(o); os.replace(to + '.t', to); return True
place = turn('pre', 2 * JOBS if FAR else JOBS)   # (several builds at once: their preprocessors would pile up)
pp = subprocess.run([x for x in clean if x != '-c' and x not in libs] + ['-E'] + (['-MD', '-MF', dep, '-MT', out] if dep else []), stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
place.close()
if pp.returncode: plain()
key = pp.stdout + '\0'.join(clean).encode(); key = key.replace(TREE.encode(), b'@') if SHARED else key
f = os.path.join(C, hashlib.sha1(key + b''.join(hashlib.sha1(open(x, 'rb').read()).digest() for x in libs)).hexdigest() + '.o')
with open(f + '.lock', 'w') as l:   # someone else may be on the same file: wait for theirs
    fcntl.flock(l, fcntl.LOCK_EX)
    if os.path.exists(f): shutil.copyfile(f, out); prog and os.chmod(out, 0o755); os.utime(f); sys.exit(0)
    there = None; slot = None
    while slot is None:   # a place there; here only when there is no other machine, or it failed
        if there is None: there = far(pp.stdout, clean, f)
        if there: shutil.copyfile(f, out); sys.exit(0)
        if there is None: time.sleep(0.2); continue   # (owner, 23 Dec: Linux builds on the builder only) all its places are taken: wait for one; compiled here only when it is down or refuses the file
        for k in range(JOBS if room() >= ROOM else 1):
            h = open(os.path.join(C, 'slot%d' % k), 'w')
            try: fcntl.flock(h, fcntl.LOCK_EX | fcntl.LOCK_NB); slot = h; break
            except OSError: h.close()
        else: time.sleep(0.2)
    r = subprocess.run(a).returncode; slot.close()
    if r == 0: shutil.copyfile(out, f + '.t'); os.replace(f + '.t', f)
q = sorted((os.stat(os.path.join(C, n)).st_mtime, os.stat(os.path.join(C, n)).st_size, n) for n in os.listdir(C) if n.endswith('.o')) if r == 0 and hash(f) % 8 == 0 else []
s = sum(x[1] for x in q)
for t, z, n in q:
    if s < LIMIT: break
    s -= z
    try: os.remove(os.path.join(C, n)); os.remove(os.path.join(C, n + '.lock'))
    except OSError: pass
sys.exit(r)
