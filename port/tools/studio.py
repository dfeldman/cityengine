#!/usr/bin/env python3
"""studio.py — runs on ml1 for `ml1-live.py studio`: one game a city and hour, at the same time, each with a list of things to photograph (GP_STUDIO=1, godot/src/studio_port.cpp), and closes them.
Reads a JSON job on stdin: {bin, dir, size, env, runs: [{city, hour, shots: [spec, …]}]}; prints one JSON line with what every shot's state line said. A studio takes a place like any game of ml1-live.py (and closes
a game unused for IDLE_MIN if there is none), and one folder has at most MINE of them at once."""
import fcntl, json, os, re, shutil, signal, subprocess, sys, time, xml.etree.ElementTree as X
NEED_MB, MINE, IDLE_MIN, FRAMES, LONGEST_S = 700, 2, 4, 160, 480     # graphics memory free for one more; studios at once of one folder; a game unused for so long gives its place; pictures the light gathers over (the eye and the bounced light move a little a picture); the longest a run may take
job = json.load(sys.stdin); R = '/scratch/ce/game'
base = job['dir']; job['dir'] += f'/{int(time.time())}-{os.getpid()}'      # a folder a call: two calls of one helper at once wrote over each other's pictures
for x in os.listdir(base) if os.path.isdir(base) else []:
    if time.time() - os.stat(f'{base}/{x}').st_mtime > 3600: shutil.rmtree(f'{base}/{x}', ignore_errors=True)
def free(): return int(X.fromstring(subprocess.run(['nvidia-smi', '-q', '-x'], capture_output=True, text=True).stdout).find('gpu/fb_memory_usage/free').text.split()[0])
def used(pid):
    for p in X.fromstring(subprocess.run(['nvidia-smi', '-q', '-x'], capture_output=True, text=True).stdout).find('gpu').iter('process_info'):
        if p.find('pid').text == str(pid): return int(p.find('used_memory').text.split()[0])
    return 0
def open_now():      # every game of every folder: (folder, is a studio, pid, unused for s)
    out = []
    for p in filter(str.isdigit, os.listdir('/proc')):
        try: exe = os.readlink(f'/proc/{p}/exe'); E = open(f'/proc/{p}/environ', errors='replace').read().split('\0')
        except OSError: continue
        if not exe.startswith(R + '/') or 'cityride' not in exe: continue
        live = next((x[12:] for x in E if x.startswith('ENGINE_LIVE=')), None); st = any(x.startswith('GP_STUDIO') for x in E)
        if live is None and not st: continue
        d = f'{live}/done'; idle = time.time() - os.stat(d).st_mtime if live and os.path.exists(d) and not os.path.exists(f'{live}/cmd') else 0
        out.append((exe[len(R) + 1:].split('/')[0], live is None, int(p), idle))
    return out
def place(mb):
    try: most = int(open(R + '/limits').read().split()[0])
    except (OSError, ValueError, IndexError): most = 6
    G = open_now(); me = job['bin'][len(R) + 1:].split('/')[0]
    if sum(g[1] and g[0] == me for g in G) >= MINE: return False
    if len(G) < most and free() >= mb: return True
    old = max(G, key=lambda g: g[3], default=None)
    if old and old[3] > IDLE_MIN * 60: print(f'closed {old[0]}, unused for {old[3] / 60:.0f} min', file=sys.stderr, flush=True); os.kill(old[2], signal.SIGTERM); time.sleep(4)
    return False
