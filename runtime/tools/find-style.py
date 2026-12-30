#!/usr/bin/env python3
"""find-style.py — a camera on the nearest big enough house of a facade style: python3 runtime/tools/find-style.py CITY lat,lon style [style …]   prints view strings for tools/live.py shot"""
import json, math, os, sys
W = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); city, ll = sys.argv[1:3]; D = f'{W}/public/cities/{city}/v3/'; ix = json.load(open(D + 'index.json')); o, T, S = ix['origin'], ix['tile'], ix['dict']['styles']; la, lo = map(float, ll.split(','))
x, z = (lo - o['lon']) * math.radians(1) * 6378137 * math.cos(math.radians(o['lat'])), (la - o['lat']) * math.radians(1) * 6378137; want = {s: (1e9, None) for s in sys.argv[3:]}
for i in range(-6, 7):
    for j in range(-6, 7):
        tx, ty = math.floor(x / T) + i, math.floor(z / T) + j
        try: t = json.load(open(f'{D}{tx}_{ty}.json'))
        except OSError: continue
        n = t['nodes']; at = lambda k: (n[k * 3] / 100 + tx * T, n[k * 3 + 1] / 100 + ty * T); road = [at(k) for w in t['ways'] if w.get('role') == 'street' for k in w['nodes']]
        for b in t['buildings']:
            s = S[b['style']] if isinstance(b.get('style'), int) else None
            if s not in want or not road: continue
            c = (b['cx'] / 100 + tx * T, b['cy'] / 100 + ty * T); r = min(road, key=lambda q: math.dist(q, c)); d = math.dist(c, (x, z))
            if 7 < math.dist(r, c) < 22 and d < want[s][0]: want[s] = (d, f'x={c[0]:.1f} z={c[1]:.1f} bearing={math.degrees(math.atan2(r[0] - c[0], r[1] - c[1])) % 360:.0f} dist={math.dist(r, c):.1f} up=1.6 aim=3')
for s, (d, v) in want.items(): print(v or f'# no {s}'); print(f'# {s} {d:.0f} m', file=sys.stderr)
