#!/usr/bin/env python3
"""look.py — build the game and photograph a place: the quick way to see a changed building, road or terrain (the C++ game's look-at.ts / shoot-landmark.sh).

  python3 runtime/tools/look.py --city=paris-centre --name="Tour Eiffel"                 four sides of a landmark on one sheet
  python3 runtime/tools/look.py --city=san-francisco --ll=37.8024,-122.4058 --bearing=90 --dist=60 --up=20
  python3 runtime/tools/look.py --city=san-francisco --at=-1200,450 --view="bearing=0 dist=40" --view="from=-1230,470 up=1.7 aim=6"

A place: --name (part of a landmark's name), --ll=lat,lon, or --at=x,z (metres in the city). A view: bearing (the side it is seen from, 90 = from the east), dist, up (over the ground
there), aim (over the ground looked at), fov, or from=x,z instead of bearing and dist; also x=, z= to look at another point (within some 300 m: the tiles come round the first).
--res=tiny|low|med|hi (low), --out=FILE.jpg, --settle=S (3: landmarks and statues after the tiles), --time=noon|dusk…, --no-build, --build=DIR (runtime/build/engine-look; made on first use), --env=K=V.
Code and landmark JSON are read as they are on disk; a changed road or terrain needs its bake first."""
import json, math, os, re, subprocess, sys, tempfile, time
from PIL import Image
PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); REPO = os.path.dirname(PORT)
RES = {'tiny': (240, 150), 'low': (480, 300), 'med': (800, 500), 'hi': (1600, 1000)}; WAIT_S = int(os.environ.get("LOOK_WAIT", 240))
opt, views, env = {}, [], dict(os.environ)
for a in sys.argv[1:]:
    k, _, v = a.lstrip('-').partition('=')
    if k == 'view': views.append(v)
    elif k == 'env': env.update([v.split('=', 1)])
    elif k in ('help', 'h'): sys.exit(print(__doc__))
    else: opt[k] = v
city = opt.get('city', 'san-francisco'); index = json.load(open(f'{REPO}/public/cities/{city}/v3/index.json')); o = index['origin']
KX, KZ = math.radians(1) * 6378137 * math.cos(math.radians(o['lat'])), math.radians(1) * 6378137   # src/city/geo.ts
local = lambda lat, lon: ((lon - o['lon']) * KX, (lat - o['lat']) * KZ)
def find(name):
    region = index.get('region') or ('paris' if city.startswith('paris') else 'san-francisco'); base = f'{REPO}/public/landmarks'; files = [f'{base}/{region}.json', f'{base}/{region}-statues.json']
    if os.path.isdir(f'{base}/{region}'): files += [f'{base}/{region}/{f}' for f in sorted(os.listdir(f'{base}/{region}')) if f.endswith('.json')]
    where = json.load(open(f'{base}/{region}.where.json'))['at'] if os.path.exists(f'{base}/{region}.where.json') else {}; got = []
    for f in files:
        d = json.load(open(f)) if os.path.exists(f) else []; d = d if isinstance(d, list) else d.get('landmarks', [])
        for e in d:
            if not isinstance(e, dict) or name.lower() not in e.get('name', '').lower(): continue
            ids = [str(v) for v in e.values() if isinstance(v, str)] + [f'way/{e.get("way")}', f'relation/{e.get("relation")}', f'node/{e.get("node")}']; p = next((where[i] for i in ids if i in where), None)
            if p is None and 'lat' in e: p = [e['lat'], e['lon']]
            if p is None and e.get('within'): p = [sum(q[i] for q in e['within']) / len(e['within']) for i in (0, 1)]
            if p: got.append((len(e['name']), e['name'], p, e.get('height') or 0))
    if not got: sys.exit(f'no landmark called "{name}" with a known place in {region}')
    got.sort(key=lambda g: g[0]); print('looking at', got[0][1], *(['(also: ' + ', '.join(g[1] for g in got[1:6]) + ')'] if len(got) > 1 else [])); return local(*got[0][2]), got[0][3]
