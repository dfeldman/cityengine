#!/usr/bin/env python3
"""ml1-live.py — the real game, built and photographed on ml1.internal (RTX 3080, no window): live.py's commands, for many callers at once.

  python3 runtime/tools/ml1-live.py start paris-centre --at=NAME [--size=800x500] [--view=1] [K=V …]     sends the sources, builds, opens the game
  python3 runtime/tools/ml1-live.py shot out.jpg "ll=48.8606,2.3376 bearing=170 dist=60 up=1.7 aim=9" ["…" …] --at=NAME [--w=1200]
  python3 runtime/tools/ml1-live.py ride out.jpg "37.8199,-122.4786 wait=16 power=6" --at=NAME     from the saddle (live.py)
  python3 runtime/tools/ml1-live.py shaders --at=NAME       sends the shaders, bakes and swaps them in
  python3 runtime/tools/ml1-live.py do|go|who|log … --at=NAME   as live.py          … build --at=NAME: only send and build
  python3 runtime/tools/ml1-live.py stop --at=NAME | status | clean --at=NAME (removes the folder)
  python3 runtime/tools/ml1-live.py studio out.jpg "landmark:cityHall bearing=90" "statue:…" "boat:peniche" --at=NAME [GP_TIME=day,night]   one thing on a plain ground, in seconds (tools/studio_mac.py)
  python3 runtime/tools/ml1-live.py list landmark|statue|boat [word]     what they are called
NAME is a folder of your own there (/scratch/ce/game/NAME: sources, build, games), so nobody else's edits reach a build before you send them again. Two cities open in one folder: say --city=.
A rented machine (RTX 3070, 9 cores, 49 GB, no compiling there) takes games when ml1 has no place: `start` builds on ml1, sends the result over and opens it there; shot, do, go … then find it by themselves. --on=ml1 or --on=rent to insist. Set down as runtime/build/live/rent (user@host port); without that file there is none.
--only=geo/a.hpp,godot/src/b.cpp sends just those files (someone else's half-made edit then stays out); --no-build starts what is built."""
import os, re, shlex, subprocess, sys, tempfile
HOST = os.environ.get('ML1', 'ml1.internal'); PORTNO = '22'; R = '/scratch/ce/game'; TOOLS = '/scratch/ce/tools'; SH = R + '/share'
JOBS = 5            # compilers at once on ml1 itself, only when builder.internal is down (tools/cc.py)
NEED_MB = 2600       # graphics memory that must be free for one more game
IDLE_MIN = 4         # a game nobody asked anything for that long is closed by the next caller who needs the place
MAX_GAMES = 6        # open at once, over all folders
PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); W = os.path.dirname(PORT); KITS = os.path.expanduser('~')
LIVE_ = f'{PORT}/build/live'; WHERE = f'{LIVE_}/where'
RENT = open(f'{LIVE_}/rent').read().split() if os.path.exists(f'{LIVE_}/rent') else None   # who@where port
RENT_GAMES = 5       # its 8 GB of graphics memory hold no more (a game takes 1 to 2); 9 cores, 49 GB
def goto(far):       # the machine the next commands speak to
    global HOST, PORTNO, MAX_GAMES
    if far: HOST, PORTNO, MAX_GAMES = RENT[0], RENT[1], RENT_GAMES
    else: HOST, PORTNO, MAX_GAMES = ML1_
ML1_ = (HOST, PORTNO, MAX_GAMES)
a, opt = [], {}
for x in sys.argv[1:]:
    if x.startswith('--'): k, _, v = x[2:].partition('='); opt[k] = v
    else: a.append(x)
if not a: sys.exit(__doc__)
def ssh(cmd, quiet=False, check=True):
    r = subprocess.run(['ssh', '-p', PORTNO, '-n', '-o', 'BatchMode=yes', '-o', 'ConnectTimeout=15', '-o', 'ServerAliveInterval=20', '-o', 'ServerAliveCountMax=6', HOST, cmd], capture_output=True, text=True)
    if not quiet and r.stdout.strip(): print(r.stdout.rstrip())
    if check and r.returncode: sys.exit((r.stderr or r.stdout)[-2500:].rstrip() or f'failed: {cmd[:200]}')
    return r.stdout
