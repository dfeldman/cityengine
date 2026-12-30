#!/usr/bin/env python3
"""Every outside asset we know of, with all we know about it, in one page: runtime/web-site/CREDITS.html.

    python3 runtime/tools/credits-page.py            write the page, print the counts and the gaps
    python3 runtime/tools/credits-page.py --fetch    first ask Wikimedia Commons for makers and licences our lists lack
    python3 runtime/tools/credits-page.py --gaps     also list every entry without a licence or a maker

Comprehensive on purpose: an asset that is recorded but no longer used is listed too. Sources (each a function below):
the assetmgr indexes of assetkit, avatarkit and this repo; the statue credit lists and reference photographs; the placed
statues (their sculptors); surfaces; fonts; clothes, cars, plants, places; sounds; map data; software; the AI tools.
Sibling checkouts: ASSETKIT_DIR, AVATARKIT_DIR (default: beside the main checkout). Hand-written entries: HAND below."""
import collections, glob, html, json, os, re, sys, urllib.parse

HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(HERE, '../..')); HOME = os.path.expanduser('~')
KIT = os.environ.get('ASSETKIT_DIR', os.path.join(HOME, 'assetkit')); AVA = os.environ.get('AVATARKIT_DIR', os.path.join(HOME, 'avatarkit'))
OUT = os.path.join(REPO, 'runtime/web-site/CREDITS.html')

LICENCES = {
    'CC0-1.0': 'https://creativecommons.org/publicdomain/zero/1.0/', 'ODbL-1.0': 'https://opendatacommons.org/licenses/odbl/1-0/',
    'PDDL-1.0': 'https://opendatacommons.org/licenses/pddl/1-0/', 'OFL-1.1': 'https://openfontlicense.org/', 'MIT': 'https://opensource.org/license/mit',
    'Apache-2.0': 'https://www.apache.org/licenses/LICENSE-2.0', 'Zlib': 'https://opensource.org/license/zlib', 'BSD-3-Clause': 'https://opensource.org/license/bsd-3-clause',
    'ISC': 'https://opensource.org/license/isc-license-txt', 'CDLA-Permissive-2.0': 'https://cdla.dev/permissive-2-0/',
    'etalab-2.0': 'https://www.etalab.gouv.fr/licence-ouverte-open-licence/',
}
SECTIONS = ['Map, height and place data', 'Statues and sculpture', 'People and clothes', 'Movement', 'Cars', 'Plants', 'Trees, leaves, bark and rock: textures',
            'Surfaces and sky', 'Fonts and symbols', 'Sounds', 'Software', 'Tools that made models and pictures', 'Reference photographs', 'Other']

