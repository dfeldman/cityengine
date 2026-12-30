#!/usr/bin/env python3
"""yardstick.py — cameras from the rider's seat in the ordinary streets everyone is measured by (HELPERS.md), as view strings for tools/live.py shot.
  python3 runtime/tools/yardstick.py paris-centre|san-francisco [side]     side: turned towards the house fronts, close; else down the street"""
import json, math, os, sys
W = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); city = sys.argv[1]; D = f'{W}/public/cities/{city}/v3/'; ix = json.load(open(D + 'index.json')); o, T = ix['origin'], ix['tile']; KX, KZ = math.radians(1) * 6378137 * math.cos(math.radians(o['lat'])), math.radians(1) * 6378137; names = ix['dict'].get('names') or ix['dict'].get('strings') or ix['dict']
P = {'paris-centre': [('Rue des Martyrs', 48.8795, 2.3398), ('Rue Mouffetard', 48.8425, 2.3497), ('Rue de Buci', 48.8536, 2.3376), ('Boulevard Saint-Germain', 48.8525, 2.3385), ('Rue des Rosiers', 48.8572, 2.3590), ('Quai de la Tournelle', 48.8503, 2.3545)],
     'san-francisco': [('Valencia Street', 37.7600, -122.4214), ('Haight Street', 37.7700, -122.4460), ('Page Street', 37.7725, -122.4380), ('Columbus Avenue', 37.7985, -122.4075)]}[city]
def name(i):
    if isinstance(i, str): return i
    try: return names[i]
    except Exception: return None
for n, la, lo in P:
    x, z = (lo - o['lon']) * KX, (la - o['lat']) * KZ; best = None
    for i in range(-1, 2):
        for j in range(-1, 2):
            tx, ty = math.floor(x / T) + i, math.floor(z / T) + j
            try: t = json.load(open(f'{D}{tx}_{ty}.json'))
            except OSError as e: print("#", e, file=sys.stderr); continue
            nd = t['nodes']
            for w in t['ways']:
                if w.get('name') is None or name(w['name']) != n: continue
                q = [((nd[k * 3] if isinstance(nd[0], (int, float)) else nd[k][0]) / 100 + tx * T, (nd[k * 3 + 1] if isinstance(nd[0], (int, float)) else nd[k][1]) / 100 + ty * T) for k in w['nodes']]
                for k in range(len(q)):
                    a, b = q[max(0, k - 3)], q[min(len(q) - 1, k + 3)]
                    if math.dist(a, b) < 5: continue
                    m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2); d = math.dist(m, (x, z))
                    if best is None or d < best[0]: best = (d, m, math.degrees(math.atan2(b[0] - a[0], b[1] - a[1])), w.get('width', 600) / 100)
    if not best: print('#', n, 'not found', file=sys.stderr); continue
    d, m, br, wd = best; s = 'side' in sys.argv; B = math.radians(br); e = m if not s else (m[0] + math.cos(B) * (wd / 2 + 3) + math.sin(B) * 5, m[1] - math.sin(B) * (wd / 2 + 3) + math.cos(B) * 5)
    dist = 14 if not s else math.dist(m, e); bear = (br + 180) % 360 if not s else math.degrees(math.atan2(m[0] - e[0], m[1] - e[1])) % 360
    print(f'x={e[0]:.1f} z={e[1]:.1f} bearing={bear:.0f} dist={dist:.1f} up=1.6 aim={2.2 if s else 2.6}')
    print(f'# {n}: {d:.0f} m off, {wd} m wide', file=sys.stderr)
