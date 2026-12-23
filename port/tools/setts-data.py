#!/usr/bin/env python3
"""setts-data.py — which squares and courts of Paris and Versailles are laid in setts: OSM areas (surface sett, cobblestone, unhewn_cobblestone), which the bake keeps only as "paved". Writes geo/setts_data.hpp.
  osmium extract -b 2.07,48.78,2.42,48.92 ile-de-france-latest.osm.pbf -o p.pbf
  osmium tags-filter p.pbf a/surface a/place=square -o sq.pbf ; osmium export sq.pbf -f geojsonseq -x print_record_separator=false -o sq.jsonl ; python3 tools/setts-data.py sq.jsonl
Kinds: shaders/setts.gdshaderinc."""
import json, math, os, sys, zlib
SETT = {'sett', 'cobblestone', 'unhewn_cobblestone', 'cobblestone:flattened'}; LEAST = 60; TOL = 0.7   # m2; metres
HAND = {"Cour d'Honneur": 4, 'Cour Royale': 4, "Place d'Armes": 4, 'Esplanade du Grand Trianon': 4, 'Place du Musée du Louvre': 2, 'Cour Carrée': 2, 'Place de la Concorde': 0, 'Place Vendôme': 3, 'Place du Tertre': 1, 'Place Georges Pompidou': 0, 'Place de la Sorbonne': 2, 'Place Dauphine': 1}   # these are setts even where OSM says paving_stones or nothing
KX, KZ = 111319.49 * math.cos(math.radians(48.86)), 111319.49
def dp(p):
    if len(p) < 3: return p
    a, b = p[0], p[-1]; L = math.dist(a, b); d = [abs((q[0]-a[0])*(b[1]-a[1])-(q[1]-a[1])*(b[0]-a[0]))/L if L > 1e-6 else math.dist(a, q) for q in p[1:-1]]; m = max(d); i = d.index(m)+1
    return [a, b] if m < TOL else dp(p[:i+1])[:-1] + dp(p[i:])
rows, seen = [], set()
for l in open(sys.argv[1]):
    g = json.loads(l); t, gm = g['properties'], g['geometry']
    if gm['type'] not in ('Polygon', 'MultiPolygon') or t.get('building'): continue
    name = t.get('name', ''); hand = HAND.get(name)
    if t.get('surface') not in SETT and hand is None: continue
    for poly in ([gm['coordinates']] if gm['type'] == 'Polygon' else gm['coordinates']):
        r = [(q[0]*KX, q[1]*KZ) for q in poly[0]]; A = abs(sum(r[i][0]*r[i+1][1]-r[i+1][0]*r[i][1] for i in range(len(r)-1)))/2
        if A < LEAST: continue
        r = dp(r)[:-1]
        if len(r) < 3 or (round(r[0][0]), round(r[0][1])) in seen: continue
        seen.add((round(r[0][0]), round(r[0][1]))); h = zlib.crc32(('%d %d' % r[0]).encode()) % 100
        k = hand if hand is not None else 1 if t['surface'] != 'sett' else 2 if h < 38 else 7 if h < 52 else 3 if h < 72 else 0
        if k == 4 and r[0][0] > 2.2*KX: k = 0   # (courts of honour in Paris itself)
        rows.append((k, name, [(round(x/KX*1e6)-2300000, round(z/KZ*1e6)-48860000) for x, z in r]))
out = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'geo', 'setts_data.hpp')
with open(out, 'w') as f:
    f.write('// setts_data.hpp — made by tools/setts-data.py from OpenStreetMap (ODbL): squares and courts laid in setts. For each: kind, corners, then lon and lat of each in 1e-6 degrees from 2.3, 48.86; ends with -1.\n#pragma once\nnamespace geo { namespace setts {\ninline const int SQUARES[] = {\n')
    for k, n, r in sorted(rows): f.write('  %d,%d,%s,%s\n' % (k, len(r), ','.join('%d,%d' % q for q in r), '  // ' + n if n else ''))
    f.write('  -1};\n} }\n')
print(len(rows), 'squares,', sum(len(r[2]) for r in rows), 'corners,', os.path.getsize(out), 'bytes')