# What no list in the repo holds in a form a script can read. name, section, maker, licence, page, note
HAND = [
    ('OpenStreetMap', 0, '© OpenStreetMap contributors', 'ODbL-1.0', 'https://www.openstreetmap.org/copyright', 'Streets, buildings and their tags, parks, water, trees, shops and their names, statues, crossings. Our baked city files are made from it. Extracts from Geofabrik (https://download.geofabrik.de/) and the Overpass API.'),
    ('AWS Terrain Tiles', 0, 'Mapzen, Tilezen and the agencies they draw on (USGS, NOAA, IGN and others)', 'see page', 'https://github.com/tilezen/joerd/blob/master/docs/attribution.md', 'Heights of the ground.'),
    ('IGN: LiDAR HD, BD TOPO, BD ORTHO', 0, 'IGN, Institut national de l’information géographique et forestière', 'etalab-2.0', 'https://geoservices.ign.fr/', 'Paris: heights of roofs, roads, bridges and quays; aerial pictures looked at while modelling.'),
    ('Overture Maps: places', 0, 'Overture Maps Foundation, with data from Foursquare, Meta, Microsoft and others', 'CDLA-Permissive-2.0', 'https://docs.overturemaps.org/attribution/', 'Shops, restaurants and offices. Changed: filtered, matched to OpenStreetMap, names fitted to signs.'),
    ('BDCOM 2023, the survey of Paris shops', 0, 'Apur, Ville de Paris, CCI Paris Île-de-France', 'ODbL-1.0', 'https://opendata.apur.org/', 'What kind of shop stands where in Paris.'),
    ('Registered Business Locations; Taxable Commercial Spaces', 0, 'DataSF, City and County of San Francisco', 'PDDL-1.0', 'https://datasf.org/opendata/', 'What kind of shop stands where in San Francisco. Private names left out.'),
    ('Fichier des prénoms', 0, 'INSEE', 'etalab-2.0', 'https://www.insee.fr/fr/statistiques/7633685', 'First names, only used to keep private names off signs.'),
    ('Wikidata', 0, 'Wikidata contributors', 'CC0-1.0', 'https://www.wikidata.org/', 'Places, names, sculptors and dates of statues.'),
    ('Panoramax', 0, 'Panoramax contributors (IGN, OpenStreetMap France and others)', 'see page', 'https://panoramax.fr/', 'Street photographs looked at to compare streets and choose building styles; none is in the game.'),
    ('100STYLE', 3, 'Ian Mason, Sebastian Starke, Taku Komura', 'CC-BY-4.0', 'https://www.ianxmason.com/100style/', 'Walking and running. Changed: cut to loops, moved to our skeleton.'),
    ('Universal Animation Library', 3, 'Quaternius', 'CC0-1.0', 'https://quaternius.com/', 'Standing, sitting and talking poses.'),
    ('Generic passenger car pack', 4, 'Comrade1280', 'CC-BY-4.0', 'https://sketchfab.com/comrade1280', 'Changed: lettering left out, repainted, resized, simplified.'),
    ('Generic civil service vehicles pack', 4, 'Comrade1280', 'CC-BY-4.0', 'https://sketchfab.com/comrade1280', 'Changed: lettering left out, repainted, resized, simplified.'),
    ('Noto Emoji', 8, 'Google', 'OFL-1.1', 'https://github.com/googlefonts/noto-emoji', 'Pictures of the orders. Parts of the project are under Apache 2.0.'),
    ('FLUX', 11, 'Black Forest Labs', 'see page', 'https://bfl.ai/', 'Pictures for murals, posters, food, small props, newsstand covers, painted truck sides, and the invented statues and fountains that stand where only "a statue" is mapped. Run on our own machine.'),
    ('Hunyuan3D 2.1', 11, 'Tencent', 'Tencent Hunyuan 3D 2.1 Community License', 'https://github.com/Tencent-Hunyuan/Hunyuan3D-2.1', 'Shapes of many statues, from the photographs named here.'),
    ('TRELLIS.2', 11, 'Microsoft', 'see page', 'https://github.com/microsoft/TRELLIS.2', 'Shapes and paint of statues, food and small props.'),
    ('Tripo', 11, 'VAST', 'see page', 'https://www.tripo3d.ai/', 'Models of some statues, ships and boats, from pictures.'),
    ('Modly', 11, 'the Modly project', 'see page', '', 'The program that ran the model makers on our own machine.'),
    ('Blender', 11, 'Blender Foundation', 'GPL-3.0-or-later (the program, not what it makes)', 'https://www.blender.org/', 'Repairing and simplifying models.'),
]
SOFTWARE = {'sokol': ('Andre Weissflog', 'Zlib', 'https://github.com/floooh/sokol'), 'stb': ('Sean Barrett', 'MIT', 'https://github.com/nothings/stb'), 'stb_vorbis': ('Sean Barrett', 'MIT', 'https://github.com/nothings/stb/blob/master/stb_vorbis.c'),
            'cgltf': ('Johannes Kuhlmann', 'MIT', 'https://github.com/jkuhlmann/cgltf'), 'meshoptimizer': ('Arseny Kapoulkine', 'MIT', 'https://github.com/zeux/meshoptimizer'),
            'astc-encoder': ('Arm Limited', 'Apache-2.0', 'https://github.com/ARM-software/astc-encoder'), 'libwebp': ('Google', 'BSD-3-Clause', 'https://chromium.googlesource.com/webm/libwebp'),
            'streets-gl': ('StrandedKitty', 'MIT', 'https://github.com/StrandedKitty/streets-gl'), 'babylon-ktx2decoder': ('Babylon.js contributors', 'Apache-2.0', 'https://github.com/BabylonJS/Babylon.js'),
            'emscripten': ('Emscripten contributors', 'MIT', 'https://emscripten.org/')}

entries, dropped, left = [], collections.Counter(), collections.Counter()


def read(p, d=None):
    try: return open(p, encoding='utf-8', errors='replace').read()
    except OSError: return d


def load(p):
    t = read(p)
    if t is None: missing.append(os.path.relpath(p, HOME)); return None
    return json.loads(t)


missing = []
PRIVATE = re.compile(r'(/Users/|~/|/scratch|192\.168\.|\.internal\b|localhost|ml1\b|dfeldman|\bowner\b|OWNER|worktree)')


