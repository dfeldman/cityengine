#!/usr/bin/env python3
"""poi-bake.py — the real shops of a city, as one compact file the port reads (runtime/geo/pois.hpp).

Sources, merged (the higher one wins where two know the same place):
  OSM       the named places in the city's v3 tiles (what the runtime has), their tags from the local .pbf (ODbL)
  Overture  the places theme (CDLA-Permissive-2.0; parts of it Apache-2.0 from Foursquare and CC0 from AllThePlaces)

Writes <data>/public/cities/<city>/pois.bin (a new file; nothing else is touched). The merged file is an ODbL
database (it holds OSM rows). See runtime/ASSETS.md.

  python3 -m venv runtime/build/poi-src/venv && runtime/build/poi-src/venv/bin/pip install duckdb
  runtime/build/poi-src/venv/bin/python -I runtime/tools/poi-bake.py [--fetch] [--data DIR] [city ...]

--fetch downloads the Overture extracts (anonymous S3, ~13 MB kept); DIR holds public/cities and cache/osm.
"""
import argparse, collections, difflib, glob, json, math, os, re, struct, subprocess, sys, unicodedata

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, 'runtime', 'build', 'poi-src')
RELEASE = '2026-12-16.0'
PBF = {'paris-centre': 'ile-de-france-latest.osm.pbf', 'san-francisco': 'norcal-latest.osm.pbf'}

# ---------------------------------------------------------------- tunables
DEDUPE_M = 25.0          # two records closer than this with similar names are one place
SIMILAR = 0.74           # name similarity (difflib on the folded names)
NAME_MAX = 28            # longer names do not fit a fascia
STREET_M = 60.0          # how far a place may be from its address street for the facing byte
MIN_CONF = {'atp': 0.5, 'multi': 0.6, 'fsq': 0.7, 'brightquery': 0.8}
SRC_ID = {'osm': 0, 'atp': 1, 'multi': 2, 'fsq': 3, 'brightquery': 4}