def rsync(*args):
    r = subprocess.run(['rsync', '-e', f'ssh -p {PORTNO} -o BatchMode=yes', *args], capture_output=True, text=True)
    if r.returncode not in (0, 23, 24): sys.exit('rsync: ' + r.stderr[-800:])   # (23, 24: a file went away meanwhile, someone is editing)
name = opt.get('at') or os.environ.get('ML1_NAME', '')
if a[0] not in ('status', 'list') and not re.fullmatch(r'[A-Za-z0-9_-]+', name): sys.exit('say --at=NAME: your own folder on ml1')
if name in ('share', 'cc', 'shaders', 'texcache', 'line'): sys.exit('that name is taken')
D = f'{R}/{name}'; P = f'{D}/runtime'
SRC = ['base', 'geo', 'godot', 'engine', 'shaders', 'tune', 'tools', 'assets', 'data']
def send():
    ssh(f'mkdir -p {P}/build/shaders {SH}/public {SH}/data {SH}/src {SH}/tools {SH}/kits/assetkit/tools {SH}/kits/avatarkit/src {R}/cc {R}/shaders && cd {D} && ln -sfn {SH}/public public && ln -sfn {SH}/data data && ln -sfn {SH}/src src && ln -sfn {SH}/tools tools && ln -sfn {R}/shaders {P}/build/shaders/cache && ln -sfn /scratch/ce/public/cities {SH}/public/cities')
    # by content and without the times: a file edited here while a build ran there would otherwise look older than its object
    if opt.get('only'):
        for f in opt['only'].split(','): f = f[8:] if f.startswith('runtime/') else f; rsync('-rlpc', f'{PORT}/{f}', f'{HOST}:{P}/{f}')
    else:
        rsync('-rlpc', '--delete', '--exclude=/engine/shaders/variants', '--exclude=__pycache__', '--exclude=.DS_Store', *[f'{PORT}/{d}' for d in SRC], f'{HOST}:{P}/'); ssh(f'mkdir -p {P}/tests'); rsync('-c', f'{PORT}/tests/world_snap.cpp', f'{HOST}:{P}/tests/')   # (engine/CMakeLists.txt names that one test) (the variants by themselves: what games there wrote for shaders since changed goes)
        learn(); rsync('-rlpc', '--delete', f'{PORT}/engine/shaders/variants', f'{HOST}:{P}/engine/shaders/'); ssh(f'find {POOL} -name "*.gdshader" -mmin -1440 -exec cp -n {{}} {P}/engine/shaders/variants/ \\;', check=False)
POOL = f'{R}/variants'   # shaders some game met that the Mac's list lacks (only ones that baked, a day long): every folder bakes them before it starts, so no game has to stop for them
def learn():         # this folder's finds into the pool
    ssh(f'''mkdir -p {POOL}; cd {P}/engine/shaders/variants 2>/dev/null && python3 - <<'EOF'
import glob, os, shutil
b = ''.join(open(f).read() for f in glob.glob('{P}/build/shaders/gl*.json'))
for f in os.listdir('.'):
    if f.endswith('.gdshader') and f[:-9] in b and not os.path.exists('{POOL}/' + f): shutil.copyfile(f, '{POOL}/%s.%d' % (f, os.getpid())); os.replace('{POOL}/%s.%d' % (f, os.getpid()), '{POOL}/' + f)
EOF''', check=False)
def data(city):
    rsync('-aL', '--exclude=/cities', '--exclude=/devmaps', '--exclude=*.mp4', '--exclude=.DS_Store', f'{W}/public/', f'{HOST}:{SH}/public/')
    rsync('-aL', '--exclude=.DS_Store', f'{W}/data/', f'{HOST}:{SH}/data/'); J = ('-aL', '--prune-empty-dirs', '--include=*/', '--include=*.json', '--exclude=*')
    rsync('-aL', f'{W}/src/city', f'{HOST}:{SH}/src/'); rsync(*J, f'{W}/src/render', f'{HOST}:{SH}/src/')
    for g in ('conifergen', 'deciduousgen', 'sftrees'):
        if os.path.isdir(f'{W}/tools/{g}'): rsync(*J, f'{W}/tools/{g}', f'{HOST}:{SH}/tools/')
        if os.path.isdir(f'{KITS}/assetkit/tools/{g}'): rsync(*J, f'{KITS}/assetkit/tools/{g}', f'{HOST}:{SH}/kits/assetkit/tools/')
    rsync('-aL', '--exclude=/public/img2glb/test*', f'{KITS}/assetkit/public', f'{HOST}:{SH}/kits/assetkit/'); rsync('-aL', f'{KITS}/avatarkit/public', f'{HOST}:{SH}/kits/avatarkit/'); rsync('-aL', f'{KITS}/avatarkit/src/body', f'{HOST}:{SH}/kits/avatarkit/src/')
    if city: rsync('-aL', f'{W}/public/cities/{city}', f'{HOST}:/scratch/ce/public/cities/')
