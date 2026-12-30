#!/usr/bin/env python3
"""live.py — photographs from a game that stays open: the city loads once (about a minute), a picture then takes a second or two, and shader edits reload in place.

  python3 runtime/tools/live.py start paris-centre [--size=800x500] [--build=runtime/build/traced] [--view=1] [K=V …]     --view=1: only the tiles next to the place (default 3 round it): far places come quicker. --q.rayBounce=0 and the like go on to the game. K=V: environment (GP_TIME=dusk)
  python3 runtime/tools/live.py shot out.jpg "ll=48.8606,2.3376 bearing=170 dist=60 up=1.7 aim=9" ["…" …]    several views: one sheet. what=USPS_BOX (or POT, PLANT+3, any Kind of geo/furniture_marks.hpp) with ll= near it: the nearest one, camera 3 m in front; x= z= instead of ll=; from=lat,lon instead of bearing/dist
  python3 runtime/tools/live.py ride out.jpg "37.8199,-122.4786 wait=16 power=6 keys=U,V" […]    from the saddle: the place is pasted into the game as a player would, power put on, then a picture (keys: pressed first; no place: goes on from where he is)
  python3 runtime/tools/live.py shaders            bake and swap in what changed under runtime/shaders and runtime/engine/shaders (then: shot)
  python3 runtime/tools/live.py do "env GP_TIME=night" "wait 1" …    raw steps (engine/app/window_script.cpp)
  python3 runtime/tools/live.py stop | log
--at=NAME keeps several games apart (default: the city's name given at start, else the only one open). C++ edits need a build and a new start.
--on=ml1: the same on the Linux box (tools/ml1-live.py)."""
import json, math, os, subprocess, sys, time, signal
if '--on=ml1' in sys.argv: os.execv(sys.executable, [sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'ml1-live.py')] + [x for x in sys.argv[1:] if x != '--on=ml1'])
PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); REPO = os.path.dirname(PORT); LIVE = f'{PORT}/build/live'
a, opt, env = [], {}, {}
for x in sys.argv[1:]:
    if x.startswith('--'): k, _, v = x[2:].partition('='); opt[k] = v
    else: a.append(x)
if not a: sys.exit(__doc__)
def furniture(w, soft=False):
    """USPS_BOX, POT (all of them) or POT+3 -> furn:A-B, the numbers of geo::fine::Kind (geo/furniture_marks.hpp); soft: any other word stays as it is"""
    import re
    t = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../geo/furniture_marks.hpp')).read(); e = re.search(r'enum Kind : int \{(.*?)\}', t, re.S).group(1); K, n = {}, -1
    for x in re.sub(r'//.*', '', e).split(','):
        p = x.split('='); n = n + 1 if len(p) == 1 else sum(K[y.strip()] if y.strip() in K else int(y) for y in p[1].split('+')); K[p[0].strip()] = n
    m = re.fullmatch(r'([A-Z0-9_]+?)(?:\+(\d+))?', w)
    if not m or m.group(1) not in K:
        if soft: return w
        sys.exit(f'no such furniture: {w}; there is ' + ' '.join(sorted(K)))
    k = K[m.group(1)]
    if m.group(2): return f'furn:{k + int(m.group(2))}-{k + int(m.group(2))}'
    return f'furn:{k}-{min(v for v in K.values() if v > k) - 1}'

def folder():
    if 'at' in opt: return f'{LIVE}/{opt["at"]}'
    up = [d for d in (os.listdir(LIVE) if os.path.isdir(LIVE) else []) if alive(f'{LIVE}/{d}')]
    if len(up) != 1: sys.exit(f'open games: {up or "none"}; say --at=NAME')
    return f'{LIVE}/{up[0]}'
def alive(d):
    try: i = int(open(f'{d}/pid').read())
    except Exception: return False
    try: os.waitpid(i, os.WNOHANG)   # (our own child, crashed: it would answer until it is buried)
    except OSError: pass
    try: os.kill(i, 0); return True
    except Exception: return False