def clean(t):
    """A note as the world may read it: sentences that name our machines, folders or people go."""
    if not t: return ''
    t = re.sub(r'\s+', ' ', str(t)).strip(); t = re.sub(r'[\w.+-]+@[\w-]+\.[\w.]+', '', t)
    return ' '.join(s for s in re.split(r'(?<=[.;])\s+', t) if not PRIVATE.search(s)).strip()


def licence(t):
    """One spelling: SPDX-like where we can tell."""
    if not t: return ''
    s = str(t).strip().rstrip('.'); u = s.upper().replace('_', '-')
    if re.search(r'PUBLIC DOMAIN|^PD\b', u): return 'Public domain'
    if re.match(r'CC[ -]?0', u): return 'CC0-1.0'
    m = re.match(r'CC[ -]BY((?:-(?:NC|SA|ND))*)[ -]?(\d\.\d)?(?:[ -]([A-Z]{2}))?', u)
    if m: return 'CC-BY' + m[1] + (f'-{m[2]}' if m[2] else '') + (f'-{m[3]}' if m[3] else '')
    for k, v in (('OFL', 'OFL-1.1'), ('ODBL', 'ODbL-1.0'), ('APACHE', 'Apache-2.0'), ('PDDL', 'PDDL-1.0')):
        if k in u: return v
    return s


def licence_url(l):
    m = re.fullmatch(r'CC-(BY(?:-NC|-SA|-ND)*)-(\d\.\d)(?:-([A-Z]{2}))?', l)
    if m: return f'https://creativecommons.org/licenses/{m[1].lower()}/{m[2]}/' + (m[3].lower() + '/' if m[3] else '')
    return LICENCES.get(l)


def page_name(u):
    return urllib.parse.unquote(u.split('/')[-1]).replace('_', ' ').removeprefix('File:') if u else ''


def add(section, name, maker='', lic='', page='', **more):
    """more: any further facts, shown as they are ('Made from', 'Changed', 'Size' …); empty ones are left out."""
    if isinstance(section, int): section = SECTIONS[section]
    pages = [p for p in (page if isinstance(page, list) else [page]) if p and str(p).startswith('http')]
    entries.append({'section': section, 'name': clean(name) or '(no name)', 'maker': clean(maker), 'licence': licence(lic), 'pages': list(dict.fromkeys(pages)),
                    'more': {k.replace('_', ' '): v for k, v in ((k, clean(v)) for k, v in more.items()) if v}})


def attribution(t):
    """'Made from "FILE" by WHO (URL), LICENCE' -> its parts."""
    m = re.match(r'(?:Made from )?"(.+?)" by (.+?) \((https?://.+?)\),? ?(.*)$', t or '', re.S)
    return (m[1], m[2], m[3], m[4]) if m else None


# ---- the sources ----

def section_of(index, a):
    kind, sub = a.get('type'), a.get('subtype') or ''
    if 'sound' in index or kind == 'audio': return 'Sounds'
    if 'avatarkit' in index: return 'Movement' if sub == 'animation' else 'People and clothes'
    if 'models' in index or 'statue' in index: return 'Statues and sculpture'
    if 'texture' in index or 'texture' in sub: return 'Trees, leaves, bark and rock: textures'
    return 'Other'