FAR = f'ssh -i {TOOLS}/builder_key -o IdentitiesOnly=yes -o BatchMode=yes -o ConnectTimeout=5 -o ServerAliveInterval=15 -o UserKnownHostsFile={TOOLS}/builder_known dfeldman@builder.internal'   # takes files to compile (tools/far-cc.sh, tools/cc.py)
ENV = f'export __GL_SHADER_DISK_CACHE_SKIP_CLEANUP=1 CC_FAR="{FAR}" PATH={TOOLS}/bin:$PATH CC_DIR={R}/cc CC_JOBS={JOBS} SOKOL_SHDC={TOOLS}/shdc/sokol-shdc ENGINE_KITS={SH}/kits GP_TEXCACHE={R}/texcache GP_TEXROOT={D}'   # (one cache of packed pictures for all folders: a first start need not pack them again; the driver keeps every compiled shader: at its usual 1 GB it threw away what other folders still used, and a start then took 1 to 4 min of compiling)
def make():
    return ssh(f'''{ENV}; cd {P} && mkdir -p build/traced && {TOOLS}/cmake/bin/cmake -S engine -B build/traced -DGL_SYS={TOOLS}/sys -DENGINE_NOREPO=ON -DCMAKE_C_COMPILER={TOOLS}/bin/clang -DCMAKE_CXX_COMPILER={TOOLS}/bin/clang++ > build/cmake.txt 2>&1 || {{ tail -20 build/cmake.txt; exit 1; }}
printf '#!/bin/sh\\nexec {P}/build/traced/cityride --repo={D} "$@"\\n' > build/traced/run && chmod +x build/traced/run
s=$(date +%s); nice make -k -C build/traced -j {JOBS + 10} > build/make.txt 2>&1; r=$?; grep -E "error|undefined|Error " build/make.txt | head -40; [ $r = 0 ] && echo "built in $(( $(date +%s) - s )) s"; python3 engine/tools/bake_shaders.py | tail -4; exit $r''', check=False)
GOOD = os.path.dirname(R) + '/good'   # the sources of the last build that went through, whoever's it was
def build():         # a file that does not compile and is not named in --mine=geo/x.hpp,... (someone is in the middle of writing it) is taken as it was in the last good build
    mine = [x[8:] if x.startswith('runtime/') else x for x in opt.get('mine', '').split(',') if x]; swapped = []
    for go in range(3):
        out = make()
        if 'built in' in out: break
        bad = sorted({m for m in re.findall(re.escape(P) + r'/((?:base|geo|godot|shaders|engine)/[^:\s]+):\d+:\d+: (?:fatal )?error', out)} - set(mine) - set(swapped)) if 'mine' in opt else []
        if go == 2 or not bad: sys.exit('the build failed' + ('' if 'mine' in opt else ' (errors in files of others? say --mine=your,files and theirs are taken from the last good build)'))
        ssh(f'mkdir -p {GOOD}; cd {GOOD}; ' + '; '.join(f'[ -f {shlex.quote(b)} ] && cp {shlex.quote(b)} {P}/{shlex.quote(b)}' for b in bad) + '; true'); swapped += bad; print('not yours and broken just now, taken from the last good build: ' + ', '.join(bad))
    if not swapped: ssh(f'mkdir -p {GOOD}; flock {GOOD}.lock rsync -a --delete --exclude=variants {P}/base {P}/geo {P}/godot {P}/engine {P}/shaders {P}/tune {GOOD}/', check=False)