def send(d, steps, wait=900):
    if os.path.exists(f'{d}/done'): os.remove(f'{d}/done')
    open(f'{d}/cmd.tmp', 'w').write('\n'.join(steps) + '\n'); os.replace(f'{d}/cmd.tmp', f'{d}/cmd'); t = time.time()
    while not os.path.exists(f'{d}/done'):
        if not alive(d): sys.exit('the game has ended:\n' + tail(d))
        if time.time() - t > wait: sys.exit('no answer:\n' + tail(d))
        time.sleep(0.05)
    return time.time() - t
def tail(d, n=12): return '\n'.join(l[:220] for l in open(f'{d}/log', errors='replace').read().splitlines()[-n:])
def index(city): return json.load(open(f'{REPO}/public/cities/{city}/v3/index.json'))
if a[0] == 'start':
    city = a[1]; d = f'{LIVE}/{opt.get("at", city)}'; os.makedirs(d, exist_ok=True)
    if alive(d): sys.exit('already open')
    for f in ('cmd', 'done'):
        if os.path.exists(f'{d}/{f}'): os.remove(f'{d}/{f}')
    env = dict(os.environ, ENGINE_LIVE=d, **dict(x.split('=', 1) for x in a[2:])); env.setdefault('ENGINE_USER_DIR', d + '/user'); b = os.path.abspath(opt.get('build') or f'{PORT}/build/traced'); json.dump(city, open(f'{d}/city', 'w'))
    p = subprocess.Popen([os.environ.get('LIVE_BIN') or f'{b}/cityride', '--offscreen', '--fresh', f'--city={city}', '--power=0', f'--size={opt.get("size", "800x500")}', *([f'--view={opt["view"]}'] if 'view' in opt else []), *[f'--{k}={opt[k]}' for k in ('traffic', 'crowd') if k in opt], *[f'--{k}={v}' for k, v in opt.items() if k.startswith('q.') or k == 'phone']], env=env, stdout=open(f'{d}/log', 'w'), stderr=subprocess.STDOUT, start_new_session=True); open(f'{d}/pid', 'w').write(str(p.pid))
    t = time.time(); time.sleep(1); send(d, ['until ready=1', 'until idle=1']); print(f'{city} open after {time.time() - t:.0f} s')
elif a[0] == 'stop': d = folder(); os.kill(int(open(f'{d}/pid').read()), signal.SIGTERM); print('closed')
elif a[0] == 'log': print(tail(folder(), int(opt.get('n', 25))))
elif a[0] == 'shaders': d = folder(); s = send(d, ['shaders']); print(f'{s:.0f} s', *[l[:400] for l in open(f'{d}/log', errors='replace').read().splitlines()[-40:] if 'DO shaders' in l or 'FAIL' in l or 'rror' in l][-6:], sep='\n')
elif a[0] == 'go':    # go lat,lon: the rider himself moves there (birds, animals, people and traffic live round him, not round the picture)
    d = folder(); o = index(json.load(open(f'{d}/city')))['origin']; la, lo = map(float, a[1].split(',')); x, z = (lo - o['lon']) * math.radians(1) * 6378137 * math.cos(math.radians(o['lat'])), (la - o['lat']) * math.radians(1) * 6378137
    T = index(json.load(open(f'{d}/city')))['tile']; send(d, ['look off', f'focus {math.floor(x / T)},{math.floor(z / T)}', f'go {x:.1f},{z:.1f}', 'wait 1', 'until ready=1', 'until idle=1', f'wait {opt.get("wait", "6")}']); print(tail(d, 3))
elif a[0] == 'who':   # who "bird_|critter_" 300 [ll=lat,lon]: what is drawn within 300 m of there (or of the last picture)
    d = folder(); n0 = len(open(f'{d}/log', errors='replace').read()); send(d, [f'who {furniture(a[1], True)} {a[2] if len(a) > 2 else 300}', 'wait 0.1']); time.sleep(0.3); print('\n'.join(l for l in open(f'{d}/log', errors='replace').read()[n0:].splitlines() if l.startswith(('WHO', '  '))))
