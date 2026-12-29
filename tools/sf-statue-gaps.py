#!/usr/bin/env python3
"""
San Francisco's statues, sculptures, fountains, memorials and follies that the game does not draw yet (2026-12-12; owner:
"we only have 88 statues in SF and over 800 in Paris"). Writes docs/landmarks/SF_STATUE_GAPS.md.

Sources: OSM from the local norcal pbf (osmium, seconds) and a Wikidata box query (4 tiles, 2 s apart). A work counts as
already drawn (the PARIS_MINOR_MONUMENTS rule) when an SF landmark/statue entry lies within NEAR_M, or within NAME_M and
shares a name word, or the SF manifests/builders name its Wikidata id or full name. Works inside an OSM building footprint
(lobbies, museums) are dropped unless the element is itself the building (a pavilion, a bandstand).

  python3 tools/sf-statue-gaps.py <scratch dir>        (re-uses <scratch>/wd.json if there; delete it to re-query)
"""
import glob, json, math, os, re, subprocess, sys, time, urllib.parse

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCR = sys.argv[1] if len(sys.argv) > 1 else '/tmp/sf-statue-gaps'
os.makedirs(SCR, exist_ok=True)
BOX = (-122.5234, 37.7526, -122.3233, 37.8765)          # tools/cities.ts san-francisco box (centre ± box metres)
NEAR_M, NAME_M = 12, 60
UA = 'cityengine-reference/0.1 (reference list for a city model; low volume, serial)'
HIST = {'memorial', 'monument', 'statue', 'artwork', 'cannon', 'ship', 'anchor', 'bell', 'wayside_shrine', 'wayside_cross',
        'tomb', 'locomotive', 'aircraft', 'tank', 'railway_car', 'cross', 'ruins', 'stone', 'vehicle', 'gun', 'milestone'}
SKIP_ART = {'mural', 'graffiti', 'painting', 'mosaic', 'installation_light', 'street_art', 'parklet', 'photograph',
            'textile', 'cyanotype', 'tilework', 'sign', 'calligraphy', 'coat_of_arms', 'plaque'}
SKIP_NAME = re.compile(r'mural|gallery|parklet|honor walk|plaque|bench|shoreline|air field|stairway|cafe|wall\b', re.I)
STOP = {'the', 'and', 'of', 'san', 'francisco', 'statue', 'memorial', 'monument', 'fountain', 'sculpture', 'park', 'in', 'de', 'la', 'to'}


def run(*a):
    subprocess.run(a, check=True, capture_output=True)


def osm():
    sf = f'{SCR}/sf.pbf'
    if not os.path.exists(sf):
        run('osmium', 'extract', '-b', ','.join(map(str, BOX)), f'{ROOT}/tools/cache/osm/norcal-latest.osm.pbf', '-o', sf, '--overwrite')
    run('osmium', 'tags-filter', sf, 'nwr/tourism=artwork', 'nwr/historic', 'nwr/amenity=fountain,clock', 'nwr/natural=tree',
        'nwr/man_made=obelisk,cross,windmill,lighthouse,sundial', 'nwr/building=bandstand,pavilion,gazebo,folly',
        'nwr/leisure=bandstand', '-o', f'{SCR}/art.pbf', '--overwrite')
    run('osmium', 'export', f'{SCR}/art.pbf', '-f', 'geojsonseq', '-o', f'{SCR}/art.geojsonseq', '--overwrite', '-a', 'type,id')
    if not os.path.exists(f'{SCR}/bld.geojsonseq'):
        run('osmium', 'tags-filter', sf, 'w/building', '-o', f'{SCR}/bld.pbf', '--overwrite')
        run('osmium', 'export', f'{SCR}/bld.pbf', '-f', 'geojsonseq', '-o', f'{SCR}/bld.geojsonseq', '--overwrite', '--geometry-types=polygon', '-a', 'type,id')
    for line in open(f'{SCR}/art.geojsonseq'):
        yield json.loads(line.strip('\x1e'))


def wikidata():
    path = f'{SCR}/wd.json'
    if os.path.exists(path):
        return json.load(open(path))
    w0, s0, e0, n0 = BOX
    mx, my = -122.42, 37.815
    res = []
    for w, e, s, n in [(w0, mx, s0, my), (mx, e0, s0, my), (w0, mx, my, n0), (mx, e0, my, n0)]:
        q = f'''SELECT ?i ?l ?c ?tl ?al WHERE {{ SERVICE wikibase:box {{ ?i wdt:P625 ?c. bd:serviceParam wikibase:cornerSouthWest "Point({w} {s})"^^geo:wktLiteral. bd:serviceParam wikibase:cornerNorthEast "Point({e} {n})"^^geo:wktLiteral. }}
 ?i wdt:P31 ?t. VALUES ?t {{ wd:Q860861 wd:Q179700 wd:Q4989906 wd:Q483453 wd:Q5003624 wd:Q575727 wd:Q1779653 wd:Q245117 wd:Q838948 wd:Q1066288 wd:Q2620059 wd:Q7322419 wd:Q193475 wd:Q15077340 wd:Q1440300 wd:Q11060274 }}
 OPTIONAL{{?i rdfs:label ?l FILTER(lang(?l)="en")}} OPTIONAL{{?t rdfs:label ?tl FILTER(lang(?tl)="en")}} OPTIONAL{{?i wdt:P170 ?a. ?a rdfs:label ?al FILTER(lang(?al)="en")}} }}'''
        out = subprocess.run(['curl', '-s', '-A', UA, 'https://query.wikidata.org/sparql?format=json&query=' + urllib.parse.quote(q)],
                             capture_output=True, text=True).stdout
        try:
            res += json.loads(out)['results']['bindings']
        except Exception:
            print('wikidata tile failed:', out[:120], file=sys.stderr)
        time.sleep(2)
    json.dump(res, open(path, 'w'))
    return res


