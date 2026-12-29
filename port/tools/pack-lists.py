#!/usr/bin/env python3
"""Pack file lists from GP_FILELOG ride logs (port/ASSETS.md).

  pack-lists.py --logs DIR [--out port/build/packs/lists]

DIR holds, per city, <city>-mobile*.txt and <city>-desktop*.txt: GP_FILELOG=1 logs (`GP_FILE` lines) of the pack
sweep (main.gd --pack-sweep: every tile through the ride's own tile build, plus every start-time load) and of any
rides, all run with an empty GP_TEXCACHE so texture sources are read too. Every file matching a city and quality is
read. Writes shared.txt, <city>-basic.txt and <city>-advanced.txt. The rules (ASSETS.md Inventory):
- shared: every logged file that belongs to no city (kits, facades, roads, trees, signs, appearance data).
- <city>-basic: the city's whole tile folder (public/cities/<city>/, every tile) plus the city's files a mobile log reads.
- <city>-advanced: the city's files only a desktop log reads, plus placed statue models (all LODs) and shop interiors.
  An advanced pack never repeats a basic file.
- catalogues (CATALOGUES): an index a log read pulls in every file it lists, so a pick made at random or lazily (a
  crowd body's clothes, a plant) is never left to luck. Where they go: the cities whose logs read any of its entries
  (none: those that read the index; both: shared; one: that city), basic when a mobile log read them, else advanced.
"""
import argparse, fnmatch, glob, json, os, re, sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.dirname(__file__))
from importlib import import_module
bp = import_module('build-packs')  # its source() maps kits/ keys to the kit folders

CITIES = {'paris-centre': ('paris', 'versailles'), 'san-francisco': ('san-francisco', 'sf')}
STATUES = {'paris-centre': 'port/assets/statue-models-paris.json', 'san-francisco': 'port/assets/statue-models-sf.json'}


# read in every city whatever its name says (found by the pack-only proof rides): shared
SHARED_ANYWAY = ('port/data/landmarks/', 'src/city/paris-looks.json', 'src/render/paris/square-benches.json', 'port/assets/statue-models-', 'tools/sftrees/', 'public/sftrees/')


def city_of(rel):
    if rel.startswith(SHARED_ANYWAY):
        return None
    parts = rel.split('/')
    if rel.startswith('public/cities/'):
        return parts[2] if parts[2] in CITIES else None
    for city, tags in CITIES.items():
        for t in tags:
            if rel.startswith((f'public/landmarks/{t}', f'src/city/{t}', f'src/render/{t}', f'public/models/{t}/')):
                return city
    if rel.startswith('tools/sftrees/') or rel.startswith('public/landmarks/sf'):
        return 'san-francisco'
    if rel.startswith('port/assets/statue-models-'):
        return 'paris-centre' if 'paris' in rel else 'san-francisco'
    if rel.startswith('port/assets/mosaics/') or rel.startswith('src/city/paris'):
        return 'paris-centre'
    return None


def logged(logs, city, quality):
    """Every file the logs of this city and quality read (<city>-<quality>*.txt: the sweep and any rides)."""
    out = set()
    for path in sorted(glob.glob(f'{logs}/{city}-{quality}*.txt')):
        for line in open(path, errors='replace'):
            p = line.split()
            if len(p) >= 3 and p[0] == 'GP_FILE' and p[2] not in ('missing', 'outside', 'corrupt'):
                out.add(p[1])
    return out


def _strings(j):
    if isinstance(j, str):
        yield j
    elif isinstance(j, dict):
        for v in j.values():
            yield from _strings(v)
    elif isinstance(j, list):
        for v in j:
            yield from _strings(v)


FILE_REF = re.compile(r'^[\w./-]+\.(glb|gltf|bin|png|jpg|jpeg|webp|ktx2?|json)$')


def refs_files(base=None):
    """Every string in the index that names a file (`file`: "x.glb", "tex/a.png"), under `base` (default: the index's own folder)."""
    def f(rel, j):
        b = base or os.path.dirname(rel)
        return {f'{b}/{v}' for v in _strings(j) if FILE_REF.match(v)}
    return f