# ---------------------------------------------------------------- categories -> the game's trades
# Matched against the Overture taxonomy path (a/b/c) or "shop=x" / "amenity=x" for OSM. First match wins;
# a None trade drops the place; no match drops it too.  (paris trade, sf trade)
DROP = (None, None)
RULES = [
  # not a street front
  (r'legal_service|attorney|lawyer|accountant|consult|corporate_or_business_office|professional_service|b2b_service|software|'
   r'information_technology|investment|financial_advising|atm$|holiday_rental|private_lodging|home_service/|building_or_construction|'
   r'design_service|media_service|marketing|publisher|manufacturer|caterer|event_or_party|condominium|property_management|'
   r'it_service|artist_studio|automotive|vehicle_dealer|building_supply|wholesale', DROP),
  (r'bakery|boulang|shop=bakery|donut|bagel', ('boulangerie', 'bakery')),
  (r'pastry|patisser|dessert|cupcake|chocolat|candy|confection|macaron|ice_cream|gelato|frozen_yogurt', ('patisserie', 'bakery')),
  (r'tea_room|tea_house|teahouse|shop=tea|/tea_', ('salon-the', 'coffee')),
  (r'coffee|shop=coffee|juice_bar|smoothie|bubble_tea|boba', ('coffee-shop', 'coffee')),
  (r'/cafe$|amenity=cafe|/cafe/', ('cafe', 'coffee')),
  (r'vape|e_cigarette|shop=e-cigarette', ('boutique', 'smoke')),       # (no tabac carotte over a vape shop or a paper shop)
  (r'newsagent|newsstand|shop=(newsagent|kiosk)', ('librairie', 'corner')),
  (r'tobacco|cigar', ('tabac', 'smoke')),
  (r'pizz', ('restaurant', 'pizza')),
  (r'mexican|taco|burrito|taquer', ('restaurant', 'taqueria')),
  (r'chinese|dim_sum|dumpling|noodle|cantonese', ('asian', 'chinese')),
  (r'asian|japanese|sushi|ramen|thai|vietnam|korean|(^|[/_=])pho([/_]|$)', ('asian', 'chinese')),
  (r'lodging/bed_and_breakfast|lodging/hotel|lodging/inn|tourism=(hotel|hostel|guest_house)|bed_and_breakfast', ('hall-lobby', 'hall-lobby')),
  (r'burger|diner|fast_food|sandwich|breakfast|brunch|chicken|hot_dog|food_truck|food_court', ('restaurant', 'diner')),
  (r'bistro|brasserie|creperie|crêperie', ('bistrot', 'diner')),
  (r'wine_shop|wine_store|liquor|shop=wine|shop=alcohol|shop=beverages|winery_store|beer_store', ('caviste', 'liquor')),
  (r'amenity=(bar|pub)$|/bar$|/bar/|alcoholic_beverage_venue|/pub$|brewery|lounge|nightclub|amenity=nightclub', ('cafe', 'bar')),
  (r'restaurant|food_and_drink/|amenity=restaurant', ('restaurant', 'diner')),
  (r'pharmacy|drug_store|shop=chemist|amenity=pharmacy', ('pharmacie', 'pharmacy')),
  (r'eyewear|optician|shop=optician|optometr', ('opticien', 'optician')),
  (r'grocery|supermarket|convenience|food_and_beverage_store|butcher|cheese|greengrocer|seafood_market|fish_market|(^|[/_=])deli(catessen)?([/_]|$)|farmers_market|'
   r'shop=(supermarket|convenience|butcher|cheese|greengrocer|seafood|deli|farm|frozen_food|pasta|spices|health_food|dairy)', ('epicerie', 'corner')),
  (r'florist|shop=florist|shop=garden_centre', ('fleuriste', 'boutique')),
  (r'bookstore|shop=books|comic|stationery|shop=stationery|music_and_video|shop=music$|record', ('librairie', 'books')),
  (r'art_gallery|shop=art$|tourism=gallery|antique|shop=antiques|framing', ('galerie', 'gallery')),
  (r'fashion_and_apparel|shoe|jewel|clothing|boutique|leather|handbag|watch_store|'
   r'shop=(clothes|shoes|jewelry|jewellery|boutique|bag|leather|watches|fashion_accessories|fashion|second_hand|charity)', ('mode', 'boutique')),
  (r'laundry|laundromat|dry_clean|shop=laundry|shop=dry_cleaning', ('boutique', 'laundromat')),
  (r'lodging/hotel|lodging/inn|hostel|tourism=(hotel|hostel)|bed_and_breakfast', ('hall-lobby', 'hall-lobby')),
  (r'bank_or_credit_union|amenity=(bank|bureau_de_change)$|insurance|real_estate|shop=estate_agent|travel_agent|shop=travel_agency|'
   r'employment_agency|shipping_or_delivery|post_office|currency_exchange|amenity=post_office|office=(estate_agent|insurance|travel_agent)', ('office', 'office')),
  (r'beauty|hair|nail|barber|spa$|massage|tattoo|shop=(hairdresser|beauty|massage|tattoo|cosmetics|perfumery)|cosmetics', ('boutique', 'boutique')),
  (r'^shopping(/|$)|shop=|furniture|hardware|electronics|mobile_phone|toy|gift|sporting|bicycle|pet_store|optical', ('boutique', 'boutique')),
  (r'movie_theater|cinema|amenity=(cinema|theatre)|performing_arts_theatre|theatre_venue', ('hall-lobby', 'hall-lobby')),
]
RULES = [(re.compile(p), v) for p, v in RULES]
OSM_DROP = re.compile(r'shop=(vacant|no|car|car_repair|car_parts|tyres|storage_rental|trade|wholesale)$|amenity=(atm|bicycle_rental|parking.*|school|'
                      r'place_of_worship|police|townhall|library|bench|toilets|fountain|waste.*|post_box|telephone|vending_machine|charging_station|'
                      r'car_sharing|taxi|clinic|doctors|dentist|kindergarten|college|university|community_centre|social_facility|courthouse|embassy|fire_station)$')