def from_indexes():
    not_free = load(os.path.join(REPO, 'runtime/tools/not-free-models.json')) or {}
    blocked, review = not_free.get('blocked', {}), not_free.get('review', {})
    files = sorted(glob.glob(f'{KIT}/indexes/*.json') + glob.glob(f'{AVA}/indexes/*.json') + glob.glob(f'{REPO}/indexes/*.json'))
    if not files: missing.append('asset indexes')
    for f in files:
        j = load(f); d = j.get('defaults', {}); index = os.path.basename(f)
        for a in j.get('assets', []):
            outside = a.get('sourceUrl') or a.get('attribution') or a.get('artist') or a.get('aiTool')
            if not outside or a.get('artist') == 'CityEngine': dropped['our own, ' + index] += 1; continue
            if a['id'] in blocked: dropped['blocked: no free licence'] += 1; continue
            if index == 'asset-index-avatarkit-targets.json': targets.append(a); continue
            sec = section_of(index, a); at = attribution(a.get('attribution')); lic = a.get('license') or ''
            made = sec == 'Statues and sculpture'
            if not lic and at: lic = at[3]
            if not lic and re.search(r'\bCC0\b', a.get('attribution') or ''): lic = 'CC0'
            if a['id'] in review: lic = review[a['id']].get('licence') or lic
            if not lic and not made: lic = d.get('license') or ''
            files_ = [x for x in a.get('assetFiles', []) if not x.get('isDeleted')]
            size = '' if not files_ else f"{len(files_)} file{'s' * (len(files_) > 1)}, {', '.join(sorted({x.get('fileFormat', '?') for x in files_}))}, {sum(x.get('size', 0) for x in files_) / 1e6:.1f} MB"
            dims = ' x '.join(f'{a[k]:g}' for k in ('length', 'width', 'height') if isinstance(a.get(k), (int, float)))
            ex = next((v for v in (a.get('extra') or {}).values() if isinstance(v, dict)), {})
            urls = [a.get('sourceUrl')] + (a.get('aiSourceUrls') or [])
            add(sec, a.get('name') or a['id'], (at[1] if at else '') or ('' if made else a.get('artist')) or (a.get('attribution') if not at else '') or '', lic, urls,
                Artist_of_the_work=a.get('artist') if made else '', Made_from=f'"{at[0]}"' if at else '', Credit_line=a.get('attribution') if at or (made and a.get('attribution')) else '',
                Description=a.get('description'), Notes=a.get('notes'), Kind=a.get('subtype'), Pack=ex.get('pack'), Length_x_width_x_height_in_metres=dims,
                Recorded_title=ex.get('title'), Model_made_with=', '.join(str(x) for x in (a.get('aiTool'), a.get('aiModel')) if x), Fetched=a.get('downloadDate'),
                Files=size, Id=a['id'])


targets = []


def from_targets():
    by = collections.defaultdict(list)
    for a in targets: by[(a.get('artist') or a.get('attribution') or 'MakeHuman team', a.get('license') or 'CC0-1.0', a.get('sourceUrl') or 'http://www.makehumancommunity.org/')].append(a.get('name') or a['id'])
    for (who, lic, url), names in by.items():
        add('People and clothes', f'MakeHuman body shapes ({len(names)})', who, lic, url, Contains=', '.join(sorted(names)), Changed='Converted for our own people.')


def md_rows(text):
    """The rows of every markdown table: list of cells."""
    for line in (text or '').splitlines():
        if line.startswith('|') and not re.match(r'\|[\s:|-]+\|$', line): yield [c.strip() for c in line.strip().strip('|').split(' | ')]


def links(cell): return re.findall(r'\[(.+?)\]\((https?://[^)]+)\)', cell)


def from_statue_lists():
    for row in md_rows(read(f'{REPO}/docs/credits/statues.md')):
        if len(row) < 3 or row[0] == 'statue': continue
        at = attribution(' | '.join(row[2:]))
        add(1, row[0], at[1] if at else '', row[1], at[2] if at else '', Made_from=f'"{at[0]}"' if at else row[2], Credit_line=row[2], Changed='Cut out, turned into a model, simplified.')
    extra = load(f'{REPO}/runtime/tools/statue-credits-extra.json') or {}
    for who, photos in extra.get('models', {}).items():
        for name, lic, by, url in photos: add(1, who.replace('-', ' '), by, lic, url, Made_from=f'"{name}"', Changed='Cut out, turned into a model, simplified.', Id=who)


def from_placed():
    """Statues standing in the cities: what the placement notes say of the work itself."""
    for city, f in (('Paris', 'paris-statues'), ('Paris', 'paris-statues-img2glb'), ('San Francisco', 'san-francisco-statues'), ('Paris', 'paris-cemeteries')):
        j = load(f'{REPO}/public/landmarks/{f}.json')
        for r in j if isinstance(j, list) else []:
            if r.get('asset'): placed.setdefault(r['asset'], []).append((city, r))


placed = {}


def join_placed():
    by = {e['more'].get('Id'): e for e in entries if e['more'].get('Id')}
    for asset, rows in placed.items():
        city, r = rows[0]; e = by.get(asset); where = f"{city}, {r.get('lat')}, {r.get('lon')}" + (f' and {len(rows) - 1} more' if len(rows) > 1 else '')
        if e: e['more'].setdefault('Stands in', where); e['more'].setdefault('Placement note', clean(r.get('note')))
        else: add(1, r.get('name') or asset, Stands_in=where, Placement_note=r.get('note'), Id=asset)
    for e in entries: e['more'] = {k: v for k, v in e['more'].items() if v}


