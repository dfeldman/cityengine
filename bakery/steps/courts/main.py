# The courts the bake of the map leaves out (boules, table tennis, skate parks, baseball), off OpenStreetMap.
# A row: lat, lon of the middle; length, width (m); heading (rad, east to north, of the length; baseball: from home plate to second base).
# Copied from runtime/tools/extra-courts.py, which knew the box of each city; here it is a parameter.
import math
import job, osm, places

NAMES = ['boules', 'table-tennis', 'skatepark', 'baseball']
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


box = job.params["box"]
rows, seen = [], set()
for q in osm.features(box, ['nwr/sport=' + ','.join(WHAT)], '-a', 'id'):
    p = q['properties']; what = next((WHAT[s] for s in str(p.get('sport', '')).split(';') if s in WHAT), None)
    if what is None or p.get('building') or p.get('indoor') in ('yes', 'room') or p.get('level') or p.get('leisure') in ('sports_centre', 'sports_hall', 'stadium', 'park') or p.get('shop') or p.get('club') or p.get('covered') == 'yes': continue
    R = ring(q['geometry']); lon, lat = R[0]
    if not (box[0] < lon < box[2] and box[1] < lat < box[3]): continue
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
rows.sort(key=lambda r: (r[5], r[0]))
courts = [{'what': NAMES[r[5]], 'at': [round(r[0], 6), round(r[1], 6)], 'size': [round(r[2], 1), round(r[3], 1)], 'heading': round(r[4], 2)} for r in rows]
note = 'Made by runtime/tools/extra-courts.py from OpenStreetMap (ODbL).'   # (as today, so that the file stays the same)
job.write('courts.json', places.pretty({'_about': note, 'courts': courts}).encode())