# runs there: the games of all folders, told by their program's place; nothing else on the box is looked at, let alone touched
BOX = r"""
import fcntl, glob, os, signal, subprocess, sys, time, xml.etree.ElementTree as X
R, MAX, IDLE, NEED, what = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
def games():
    out = []
    for p in filter(str.isdigit, os.listdir('/proc')):
        try: exe = os.readlink(f'/proc/{p}/exe'); arg = open(f'/proc/{p}/cmdline').read().split('\0'); E = open(f'/proc/{p}/environ').read().split('\0'); live = next((x[12:] for x in E if x.startswith('ENGINE_LIVE=')), None) or next('studio' for x in E if x.startswith('GP_STUDIO'))   # (a studio takes a place too: tools/studio.py)
        except (OSError, StopIteration): continue
        if not exe.startswith(R + '/') or 'cityride' not in exe: continue
        d = live + '/done'; now = time.time(); idle = now - os.stat(d).st_mtime if os.path.exists(d) and not os.path.exists(live + '/cmd') else 0
        rss = next((int(l.split()[1]) >> 10 for l in open(f'/proc/{p}/status') if l.startswith('VmRSS')), 0); out.append(dict(pid=int(p), studio=any(x.startswith('GP_STUDIO') for x in E), name=exe[len(R) + 1:].split('/')[0], city=os.path.basename(live), idle=idle, age=now - os.stat(f'/proc/{p}').st_mtime, rss=rss))
    return out
def card():
    g = X.fromstring(subprocess.run(['nvidia-smi', '-q', '-x'], capture_output=True, text=True).stdout).find('gpu'); mb = lambda e: int(e.text.split()[0]) if e is not None and e.text[0].isdigit() else 0
    return mb(g.find('fb_memory_usage/free')), g.find('utilization/gpu_util').text, {int(p.find('pid').text): mb(p.find('used_memory')) for p in g.iter('process_info')}
def status():
    free, use, by = card(); G = games(); m = {l.split(':')[0]: int(l.split()[1]) >> 20 for l in open('/proc/meminfo')}
    for g in sorted(G, key=lambda g: g['name']): print(f"{g['name']:12} {g['city']:14} open {g['age'] / 60:.0f} min, " + (f"unused {g['idle'] / 60:.0f} min" if g['idle'] else 'working') + f", {g['rss'] / 1024:.1f} GB memory, {by.get(g['pid'], 0)} MB graphics")
    print(f"{sum(not g['studio'] for g in G)} of {MAX} games; {sum(g['studio'] for g in G)} studios; load {os.getloadavg()[0]:.0f} of {os.cpu_count()}; memory free {m['MemAvailable']} of {m['MemTotal']} GB; graphics memory free {free} MB, card {use} busy")
BUSY = os.path.exists(R + '/gpu-busy')   # the whole card is lent to something else (evening.sh): no games or studios on this machine
if BUSY and what == 'status': print('the card is lent out, no places here: ' + open(R + '/gpu-busy').read().strip()); status(); sys.exit()
if what == 'status': status(); sys.exit()
STUDIO = any(k.startswith('GP_STUDIO') for k in os.environ); STUDIOS, STUDIO_MB = 2, 1400   # studios (seconds each) have their own line and places, beside the games: they never wait for a city
said = False; t0 = time.time(); lock = open(R + ('/studio.lock' if STUDIO else '/start.lock'), 'w'); mine = sys.argv[6][len(R) + 1:].split('/')[0] if sys.argv[6].startswith(R + '/') else os.environ.get('LIVE_NAME', '')
def say(why):
    global said
    if not said: print(f'waiting for a place: {why} (games unused for {IDLE} min are closed; status shows them)', flush=True); said = True
# the line: one file a caller, named by the time it came. First come, first served, but who has no game open goes before who has one. A caller that has gone away leaves the line
Q = R + ('/line-studio' if STUDIO else '/line'); os.makedirs(Q, exist_ok=True); me = f'{Q}/{time.time_ns()}-{os.getpid()}'; open(me, 'w').write(mine)
import atexit; atexit.register(lambda: os.path.exists(me) and os.remove(me)); FROM = os.getppid()
for sig in (signal.SIGTERM, signal.SIGHUP): signal.signal(sig, lambda *_: sys.exit('stopped'))
def first():
    have = {g['name'] for g in games() if g['studio'] == STUDIO}; L = []
    try: vip = open(R + '/urgent').read().split()   # (names main has put first)
    except OSError: vip = []
    for n in os.listdir(Q):
        try: os.kill(int(n.split('-')[1]), 0); who = open(f'{Q}/{n}').read(); L.append((who not in vip, who in have, int(n.split('-')[0]), n))
        except OSError:
            try: os.remove(f'{Q}/{n}')
            except OSError: pass
    L.sort(); return not L or L[0][-1] == os.path.basename(me)
while True:
    if os.getppid() != FROM: sys.exit('the caller has gone')
    if time.time() - t0 > 5400: sys.exit('no place after 90 min')
    if first():
        try: fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB); break
        except OSError: pass
    say('others came first'); time.sleep(2)
while True:
    if os.getppid() != FROM: sys.exit('the caller has gone')
    try: MAX, NEED = map(int, open(R + '/limits').read().split())   # (the newest numbers, also for who waits already)
    except (OSError, ValueError): pass
    if STUDIO: MAX, NEED = STUDIOS, STUDIO_MB
    if os.path.exists(R + '/gpu-busy'): MAX = 0
    G = [g for g in games() if g['studio'] == STUDIO]; full = len(G) >= MAX; free = card()[0]
    if not full and free >= NEED: break
    old = [g for g in G if g['idle'] > IDLE * 60]
    if old: g = max(old, key=lambda g: g['idle']); print(f"closed {g['name']} {g['city']}, unused for {g['idle'] / 60:.0f} min", flush=True); os.kill(g['pid'], signal.SIGTERM); time.sleep(4); continue
    if time.time() - t0 > 5400: sys.exit('no place after 90 min')
    say(f'{len(G)} games are open' if full else f'only {free} MB of graphics memory free'); time.sleep(5)
os.remove(me); p = subprocess.Popen(sys.argv[6:], close_fds=True); time.sleep(4); fcntl.flock(lock, fcntl.LOCK_UN); sys.exit(p.wait())
"""
def box(what, *cmd, env=''):
    r = subprocess.run(['ssh', '-p', PORTNO, '-o', 'BatchMode=yes', '-o', 'ConnectTimeout=15', '-o', 'ServerAliveInterval=20', '-o', 'ServerAliveCountMax=6', HOST, f'mkdir -p {R}; echo {MAX_GAMES} {NEED_MB} > {R}/limits; export LIVE_NAME={name}; {env} exec python3 - ' + ' '.join(shlex.quote(str(x)) for x in (R, MAX_GAMES, IDLE_MIN, NEED_MB, what, *cmd))], input=BOX, text=True)
    if r.returncode: sys.exit(r.returncode)