def from_recipes():
    """Photographs behind the statues made by hand from several pictures."""
    for f in sorted(glob.glob(f'{REPO}/data/statue-recipes/**/*', recursive=True)):
        if not f.endswith(('.md', '.json', '.txt', '.tsv')) or '_rejected' in f: continue
        slug = os.path.basename(os.path.dirname(f)).replace('-', ' '); t = read(f) or ''
        for u in sorted(set(re.findall(r'https?://(?:commons\.wikimedia\.org/wiki/File:|www\.flickr\.com/photos/)[^\s"\'<>|\\]+', t))): seen_url.append((slug, u.rstrip('.,;)')))


seen_url = []


def norm(u): return urllib.parse.unquote(u).replace(' ', '_').rstrip('/').lower()


def join_recipes():
    have = {norm(p) for e in entries for p in e['pages']}
    for slug, u in seen_url:
        if norm(u) in have: continue
        have.add(norm(u)); add('Reference photographs', page_name(u), '', '', u, Used_for=slug)


def from_reference_tsv():
    files = collections.OrderedDict()
    for line in (read(f'{REPO}/data/statue-picture-sources.tsv') or '').splitlines():
        c = line.split('\t')
        if len(c) >= 5: files.setdefault((c[3], c[4]), []).append((c[0], c[1]))
    for (title, tail), uses in files.items():
        if 'unrecorded' in title: dropped['reference with no record'] += 1; continue
        parts = [p.strip() for p in re.sub(r'^Wikimedia Commons\),?\s*', '', tail).split(',', 1)]
        lic = parts[0]; who = parts[1] if len(parts) > 1 else ''
        commons = 'wikimedia' in tail.lower(); url = 'https://commons.wikimedia.org/wiki/File:' + urllib.parse.quote(title.replace(' ', '_')) if commons else ''
        if not commons: lic, who = '', tail
        add('Reference photographs', title, who, lic, url, Used_for=', '.join(sorted({u[1].replace('-', ' ') for u in uses})), From='Wikimedia Commons' if commons else '')


def from_surfaces():
    for row in md_rows(read(f'{REPO}/docs/credits/surfaces.md')):
        if len(row) < 4 or row[0] == 'Layers': continue
        l = links(row[1]); add(7, l[0][0] if l else row[1], row[2], row[3], l[0][1] if l else '', Used_for=row[0].replace('_', ' ').lower(), Changed='Evened out, some made neutral, packed.')
    for name, base in (('assetkit', f'{KIT}/CREDITS.md'), ('rocks', f'{REPO}/public/rocks/textures/CREDITS.md')):
        if read(base) is None: missing.append(base.replace(HOME, '~')); continue
        for row in md_rows(read(base)):
            if row[0] in ('use', 'file'): continue
            ls = links(row[1]) if len(row) > 1 else []
            if name == 'rocks' and len(row) > 1 and not ls: ls = [(row[1], 'https://polyhaven.com/a/' + row[1])]
            for n, u in ls: add('Trees, leaves, bark and rock: textures', n.replace('_', ' '), 'Poly Haven', row[2] if len(row) > 2 else 'CC0', u, Used_for=row[0])


def from_avatar_credits():
    for row in md_rows(read(f'{AVA}/CREDITS.md')):
        if len(row) >= 5 and row[0] != 'Asset': add(2, row[0], row[2], row[3], 'http://www.makehumancommunity.org/', Kind=row[1], Pack=row[4], Changed='Converted for the web, simplified, recoloured.')


def from_game_page():
    """runtime/assets/credits/credits.html: the paragraphs that name clothes, plants."""
    t = read(f'{REPO}/runtime/assets/credits/credits.html') or ''
    m = re.search(r'Clothes:(.*?)by\s*(?:<[^>]+>)?\s*Style3D', t, re.S)
    for u, n in re.findall(r'<a[^>]*href="([^"]+)"[^>]*>(.*?)</a>', m[1] if m else '', re.S):
        add(2, html.unescape(re.sub('<[^>]+>', '', n)), 'Style3D CG', 'CC-BY-4.0', html.unescape(u), Kind='outfit', Changed='Fitted to other bodies, simplified, recoloured.')
    plain = html.unescape(re.sub(r'<[^>]+>', ' ', t)); m = re.search(r'Pots and plants:(.*?)Sky:', plain, re.S)
    for names, who in re.findall(r'([A-Z][^();:]*?)\s*\(([^)]*)\)', re.sub(r'^.*?by us:', '', re.sub(r'\s+', ' ', m[1])) if m else ''):
        add(5, names.strip(' ,'), who + ', Poly Haven', 'CC0', 'https://polyhaven.com/models', Changed='Thinned to three levels of detail, pictures made smaller.')
    add(7, 'Sky pictures', 'Poly Haven', 'CC0', 'https://polyhaven.com/hdris')


