"""The rules of the declared files (runtime/data/files/*.json): how the names of a set of files follow from data.

A rule is a function (ctx, entry) -> keys, read from sources and data alone: nothing here runs the game.
ctx is files.Ctx: ctx.city, ctx.region, ctx.json(key), ctx.exists(key), ctx.fill(text), ctx.first(paths).
A key may also be (key, pack, level) where one rule feeds two packs."""
import bisect, glob, json, math, os, re, struct

_images = {}


def glb_images(ctx, key):
    """Pictures that a GLB names by path instead of holding them."""
    if key not in _images:
        with open(ctx.path(key), 'rb') as f:
            head = f.read(20)
            doc = json.loads(f.read(struct.unpack('<I', head[12:16])[0])) if head[:4] == b'glTF' else {}
        _images[key] = [os.path.normpath(os.path.dirname(key) + '/' + i['uri']) for i in doc.get('images', [])
                        if i.get('uri') and not i['uri'].startswith('data:')]
    return _images[key]


def catalogue(ctx, e):
    """An index, and every `file` it names, beside `base`."""
    out = {e['index']}

    def walk(v):
        if isinstance(v, dict):
            for k, x in v.items():
                if k == 'file' and isinstance(x, str):
                    out.add(e['base'] + '/' + x)
                else:
                    walk(x)
        elif isinstance(v, list):
            for x in v:
                walk(x)
    walk(ctx.json(e['index']))
    return out


def manifest(ctx):
    """The landmark list of the city (else of its region) with all it includes (geo/prepare.hpp): files, entries."""
    files, entries = [], []

    def take(name):
        key = 'public/landmarks/' + name
        if key in files or not ctx.exists(key):
            return
        files.append(key)
        for x in ctx.json(key):
            take(x['include']) if isinstance(x.get('include'), str) else entries.append(x)
    take(os.path.basename(ctx.first(['public/landmarks/{city}.json', 'public/landmarks/{region}.json'])))
    return files, entries


def landmarks(ctx, e):
    return manifest(ctx)[0]


def tower_rows(ctx, e):
    """The sets of tower rows with a builder that the city's landmark list uses (geo/tower_rows.hpp)."""
    used = {x.get('procedural') for x in manifest(ctx)[1]}
    d = os.path.dirname(e['index'])
    return {f'{d}/{s}.json' for s, names in ctx.json(e['index']).items() if used & set(names)}


def ext_signs(ctx, e):
    d = os.path.dirname(e['index'])
    return {e['index']} | {f'{d}/ext-{n}.bin' for n, c in ctx.json(e['index']).items() if c == ctx.city}


def road_signs(ctx, e):
    """The profile's catalogue; one that borrows (`from`) has no picture of its own, the lender's is read."""
    own = ctx.fill('{profile:roadSigns.catalogue}')
    if not own:
        return set()
    lender = ctx.json(f"{e['base']}/{own}.json").get('from')
    return {f"{e['base']}/{own}.json", f"{e['base']}/{lender or own}.json", f"{e['base']}/{lender or own}.png"}


def scans(ctx, e):
    """layers.txt: row k NAME ... has pictures m<k>_{c,n,a}.jpg, in lib/ or, for the first ones, beside it."""
    d, out = os.path.dirname(e['index']), set()
    for line in ctx.text(e['index']).splitlines():
        if not line.strip():
            continue
        for x in 'cna':
            name = f'm{line.split()[0]}_{x}.jpg'
            key = f'{d}/{name}' if ctx.exists(f'{d}/{name}') else f'{os.path.dirname(d)}/{name}'
            if x != 'a' or ctx.exists(key):   # (most surfaces need no third picture)
                out.add(key)
    return out


def species(ctx, e):
    """The species files a tree library's rows grow from, and those they extend (geo/treekit/species.hpp)."""
    out = set()

    def take(lib, name):
        if name.startswith(('tt:', 'ttc:')):   # a species of the kit's own generators
            gen = 'conifergen' if name.startswith('ttc:') else 'deciduousgen'
            return take('kits/assetkit/tools/' + gen, name.split(':', 1)[1])
        key = f'{lib}/species/{name}.json'
        if key not in out:
            out.add(key)
            base = ctx.json(key).get('extends')
            if base:
                take(lib, base)
    for lib in e['libraries']:
        for index in e.get('index', ['library.json']):
            for row in ctx.json(f'{lib}/{index}')['trees']:
                take(lib, row['species'])
    return out