def refs_species(rel, j):
    """A generator library (treekit): each species it lists is species/<name>.json beside it."""
    d = os.path.dirname(rel)
    return {f'{d}/species/{t["species"]}.json' for t in j.get('trees', []) if isinstance(t, dict) and t.get('species')}


def refs_sets(rel, j):
    """The rows of landmarks: each set the index names is <set>.json beside it."""
    return {f'{os.path.dirname(rel)}/{s}.json' for s in j}


def refs_mh_assets(rel, j):
    """avatarkit's MakeHuman index (geo/avatarkit/assets.hpp): every asset's proxy, proxy/<kind>/<id>.bin, plus the hair
    textures (the only ones the port reads: crowd_port.cpp hairTexture), both resolutions."""
    d, out = os.path.dirname(rel), set()
    for a in j.get('assets', []):
        k, i = a.get('kind'), a.get('id')
        if not k or not i:
            continue
        out.add(f'{d}/proxy/{k}/{i}.bin')
        if k == 'hair':
            out |= {f'{d}/tex/hair/{i}.png', f'{d}/tex/hair/{i}.lo.png'}
    return out


def refs_mh_targets(rel, j):
    """avatarkit's modifiers: every target a macro or modifier can blend, targets/<t>.bin (assets.hpp:147)."""
    d = os.path.dirname(rel)
    return {f'{d}/targets/{v}.bin' for v in _strings(j) if '/' in v and not v.startswith('http') and ' ' not in v}


# Catalogues: (glob of the index's pack key, what it references, or None: listed on purpose, pulls in nothing)
CATALOGUES = [
    ('port/data/landmarks/index.json', refs_sets),                                       # tower_rows.hpp: a set is read when its first landmark is built
    ('kits/assetkit/public/plants/index.json', refs_files()),                            # plants.ts picks per bed
    ('public/props/index.json', refs_files('public/props')),                             # veg_port.h, goods_port.cpp: our own props
    ('public/food/index.json', refs_files('public/food')),                               # food_port.h: the orders in the bicycle's basket
    ('public/rocks/index.json', refs_files('kits/assetkit/public/rocks')),               # veg_port.h: the kit's rock GLBs
    ('kits/assetkit/tools/*/library.json', refs_species),                                # treekit generator species
    ('kits/avatarkit/public/mh/index.json', refs_mh_assets),                             # crowd bodies: random clothes, hair
    ('kits/avatarkit/public/mh/modifiers.json', refs_mh_targets),
    # tree GLB libraries: the device generates its trees (treekit; VEG_GLB=1 is a desktop test switch), so the 682 + 60 MB of
    # GLBs they list are not data; the few a generator cannot make are read per tile, and the sweep logs them
    ('kits/assetkit/public/trees/index.json', None),
    ('public/sftrees/index.json', None),
    # statue manifests: only placed models ship (statue_models below); city tile indexes: the whole folder ships
    ('port/assets/statue-models-*.json', None),
    ('public/cities/*', None),
]


def catalogue_refs(rel):
    for pat, fn in CATALOGUES:
        if fnmatch.fnmatch(rel, pat):
            if fn is None:
                return None
            j = json.load(open(bp.source(rel)))
            return {r for r in fn(rel, j) if os.path.isfile(bp.source(r))}
    if (fnmatch.fnmatch(rel, 'kits/assetkit/public/*/index.json') or fnmatch.fnmatch(rel, 'public/*/index.json')):
        raise SystemExit(f'{rel}: a catalogue index with no CATALOGUES rule: add one (what it references, or None)')
    return None


def walk(rel_dir):
    out = set()
    for d, _, fs in os.walk(os.path.join(REPO, rel_dir)):
        if d.endswith('/post/as') or '/post/as/' in d:   # maps in another city's dress: for developers only (postbake/dress.py)
            continue
        for f in fs:
            out.add(os.path.relpath(os.path.join(d, f), REPO))
    return out


STATUE_ENTRIES = {'paris-centre': ('paris-statues.json', 'paris-statues-img2glb.json', 'versailles-vases.json'),
                  'san-francisco': ('san-francisco-statues.json', 'san-francisco-statues-img2glb.json')}