def from_fonts():
    for f in sorted(glob.glob(f'{REPO}/runtime/assets/signs/licences/*') + glob.glob(f'{REPO}/runtime/engine/third_party/fonts/*')):
        n = os.path.basename(f); t = read(f, '')
        if not re.search(r'(OFL|LICEN[CS]E)', n, re.I): continue
        m = re.search(r'Copyright\s*(?:\(c\)|©)?\s*(.+)', t or '', re.I); stem = re.split(r'-(?:OFL|LICEN)', n)[0]
        add(8, stem, m[1].strip() if m and 'OFL' in n else ('Font Diner' if 'marker' in n else 'Astigmatic' if 'yellowtail' in n else ''), 'OFL-1.1' if 'OFL' in n else 'Apache-2.0',
            f'https://fonts.google.com/?query={stem}', Used_for='Lettering of signs' + (' in other scripts' if 'noto' in n else ''), Changed='Drawn into one page of letters.')


def from_sounds():
    for s in load(f'{REPO}/data/sound/sources.json') or []:
        if s.get('maker') == 'CityEngine': dropped['our own sounds'] += 1; continue
        add(9, s.get('title') or s.get('file'), s.get('maker'), s.get('licence'), s.get('page'), Used_for=': '.join(x for x in (s.get('group'), s.get('use')) if x),
            Uploaded=s.get('uploaded'), Fetched=s.get('downloaded'), Changed=s.get('changes') or s.get('changed'), Notes=s.get('note'))


def from_software():
    here = [os.path.basename(p) for p in glob.glob(f'{REPO}/runtime/engine/third_party/*') + glob.glob(f'{REPO}/src/vendor/*')] + ['emscripten'] + ['stb_vorbis'] * os.path.exists(f'{REPO}/runtime/engine/third_party/stb/stb_vorbis.c')
    for n in sorted(set(here)):
        if n in SOFTWARE: w, l, u = SOFTWARE[n]; add(10, n, w, l, u)
        elif n not in ('fonts', 'beacons'): add(10, n)
    pk = load(f'{REPO}/package.json') or {}; lock = (load(f'{REPO}/package-lock.json') or {}).get('packages', {})
    for part, use in (('dependencies', 'In the earlier version of the game'), ('devDependencies', 'Used while building')):
        for n in sorted(pk.get(part, {})):
            if n.startswith('@types/'): continue
            q = lock.get('node_modules/' + n, {}); w = json.loads(read(f'{REPO}/node_modules/{n}/package.json') or read(f'{HOME}/cityengine/node_modules/{n}/package.json') or '{}').get('author') or ''
            add(10, n, re.sub(r'\s*[<(].*', '', w if isinstance(w, str) else w.get('name', '')) or 'its contributors', q.get('license') or '', 'https://www.npmjs.com/package/' + n, Used_for=use, Version=q.get('version'))


COMMONS = os.path.join(REPO, 'data/credits-commons.json')   # what Commons says of files our own lists name without a maker or licence; --fetch adds to it


def from_commons(fetch):
    facts = json.loads(read(COMMONS) or '{}'); title = lambda e: next((page_name(p) for p in e['pages'] if 'commons.wikimedia.org/wiki/File:' in p), '')
    short = [e for e in entries if title(e) and not (e['maker'] and e['licence'])]; want = sorted({title(e) for e in short} - set(facts))
    if fetch and want:
        import time, urllib.request
        for i in range(0, len(want), 40):
            q = urllib.parse.urlencode({'action': 'query', 'format': 'json', 'prop': 'imageinfo', 'iiprop': 'extmetadata', 'iiextmetadatafilter': 'Artist|LicenseShortName|DateTimeOriginal', 'titles': '|'.join('File:' + w for w in want[i:i + 40])})
            j = json.load(urllib.request.urlopen(urllib.request.Request('https://commons.wikimedia.org/w/api.php', q.encode(), {'User-Agent': 'credits-list/1.0 (read-only script)'}), timeout=60))
            back = {n['to']: n['from'] for n in j['query'].get('normalized', [])}
            for g in j['query']['pages'].values():
                m = (g.get('imageinfo') or [{}])[0].get('extmetadata', {}); v = lambda k: re.sub(r'\s+', ' ', html.unescape(re.sub(r'<[^>]+>', ' ', m.get(k, {}).get('value', '')))).strip()
                facts[back.get(g['title'], g['title']).removeprefix('File:')] = [v('Artist')[:200], v('LicenseShortName'), v('DateTimeOriginal')[:40]]
            time.sleep(1)
        open(COMMONS, 'w', encoding='utf-8').write(json.dumps(facts, ensure_ascii=False, indent=0, sort_keys=True))
    for e in short:
        f = facts.get(title(e))
        if not f: continue
        e['maker'] = e['maker'] or clean(f[0]); e['licence'] = e['licence'] or licence(f[1])
        if f[2]: e['more'].setdefault('Taken', f[2])