tall = 0
if 'name' in opt: at, tall = find(opt['name'])
elif 'll' in opt: at = local(*map(float, opt['ll'].split(',')))
elif 'at' in opt: at = tuple(map(float, opt['at'].split(',')))
else: sys.exit(__doc__)
size = max(12.0, float(tall or 15)); given = {k: opt[k] for k in ('bearing', 'dist', 'up', 'aim', 'fov', 'from') if k in opt}
if not views: views = [''] if 'bearing' in given or 'from' in given else [f'bearing={b}' for b in (180, 90, 0, 270)]
def spec(v):
    d = {'x': at[0], 'z': at[1], 'dist': size * 2.2, 'up': size * 0.8, 'aim': size * 0.4, 'bearing': 180, 'fov': 50, **given, **dict(kv.split('=', 1) for kv in v.split())}
    if 'from' in d: fx, fz = map(float, d.pop('from').split(',')); dx, dz = fx - float(d['x']), fz - float(d['z']); d['dist'] = math.hypot(dx, dz); d['bearing'] = math.degrees(math.atan2(dx, dz))
    return ' '.join(f'{k}={float(x):.3f}' for k, x in d.items())
build = opt.get('build') or f'{PORT}/build/engine-look'
if 'no-build' not in opt:
    t = time.time()
    subprocess.run(   # (always: a new source file is found only by configuring)
        ['cmake', '-S', f'{PORT}/engine', '-B', build, *([] if os.path.exists(f'{build}/CMakeCache.txt') else ['-DCMAKE_BUILD_TYPE=Release'])], check=True, stdout=subprocess.DEVNULL)
    r = subprocess.run(['cmake', '--build', build, '-j', opt.get('j', '4')], capture_output=True, text=True)
    if r.returncode: sys.exit('\n'.join([l for l in (r.stdout + r.stderr).splitlines() if 'error' in l][:12]) or r.stderr[-800:])
    print(f'built in {time.time() - t:.0f} s')
W, H = RES[opt.get('res', 'low')]; tmp = tempfile.mkdtemp(prefix='look-'); do, t = [f'{i}:until idle=1' for i in (0, 2, 4, 6)], 6 + float(opt.get('settle', 3)); shots = []
for i, v in enumerate(views): shots.append(f'{tmp}/{i}.png'); do += [f'{t - 0.4 if i == 0 else t:.1f}:look {spec(v)}', f'{t + 0.4:.1f}:shot {shots[-1]}']; t += 0.8
do.append(f'{t:.1f}:end'); env.update(ENGINE_DO=';'.join(do), GP_START_XZ=f'{at[0]:.1f},{at[1]:.1f}'); env.pop('ENGINE_USER_DIR', None)
if 'time' in opt: env['GP_TIME'] = opt['time']
t0 = time.time()
if not os.path.exists(f'{build}/cityride'): sys.exit(f'no game in {build}: leave out --no-build')
try: r = subprocess.run([f'{build}/cityride', '--offscreen', '--fresh', f'--city={city}', '--power=0', f'--size={W}x{H}'], env=env, capture_output=True, text=True, timeout=WAIT_S)
except subprocess.TimeoutExpired: sys.exit(f'the game did not finish in {WAIT_S} s')
log = r.stdout + r.stderr; open(f'{tmp}/log.txt', 'w').write(log)
for l in log.splitlines():
    if re.search(r'NEVER|FAILED|cannot read|rror:|not built|exception', l): print(l[:200])
pics = [Image.open(s).convert('RGB') for s in shots if os.path.exists(s)]
if not pics: sys.exit(f'no picture; the log: {tmp}/log.txt')
n = 1 if len(pics) == 1 else 2; sheet = Image.new('RGB', (W * n, H * math.ceil(len(pics) / n)))
for i, p in enumerate(pics): sheet.paste(p.resize((W, H)), (i % n * W, i // n * H))
out = opt.get('out') or f'{tmp}/look.jpg'; sheet.save(out, quality=88); print(f'{out}  ({len(pics)} views, {time.time() - t0:.0f} s; log {tmp}/log.txt)')
