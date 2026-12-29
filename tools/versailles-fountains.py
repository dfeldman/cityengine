#!/usr/bin/env python3
"""
The fountains of the Versailles gardens and park as moving water (src/render/fountains.ts): one fountain per basin, a jet at every
`amenity=fountain` point OSM maps in it (the Encelade's ring of 18, Latone's tiers, the Obélisque's sheaf), tallest where the basin's
own great jet is. Written into public/landmarks/paris-fountains.json, replacing what this tool wrote before (`"source"` below), so it
can be re-run. OSM has the points; their heights are the tunables in JET, from the château's own figures where they give one.

  python3 -I tools/versailles-fountains.py
"""
import json, math, os, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PBF = os.path.join(ROOT, 'tools', 'cache', 'osm', 'ile-de-france-latest.osm.pbf')
OUT = os.path.join(ROOT, 'public', 'landmarks', 'paris-fountains.json')
SOURCE = 'tools/versailles-fountains.py'
# the gardens, the park and the Trianons (lon0, lat0, lon1, lat1)
BOX = (2.075, 48.799, 2.126, 48.822)

# ---- tunables
# a basin's jets by its name (substring, first match): [height of its tallest jet, height of the rest]
JET = [
    ('Encelade', 23, 3),         # "a jet 25 m high" from the giant's mouth
    ('Obélisque', 25, 25),       # the sheaf of 231 jets: one tall plume
    ('Apollon', 15, 4),
    ('Latone', 6, 2.5),
    ('Lézards', 2.5, 2),
    ('Neptune', 12, 6),
    ('Dragon', 27, 4),
    ('Miroir', 4, 2.5),
    ('Bacchus', 5, 3), ('Saturne', 5, 3), ('Cérès', 5, 3), ('Flore', 5, 3),
    ('Pyramide', 4, 2),
    ('Couronnes', 4, 3),
    ('Enfants', 4, 2.5),
    ('Buffet', 3, 2),
]
DEFAULT = (4.5, 3)
# a lone point's jet; a jet's radius at the nozzle
LONE, R = 3.5, 0.09
# points with no basin are grouped when this close (m)
CLUSTER = 25

# ---- per-basin overrides: where the real water comes from relative to the sculpture. Each replaces every OSM-point fountain within
# `rad` m of the landmark's centre with pieces in the LANDMARK's frame (the same frame as a statue entry's attach.at: x, y, z), attached
# to the landmark by name, so they follow its placement. y is over the landmark's base (statues sit at attach.at y).
# Dragon: one tall jet from the mouth; each cupid-and-dolphin throws an arc toward it
DRAGON_MOUTH = (0, 3.0, 0)          # the rearing dragon: attach y 0.8 + ~2.2 m of its 2.4 m
DRAGON_JET = 24                     # above the mouth: the real jet is ~27 m over the water
DOLPHIN_MOUTH_Y, DOLPHIN_LAND = 2.0, 0.42   # arc leaves the dolphin's mouth, lands this fraction of the way to the centre
DOLPHIN_RISE = 2.2
# Saisons: the central jets rise behind/among the god, not through him: [ring radius, count, first angle deg, height]
SAISONS_RING = (3.0, 3, 90, 3.0)
# Apollon: the great jet rises BEHIND the chariot (west of Apollo, whose x is -3.5), the tritons blow arcs outward
APOLLON_JET = ((-8.5, 0, 0), 15)
TRITON_CONCH_Y, TRITON_REACH, TRITON_RISE = 2.4, 3.0, 1.4
# Trianon Trois enfants: small arcs spilling from the group's top outward (ring radius at the top, landing radius, group top, rise)
ENFANTS = (0.35, 2.4, 1.5, 0.45, 3)
ARC_R = 0.045