# ---- the page ----

def merge():
    """The same thing from two lists becomes one entry; the fuller record leads."""
    out = collections.OrderedDict()
    by_page = ('Reference photographs', 'Sounds')
    order = sorted(entries, key=lambda e: -len(e['more']) - 2 * bool(e['licence']) - bool(e['maker']))
    plain = lambda s: re.sub(r'\W+', '', s.lower())
    for e in order:
        if e['section'] == 'Statues and sculpture': key = (e['section'], norm(e['pages'][0]) if e['pages'] else '', plain(e['name']))
        else: key = (e['section'], norm(e['pages'][0]) if e['section'] in by_page and e['pages'] else '', '' if e['section'] in by_page and e['pages'] else plain(e['name']), plain(e['maker'])[:12] if e['section'] not in by_page + ('Trees, leaves, bark and rock: textures',) else '')
        o = out.get(key)
        if not o: out[key] = e; continue
        dropped['named twice'] += 1
        for k in ('maker', 'licence'): o[k] = o[k] or e[k]
        o['pages'] = list(dict.fromkeys(o['pages'] + e['pages']))
        for k, v in e['more'].items():
            if k not in o['more']: o['more'][k] = v
            elif k == 'Used for' and v not in o['more'][k]: o['more'][k] += '; ' + v
    return sorted(out.values(), key=lambda e: (SECTIONS.index(e['section']) if e['section'] in SECTIONS else 99, e['name'].lower()))


CSS = '''body{margin:0;background:#0b0e1c;color:#dfe5f5;font:15px/1.5 system-ui,sans-serif}main{max-width:1000px;margin:0 auto;padding:32px 20px}h1{margin:0 0 8px}h2{margin:40px 0 8px;border-bottom:1px solid #2a3154;padding-bottom:6px}
a{color:#5fd0f5}nav{columns:2;margin:20px 0}nav a{display:block}article{padding:10px 0;border-bottom:1px solid #1b2140}h3{margin:0;font-size:16px}p{margin:2px 0}.by{color:#fff}
dl{margin:4px 0 0;display:grid;grid-template-columns:max-content 1fr;gap:0 12px;font-size:13px;color:#aab4d4}dt{color:#7f8ab0}dd{margin:0;overflow-wrap:anywhere}.n{color:#7f8ab0;font-weight:400;font-size:14px}
input{width:100%;box-sizing:border-box;padding:10px;font:inherit;background:#141a33;color:inherit;border:1px solid #2a3154;border-radius:8px}@media(max-width:600px){nav{columns:1}dl{grid-template-columns:1fr}dt{margin-top:4px}}'''
JS = '''const q=document.querySelector('input'),a=[...document.querySelectorAll('article')];q.oninput=()=>{const w=q.value.toLowerCase().split(/\\s+/);for(const e of a){e._t??=e.textContent.toLowerCase();e.hidden=!w.every(x=>e._t.includes(x))}for(const s of document.querySelectorAll('section'))s.hidden=!s.querySelector('article:not([hidden])')}'''


