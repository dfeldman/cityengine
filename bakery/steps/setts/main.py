# Which squares and courts are laid in setts, off OpenStreetMap: the bake of the map keeps them only as "paved".
# The kinds: runtime/shaders/setts.gdshaderinc. Copied from runtime/tools/setts-data.py; the box and the squares known by name are parameters.
import math, zlib
import job, osm, places

p = job.params
SETT = {'sett', 'cobblestone', 'unhewn_cobblestone', 'cobblestone:flattened'}
LEAST, TOL = 60, 0.7   # m2; metres
KX, KZ = 111319.49 * math.cos(math.radians(p['lat'])), 111319.49


def dp(p):   # fewer points, none further off than TOL
    if len(p) < 3: return p
    a, b = p[0], p[-1]; L = math.dist(a, b); d = [abs((q[0]-a[0])*(b[1]-a[1])-(q[1]-a[1])*(b[0]-a[0]))/L if L > 1e-6 else math.dist(a, q) for q in p[1:-1]]; m = max(d); i = d.index(m)+1
    return [a, b] if m < TOL else dp(p[:i+1])[:-1] + dp(p[i:])


rows, seen = [], set()
for g in osm.features(p['box'], ['a/surface', 'a/place=square']):
    t, gm = g['properties'], g['geometry']
    if gm['type'] not in ('Polygon', 'MultiPolygon') or t.get('building'): continue
    name = t.get('name', ''); hand = p['kinds'].get(name)
    if t.get('surface') not in SETT and hand is None: continue
    for poly in ([gm['coordinates']] if gm['type'] == 'Polygon' else gm['coordinates']):
        r = [(q[0]*KX, q[1]*KZ) for q in poly[0]]; A = abs(sum(r[i][0]*r[i+1][1]-r[i+1][0]*r[i][1] for i in range(len(r)-1)))/2
        if A < LEAST: continue
        r = dp(r)[:-1]
        if len(r) < 3 or (round(r[0][0]), round(r[0][1])) in seen: continue
        seen.add((round(r[0][0]), round(r[0][1]))); h = zlib.crc32(('%d %d' % r[0]).encode()) % 100
        k = hand if hand is not None else 1 if t['surface'] != 'sett' else 2 if h < 38 else 7 if h < 52 else 3 if h < 72 else 0
        if k == 4 and r[0][0] > p['honour_west_of'] * KX: k = 0   # (there are courts of honour only in the west)
        rows.append((k, name, [[round(z / KZ, 6), round(x / KX, 6)] for x, z in r]))
squares = [{'kind': k, **({'name': n} if n else {}), 'ring': r} for k, n, r in sorted(rows, key=lambda q: (q[0], q[1] or ''))]
about = 'squares and courts laid in setts; made by tools/setts-data.py from OpenStreetMap (ODbL); kind: geo/setts.hpp'
job.write('setts.json', places.pretty({'_about': about, 'squares': squares}).encode())