def _jet(at, h, r=R): return {'kind': 'jet', 'at': list(at), 'height': h, 'r': r}
def _arc(a, b, rise, r=ARC_R): return {'kind': 'arc', 'from': [round(v, 2) for v in a], 'to': [round(v, 2) for v in b], 'rise': rise, 'r': r}


def dragon_pieces():
    pcs = [_jet(DRAGON_MOUTH, DRAGON_JET, R * 1.6)]
    for sx, sz in ((1, 1), (1, -1), (-1, -1), (-1, 1)):
        x, z = 6.01 * sx, 6.01 * sz
        pcs.append(_arc((x, DOLPHIN_MOUTH_Y, z), (x * DOLPHIN_LAND, 0.05, z * DOLPHIN_LAND), DOLPHIN_RISE))
    return pcs


def saisons_pieces():
    rad, n, a0, h = SAISONS_RING
    return [_jet((rad * math.cos(math.radians(a0 + 360 * i / n)), 0.05, rad * math.sin(math.radians(a0 + 360 * i / n))), h, R * 0.8) for i in range(n)]


def apollon_pieces():
    pcs = [_jet((APOLLON_JET[0][0], 0.05, APOLLON_JET[0][2]), APOLLON_JET[1], R * 1.6)]
    for x, z in ((4.5, -4.5), (4.5, 4.5), (-4.5, -4.0), (-4.5, 4.0)):
        d = 1 if z > 0 else -1
        pcs.append(_arc((x, TRITON_CONCH_Y, z), (x + 0.8, 0.05, z + d * TRITON_REACH), TRITON_RISE))
    return pcs


def enfants_pieces():
    r0, r1, top, rise, n = ENFANTS
    pcs = []
    for i in range(n):
        a = math.radians(360 * i / n + 30)
        pcs.append(_arc((r0 * math.cos(a), top, r0 * math.sin(a)), (r1 * math.cos(a), 0.05, r1 * math.sin(a)), rise))
    return pcs


# (landmark name, radius m to clear OSM jets, pieces)
OVERRIDE = [
    ('Versailles: Bassin du Dragon', 12, dragon_pieces),
    ('Versailles: Bassin de Bacchus (Automne)', 6, saisons_pieces),
    ('Versailles: Bassin de C\u00e9r\u00e8s (\u00c9t\u00e9)', 6, saisons_pieces),
    ('Versailles: Bassin de Flore (Printemps)', 6, saisons_pieces),
    ('Versailles: Bassin de Saturne (Hiver)', 6, saisons_pieces),
    ("Versailles: Bassin d'Apollon", 14, apollon_pieces),
    ('Fontaine des Trois enfants jouant avec des oiseaux (Petit Trianon)', 5, enfants_pieces),
    ('Fontaine des Trois enfants jouant avec des poissons (Petit Trianon)', 5, enfants_pieces),
]


def run_export():
    d = tempfile.mkdtemp()
    cut = os.path.join(d, 'box.osm.pbf')
    subprocess.run(['osmium', 'extract', '-b', ','.join(map(str, BOX)), PBF, '-o', cut, '--overwrite'], check=True, capture_output=True)
    out = subprocess.run(['osmium', 'export', cut, '-f', 'geojsonseq'], check=True, capture_output=True, text=True).stdout
    return [json.loads(l.lstrip('\x1e')) for l in out.splitlines() if l.strip()]