elif a[0] == 'do': send(folder(), a[1:])
elif a[0] in ('shot', 'ride'):
    d = folder(); city = json.load(open(f'{d}/city')); ix = index(city); o = ix['origin']; KX, KZ = math.radians(1) * 6378137 * math.cos(math.radians(o['lat'])), math.radians(1) * 6378137; T = ix.get('tileSize') or ix.get('tile') or 512
    loc = lambda s: (lambda la, lo: ((lo - o['lon']) * KX, (la - o['lat']) * KZ))(*map(float, s.split(','))); steps, pics, last = [], [], None; settle = float(opt.get('settle', 0.6))
    last_xz = 0, 0
    for i, v in enumerate(a[2:] if a[0] == 'ride' else []):
        w = v.split(); q = {'wait': 16, 'power': 6, 'keys': '', **dict(x.split('=', 1) for x in w if '=' in x)}; ll = [x for x in w if '=' not in x]
        steps += ['look off'] + ([f'paste {ll[0]}', 'wait 2', 'until ready=1', 'until idle=1'] if ll else []) + [f'key {k}' for k in q['keys'].split(',') if k] + ['key ='] * (int(q['power']) if ll else 0) + [f'wait {q["wait"]}']; pics.append(f'{d}/{i}.png'); steps += [f'shot {pics[-1]}']
    for i, v in enumerate(a[2:] if a[0] == 'shot' else []):
        g = dict(kv.split('=', 1) for kv in v.split()); q = {'dist': 40, 'up': 1.7, 'aim': 4, 'bearing': 180, 'fov': 60, **({'dist': 3, 'up': 0.8, 'aim': 0, 'bearing': 20} if 'what' in g else {}), **g}
        if 'what' in q: q['who'] = furniture(q.pop('what'))
        if 'll' in q: q['x'], q['z'] = loc(q.pop('ll'))
        if 'from' in q: fx, fz = loc(q.pop('from')); dx, dz = fx - float(q['x']), fz - float(q['z']); q['dist'] = math.hypot(dx, dz); q['bearing'] = math.degrees(math.atan2(dx, dz))
        if 'who' in q and 'x' not in q: q['x'], q['z'] = last_xz
        last_xz = q['x'], q['z']; t = (math.floor(float(q['x']) / T), math.floor(float(q['z']) / T))
        look = f'look ' + ' '.join(f'{k}={x}' if k in ('who', 'nth') else f'{k}={float(x):.3f}' for k, x in q.items()); steps += [look]
        if t != last: steps += [f'focus {t[0]},{t[1]}', 'wait 0.4', 'until idle=1', f'wait {opt.get("arrive", "2")}']; last = t
        if 'who' in q: steps += [look, 'wait 0.2']   # (again: the first look may have caught a far one while the near tiles were still loading)
        pics.append(f'{d}/{i}.png'); steps += [f'wait {settle}'] + (['frames 40'] if sys.platform == 'linux' else []) + [ f'shot {pics[-1]}']
    for p in pics:
        if os.path.exists(p): os.remove(p)
    s = send(d, steps + ['wait 0.05'])
    if 'parts' in opt: print(f'{s:.1f}', *pics); sys.exit()   # the pictures one by one (ml1-live.py puts them together)
    from PIL import Image
    ims = [Image.open(p).convert('RGB') for p in pics]; W, H = ims[0].size; n = 1 if len(ims) == 1 else 2; sh = Image.new('RGB', (W * n, H * math.ceil(len(ims) / n)))
    for i, im in enumerate(ims): sh.paste(im, (i % n * W, i // n * H))
    if 'w' in opt: sh = sh.resize((int(opt['w']), int(sh.height * int(opt['w']) / sh.width)))
    import lowres; lowres.save(sh, a[1]); print(f'{a[1]} {len(ims)} views {s:.1f} s')
else: sys.exit(__doc__)