CLOCK = 100      # the game's clock stands at this second for every picture
TILE_MB, TILE_ENV = 1100, dict(GP_STUDIO_TILE='1', GP_FARMASS='0', GP_NOBIRDS='1', GP_NOTRAMS='1')      # tile: the ride itself with only the tiles asked for, nobody about, no far city
def tile_steps(run, d):
    import math
    ix = json.load(open(f"{os.path.dirname(os.path.dirname(job['bin']))}/../../public/cities/{run['city']}/v3/index.json")); o, T = ix['origin'], ix.get('tileSize') or ix.get('tile'); K = math.radians(1) * 6378137; steps, last = [], None
    for k, s in enumerate(run['shots']):
        at, *kv = s.split('\t'); la, lo = map(float, at.split(':')[1].split(',')); q = dict(dist=60, up=1.7, aim=6, bearing=200, fov=60); q.update(x=(lo - o['lon']) * K * math.cos(math.radians(o['lat'])), z=(la - o['lat']) * K); q.update(p.split('=') for p in kv)
        if k == 0: run['start'] = f"{float(q['x']):.1f},{float(q['z']):.1f}"      # the ride begins on the nearest street, so no other place is loaded first
        steps.append('0:look ' + ' '.join(f'{a}={float(b):.3f}' for a, b in q.items())); t = math.floor(float(q['x']) / T), math.floor(float(q['z']) / T)
        if t != last: steps += [f'0:focus {t[0]},{t[1]}', '0:frames 8', '0:until idle=1']; last = t
        steps += [f"0:frames {job.get('frames') or FRAMES}", f'0:shot {d}/{k}.png']
    k = len(steps) - 1 - next(i for i, x in enumerate(reversed(steps)) if x.startswith('0:until')); steps.insert(k + 1, f'0:clock {CLOCK}')      # (tiles still come while the clock runs: so it stands from the last place on)
    return steps
procs = []
def bye(*_):
    for r in procs:
        if r['p'].poll() is None: r['p'].terminate()
    sys.exit(1)
for s in (signal.SIGTERM, signal.SIGHUP, signal.SIGINT): signal.signal(s, bye)
t0 = time.time(); waiting = list(enumerate(job['runs'])); out = [None] * len(waiting); said = False
while waiting or any(r['p'].poll() is None for r in procs):
    if waiting:
        with open(R + '/studio.lock', 'w') as l:
            fcntl.flock(l, fcntl.LOCK_EX)
            if place(NEED_MB if waiting[0][1].get('ring') is None else TILE_MB):
                i, run = waiting.pop(0); d = f"{job['dir']}/{i}"; os.makedirs(d, exist_ok=True); steps = []; ring = run.get('ring')
                if ring is not None: steps = tile_steps(run, d)
                else:
                    for k, s in enumerate(run['shots']): steps += [f'0:studio {s}', '0:until idle=1', f'0:clock {CLOCK}', f'0:frames {job.get("frames") or FRAMES}', f'0:shot {d}/{k}.png']
                env = dict(os.environ, **job['env'], **(dict(GP_STUDIO='1') if ring is None else dict(TILE_ENV, GP_START_XZ=run['start'])), ENGINE_DO=';'.join(steps + ['0:frames 2', '0:end']), ENGINE_USER_DIR=d + '/user'); env.pop('ENGINE_LIVE', None)
                if run['hour'] != 'day': env['GP_TIME'] = run['hour']
                p = subprocess.Popen([job['bin'], '--offscreen', '--fresh', f"--city={run['city']}", '--power=0', f"--size={job['size']}", '--traffic=0', '--crowd=0', *([] if ring is None else [f'--view={ring}'])], env=env, stdout=open(d + '/log', 'w'), stderr=subprocess.STDOUT)
                procs.append(dict(p=p, i=i, d=d, t=time.time(), gpu=0, ram=0)); time.sleep(0.6)     # (its memory shows before the next one asks)
            elif not said: said = True; print(f'waiting for a place: {len(open_now())} games open, {free()} MB of graphics memory free', file=sys.stderr, flush=True)
    for r in procs:
        if r['p'].poll() is None:
            if time.time() - r['t'] > LONGEST_S: r['p'].kill()
            try: r['ram'] = max(r['ram'], next(int(l.split()[1]) >> 10 for l in open(f"/proc/{r['p'].pid}/status") if l.startswith('VmRSS')))
            except (OSError, StopIteration): pass
            r['gpu'] = max(r['gpu'], used(r['p'].pid))
        elif 'end' not in r: r['end'] = time.time()
    time.sleep(0.1 if not waiting else 0.5)
for r in procs:
    log = open(r['d'] + '/log', errors='replace').read(); shots = {}
    for m in re.finditer(r'^DO [\d.]+ shot (\S+)/(\d+)\.png \| (.*)$', log, re.M): shots[int(m[2])] = m[3]
    out[r['i']] = dict(dir=r['d'], shots=shots, code=r['p'].returncode, s=round(r.get('end', time.time()) - r['t'], 1), gpu=r['gpu'], ram=r['ram'], said=[l for l in log.splitlines() if l.startswith(('STUDIO', 'CRASH'))], tail=log.splitlines()[-12:] if r['p'].returncode else [])
print(json.dumps(dict(runs=out, s=round(time.time() - t0, 1))))
