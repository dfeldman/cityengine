#!/usr/bin/env python3
"""extra-courts.py FR.geojson SF.geojson > geo/extra_courts_data.hpp
The courts the bake leaves out (boules, table tennis, skate parks, baseball), off OpenStreetMap (ODbL):
  osmium tags-filter CITY.osm.pbf 'nwr/sport=boules,table_tennis,skateboard,petanque,baseball' -o x.pbf; osmium export x.pbf -a id -o x.geojson
A row: lat, lon of the middle, length, width (m), heading (rad, east to north, of the length; baseball: from home plate to second base), what."""
import json, math, sys
BOX = [('PARIS', (2.215, 48.785, 2.445, 48.936)), ('BAY', (-122.54, 37.70, -122.35, 37.88))]
WHAT = {'boules': 0, 'petanque': 0, 'table_tennis': 1, 'skateboard': 2, 'baseball': 3}
def ring(g):
    c = g['coordinates']
    return c[0][0] if g['type'] == 'MultiPolygon' else c[0] if g['type'] == 'Polygon' else c if g['type'] == 'LineString' else [c]
def rect(P):   # the least rectangle round the points
    best = None
    for i in range(len(P)):
        a, b = P[i - 1], P[i]; l = math.dist(a, b)
        if l < .3: continue
        c, s = (b[0] - a[0]) / l, (b[1] - a[1]) / l; u = [p[0] * c + p[1] * s for p in P]; v = [-p[0] * s + p[1] * c for p in P]
        w, h = max(u) - min(u), max(v) - min(v)
        if best is None or w * h < best[0]: m, n = (max(u) + min(u)) / 2, (max(v) + min(v)) / 2; best = (w * h, w, h, m * c - n * s, m * s + n * c, math.atan2(s, c))
    if not best: return None
    _, w, h, x, y, a = best
    return (x, y, w, h, a) if w >= h else (x, y, h, w, a + math.pi / 2)
def diamond(P):   # home plate: the squarest corner with the longest sides
    if math.dist(P[0], P[-1]) < .1: P = P[:-1]
    # drop points on straight runs
    Q = [p for i, p in enumerate(P) if abs((p[0] - P[i - 1][0]) * (P[(i + 1) % len(P)][1] - p[1]) - (p[1] - P[i - 1][1]) * (P[(i + 1) % len(P)][0] - p[0])) > .06 * max(1e-6, math.dist(p, P[i - 1]) * math.dist(p, P[(i + 1) % len(P)]))]
    best = None
    for i, p in enumerate(Q):
        a, b = Q[i - 1], Q[(i + 1) % len(Q)]; la, lb = math.dist(p, a), math.dist(p, b)
        if min(la, lb) < 12: continue
        ua, ub = ((a[0] - p[0]) / la, (a[1] - p[1]) / la), ((b[0] - p[0]) / lb, (b[1] - p[1]) / lb); cs = abs(ua[0] * ub[0] + ua[1] * ub[1])
        if cs > .35: continue
        d = (ua[0] + ub[0], ua[1] + ub[1]); score = min(la, lb, 90) * (1 - cs)
        far = max((q[0] - p[0]) * d[0] / math.hypot(*d) + (q[1] - p[1]) * d[1] / math.hypot(*d) for q in Q)
        if best is None or score > best[0]: best = (score, p, math.atan2(d[1], d[0]), min(la, lb), far)
    if not best: return None
    _, p, a, side, far = best; base = max(16., min(27.4, side * .32)); L = max(base * 1.8, min(far, base * 3.2))
    return p[0] + math.cos(a) * L / 2, p[1] + math.sin(a) * L / 2, L, base, a
print('#pragma once\n// extra_courts_data.hpp -- made by tools/extra-courts.py from OpenStreetMap (ODbL). Rows: lat, lon, length, width, heading, what (0 boules, 1 table tennis, 2 skate park, 3 baseball: width = base path)\nnamespace geo::extra_courts {\nstruct Row { double lat, lon; float len, wid, heading; int what; };')
for f, (name, b) in zip(sys.argv[1:3], BOX):
    rows, seen = [], set()
    for q in json.load(open(f))['features']:
        p = q['properties']; what = next((WHAT[s] for s in str(p.get('sport', '')).split(';') if s in WHAT), None)
        if what is None or p.get('building') or p.get('indoor') in ('yes', 'room') or p.get('level') or p.get('leisure') in ('sports_centre', 'sports_hall', 'stadium', 'park') or p.get('shop') or p.get('club') or p.get('covered') == 'yes': continue
        R = ring(q['geometry']); lon, lat = R[0]
        if not (b[0] < lon < b[2] and b[1] < lat < b[3]): continue
        k = 111320 * math.cos(math.radians(lat)); P = [((x - lon) * k, (y - lat) * 111320) for x, y in R]
        if len(P) < 4: r = (0, 0, {0: 12, 1: 2.74, 2: 18, 3: 0}[what], {0: 4, 1: 1.525, 2: 10, 3: 0}[what], (lat * 1e5 % 7) * .45)
        else: r = diamond(P) if what == 3 else rect(P)
        if not r or r[2] < 1: continue
        x, y, L, W, a = r
        if what == 1:
            n = 1 if len(P) < 4 or L < 6 else 2 if L < 14 else 3   # an area with tables: a few of them
            at = [(x + math.cos(a) * (i - (n - 1) / 2) * L / n, y + math.sin(a) * (i - (n - 1) / 2) * L / n) for i in range(n)]; a += math.pi / 2 if n > 1 else 0; L, W = 2.74, 1.525
        else:
            at = [(x, y)]
            if what == 0: L, W = min(L, 34), min(W, 18)
            if what == 0 and (L < 5 or W < 1.5): continue
            if what == 2:
                L, W = min(L, 40), min(W, 24)
                if L < 9 or W < 5: continue
        for x, y in at:
            key = (round((lat + y / 111320) * 3e4), round((lon + x / k) * 2e4), what)
            if key in seen: continue
            seen.add(key); rows.append((lat + y / 111320, lon + x / k, L, W, math.remainder(a, 2 * math.pi), what))
    rows.sort(key=lambda r: (r[5], r[0])); print(f'inline const Row {name}[] = {{'); line = '  '
    for r in rows:
        t = '{%.6f, %.6f, %.1ff, %.1ff, %.2ff, %d}, ' % r
        if len(line) + len(t) > 180: print(line); line = '  '
        line += t
    print(line + '\n};'); print(name, len(rows), [sum(r[5] == w for r in rows) for w in range(4)], file=sys.stderr)
print('}  // namespace geo::extra_courts')