LICENCE = '''pois.bin - the shops of this city (runtime/tools/poi-bake.py)

A database holding OpenStreetMap data, made available under the Open Database License (ODbL) 1.0:
https://opendatacommons.org/licenses/odbl/1-0/  -  (c) OpenStreetMap contributors, https://www.openstreetmap.org/copyright
Merged with the places theme of Overture Maps, release {release} (https://overturemaps.org), changed here (filtered,
renamed to fit a shop sign, mapped to the game's trades):
  CDLA-Permissive-2.0  https://cdla.dev/permissive-2-0/  (Overture, Meta, Microsoft, BrightQuery and others)
  Apache-2.0           https://www.apache.org/licenses/LICENSE-2.0  (records from Foursquare OS Places, (c) Foursquare Labs, Inc.)
  CC0-1.0              https://creativecommons.org/publicdomain/zero/1.0/  (records from AllThePlaces)
'''


def trade_of(key, region):
    for rx, v in RULES:
        if rx.search(key):
            return v[0 if region == 'paris' else 1]
    return None


def fold(s):
    s = unicodedata.normalize('NFKD', s.lower())
    s = ''.join(c for c in s if not unicodedata.combining(c))
    return re.sub(r'[^\w]+', ' ', s.replace('’', "'").replace("'", '')).strip()


GENERIC = {'the', 'le', 'la', 'les', 'l', 'de', 'du', 'des', 'd', 'and', 'et', 'restaurant', 'cafe', 'bar', 'shop', 'store', 'sf', 'paris',
           'san', 'francisco', 'boulangerie', 'patisserie', 'brasserie', 'bistrot', 'pharmacie', 'hotel', 'coffee', 'company', 'co', 'maison'}


def core(name):
    w = fold(name).split()
    return ' '.join(t for t in w if t not in GENERIC) or ' '.join(w)


def similar(a, b):
    ca, cb = core(a), core(b)
    if not ca or not cb:
        return False
    if ca == cb or ca.replace(' ', '') == cb.replace(' ', ''):
        return True
    ta, tb = set(ca.split()), set(cb.split())
    if (ta <= tb or tb <= ta) and len(min(ca, cb, key=len)) >= 4:
        return True
    return difflib.SequenceMatcher(None, ca, cb).ratio() >= SIMILAR