def placed_assets(city):
    """Statue assets a placement in the city's own box uses (statues_port.cpp reads these entry files): only these
    ship, not every model in the manifest (owner, 2026-12-16: "only if they're really used")."""
    bb = bp.city_bbox(city)
    out = set()
    for f in STATUE_ENTRIES[city]:
        p = os.path.join(REPO, 'public/landmarks', f)
        if not os.path.exists(p):
            continue
        j = json.load(open(p))
        ents = j if isinstance(j, list) else next((v for v in j.values() if isinstance(v, list)), [])
        for e in ents:
            if not e.get('asset') and not e.get('model'):
                continue
            # (an attached statue stands on a landmark, so it has no place of its own: always used)
            if 'lat' in e and bb and not (bb['lat0'] <= e['lat'] <= bb['lat1'] and bb['lon0'] <= e['lon'] <= bb['lon1']):
                continue
            # a hand-made GLB (statues_port.cpp: `model`, no asset) is <repo>/public/models/<model>
            out.add(e['asset'] if e.get('asset') else 'public/models/' + e['model'])
    return out


def statue_models(city):
    # every manifest, as statues_port.cpp and TS modelInfo read them: guided sf-* models sit in the Paris manifest
    models = {}
    for rel in STATUES.values():
        p = os.path.join(REPO, rel)
        if os.path.exists(p):
            models.update(json.load(open(p)).get('models', {}))
    out, used = set(), placed_assets(city)
    out |= {u for u in used if u.startswith('public/models/') and os.path.isfile(bp.source(u))}
    used = {u for u in used if not u.startswith('public/models/')}
    missing = sorted(used - models.keys())
    if missing:
        raise SystemExit(f'{city}: placed statue assets in no manifest: {missing[:10]}')
    for key, m in models.items():
        if key not in used:
            continue
        path, lods = m.get('path', ''), int(m.get('lods', 1) or 1)
        if not path:
            continue
        for lod in range(lods):
            rel = 'kits/assetkit/' + path.replace('{lod}', str(lod))
            if os.path.isfile(bp.source(rel)):
                out.add(rel)
    return out


BLOCKED = set(json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'not-free-models.json')))['blocked'])


