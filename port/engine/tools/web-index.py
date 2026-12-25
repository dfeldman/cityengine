#!/usr/bin/env python3
"""web-index.py : port/build/web/index.txt, "size key" a line: what datafs.hpp's stat and list answer from in the browser. The files the packs hold (port/build/packs/lists) but for city tiles, which are only ever read, plus all that sits beside them."""
import glob, json, os, re
R = os.path.abspath(os.path.dirname(__file__) + '/../../..'); H = os.path.expanduser('~')
KITS = {'kits/assetkit/': os.environ.get('ASSETKIT_DIR', H + '/assetkit') + '/', 'kits/avatarkit/': H + '/avatarkit/'}
def disk(k): return next((d + k[len(p):] for p, d in KITS.items() if k.startswith(p)), R + '/' + k)
keys = {l.strip() for f in glob.glob(R + '/port/build/packs/lists/*.txt') for l in open(f)}; keys = {k for k in keys if k and not re.search(r'/v3/-?\d+_-?\d+\.', k)}
for d in {os.path.dirname(k) for k in keys} | {'port/assets'}:
    if d.endswith('/v3') or not os.path.isdir(disk(d)): continue
    for n in os.listdir(disk(d)):
        if n[0] != '.' and os.path.isfile(disk(d) + '/' + n): keys.add(d + '/' + n)
for d in ('public/traced', 'public/murals', 'public/affiches', 'public/flags', 'public/rocks', 'public/props', 'public/food', 'public/shop-interiors', 'public/facades', 'public/patches', 'public/landmarks', 'public/models', 'public/palms', 'public/roads', 'public/sftrees', 'public/sound', 'port/assets', 'port/tune', 'data'):   # newer than the packs' lists: whole
    for a, _, fs in os.walk(R + '/' + d, followlinks=True): keys |= {os.path.relpath(a, R) + '/' + n for n in fs if n[0] != '.'}
# the statues' models as the table the game reads names them: the packs' lists are older, and when the models moved to img2glb/webp nearly every pedestal on the site stood bare
for f in glob.glob(R + '/port/assets/statue-models-*.json'):
    for v in json.load(open(f))['models'].values(): keys |= {'kits/assetkit/' + v['path'].replace('{lod}', str(l)) for l in range(v.get('lods', 1)) if v.get('path')}
os.makedirs(R + '/port/build/web', exist_ok=True); n = 0
with open(R + '/port/build/web/index.txt', 'w') as o:
    for k in sorted(keys):
        if os.path.isfile(disk(k)): o.write('%d %s\n' % (os.path.getsize(disk(k)), k)); n += 1
print('web index: %d files' % n)