def write(rows):
    h = html.escape; by = collections.OrderedDict((s, []) for s in SECTIONS)
    for e in rows: by.setdefault(e['section'], []).append(e)
    o = ['<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="robots" content="noindex"><title>Cycle Dash: credits</title><style>', CSS, '</style></head><body><main><h1>Credits</h1>',
         f'<p>{len(rows):,} things made by others that went into Cycle Dash or were used while making it, with what we know about each. Some are no longer in the game. Thank you to everyone named here.</p>',
         '<p>Models of statues were made from photographs and keep the licence of their photograph. Mistakes are ours: where a field is missing, we have no record of it.</p><input type="search" placeholder="Search names, makers, licences" aria-label="Search"><nav>']
    slug = lambda s: re.sub(r'\W+', '-', s.lower()).strip('-')
    o += [f'<a href="#{slug(s)}">{h(s)} <span class="n">{len(v):,}</span></a>' for s, v in by.items() if v]; o.append('</nav>')
    for s, v in by.items():
        if not v: continue
        o.append(f'<section><h2 id="{slug(s)}">{h(s)} <span class="n">{len(v):,}</span></h2>')
        for e in v:
            u = licence_url(e['licence']); lic = (f'<a href="{h(u)}">{h(e["licence"])}</a>' if u else h(e['licence'])) if e['licence'] else 'licence not recorded'
            o.append(f'<article><h3>{h(e["name"])}</h3><p><span class="by">{h(e["maker"]) or "maker not recorded"}</span> · {lic}</p>')
            facts = [('Source', ' '.join(f'<a href="{h(p)}">{h(urllib.parse.unquote(p)[:110])}</a>' for p in e['pages']))] if e['pages'] else []
            note = e['more'].get('Source') == 'probably this picture'
            if note and facts: facts = [('Source', 'probably this picture: ' + facts[0][1])]
            facts += [(k, h(v)) for k, v in e['more'].items() if not (note and k == 'Source')]
            if facts: o.append('<dl>' + ''.join(f'<dt>{h(k)}</dt><dd>{v}</dd>' for k, v in facts) + '</dl>')
            o.append('</article>')
        o.append('</section>')
    o += ['</main><script>', JS, '</script></body></html>']
    os.makedirs(os.path.dirname(OUT), exist_ok=True); open(OUT, 'w', encoding='utf-8').write('\n'.join(o))


def main():
    from_indexes(); from_targets(); from_statue_lists(); from_placed(); join_placed(); from_surfaces(); from_avatar_credits(); from_game_page(); from_fonts(); from_sounds(); from_software()
    for n, s, who, lic, page, note in HAND: add(s, n, who, lic, page, Notes=note)
    from_reference_tsv(); from_recipes(); join_recipes(); from_commons('--fetch' in sys.argv)
    rows = merge()
    found = json.loads(read(os.path.join(REPO, 'data/tripo-pictures.json')) or '{}')   # the Wikipedia pictures since traced, graded 'sure' or 'likely'
    for e in rows:
        f = found.get(e['more'].get('Id'))
        if not f or e['section'] != 'Statues and sculpture' or e['licence']: continue
        e['maker'], e['licence'], e['pages'] = clean(f['by']), licence(f['licence']), [f['page']]; e['more']['Made from'] = f'"{f["file"]}"'
        if f['grade'] != 'sure': e['more']['Source'] = 'probably this picture'
    for e in rows:   # the owner, 24 Dec 2026: every picture given to Tripo came from Wikipedia; which file was not written down
        if e['section'] == 'Statues and sculpture' and not e['pages'] and not e['licence']:
            tripo = 'tripo' in ' '.join(e['more'].values()).lower(); left['Tripo, picture from Wikipedia' if tripo else e['name']] += 1
            if tripo: e['maker'] = e['maker'] or 'a Wikipedia photographer, name not recorded'; e['licence'] = 'that of the Wikipedia picture, not recorded'; e['more']['Made from'] = 'A picture from Wikipedia; which one was not recorded.'
    write(rows)
    count = lambda f: collections.Counter(e['section'] for e in rows if f(e))
    total, nolic, nomaker = count(lambda e: 1), count(lambda e: not e['licence']), count(lambda e: not e['maker'])
    print(f"{'section':45} {'all':>6} {'no licence':>11} {'no maker':>9}")
    for s in SECTIONS: print(f'{s:45} {total[s]:6} {nolic[s]:11} {nomaker[s]:9}')
    print(f"{'total':45} {len(rows):6} {sum(nolic.values()):11} {sum(nomaker.values()):9}   {os.path.getsize(OUT) / 1e6:.1f} MB  {os.path.relpath(OUT, REPO)}")
    print('statues without a source page:', dict(left)); print('left out:', dict(dropped)); print('not found:', missing or 'nothing')
    if '--gaps' in sys.argv:
        for e in rows:
            if not e['licence'] or not e['maker']: print(f"{e['section'][:12]} | {e['name'][:60]} | {e['maker'][:30]} | {e['licence']} | {(e['pages'] or [''])[0][:70]}")


if __name__ == '__main__': main()