def entities(qids):
    """P18 (image), P373 (Commons category), P576/P5816 (gone) for the ids, in batches of 50 via wbgetentities."""
    path = f'{SCR}/ent.json'
    have = json.load(open(path)) if os.path.exists(path) else {}
    need = [q for q in qids if q not in have]
    for k in range(0, len(need), 50):
        ids = '|'.join(need[k:k + 50])
        out = subprocess.run(['curl', '-s', '-A', UA, f'https://www.wikidata.org/w/api.php?action=wbgetentities&format=json&props=claims&ids={ids}'],
                             capture_output=True, text=True).stdout
        try:
            for q, e in json.loads(out).get('entities', {}).items():
                c = e.get('claims', {})
                have[q] = {p: bool(c.get(p)) for p in ('P18', 'P373', 'P576', 'P5816')}
        except Exception:
            print('wbgetentities failed', out[:120], file=sys.stderr)
        time.sleep(1.5)
    json.dump(have, open(path, 'w'))
    return have


# ---- what the game already draws -------------------------------------------------------------------------------------
corpus, pts = '', []


def walk(o):
    if isinstance(o, dict):
        la, lo = o.get('lat'), o.get('lon')
        if isinstance(la, (int, float)) and isinstance(lo, (int, float)):
            pts.append((la, lo, str(o.get('name', o.get('id', '')))))
        for v in o.values():
            walk(v)
    elif isinstance(o, list):
        for v in o:
            walk(v)


for f in glob.glob(f'{ROOT}/public/landmarks/san-francisco*.json') + glob.glob(f'{ROOT}/public/landmarks/san-francisco/*.json'):
    t = open(f).read()
    corpus += t.lower()
    try:
        walk(json.loads(t))
    except Exception:
        pass
for f in glob.glob(f'{ROOT}/src/render/landmarks/sf/**/*.ts', recursive=True) + glob.glob(f'{ROOT}/src/render/sf/**/*.ts', recursive=True):
    corpus += open(f).read().lower()

KX, KZ = 87950, 111320


def words(s):
    return {w for w in re.findall(r'[a-z]{4,}', s.lower()) if w not in STOP}


def drawn(name, la, lo, wd):
    if wd and wd.lower() in corpus:
        return 'wikidata id'
    if len(name) > 7 and name.lower() in corpus:
        return 'name'
    nw = words(name)
    for a, b, n in pts:
        d = math.hypot((a - la) * KZ, (b - lo) * KX)
        if d < NEAR_M:
            return f'{d:.0f} m from {n[:30]}'
        if d < NAME_M and nw & words(n):
            return f'{d:.0f} m from {n[:30]}'
    return ''


ART = list(osm())

# ---- building footprints (grid index) ---------------------------------------------------------------------------------
grid = {}
for line in open(f'{SCR}/bld.geojsonseq'):
    f = json.loads(line.strip('\x1e'))
    ring = f['geometry']['coordinates'][0]
    if f['geometry']['type'] == 'MultiPolygon':
        ring = ring[0]
    xs, ys = [p[0] for p in ring], [p[1] for p in ring]
    item = (min(xs), min(ys), max(xs), max(ys), ring, f['properties'].get('@id'))
    for gx in range(int(min(xs) * 500), int(max(xs) * 500) + 1):
        for gy in range(int(min(ys) * 500), int(max(ys) * 500) + 1):
            grid.setdefault((gx, gy), []).append(item)


def inside(lo, la, own_id):
    for x0, y0, x1, y1, ring, i in grid.get((int(lo * 500), int(la * 500)), []):
        if i == own_id or not (x0 <= lo <= x1 and y0 <= la <= y1):
            continue
        c = False
        for k in range(len(ring) - 1):
            (ax, ay), (bx, by) = ring[k], ring[k + 1]
            if (ay > la) != (by > la) and lo < ax + (la - ay) * (bx - ax) / (by - ay):
                c = not c
        if c:
            return True
    return False