def live(args, quiet=False):
    at = [f'--at={opt["city"]}'] if opt.get('city') else []; return ssh(f'{ENV}; export LIVE_BIN={P}/build/traced/run; cd {P} && python3 tools/live.py ' + ' '.join(shlex.quote(x) for x in args + at), quiet)
far_ = bool(RENT and name and os.path.exists(f'{WHERE}/{name}'))
TO = 'ssh -i /scratch/ce/tools/vast_key -o IdentitiesOnly=yes -o BatchMode=yes -o ConnectTimeout=15 -o UserKnownHostsFile=/scratch/ce/tools/vast_known'   # from ml1
def places(far):     # free places there now, those who wait counted, less than 0: that many too many; -99: no answer
    goto(far); r = subprocess.run(['ssh', '-p', PORTNO, '-o', 'BatchMode=yes', '-o', 'ConnectTimeout=8', HOST, f'python3 - {R} {MAX_GAMES} {IDLE_MIN} {NEED_MB} status; ls {R}/line 2>/dev/null | wc -l'], input=BOX, capture_output=True, text=True); L = r.stdout.split('\n')
    if any('lent out' in l for l in L): return -98
    try: g = next(l for l in L if ' games; ' in l); return MAX_GAMES - int(g.split()[0]) - int([l for l in L if l.strip()][-1])
    except (StopIteration, ValueError, IndexError): return -99