def autumn_trees(ctx, e):
    """GLBs of neither summer nor winter, of the species that sources or landmark lists name as tree:<species>."""
    named = set()
    for f in glob.glob(ctx.repo + '/runtime/geo/**/*.hpp', recursive=True) + glob.glob(ctx.repo + '/public/landmarks/**/*.json', recursive=True):
        named |= set(re.findall(r'tree:([\w-]+)', open(f, errors='replace').read()))
    d = os.path.dirname(e['index'])
    return {f"{d}/{t['file']}" for t in ctx.json(e['index'])['trees']
            if t.get('season') not in ('summer', 'winter', None) and t['species'] in named}


def statue_lists(ctx, e):
    """statues_port.cpp: <city>-statues.json, else <region>-statues.json, each with -img2glb and -generic after it."""
    first = ctx.first(['public/landmarks/{city}-statues.json', 'public/landmarks/{region}-statues.json'], True)
    if not first:
        return set()
    return {k for k in (first, first[:-5] + '-img2glb.json', first[:-5] + '-generic.json') if ctx.exists(k)}


def statues(ctx, e):
    """The models that a list of the city places inside the city's box; an attached one has no place: always used."""
    box, used, models = ctx.box(), set(), {}
    lists = statue_lists(ctx, e)
    if 'garden-vases' in ctx.modules:
        lists.add('public/landmarks/versailles-vases.json')
    for key in lists:
        j = ctx.json(key)
        for x in j if isinstance(j, list) else next((v for v in j.values() if isinstance(v, list)), []):
            name = x.get('asset') or x.get('model')
            if not name or ('lat' in x and box and not (box['lat0'] <= x['lat'] <= box['lat1'] and box['lon0'] <= x['lon'] <= box['lon1'])):
                continue
            used.add(x['asset'] if x.get('asset') else 'public/models/' + x['model'])
    for folder in ctx.json('runtime/assets/statue-models.json')['folders']:
        models.update(ctx.json(f'runtime/assets/statue-models-{folder}.json').get('models', {}))
    out = {u for u in used if u.startswith('public/models/')}
    for name in used - out:
        m = models.get(name)
        if not m:
            ctx.error(f'{e["name"]}: placed statue {name} is in no model list')
        elif m.get('path'):
            out |= {'kits/assetkit/' + m['path'].replace('{lod}', str(i)) for i in range(int(m.get('lods', 1) or 1))}
    return out


def mh_targets(ctx, e):
    """Every shape a modifier of the body can blend (geo/avatarkit/assets.hpp)."""
    out, d = set(), os.path.dirname(e['index'])

    def walk(v):
        if isinstance(v, str):
            if '/' in v and ' ' not in v and not v.startswith('http'):
                out.add(f'{d}/targets/{v}.bin')
        elif isinstance(v, (dict, list)):
            for x in v.values() if isinstance(v, dict) else v:
                walk(x)
    walk(ctx.json(e['index']))
    return {k for k in out if ctx.exists(k)}   # (the list also holds names of groups, which are no files)


def mh_proxies(ctx, e):
    """The mesh of every garment, hair, eye, tooth, and the hair's picture in both sizes."""
    out, d = set(), os.path.dirname(e['index'])
    for a in ctx.json(e['index'])['assets']:
        if a['kind'] not in ('skin', 'eyes') or ctx.exists(f"{d}/proxy/{a['kind']}/{a['id']}.bin"):
            out.add(f"{d}/proxy/{a['kind']}/{a['id']}.bin")
        if a['kind'] == 'hair':
            out |= {f"{d}/tex/hair/{a['id']}.png", f"{d}/tex/hair/{a['id']}.lo.png"}
    return out


