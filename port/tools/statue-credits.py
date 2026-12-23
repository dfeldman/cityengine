#!/usr/bin/env python3
"""The credit of every placed statue model that docs/credits/paris-img2glb-statues.md does not name yet, in a section of its own at its end (written anew each time).
tools/img2glb-statues.ts writes the rest of that file, but only for the rows it placed itself. python3 tools/statue-credits.py [--check]"""
import json, os, sys, urllib.parse
HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.join(HERE, '../..'); MD = os.path.join(REPO, 'docs/credits/paris-img2glb-statues.md')
INDEX = os.path.expanduser('~/assetkit/indexes/asset-index-assetkit-models-paris.json'); HEAD = '\n## Placed since, in the C++ game\n'
PARTS = {'concorde-body-bordeaux': 'bordeaux', 'concorde-body-lyon': 'lyon', 'concorde-nantes': 'nantes', 'concorde-marseille': 'marseille'}   # own-models.json: cut from these


def main():
    index = {}
    def walk(j):
        if isinstance(j, dict):
            if 'id' in j and 'attribution' in j: index[j['id']] = j
            for v in j.values(): walk(v)
        elif isinstance(j, list):
            for v in j: walk(v)
    walk(json.load(open(INDEX)))
    norm = lambda s: urllib.parse.unquote(s).replace('_', ' ')
    text = open(MD).read().split(HEAD)[0].rstrip('\n') + '\n'; have = norm(text); rows = []; bare = []
    ids = {PARTS.get(r['asset'], r['asset']) for f in ('paris-statues', 'paris-statues-img2glb') for r in json.load(open(os.path.join(REPO, f'public/landmarks/{f}.json'))) if r.get('asset')}
    extra = json.load(open(os.path.join(HERE, 'statue-credits-extra.json')))['models']
    names = {r['asset']: r['name'] for f in ('paris-statues', 'paris-statues-img2glb') for r in json.load(open(os.path.join(REPO, f'public/landmarks/{f}.json'))) if r.get('asset')}
    for i in sorted(ids):
        m = index.get(i); u = (m or {}).get('sourceUrl') or ''
        if not u:
            for name, lic, by, page in extra.get(i, []): rows.append(f'| {names[i]} | {lic} | Made from "{name}" by {by} ({page}), {lic} |'.replace('\n', ' '))
            if i not in extra: bare.append(i)
            continue
        if norm(u).split('File:')[-1] in have: continue
        rows.append(f"| {m['name']} | {m['license']} | {m['attribution']} |".replace('\n', ' '))
    print(f'{len(ids)} models placed, {len(rows)} credits added, {len(bare)} without a source in the index: {" ".join(bare)}')
    if '--check' not in sys.argv: open(MD, 'w').write(text + (HEAD + '\nBy port/tools/statue-credits.py. The seated cities of the Place de la Concorde: Marseille and Nantes stand on pavilions cut from the models of Lyon and Bordeaux.\n\n| statue | licence | made from |\n|---|---|---|\n' + '\n'.join(rows) + '\n' if rows else ''))


main()
