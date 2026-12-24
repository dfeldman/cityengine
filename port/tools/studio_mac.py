"""studio_mac.py — the near half of `ml1-live.py studio` and `list` (its far half is tools/studio.py): finds each thing in the cities' lists, sends the job, labels the pictures, compares them.
  studio out.jpg "landmark:cityHall bearing=90 dist=120 up=3 aim=25" "statue:…" "boat:peniche" "person:3" --at=NAME [GP_TIME=day,dusk,night] [--w=1100] [--size=800x500]
    keys: bearing dist up aim fov x z (as in `shot`, heights over the thing's own ground) close=9 (that many metres before a door or window low on the front that looks to the bearing), ground=paving|grass|water  person=0  level=near|mid|far  turn=8 (that many bearings)  city=…
    without dist, up, aim the thing fills the picture.   --keep=NAME keeps the pictures; --against=NAME shows before, after and the difference (times DIFF_GAIN), with a number
    "tile:48.8606,2.3376 bearing=170 dist=60 up=1.7 aim=9 ring=1": the true place, only ring x ring tiles round it (0: one tile), no traffic, crowd or far city; heights over the ground there
    --no-build: what was built last   --on=rent: on the rented machine
  list landmark|statue|boat [word]"""
import difflib, json, os, re, subprocess, sys, tempfile, textwrap, unicodedata
DIFF_GAIN, SEEN = 8, 10          # the difference picture is this much stronger; a pixel counts as changed from this much (of 255)
CITY = {'paris': 'paris-centre', 'san-francisco': 'san-francisco'}
BOATS = 'peniche peniche_b luxemotor workbarge tripboat riverbus sloop ketch sloop_berth ferry motoryacht speedboat cruiser police rowboat kayak fisher tug pusher venue floathome houseboat houseboat_b pontoon balclutha thayer alma hercules eureka obrien pampanito shingled modern ark taj carrier'.split()
plain = lambda s: re.sub(r'[^\w]|_', '', s.lower())
def landmarks(W, region):
    out = []
    def rd(f, depth=0):
        try: L = json.load(open(f'{W}/public/landmarks/{f}'))
        except OSError: return
        for e in L:
            if 'include' in e:
                if depth < 3: rd(e['include'], depth + 1)
            elif 'procedural' in e: out.append(e)
    rd(region + '.json'); return out
def statues(W, region):
    out = []
    for f in (f'{region}-statues.json', f'{region}-statues-img2glb.json'):
        try: out += json.load(open(f'{W}/public/landmarks/{f}'))
        except (OSError, ValueError): pass
    return out
def names(W, kind):     # {plain name: (name, city)}
    out = {}
    if kind == 'boat': return {plain(b): (b, None) for b in BOATS}
    for region, city in CITY.items():
        for e in landmarks(W, region) if kind == 'landmark' else statues(W, region):
            for n in ((e.get('name'), e.get('procedural')) if kind == 'landmark' else (e.get('id'), e.get('name'))):
                if n: out.setdefault(plain(n), (n, city))
    return out
def find(W, kind, name, cache={}):
    if kind in ('person', 'runner', 'rider'): return name or '0', None
    if kind == 'tile': return name, 'paris-centre' if float(name.split(',')[0]) > 45 else 'san-francisco'
    if kind not in ('landmark', 'statue', 'boat'): sys.exit(f'the studio knows landmark: statue: boat: person: runner: rider: tile:, not {kind}:')
    if kind not in cache: cache[kind] = names(W, kind)
    N, w = cache[kind], plain(name)
    if w in N: return N[w]
    near = [N[k][0] for k in N if len(w) > 2 and w in k][:8] or [N[k][0] for k in difflib.get_close_matches(w, N, 8, 0.4)]
    sys.exit(f'no {kind} "{name}"; nearest: ' + ', '.join(near))