def mh_pictures(ctx, e):
    """What the rider wears: ids quoted in the wardrobe's sources, plus the skins the game picks by colour. Small pictures for all, full ones for a desktop."""
    d, out = os.path.dirname(e['index']), set()
    quoted = set(re.findall(r'"([\w.-]+)\\?"', ''.join(ctx.text(s) for s in e['wardrobe'])))
    always = ('eyebrows', 'eyelashes', 'teeth', 'tongue')
    for a in ctx.json(e['index'])['assets']:
        if a['kind'] == 'skin':
            pic = a.get('texture') if a.get('auto') or a['id'] in quoted else None
        elif a['kind'] == 'eyes':
            pic = a.get('texture')
        elif a['kind'] in always or a['id'] in quoted:
            b = ctx.bytes(f"{d}/proxy/{a['kind']}/{a['id']}.bin")
            pic = json.loads(b[12:12 + struct.unpack('<I', b[8:12])[0]]).get('material', {}).get('texture')
        else:
            pic = None
        if not pic:
            continue
        if a['kind'] == 'eyes':
            out.add(f'{d}/{pic}')
            continue
        stem, ext = os.path.splitext(pic)
        out |= {f'{d}/{stem}.lo{ext}', (f'{d}/{pic}', 'city', 'advanced')}
    return out


def stamp_sources(ctx, e):
    """What the post-bake was made from: post/stamp.json names it, and the game compares it when it lies beside it."""
    return {k for f in ctx.json(e['index'].replace('{city}', ctx.city))['files'].values() for k in f.get('from', {}) if ctx.exists(k)}


def stamp_files(ctx, e):
    """Every file the post-bake says it made: the game calls one that is not there missing."""
    return {os.path.dirname(e['index'].replace('{city}', ctx.city)) + '/' + f for f in ctx.json(e['index'].replace('{city}', ctx.city))['files']}


def start_tiles(ctx, e):
    """5 x 5 tiles round the first point of the edge the ride starts on (index.json `start`; a map edge, looked up as ride_port.cpp does; one that is not in the graph: the middle edge)."""
    v3 = f'public/cities/{ctx.city}/v3'
    index, side = ctx.json(v3 + '/index.json'), ctx.json(v3 + '/ride-bike.side.json')
    cols, data = {c['name']: c for c in side['cols']}, ctx.bytes(v3 + '/ride-bike.bin')

    def col(name):
        c = cols[name]
        size = {'f64': 'd', 'f32': 'f', 'u32': 'I', 'i32': 'i', 'u16': 'H', 'u8': 'B'}[c['kind']]
        return struct.unpack_from(f"<{c['len']}{size}", data, c['off'])
    ids, first = col('n:id'), index['start']['edgeId']
    joined, ends = col('oId'), col('oOff')   # the start names a MAP edge: the ride edge that was joined from it, and how far along (graph.hpp locateAlong)
    k = next((k for k, x in enumerate(joined) if x == first), None)
    if k is None:
        i, s = (ids.index(first) if first in ids else len(ids) // 2), 0
    else:
        i, lens, at = bisect.bisect_right(ends, k) - 1, col('oLen'), index['start'].get('s', 0)
        s = sum(lens[ends[i]:k]) + (lens[k] - at if col('oRev')[k] == 1 else at)
    p, (px, pz) = col('pOff'), (col('px'), col('pz'))
    x, z = px[p[i]], pz[p[i]]
    for q in range(p[i] + 1, p[i + 1] if i + 1 < len(p) else len(px)):
        d = math.hypot(px[q] - px[q - 1], pz[q] - pz[q - 1])
        t = min(1, s / d) if d else 0
        x, z, s = px[q - 1] + (px[q] - px[q - 1]) * t, pz[q - 1] + (pz[q] - pz[q - 1]) * t, s - d
        if s <= 0:
            break
    tx, tz = math.floor(x / index['tile']), math.floor(z / index['tile'])
    have = {(t['tx'], t['ty']) for t in index['tiles']}
    return {f'{v3}/{x}_{z}.json' for x in range(tx - 2, tx + 3) for z in range(tz - 2, tz + 3) if (x, z) in have}


def start_walls(ctx, e):
    """The wall pictures of the styles of the houses in the start tiles."""
    styles = ctx.json(f'public/cities/{ctx.city}/v3/index.json')['dict']['styles']
    used = {styles[b['style']] for k in start_tiles(ctx, e) for b in ctx.json(k).get('buildings', []) if isinstance(b.get('style'), int)}
    d = 'public/facades/walls/'
    return {k for s in used for k in (f'{d}{s}.png', f'{d}{s}-far.png') if ctx.exists(k)}


RULES = {k.replace('_', '-'): v for k, v in list(globals().items()) if callable(v) and getattr(v, '__module__', '') == __name__ and k not in ('manifest', 'glb_images')}
