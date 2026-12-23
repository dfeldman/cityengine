#!/usr/bin/env python3
"""building-use.py -- what each building of a city is used for, from the map's tags: assets/poi/<city>-use.bin (geo/building_use.hpp reads it), so that the
rooms behind its windows fit (geo/room_slots.hpp). A building's own tags first, then the grounds it stands on (a school's, a hospital's), then a place mapped as a point inside it.

  python3 -I port/tools/building-use.py [--data DIR] [city ...]       DIR holds public/cities and tools/cache/osm. ODbL (OpenStreetMap), as the city files.
File: "USE1", u32 count, then per building, by id: u64 OSM id, u8 use (USES' place in the list)."""
import collections, json, os, re, struct, subprocess, sys, tempfile
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PBF = {'paris-centre': 'ile-de-france-latest.osm.pbf', 'san-francisco': 'norcal-latest.osm.pbf'}
USES = ['', 'homes', 'office', 'school', 'library', 'theatre', 'hotel', 'museum', 'church', 'mall', 'store', 'gym', 'hospital', 'none']   # geo/building_use.hpp has the same list
RULES = [  # first match wins; on "key=value" of each tag
    ('school', r'^(amenity|building)=(school|kindergarten|college|university|prep_school|music_school|language_school)$'), ('library', r'^(amenity|building)=library$'), ('theatre', r'^(amenity|building)=(theatre|cinema|concert_hall|arts_centre|music_venue)$'),
    ('hotel', r'^(tourism|building)=(hotel|hostel|motel)$'), ('museum', r'^(tourism|building)=(museum|gallery)$'), ('church', r'^(amenity=place_of_worship|building=(church|cathedral|chapel|synagogue|temple|mosque|basilica))$'),
    ('mall', r'^(shop|building)=mall$'), ('store', r'^(shop|building)=department_store$'), ('gym', r'^leisure=(fitness_centre|sports_centre|sports_hall)$'), ('hospital', r'^(amenity|building)=(hospital|clinic|nursing_home)$'),
    ('none', r'^(building|amenity|man_made)=(industrial|warehouse|garage|garages|parking|carport|shed|hangar|service|train_station|transportation|stadium|grandstand|greenhouse|roof|ruins|prison|fire_station|barn|storage_tank|bunker|construction|police)$'),
    ('homes', r'^building=(apartments|residential|house|detached|semidetached_house|terrace|dormitory|houseboat|bungalow)$'),
    ('office', r'^(building=(office|commercial|government|public)|office=.+|amenity=(townhall|bank|courthouse|embassy))$')]
WEAK = {'office', 'gym', 'library', 'museum', 'theatre'}   # a point of these is one tenant: it makes the building's use only where it is small (SMALL m2) or nothing else is known
SMALL = 700.0
def use_of(tags, skip=()):
    for use, rx in RULES:
        if use not in skip and any(re.match(rx, f'{k}={v}') for k, v in tags.items()): return use
    return ''
def area(r): return abs(sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(r, r[1:] + r[:1]))) / 2
def inside(r, x, y):
    c = False; j = r[-1]
    for i in r:
        if (i[1] > y) != (j[1] > y) and x < (j[0] - i[0]) * (y - i[1]) / (j[1] - i[1]) + i[0]: c = not c
        j = i
    return c
def main():
    a = sys.argv[1:]; data = a.pop(a.index('--data') + 1) if '--data' in a else ROOT; cities = [c for c in a if not c.startswith('--')] or list(PBF)
    for city in cities:
        ix = json.load(open(f'{data}/public/cities/{city}/v3/index.json')); o = ix['origin']; import math
        kx, ky = 111320 * math.cos(math.radians(o['lat'])), 110574; dlat, dlon = ix['radius'] / ky if ix.get('radius') else .1, ix['radius'] / kx if ix.get('radius') else .15
        with tempfile.TemporaryDirectory() as t:
            run = lambda *c: subprocess.run(['nice', '-n', '15', 'osmium', *c], check=True, stderr=subprocess.DEVNULL)
            run('extract', '-b', f"{o['lon'] - dlon},{o['lat'] - dlat},{o['lon'] + dlon},{o['lat'] + dlat}", f'{data}/tools/cache/osm/{PBF[city]}', '-o', f'{t}/b.pbf')
            run('tags-filter', f'{t}/b.pbf', 'nwr/building', 'nwr/amenity', 'nwr/tourism', 'nwr/office', 'nwr/shop=mall,department_store', 'nwr/leisure=fitness_centre,sports_centre,sports_hall', '-o', f'{t}/f.pbf')
            run('export', f'{t}/f.pbf', '-f', 'geojsonseq', '-x', 'print_record_separator=false', '-a', 'type,id', '-o', f'{t}/o.seq'); rows = [json.loads(l) for l in open(f'{t}/o.seq')]
        B, G, P = [], [], []; loc = lambda p: ((p[0] - o['lon']) * kx, (p[1] - o['lat']) * ky)
        for f in rows:
            t, g = f['properties'], f['geometry']; oid = t.pop('@id'); t.pop('@type', 0)
            if g['type'] == 'Point': (u := use_of(t)) and P.append((loc(g['coordinates']), u)); continue
            if g['type'] not in ('Polygon', 'MultiPolygon'): continue
            for poly in g['coordinates'] if g['type'] == 'MultiPolygon' else [g['coordinates']]:
                r = [loc(p) for p in poly[0][:-1]]
                if t.get('building') not in (None, 'no'): B.append((oid, r, t))
                elif (u := use_of(t, ('none', 'homes', 'office'))): G.append((r, u))
        S = 60.0; grid = collections.defaultdict(list)
        for i, (r, u) in enumerate(G):
            xs, ys = [p[0] for p in r], [p[1] for p in r]
            for x in range(int(min(xs) // S), int(max(xs) // S) + 1):
                for y in range(int(min(ys) // S), int(max(ys) // S) + 1): grid[x, y].append(i)
        pg = collections.defaultdict(list); [pg[int(p[0] // S), int(p[1] // S)].append((p, u)) for p, u in P]; out = {}; n = collections.Counter()
        for oid, r, t in B:
            u = use_of(t); own = u
            if u in ('', 'office', 'none', 'homes') and not (u and u != 'office' and u != ''):
                cx, cy = sum(p[0] for p in r) / len(r), sum(p[1] for p in r) / len(r); on = [G[i] for i in grid.get((int(cx // S), int(cy // S)), ()) if inside(G[i][0], cx, cy)]
                if on: u = min(on, key=lambda g: area(g[0]))[1]
                else:
                    A = area(r); xs, ys = [p[0] for p in r], [p[1] for p in r]; near = {v for x in range(int(min(xs) // S), int(max(xs) // S) + 1) for y in range(int(min(ys) // S), int(max(ys) // S) + 1) for p, v in pg.get((x, y), ()) if inside(r, *p)}
                    for v in USES[1:]:
                        if v in near and v not in ('none', 'homes') and (v not in WEAK or A < SMALL or v in ('theatre', 'museum', 'library')): u = v; break
                    u = u or own
            if u: out[oid] = USES.index(u); n[u] += 1
        os.makedirs(f'{ROOT}/port/assets/poi', exist_ok=True); open(f'{ROOT}/port/assets/poi/{city}-use.bin', 'wb').write(b'USE1' + struct.pack('<I', len(out)) + b''.join(struct.pack('<QB', *q) for q in sorted(out.items())))
        print(city, len(B), 'buildings,', len(out), 'with a use:', dict(n))
main()