def inside(ring, x, y):
    c = False
    j = len(ring) - 1
    for i in range(len(ring)):
        xi, yi = ring[i]; xj, yj = ring[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            c = not c
        j = i
    return c


def main():
    feats = run_export()
    points, basins = [], []
    for f in feats:
        p, g = f['properties'], f['geometry']
        if g['type'] == 'Point' and p.get('amenity') == 'fountain' and p.get('fountain', 'jet_water') in ('jet_water', 'yes', 'decorative'):
            points.append((g['coordinates'][0], g['coordinates'][1], p.get('name', '')))
        elif g['type'] in ('Polygon', 'MultiPolygon') and (p.get('natural') == 'water' or p.get('amenity') == 'fountain'):
            polys = [g['coordinates']] if g['type'] == 'Polygon' else g['coordinates']
            for poly in polys:
                basins.append((p.get('name', ''), poly[0]))
    # each point to the smallest basin holding it
    area = lambda r: abs(sum(r[i][0] * r[i - 1][1] - r[i - 1][0] * r[i][1] for i in range(len(r)))) / 2
    basins.sort(key=lambda b: area(b[1]))
    groups = {}
    for (lon, lat, name) in points:
        key = None
        for bi, (bn, ring) in enumerate(basins):
            if inside(ring, lon, lat):
                key = ('b', bi); break
        if key is None:
            for k, g in groups.items():
                if k[0] == 'c' and any(math.hypot((lon - q[0]) * 73300, (lat - q[1]) * 111300) < CLUSTER for q in g):
                    key = k; break
            if key is None:
                key = ('c', len(groups))
        groups.setdefault(key, []).append((lon, lat, name))

    specs = []
    for key, pts in groups.items():
        bname = basins[key[1]][0] if key[0] == 'b' else ''
        names = ' '.join([bname] + [q[2] for q in pts])
        tall, rest = next(((t, r) for n, t, r in JET if n in names), DEFAULT if len(pts) > 1 else (LONE, LONE))
        cx = sum(q[0] for q in pts) / len(pts); cy = sum(q[1] for q in pts) / len(pts)
        # the anchor is a jet, so it stands in the water; the tallest jet is the one nearest the basin's middle
        if key[0] == 'b':
            ring = basins[key[1]][1]
            cx = sum(q[0] for q in ring) / len(ring); cy = sum(q[1] for q in ring) / len(ring)
        order = sorted(pts, key=lambda q: math.hypot((q[0] - cx) * 73300, (q[1] - cy) * 111300))
        lon0, lat0 = order[0][0], order[0][1]
        pieces = []
        for i, (lon, lat, _) in enumerate(order):
            dx = round((lon - lon0) * 111320 * math.cos(math.radians(lat0)), 2)
            dz = round((lat - lat0) * 111320, 2)
            h = tall if i == 0 else rest
            pieces.append({'kind': 'jet', 'at': [dx, 0.1, dz], 'height': h, 'r': R * (1.6 if h > 10 else 1)})
            pieces.append({'kind': 'foam', 'at': [dx, 0.05, dz], 'r': max(0.6, h * 0.12)})
        spec = {'source': SOURCE, 'lat': round(lat0, 7), 'lon': round(lon0, 7), 'onWater': True, 'probe': 0, 'pieces': pieces}
        if bname: spec['name'] = bname
        specs.append(spec)

    # overrides: drop the OSM-point fountains round each landmark, attach the sculpture-aware pieces to it
    mon = json.load(open(os.path.join(ROOT, 'public', 'landmarks', 'paris', 'monuments.json')))
    mon = mon if isinstance(mon, list) else mon['landmarks']
    byname = {e['name']: e for e in mon}
    n_over = 0
    for name, rad, fn in OVERRIDE:
        lm = byname[name]
        near = lambda sp: math.hypot((sp['lon'] - lm['lon']) * 73300, (sp['lat'] - lm['lat']) * 111300) < rad
        specs = [sp for sp in specs if 'lon' not in sp or not near(sp)]
        specs.append({'source': SOURCE, 'landmark': name, 'pieces': fn()})
        n_over += 1

    old = json.load(open(OUT))
    kept = [s for s in old if s.get('source') != SOURCE]
    json.dump(kept + specs, open(OUT, 'w'), indent=1, ensure_ascii=False)
    print(f'{len(points)} jets in {len(specs)} fountains ({sum(1 for k in groups if k[0] == "b")} in a mapped basin); {len(kept)} other fountains kept; {n_over} sculpture overrides')


if __name__ == '__main__':
    sys.exit(main())