def not_free(rel):
    """A file of a model made from a photograph that is not free (tools/not-free-models.json): in no pack, whatever asks for it."""
    return not BLOCKED.isdisjoint(p.split('.lod')[0].removesuffix('.glb') for p in rel.split('/'))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--logs', required=True)
    ap.add_argument('--out', default=os.path.join(REPO, 'port/build/packs/lists'))
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    shared, lists = set(), {}
    logs = {city: (logged(a.logs, city, 'mobile'), logged(a.logs, city, 'desktop')) for city in CITIES}
    for city, (mob, desk) in logs.items():
        if not mob or not desk:
            raise SystemExit(f'{city}: no mobile or no desktop log in {a.logs}')
    # catalogues: every file an index lists joins the logs of the cities (and qualities) that read the index or an entry of it
    cats = {}
    for city, (mob, desk) in logs.items():
        for r in mob | desk:
            if r not in cats:
                refs = catalogue_refs(r)
                if refs is not None:
                    cats[r] = refs
    extra_city = {}  # rel -> the city a catalogue's file belongs to (None: shared), whatever its path says
    for idx, refs in sorted(cats.items()):
        # the cities whose logs read one of its entries (a shared index such as rocks/ serves one city's landmarks); none: those reading the index
        readers = [c for c, (mob, desk) in logs.items() if (mob | desk) & refs] or [c for c, (mob, desk) in logs.items() if idx in mob | desk]
        mobile = any((logs[c][0]) & (refs | {idx}) for c in readers)
        owner = readers[0] if len(readers) == 1 else None
        new = 0
        for c in (readers if owner else list(CITIES)[:1]):
            m, d = logs[c]
            add = refs - m - d
            new += len(add)
            (m if mobile else d).update(add)
        for r in refs:
            extra_city[r] = owner
        print(f'catalogue {idx}: {len(refs)} files ({new} no log read), {owner or "shared"}, {"basic" if mobile else "advanced"}')
    global city_of
    path_city = city_of
    city_of = lambda r: extra_city[r] if r in extra_city else path_city(r)
    for city, (mob, desk) in logs.items():
        shared |= {r for r in mob | desk if city_of(r) is None}
        basic = walk(f'public/cities/{city}') | {r for r in mob if city_of(r) == city}
        tag = 'paris' if city == 'paris-centre' else 'sf'
        adv = ({r for r in desk if city_of(r) == city} | statue_models(city)
               | {r for r in walk('public/shop-interiors') if os.path.basename(r).startswith(tag)})
        lists[f'{city}-basic'] = basic
        lists[f'{city}-advanced'] = adv - basic
    # placed statue models are advanced, whatever reads them (a mobile sweep loads the ones near its stops; basic stays
    # small and degrades to bare pedestals): never shared or basic, even when a mobile log read them
    for city in CITIES:
        st = statue_models(city)
        shared -= st
        lists[f'{city}-basic'] -= st
        lists[f'{city}-advanced'] |= st
    # shop interiors live in the advanced packs, not shared, even when a ride logged them
    shared -= walk('public/shop-interiors')
    # custom 3D (extruded) landmark signs: each goes in the basic pack of the city whose builders name it (sign-extruded.mjs writes the index),
    # whether or not a logged ride loaded its tile; a sign both cities use (null) stays in shared
    ext = json.load(open(os.path.join(REPO, 'port/assets/signs/ext-index.json')))
    for name, city in ext.items():
        rel = f'port/assets/signs/ext-{name}.bin'
        if city in CITIES:
            lists[f'{city}-basic'].add(rel); shared.discard(rel); lists[f'{city}-advanced'].discard(rel)
        else:
            shared.add(rel)
    # the real shops (tools/poi/build.py): each city's in its basic pack, their licences with everything
    for city in CITIES:
        for rel in (f'port/assets/poi/{city}.bin', f'port/assets/poi/{city}-use.bin'):   # (and what each building is for, tools/building-use.py)
            if os.path.isfile(os.path.join(REPO, rel)):
                lists[f'{city}-basic'].add(rel); shared.discard(rel); lists[f'{city}-advanced'].discard(rel)
    if os.path.isfile(os.path.join(REPO, 'port/assets/poi/LICENSE.txt')):
        shared.add('port/assets/poi/LICENSE.txt')
    shared |= {'port/assets/cities.json', 'port/assets/signs/letters3d.bin', 'port/assets/bridges/masks.bin', 'port/assets/signs/letters.json', 'port/assets/signs/scripts.json', 'port/assets/signs/scripts.png', 'port/assets/signs/boards-fr.png', 'port/assets/signs/boards-en.png', 'port/assets/signs/glyphs-shop.json', 'port/assets/signs/glyphs-shop.png', 'port/assets/signs/near.json', 'port/assets/signs/near.webp'}  # the large name signs of both cities: also when no logged ride came by after they were added
    shared |= {'port/assets/signs/licences/' + f for f in os.listdir(os.path.join(REPO, 'port/assets/signs/licences'))}  # the shop fonts' licences go with their letters
    shared |= {'port/assets/credits/credits.html', 'docs/credits/paris-img2glb-statues.md'}  # the menu's credits page: no ride opens it
    lists['shared'] = shared
    shared = lists['shared'] = {r for r in shared if not not_free(r)}
    for k in lists:
        lists[k] = {r for r in lists[k] if not not_free(r)}
        if k != 'shared':
            lists[k] -= shared
    for k, v in sorted(lists.items()):
        with open(os.path.join(a.out, k + '.txt'), 'w') as f:
            f.write('\n'.join(sorted(v)) + '\n')
        size = sum(os.path.getsize(bp.source(r)) for r in v if os.path.isfile(bp.source(r)))
        print(f'{k}: {len(v)} files, {size / 1e6:.0f} MB')


if __name__ == '__main__':
    main()