# ---- gather -----------------------------------------------------------------------------------------------------------
rows = {}
for f in ART:
    p, g = f['properties'], f['geometry']
    c = g['coordinates']
    while isinstance(c[0], list):
        c = c[0]
    lo, la = c[0], c[1]
    name, at, hist = p.get('name') or '', p.get('artwork_type', ''), p.get('historic', '')
    if p.get('natural') == 'tree' and not (name or p.get('denotation') in ('natural_monument', 'landmark')):
        continue
    if p.get('amenity') == 'fountain' and (p.get('fountain') in ('drinking', 'bubbler', 'bottle_refill') or p.get('drinking_water') == 'yes') and not name:
        continue
    if p.get('amenity') == 'clock' and p.get('display') != 'sundial':
        continue
    if hist and hist not in HIST and not p.get('tourism') and not p.get('amenity'):
        continue
    if at in SKIP_ART or (name and SKIP_NAME.search(name)):
        continue
    if hist == 'memorial' and p.get('memorial') in ('plaque', 'blue_plaque', 'stolperstein', 'bench', 'tree', 'stone', 'sign') and not at:
        continue
    if p.get('building') is None and inside(lo, la, None):
        continue
    kind = at or p.get('memorial') or hist or p.get('man_made') or p.get('building') or p.get('amenity') or p.get('natural') or 'artwork'
    oid = f"{p['@type'][0]}{p['@id']}"
    key = (name.lower(), round(la, 3), round(lo, 3)) if name else oid       # node + way of one work fold together
    if key in rows:
        continue
    rows[key] = dict(name=name, kind=kind, lat=round(la, 6), lon=round(lo, 6), artist=p.get('artist_name', ''), wd=p.get('wikidata', ''),
                     src=oid, mat=p.get('material', ''))

osm_wd = {r['wd'] for r in rows.values() if r['wd']}
for b in wikidata():
    q = b['i']['value'].split('/')[-1]
    tl = b.get('tl', {}).get('value', '')
    if q in osm_wd or 'church' in tl or any(r['src'] == q for r in rows.values()):
        continue
    m = re.match(r'Point\(([-\d.]+) ([-\d.]+)\)', b['c']['value'])
    lo, la = float(m[1]), float(m[2])
    if inside(lo, la, None):
        continue
    l = b.get('l', {}).get('value', '').strip('"\'')
    near = [r for r in rows.values() if r['name'] and abs(r['lat'] - la) * KZ < 40 and abs(r['lon'] - lo) * KX < 40 and words(r['name']) & words(l)]
    if near:
        near[0]['wd'] = near[0]['wd'] or q
        continue
    rows[q] = dict(name=l, kind=tl or 'artwork', lat=round(la, 6), lon=round(lo, 6), artist=b.get('al', {}).get('value', ''), wd=q, src=q, mat='')

ent = entities(sorted({r['wd'] for r in rows.values() if re.fullmatch(r'Q\d+', r['wd'] or '')}))
todo, done = [], 0
for r in rows.values():
    r['done'] = drawn(r['name'], r['lat'], r['lon'], r['wd'])
    e = ent.get(r['wd'], {})
    if e.get('P576') or e.get('P5816'):
        r['done'] = 'gone (Wikidata)'
    r['photo'] = 'P18' if e.get('P18') else ('cat' if e.get('P373') else '')
    if r['done']:
        done += 1
    elif r['name'] or r['artist'] or r['wd']:
        todo.append(r)

MARIN = lambda r: r['lat'] > 37.83 and r['lon'] < -122.44
todo.sort(key=lambda r: (MARIN(r), not r['photo'], not r['wd'], not r['artist'], r['kind'], r['name']))
json.dump(todo, open(f'{SCR}/gaps.json', 'w'), indent=0)
X = lambda lo: round((lo + 122.412) * KX)
Z = lambda la: round((la - 37.793) * KZ)
with open(f'{ROOT}/docs/landmarks/SF_STATUE_GAPS.md', 'w') as o:
    o.write('# San Francisco statue gaps\n\nGenerated by tools/sf-statue-gaps.py (OSM norcal pbf + Wikidata box). '
            f'{len(rows)} works found, {done} already drawn (within {NEAR_M} m, or {NAME_M} m with a shared name word, or named in the SF '
            'manifests/builders), works inside building footprints dropped. The match is loose: check before modelling. '
            'Photo: P18 = Wikidata image, cat = Commons category. x/z: game metres from the SF origin (37.7930, -122.4120). '
            'Marin rows (north of the Gate) sort last. Hand notes and the route go in the Status section of SF_MINOR_MONUMENTS.md.\n\n')
    o.write('| name | kind | artist | photo | wikidata | x, z | lat, lon | source |\n|---|---|---|---|---|---|---|---|\n')
    for r in todo:
        o.write(f"| {r['name'] or '(unnamed)'} | {r['kind']} | {r['artist']} | {r['photo']} | {r['wd']} | {X(r['lon'])}, {Z(r['lat'])} | "
                f"{r['lat']}, {r['lon']} | {r['src']} |\n")
print(f'{len(rows)} works, {done} drawn, {len(todo)} to do, {sum(1 for r in todo if r["photo"])} with a photo')