def carry():         # ml1's finished build to the rented machine; the program gets ml1's own C library (its system is older)
    goto(False); T = RENT[0]; E_ = f"{TO} -p {RENT[1]}"
    if T: ssh(f'''mkdir -p {POOL}; rsync -a --ignore-existing --include='*.gdshader' --exclude='*' -e "{E_}" {T}:{P}/engine/shaders/variants/ {POOL}/''', check=False)
    ssh(f'''set -e; {E_} {T} mkdir -p {D} {R}/texcache; cd {R}; rsync -a --delete --exclude=/build/live --exclude=CMakeFiles --exclude='*.o' --exclude='*.a' -e "{E_}" {P}/ {T}:{P}/; for l in public data src tools; do rsync -a -e "{E_}" {D}/$l {T}:{D}/; done
rsync -a -e "{E_}" {SH} {T}:{R}/; rsync -a --ignore-existing -e "{E_}" {R}/texcache {T}:{R}/; rsync -a -e "{E_}" {TOOLS}/shdc {T}:{TOOLS}/
{E_} {T} "patchelf --set-interpreter {TOOLS}/lib/ld-linux-x86-64.so.2 --set-rpath {TOOLS}/lib:/usr/lib/x86_64-linux-gnu {P}/build/traced/cityride"''')
if far_ and a[0] not in ('status', 'build', 'start', 'studio', 'list'): goto(True)
if a[0] == 'status':
    box('status')
    if RENT: print('-- rented machine'); goto(True); box('status')
elif a[0] in ('studio', 'list'): import studio_mac; studio_mac.main(globals())
elif a[0] == 'build': send(); build()
elif a[0] == 'start':
    if 'no-build' not in opt: send(); data(a[1]); build()
    here = places(False) if RENT and not opt.get('on') else 1; on = opt.get('on') or ('rent' if here <= 0 and places(True) > here else 'ml1'); goto(False)   # (both full: where fewer wait)
    STOP = f'p=$(cat {P}/build/live/*/pid 2>/dev/null); for i in $p; do case "$(readlink /proc/$i/exe)" in {D}/*) kill $i;; esac; done'   # one game a name, over both machines
    if on == 'rent': ssh(STOP, check=False)
    # (the same folder's other city stays open if it stays on that machine: this line used to close it without a word, 23 December)
    SAME = STOP.replace('live/*/pid', f'live/{a[1]}/pid')
    if far_: goto(True); ssh(SAME if on == 'rent' else STOP, check=False); goto(False); os.remove(f'{WHERE}/{name}')
    if on == 'rent': print('on the rented machine', flush=True); carry(); goto(True); os.makedirs(WHERE, exist_ok=True); open(f'{WHERE}/{name}', 'w').write('rent')
    box('start', 'python3', f'{P}/tools/live.py', *a, *[f'--{k}={v}' for k, v in opt.items() if k in ('size', 'view', 'phone') or k.startswith('q.')], env=f'{ENV}; export LIVE_BIN={P}/build/traced/run; cd {P};')
elif a[0] == 'shaders':
    if opt.get('only'): send()
    else:
        for d in ('shaders', 'engine/shaders'): rsync('-rlpc', '--exclude=/variants', f'{PORT}/{d}/', f'{HOST}:{P}/{d}/')
    live(['shaders'])
elif a[0] in ('shot', 'ride'):   # (ride: from the saddle, live.py)
    from PIL import Image
    import math
    out = live([a[0], 'x', *a[2:], '--parts'] + [f'--{k}={v}' for k, v in opt.items() if k in ('settle', 'arrive')], True).split(); s, pics = out[0], out[1:]
    with tempfile.TemporaryDirectory() as td:
        rsync('-a', f'{HOST}:{os.path.dirname(pics[0])}/[0-9]*.png', td + '/'); ims = [Image.open(f'{td}/{os.path.basename(p)}').convert('RGB') for p in pics]
    w, h = ims[0].size; n = 1 if len(ims) == 1 else 2; sheet = Image.new('RGB', (w * n, h * math.ceil(len(ims) / n)))
    for i, im in enumerate(ims): sheet.paste(im, (i % n * w, i // n * h))
    if 'w' in opt: sheet = sheet.resize((int(opt['w']), int(sheet.height * int(opt['w']) / sheet.width)))
    import lowres; lowres.save(sheet, a[1]); print(f'{a[1]} {len(ims)} views {s} s')
elif a[0] == 'stop': live(a)
elif a[0] == 'clean': ssh(f'for p in {P}/build/live/*/pid; do [ -e $p ] && i=$(cat $p) && case "$(readlink /proc/$i/exe)" in {D}/*) kill $i;; esac; done; sleep 1; rm -rf {D}'); print('removed')
else: live(a + [f'--{k}={v}' for k, v in opt.items() if k in ('n', 'wait')])