def main(g):
    a, opt, W = g['a'], g['opt'], g['W']
    if a[0] == 'list':
        if len(a) < 2 or a[1] not in ('landmark', 'statue', 'boat'): sys.exit('list landmark|statue|boat [word]')
        for n, c in sorted({v for v in names(W, a[1]).values() if len(a) < 3 or plain(a[2]) in plain(v[0])}, key=str): print(f'{n}' + (f'   ({c})' if c else ''))
        return
    g['goto'](False); rent = opt.get('on') == 'rent'
    if rent and not g['RENT']: sys.exit('no rented machine')
    env = dict(x.split('=', 1) for x in a[2:] if re.match(r'[A-Z][A-Z0-9_]*=', x)); hours = env.pop('GP_TIME', 'day').split(','); specs = [x for x in a[2:] if not re.match(r'[A-Z][A-Z0-9_]*=', x)]
    if not specs: sys.exit(__doc__)
    want = []      # (label, city, spec for the engine)
    for s in specs:
        ws = s.split(' '); k = next((i for i, x in enumerate(ws) if '=' in x), len(ws)); kind, _, name = ' '.join(ws[:k]).partition(':'); kv = dict(x.split('=', 1) for x in ws[k:] if x)
        name, city = find(W, kind.lower(), name); city = kv.pop('city', city) or opt.get('city'); turn = int(kv.pop('turn', 1)); b0 = float(kv.get('bearing', 200))
        for t in range(turn):
            if turn > 1: kv['bearing'] = f'{(b0 + 360 * t / turn) % 360:g}'
            want.append([f'{kind.lower()}:{name}', city, dict(kv)])
    for w in want: w[1] = w[1] or next((c for _, c, _ in want if c), 'paris-centre')      # a boat goes with what else is asked
    runs, back = [], []
    for w in want: w.append(int(w[2].pop('ring', 1)) if w[0].startswith('tile:') else None)      # tiles: a run of the ride itself, with that many rings of tiles
    for city, ring in dict.fromkeys((w[1], w[3]) for w in want):
        for h in hours: runs.append(dict(city=city, hour=h, ring=ring, shots=['\t'.join([n, *(f'{k}={v}' for k, v in kv.items())]) for n, c, kv, g_ in want if (c, g_) == (city, ring)]))
    for n, c, kv, ring in want:
        for h in hours: r = next(i for i, x in enumerate(runs) if (x['city'], x['ring'], x['hour']) == (c, ring, h)); back.append((n, kv if ring in (None, 1) else dict(kv, ring=ring), h, r, sum(1 for b in back if b[3] == r)))
    if 'no-build' not in opt:
        g['send'](); g['rsync']('-aL', f'{W}/public/landmarks', f"{g['HOST']}:{g['SH']}/public/"); g['build']()
    if rent: g['carry'](); g['goto'](True)      # (the finished build, as `start` does)
    job = dict(bin=f"{g['P']}/build/traced/run", dir=f"{g['P']}/build/live/studio", size=opt.get('size', '800x500'), env=env, runs=runs, frames=int(opt.get('frames', 0)))
    r = subprocess.run(['ssh', '-p', g['PORTNO'], '-o', 'BatchMode=yes', '-o', 'ConnectTimeout=15', '-o', 'ServerAliveInterval=20', g['HOST'], f"{g['ENV']}; cd {g['P']} && exec python3 tools/studio.py"], input=json.dumps(job), stdout=subprocess.PIPE, text=True)
    if r.returncode or not r.stdout.strip(): sys.exit(f'studio: no answer ({r.returncode})')
    res = json.loads(r.stdout.splitlines()[-1]); bad = False
    for x, run in zip(res['runs'], runs):
        print(f"{run['city']} {run['hour']}: {len(x['shots'])} of {len(run['shots'])} pictures in {x['s']} s, {x['ram'] / 1024:.1f} GB memory, {x['gpu']} MB graphics")
        for l in x['said']:
            if 'ERROR' in l or 'CRASH' in l: print('  ' + l); bad = True
        slow = [l for l in x['said'] if ' to compile; ' in l]
        if slow: print('  the driver compiled:', slow[-1].split('compile; ')[1], '(new to its cache; the next run is quick)')
        if x['code']: print('  ended with', x['code'], *x['tail'], sep='\n  '); bad = True
    from PIL import Image, ImageChops, ImageDraw
    keep, was = opt.get('keep'), opt.get('against'); store = lambda n: f"{g['PORT']}/build/live/studio-kept/{n}"; rows = []
    with tempfile.TemporaryDirectory() as td:
        for i, x in enumerate(res['runs']): g['rsync']('-a', '--include=*.png', '--exclude=*', f"{g['HOST']}:{x['dir']}/", f'{td}/{i}/')
        for n, kv, h, ri, k in back:
            st = res['runs'][ri]['shots'].get(str(k)); f = f'{td}/{ri}/{k}.png'
            if st is None or 'failed=1' in st or not os.path.exists(f): continue
            im = Image.open(f).convert('RGB'); q = dict(p.split('=') for p in st.split() if '=' in p); tag = re.sub(r'[^\w=.-]+', '_', ' '.join([n, *(f'{a}={b}' for a, b in kv.items()), h]))
            text = f"{n}  {' '.join(f'{a}={b}' for a, b in kv.items())}  {h}   " + (f"{int(q['own']):,} tri, " if int(q.get('own', 0)) else '') + (f"drawn {int(q['prims']):,} in {q['draws']}" if 'prims' in q else ''); ims = [im]
            if keep: os.makedirs(store(keep), exist_ok=True); im.save(f'{store(keep)}/{tag}.png')
            if was:
                p = f'{store(was)}/{tag}.png'
                if not os.path.exists(p): print(f'  nothing kept in "{was}" for {tag}'); bad = True
                else:
                    old = Image.open(p).convert('RGB'); d = ImageChops.difference(old, im) if old.size == im.size else Image.new('RGB', im.size, (255, 0, 255)); hist = d.convert('L').histogram(); N = im.size[0] * im.size[1]
                    mean, more = sum(v * c for v, c in enumerate(hist)) / N, sum(hist[SEEN:]) / N * 100; ims = [old, im, d.point(lambda v: min(255, v * DIFF_GAIN))]; text += f'   changed {more:.2f}% of pixels, mean {mean:.2f}/255'; print(f'  {n} {h}: changed {more:.2f}% of pixels, mean {mean:.2f} of 255')
            rows.append((ims, text))
    if not rows: sys.exit('no picture')
    w, h = rows[0][0][0].size; bar = 34; cols = 1 if was or len(rows) == 1 else 2 if len(rows) < 7 else 4; wide = max(len(r[0]) for r in rows) if was else cols; n = len(rows) if was else -(-len(rows) // cols); W_ = int(opt.get('w', 1100)); k = W_ / (w * wide); cw, ch = int(w * k), int(h * k)
    sheet = Image.new('RGB', (cw * wide, (ch + bar) * n), (24, 24, 24)); dr = ImageDraw.Draw(sheet)
    for i, (ims, text) in enumerate(rows):
        x, y = (0, i) if was else (i % cols, i // cols)
        for j, im in enumerate(ims): sheet.paste(im.resize((cw, ch), Image.LANCZOS), ((x + j) * cw, y * (ch + bar)))
        dr.text((x * cw + 4, y * (ch + bar) + ch + 5), '\n'.join(textwrap.wrap(unicodedata.normalize('NFKD', text).encode('ascii', 'ignore').decode(), int(cw * (wide if was else 1) / 6.2))[:2]), fill=(235, 235, 235))
    import lowres; lowres.save(sheet, a[1]); print(f"{a[1]} {len(rows)} pictures, {res['s']} s there"); sys.exit(1 if bad else 0)
