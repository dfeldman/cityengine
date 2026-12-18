#!/usr/bin/env python3
"""Pack file lists from GP_FILELOG ride logs (port/ASSETS.md).

  pack-lists.py --logs DIR [--out port/build/packs/lists]

DIR holds <city>-mobile.txt and <city>-desktop.txt for each city: the `GP_FILE` lines of rides run with
GP_FILELOG=1 and an empty GP_TEXCACHE, so texture sources are read too. Writes shared.txt, <city>-basic.txt and
<city>-advanced.txt. The rules:
- shared: every logged file that belongs to no city (kits, facades, roads, trees, signs, appearance data).
- <city>-basic: the city's whole tile folder (public/cities/<city>/, every tile, not only those a ride visited) plus
  the city's files a mobile ride reads.
- <city>-advanced: the city's files only a desktop ride reads, plus every statue model (all LODs) and shop interiors.
  An advanced pack never repeats a basic file.
"""
import argparse, json, os, sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
sys.path.insert(0, os.path.dirname(__file__))
from importlib import import_module
bp = import_module('build-packs')  # its source() maps kits/ keys to the kit folders

CITIES = {'paris-centre': ('paris', 'versailles'), 'san-francisco': ('san-francisco', 'sf')}
STATUES = {'paris-centre': 'port/assets/statue-models-paris.json', 'san-francisco': 'port/assets/statue-models-sf.json'}


# read in every city whatever its name says (found by the pack-only proof rides): shared
SHARED_ANYWAY = ('src/city/paris-looks.json', 'src/render/paris/square-benches.json', 'port/assets/statue-models-', 'tools/sftrees/', 'public/sftrees/')


def city_of(rel):
    if rel.startswith(SHARED_ANYWAY):
        return None
    parts = rel.split('/')
    if rel.startswith('public/cities/'):
        return parts[2] if parts[2] in CITIES else None
    for city, tags in CITIES.items():
        for t in tags:
            if rel.startswith(f'public/landmarks/{t}') or rel.startswith(f'src/city/{t}') or rel.startswith(f'src/render/{t}'):
                return city
    if rel.startswith('tools/sftrees/') or rel.startswith('public/landmarks/sf'):
        return 'san-francisco'
    if rel.startswith('port/assets/statue-models-'):
        return 'paris-centre' if 'paris' in rel else 'san-francisco'
    if rel.startswith('port/assets/mosaics/') or rel.startswith('src/city/paris'):
        return 'paris-centre'
    return None


def logged(path):
    out = set()
    if not os.path.exists(path):
        return out
    for line in open(path):
        p = line.split()
        if len(p) >= 3 and p[0] == 'GP_FILE' and p[2] not in ('missing', 'outside', 'corrupt'):
            out.add(p[1])
    return out


def walk(rel_dir):
    out = set()
    for d, _, fs in os.walk(os.path.join(REPO, rel_dir)):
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
            if not e.get('asset'):
                continue
            # (an attached statue stands on a landmark, so it has no place of its own: always used)
            if 'lat' in e and bb and not (bb['lat0'] <= e['lat'] <= bb['lat1'] and bb['lon0'] <= e['lon'] <= bb['lon1']):
                continue
            out.add(e['asset'])
    return out


def statue_models(city):
    # every manifest, as statues_port.cpp and TS modelInfo read them: guided sf-* models sit in the Paris manifest
    models = {}
    for rel in STATUES.values():
        p = os.path.join(REPO, rel)
        if os.path.exists(p):
            models.update(json.load(open(p)).get('models', {}))
    out, used = set(), placed_assets(city)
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


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--logs', required=True)
    ap.add_argument('--out', default=os.path.join(REPO, 'port/build/packs/lists'))
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    shared, lists = set(), {}
    for city in CITIES:
        mob, desk = logged(f'{a.logs}/{city}-mobile.txt'), logged(f'{a.logs}/{city}-desktop.txt')
        shared |= {r for r in mob | desk if city_of(r) is None}
        basic = walk(f'public/cities/{city}') | {r for r in mob if city_of(r) == city}
        tag = 'paris' if city == 'paris-centre' else 'sf'
        adv = ({r for r in desk if city_of(r) == city} | statue_models(city)
               | {r for r in walk('public/shop-interiors') if os.path.basename(r).startswith(tag)})
        lists[f'{city}-basic'] = basic
        lists[f'{city}-advanced'] = adv - basic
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
    # whole catalogues a ride picks from at random: a short ride reads only some (the 10-minute SF ride found 4 more)
    for cat in ('plants',):
        idx = 'kits/assetkit/public/' + cat + '/index.json'
        if idx in shared:
            import re
            for f in set(re.findall(r'[\w./-]+\.glb', open(bp.source(idx)).read())):
                rel = 'kits/assetkit/public/' + cat + '/' + f
                if os.path.isfile(bp.source(rel)):
                    shared.add(rel)
    lists['shared'] = shared
    for k in lists:
        if k != 'shared':
            lists[k] -= shared
    for k, v in sorted(lists.items()):
        with open(os.path.join(a.out, k + '.txt'), 'w') as f:
            f.write('\n'.join(sorted(v)) + '\n')
        size = sum(os.path.getsize(bp.source(r)) for r in v if os.path.isfile(bp.source(r)))
        print(f'{k}: {len(v)} files, {size / 1e6:.0f} MB')


if __name__ == '__main__':
    main()