class Grid:
    def __init__(self, cell):
        self.cell, self.d = cell, collections.defaultdict(list)

    def add(self, x, z, v):
        self.d[(int(x // self.cell), int(z // self.cell))].append((x, z, v))

    def near(self, x, z, r):
        i, j, n = int(x // self.cell), int(z // self.cell), int(math.ceil(r / self.cell))
        for a in range(i - n, i + n + 1):
            for b in range(j - n, j + n + 1):
                for px, pz, v in self.d.get((a, b), ()):
                    if math.hypot(px - x, pz - z) <= r:
                        yield px, pz, v


# ---------------------------------------------------------------- names
def glyph_set(data):
    """the code points every Latin lettering style of runtime/assets/signs/glyphs.json has"""
    g = json.load(open(os.path.join(ROOT, 'runtime', 'assets', 'signs', 'glyphs.json')))
    sets = [{int(k) for k in s['glyphs']} for s in g['styles']]
    base = [s for s in sets if max(s) < 0x2E80]
    out = set.intersection(*base)
    return out | {c for c in range(0x20, 0x7F)}


LEGAL = re.compile(r'[\s,]+(s\.?a\.?r\.?l\.?|s\.?a\.?s\.?u?|e\.?u\.?r\.?l\.?|s\.c\.i\.|inc\.?|llc\.?|l\.l\.c\.|ltd\.?|corp\.?|corporation)$', re.I)


def clean(name, glyphs):
    n = name.replace('’', "'").replace('‘', "'").replace('–', '-').replace('—', '-').strip()
    n = re.split(r'\s+[|\-]\s+|\s*\|\s*|\s*[(\[]|\s+@\s+|,\s', n)[0].strip()
    n = LEGAL.sub('', n).strip(' .,-')
    n = ''.join(c if ord(c) in glyphs else unicodedata.normalize('NFKD', c)[0] for c in n)
    if not (2 <= len(n) <= NAME_MAX) or not any(c.isalpha() for c in n) or any(ord(c) not in glyphs for c in n):
        return None
    if re.match(r'(?i)(sci|snc|asso|association|syndicat|copropri)', fold(n).split(' ')[0] if fold(n) else ''):
        return None
    return n


# ---------------------------------------------------------------- inputs
def city_frame(data, city):
    d = os.path.join(data, 'public', 'cities', city)
    idx = json.load(open(os.path.join(d, 'v3', 'index.json')))
    kz = math.pi / 180 * 6378137
    kx = kz * math.cos(math.radians(idx['origin']['lat']))
    o = idx['origin']
    built = {(t['tx'], t['ty']) for t in idx['tiles'] if t['buildings'] > 0}
    T = idx['tile']
    xs, zs = [t[0] for t in built], [t[1] for t in built]
    bbox = (o['lon'] + min(xs) * T / kx, o['lat'] + min(zs) * T / kz, o['lon'] + (max(xs) + 1) * T / kx, o['lat'] + (max(zs) + 1) * T / kz)
    return d, idx, built, bbox, lambda lon, lat: ((lon - o['lon']) * kx, (lat - o['lat']) * kz)


def fetch(city, bbox):
    import duckdb
    con = duckdb.connect()
    con.execute(f"SET extension_directory='{SRC}/ext'; INSTALL httpfs; LOAD httpfs; SET s3_region='us-west-2'; SET threads=4")
    U = f's3://overturemaps-us-west-2/release/{RELEASE}/theme=places/type=place/*'
    a, b, c, d = bbox
    os.makedirs(os.path.join(SRC, 'dl'), exist_ok=True)
    con.execute(f"""COPY (SELECT names."primary" AS name, confidence, operating_status, basic_category, taxonomy."primary" AS tax,
      array_to_string(taxonomy.hierarchy,'/') AS hier, addresses[1].freeform AS addr, brand.names."primary" AS brand,
      list_distinct([s.dataset for s in sources]) AS datasets, list_distinct([s.license for s in sources]) AS licences,
      len(coalesce(websites,[])) AS nweb, len(coalesce(phones,[])) AS nphone, (bbox.xmin+bbox.xmax)/2 AS lon, (bbox.ymin+bbox.ymax)/2 AS lat
      FROM read_parquet('{U}') WHERE bbox.xmin BETWEEN {a} AND {c} AND bbox.ymin BETWEEN {b} AND {d})
      TO '{SRC}/dl/overture-{city}.parquet' (FORMAT parquet, COMPRESSION zstd)""")


def osm_export(data, city, bbox):
    """named shops/amenities and named streets of the box, from the local extract (cached as geojsonseq)"""
    work = os.path.join(SRC, 'osm')
    os.makedirs(work, exist_ok=True)
    out = os.path.join(work, f'{city}.geojsonseq')
    if not os.path.exists(out):
        pbf = os.path.join(data, 'cache', 'osm', PBF[city])
        box, flt = os.path.join(work, f'{city}-box.osm.pbf'), os.path.join(work, f'{city}-flt.osm.pbf')
        a, b, c, d = bbox
        subprocess.run(['osmium', 'extract', '-b', f'{a},{b},{c},{d}', pbf, '-o', box, '--overwrite'], check=True, stderr=subprocess.DEVNULL)
        subprocess.run(['osmium', 'tags-filter', box, 'nw/shop', 'nw/amenity', 'nw/tourism', 'nw/office', 'w/highway', '-o', flt, '--overwrite'], check=True)
        subprocess.run(['osmium', 'export', flt, '-f', 'geojsonseq', '-x', 'print_record_separator=false', '-o', out + '.tmp', '--overwrite'], check=True)
        os.replace(out + '.tmp', out)
        os.remove(box)
        os.remove(flt)
    return out


def read_osm(path, local):
    places, streets = [], collections.defaultdict(Grid_)
    for line in open(path):
        f = json.loads(line)
        t, g = f['properties'], f['geometry']
        if 'highway' in t and g['type'] == 'LineString' and t.get('name'):
            pts = [local(*p) for p in g['coordinates']]
            grid = streets[fold_street(t['name'])]
            for a, b in zip(pts, pts[1:]):
                n = max(1, int(math.hypot(b[0] - a[0], b[1] - a[1]) / 40) + 1)
                for k in range(n):
                    p = (a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n)
                    q = (a[0] + (b[0] - a[0]) * (k + 1) / n, a[1] + (b[1] - a[1]) * (k + 1) / n)
                    grid.add(p[0], p[1], (p, q))
            continue
        if not t.get('name') or not any(k in t for k in ('shop', 'amenity', 'tourism', 'office')):
            continue
        if g['type'] == 'Point':
            x, z = local(*g['coordinates'])
        else:
            ring = g['coordinates']
            while ring and isinstance(ring[0][0], list):
                ring = ring[0]
            pts = [local(*p) for p in ring]
            x, z = sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)
        key = next((f'{k}={t[k]}' for k in ('shop', 'amenity', 'tourism', 'office') if k in t), '')
        places.append(dict(x=x, z=z, name=t['name'], key=key, street=t.get('addr:street'),
                           zh=t.get('name:zh-Hant') or t.get('name:yue') or t.get('name:zh')))
    return places, streets


def Grid_():
    return Grid(50.0)


def fold_street(s):
    f = fold(s)
    f = re.sub(r'\bbd\b|\bbld\b|\bboul\b', 'boulevard', f)
    f = re.sub(r'\bav\b|\bave\b', 'avenue' if 'avenue' not in f else 'av', f)
    f = re.sub(r'\bst$', 'street', f)
    f = re.sub(r'\bblvd\b', 'boulevard', f)
    f = re.sub(r'\br\b', 'rue', f)
    return f


HOUSE = re.compile(r'^\s*\d+[\w/-]*(\s*(bis|ter|b)\b)?[\s,]+', re.I)


def street_of(addr):
    if not addr:
        return None
    s = re.split(r',|\s+\d{5}\b|\s+#|\s+(Suite|Ste|Unit|Apt)\b', addr, flags=re.I)[0]
    return fold_street(HOUSE.sub('', s))


def facing_byte(p, street, streets):
    """the direction from the place to its address street, 0..254 of a turn; 255 unknown"""
    grid = streets.get(street) if street else None
    if grid is None:
        return 255
    best = None
    for _, _, (a, b) in grid.near(p[0], p[1], STREET_M):
        ex, ez = b[0] - a[0], b[1] - a[1]
        L = ex * ex + ez * ez
        t = max(0.0, min(1.0, ((p[0] - a[0]) * ex + (p[1] - a[1]) * ez) / L)) if L else 0.0
        dx, dz = a[0] + ex * t - p[0], a[1] + ez * t - p[1]
        d = math.hypot(dx, dz)
        if best is None or d < best[0]:
            best = (d, dx, dz)
    if best is None or best[0] < 1.0:
        return 255
    return int(round(math.atan2(best[2], best[1]) / (2 * math.pi) * 255)) % 255


def tile_places(d, T):
    """the named places the runtime has today (geo/tile.hpp adaptTile)"""
    out = []
    for f in sorted(glob.glob(os.path.join(d, 'v3', '*_*.json'))):
        m = json.load(open(f))
        for p in m.get('places', []):
            if 'tier' not in p:
                idx = p['name']
                out.append(((p['x'] + m['tx'] * T * 100) / 100, (p['y'] + m['ty'] * T * 100) / 100, idx, p['kind']))
    return out


KIND_DEFAULT = {'food': ('restaurant', 'diner'), 'shop': ('boutique', 'boutique'), 'culture': None, 'service': None}


def bake(data, city, stats):
    d, idx, built, bbox, local = city_frame(data, city)
    region = 'paris' if idx['region'] == 'paris' else 'sf'
    T = idx['tile']
    names = idx['dict']['names']
    glyphs = glyph_set(data)
    osm, streets = read_osm(osm_export(data, city, bbox), local)
    st = collections.Counter()

    # ---- OSM: pbf tags, plus the runtime's tile names the extract no longer has
    rec = []
    bygrid = Grid(DEDUPE_M)

    feeds = collections.defaultdict(collections.Counter)  # trade -> the source keys that fed it
    addresses = []  # (x, z, name, folded address street): --check holds the boards against them

    def add(x, z, name, trade, source, face, key='', street=None):
        if (math.floor(x / T), math.floor(z / T)) not in built:
            st['outside'] += 1
            return
        for _, _, i in bygrid.near(x, z, DEDUPE_M):
            if similar(name, rec[i][2]):
                st['dup_' + source] += 1
                if rec[i][5] == 255:
                    rec[i][5] = face
                return
        feeds[trade][key.split('/')[-1]] += 1
        if street:
            addresses.append((x, z, name, street))
        bygrid.add(x, z, len(rec))
        rec.append([x, z, name, trade, SRC_ID[source], face])
        st['kept_' + source] += 1

    osm_all = Grid(DEDUPE_M)
    for p in sorted(osm, key=lambda p: (p['x'], p['z'], p['name'])):
        osm_all.add(p['x'], p['z'], p)
        if OSM_DROP.search(p['key']):
            continue
        tr = trade_of(p['key'], region)
        if tr is None:
            continue
        name = p['name'] if len(p['name']) <= NAME_MAX else clean(p['name'], glyphs)
        if not name:
            continue
        street = p['street'] and fold_street(p['street'])
        add(p['x'], p['z'], name, tr, 'osm', facing_byte((p['x'], p['z']), street, streets), p['key'], street)
    for x, z, ni, kind in tile_places(d, T):
        name = names[ni]
        if any(similar(name, q['name']) or name == q.get('zh') for _, _, q in osm_all.near(x, z, DEDUPE_M)):
            # the runtime shows a Chinese name for some Chinatown places: carry it onto the record
            if any(ord(c) > 0x2E80 for c in name):
                for _, _, i in bygrid.near(x, z, 3.0):
                    if rec[i][4] == 0:
                        rec[i][2] = name
                        break
            continue
        tr = KIND_DEFAULT.get(kind)
        if tr:
            add(x, z, name, tr[0 if region == 'paris' else 1], 'osm', 255)

    # ---- Overture
    import duckdb
    rows = duckdb.connect().execute(
        "SELECT name, confidence, operating_status, hier, addr, datasets, lon, lat FROM read_parquet(?)",
        [os.path.join(SRC, 'dl', f'overture-{city}.parquet')]).fetchall()
    cand = []
    for name, conf, status, hier, addr, datasets, lon, lat in rows:
        st['overture_rows'] += 1
        if not name or status in ('permanently_closed', 'temporarily_closed'):
            st['drop_closed_or_unnamed'] += 1
            continue
        ds = set(datasets or [])
        source = ('atp' if 'AllThePlaces' in ds else 'multi' if ds & {'meta', 'Microsoft', 'Uberall', 'PinMeTo'} or len(ds - {'Overture', 'Overture-signals'}) > 1
                  else 'fsq' if 'Foursquare' in ds else 'brightquery')
        if (conf or 0) < MIN_CONF[source]:
            st['drop_low_confidence'] += 1
            continue
        tr = trade_of(hier or '', region)
        if tr is None:
            st['drop_not_a_shop_front'] += 1
            continue
        n = clean(name, glyphs)
        if not n:
            st['drop_name'] += 1
            continue
        x, z = local(lon, lat)
        cand.append((SRC_ID[source], -(conf or 0), x, z, n, tr, source, addr or '', hier or ''))
    cand.sort(key=lambda c: c[:5])
    for _, _, x, z, n, tr, source, addr, hier in cand:
        add(x, z, n, tr, source, facing_byte((x, z), street_of(addr), streets), hier, street_of(addr))
    with open(os.path.join(SRC, f'addresses-{city}.tsv'), 'w') as f:
        for x, z, n, street in addresses:
            f.write(f'{x:.2f}\t{z:.2f}\t{n}\t{street}\n')

    # ---- write
    trades = sorted({r[3] for r in rec})
    tid = {t: i for i, t in enumerate(trades)}
    tiles = collections.defaultdict(list)
    for r in rec:
        tiles[(math.floor(r[0] / T), math.floor(r[1] / T))].append(r)
    body, table = bytearray(), []
    for key in sorted(tiles):
        table.append((key[0], key[1], len(body), len(tiles[key])))
        for x, z, name, trade, source, face in sorted(tiles[key], key=lambda r: (r[0], r[1], r[2])):
            b = name.encode('utf-8')
            body += struct.pack('<iiBBBB', round(x * 100), round(z * 100), tid[trade], source, face, len(b)) + b
    head = bytearray(b'POIS') + struct.pack('<Iddd', 1, idx['origin']['lat'], idx['origin']['lon'], float(T))
    head += struct.pack('<I', len(trades))
    for t in trades:
        head += struct.pack('<B', len(t)) + t.encode()
    head += struct.pack('<I', len(table))
    for row in table:
        head += struct.pack('<iiII', *row)
    out = os.path.join(d, 'pois.bin')
    with open(out + '.tmp', 'wb') as f:
        f.write(head + body)
    os.replace(out + '.tmp', out)
    with open(os.path.join(d, 'pois.LICENSE.txt'), 'w') as f:  # the licence travels with the file (the data packs take the folder)
        f.write(LICENCE.format(release=RELEASE))
    st['records'] = len(rec)
    st['with_facing'] = sum(r[5] != 255 for r in rec)
    st['bytes'] = len(head) + len(body)
    stats[city] = dict(sorted(st.items()))
    print(city, json.dumps(stats[city]))
    print(city, 'trades', dict(collections.Counter(r[3] for r in rec).most_common()))
    for t, c in sorted(feeds.items(), key=lambda kv: -sum(kv[1].values())):
        print('  ', t, ' '.join(f'{k}:{v}' for k, v in c.most_common(12)))


def check(path):
    """boards.tsv (pois_test report: city, x, z, name, the street the board looks at) against each place's address street"""
    addr = collections.defaultdict(list)
    for f in glob.glob(os.path.join(SRC, 'addresses-*.tsv')):
        city = os.path.basename(f)[10:-4]
        for line in open(f):
            x, z, n, street = line.rstrip('\n').split('\t')
            addr[(city, n)].append((float(x), float(z), street))
    tally = collections.defaultdict(collections.Counter)
    for line in open(path):
        city, spot, x, z, name, ahead = line.rstrip('\n').split('\t')
        near = [(math.hypot(a - float(x), b - float(z)), s) for a, b, s in addr.get((city, name), [])]
        near = [v for v in near if v[0] < 30]
        if not near:
            tally[spot]['no_address'] += 1
        else:
            tally[spot]['same' if min(near)[1] == fold_street(ahead) else 'other'] += 1
    for spot, c in tally.items():
        n = c['same'] + c['other']
        print(f"{spot}: {c['same']} of {n} addressed boards look at their address street ({100 * c['same'] / max(1, n):.0f} %), {c['no_address']} boards without an address")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cities', nargs='*', default=list(PBF))
    ap.add_argument('--data', default=os.environ.get('ENGINE_REPO', ROOT))
    ap.add_argument('--fetch', action='store_true')
    ap.add_argument('--check', help='boards.tsv from pois_test report')
    a = ap.parse_args()
    if a.check:
        return check(a.check)
    stats = {}
    for c in a.cities:
        if a.fetch or not os.path.exists(os.path.join(SRC, 'dl', f'overture-{c}.parquet')):
            fetch(c, city_frame(a.data, c)[3])
        bake(a.data, c, stats)


if __name__ == '__main__':
    main()
