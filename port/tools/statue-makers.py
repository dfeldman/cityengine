#!/usr/bin/env python3
"""build/live/statue-makers.tsv: which model made the shape (and the paint) of each statue model of both cities' lists. makers.json is read off the state.json files of ~/assetkit/.img2glb/work on ml1.
python3 tools/statue-makers.py makers.json"""
import collections, glob, json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); A = os.path.expanduser('~/assetkit/'); W = json.load(open(sys.argv[1])); I = {}
OWN = {**{k: ('Hunyuan3D 2.1', 'none (one colour)') for k in ('bh2-forgerons', 'bh2-electricite', 'bh2-commerce', 'bh2-science', 'bh2-travail', 'bh2-france')}, 'bh2-nautes': ('Trellis2', 'none (one colour)'),
       **{f'mir2-{k}': ('Trellis2', 'none (one colour)') for k in ('abondance', 'commerce', 'navigation', 'ville')}}
CUT = {'concorde-body-bordeaux': 'bordeaux', 'concorde-body-lyon': 'lyon', 'concorde-nantes': 'nantes', 'concorde-marseille': 'marseille'}


def name(m):
    m = (m or '').lower()
    return 'Hunyuan3D 2.1' if 'hunyuan3d-2' in m else 'Hunyuan3D mini turbo' if 'mini' in m else 'Trellis2' if 'trellis2' in m else 'Tripo' if 'tripo' in m else ''


def walk(j):
    if isinstance(j, dict):
        if 'id' in j and ('aiModel' in j or 'aiTool' in j or 'generator' in j): I.setdefault(j['id'], j)
        for v in j.values(): walk(v)
    elif isinstance(j, list):
        for v in j: walk(v)


def shape_of(i):
    """(shape model, paint model, where it is recorded)"""
    if i in OWN: return *OWN[i], 'build/statues-recipe'
    if i in CUT: return *shape_of(CUT[i])[:2], 'cut from ' + CUT[i]
    for c in ('guided', 'paris', 'sf'):
        if f'{c}/{i}' in W:
            s, t = W[f'{c}/{i}']; n = sorted({name(x.split(' ')[-1] if len(x) > 80 else x) for x in s} - {''})
            if n: return ' + '.join(n), ' + '.join(sorted({name(x) for x in t} - {''})) or 'none', f'work/{c}'
    j = I.get(i, {}); n = name(j.get('aiModel')) or name(j.get('aiTool')) or ('Tripo' if 'tripo' in json.dumps(j).lower() else '')
    return n or 'not recorded', '', 'asset index' if n else ''


def main():
    for f in glob.glob(A + 'indexes/*.json'): walk(json.load(open(f)))
    out = []
    for city, reg, lists in (('Paris', 'paris', ('paris-statues', 'paris-statues-img2glb')), ('San Francisco', 'sf', ('san-francisco-statues',))):
        M = json.load(open(f'{HERE}/../assets/statue-models-{reg}.json'))['models']; used = collections.Counter(r.get('asset') for l in lists for r in json.load(open(f'{HERE}/../../public/landmarks/{l}.json')))
        for i in sorted(set(M) | {u for u in used if u}): out.append((city, i, used[i], *shape_of(i)))
    with open(f'{HERE}/../build/live/statue-makers.tsv', 'w') as f:
        f.write('city\tmodel\tplaced\tshape made with\tpaint made with\trecorded in\n'); [f.write('\t'.join(map(str, r)) + '\n') for r in out]
    for t, q in (('placed in the game', [r for r in out if r[2]]), ('in the library, not placed', [r for r in out if not r[2]])): print(t, dict(collections.Counter((r[0], r[3]) for r in q)))
    print('not recorded, placed:', [r[1] for r in out if r[2] and r[3] == 'not recorded'][:60])


main()
