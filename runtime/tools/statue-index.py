#!/usr/bin/env python3
"""runtime/assets/statue-models-<region>.json: the slim model index statues.ts reads through assets.ts modelInfo (assetkit's asset-index-assetkit-models-<region>.json,
9 MB for Paris), plus where each model's LOD files live on this disk (relative to the asset kit's public/ folder; `{lod}` is the LOD number).
The C++ engine reads no KTX2: tools/ktx2webp.mjs keeps WebP copies in public/img2glb/webp, taken first.
San Francisco's lie in assets/models/sf under their hash names: copied to public/img2glb/sf/<id>/ first (the C++ game and ml1 read public/ only).
Copy of downloads, not a bake stage. Run:  python3 runtime/tools/statue-index.py [assetkit=/Users/dfeldman/assetkit]"""
import json, os, shutil, sys
kit = next((a.split('=', 1)[1] for a in sys.argv[1:] if a.startswith('assetkit=')), '/Users/dfeldman/assetkit')
out = os.path.join(os.path.dirname(__file__), '..', 'assets')
blocked = json.load(open(os.path.join(os.path.dirname(__file__), 'not-free-models.json')))['blocked']   # made from photographs that are not free: never in the index
for region in ('paris', 'sf'):
    idx = json.load(open(f'{kit}/indexes/asset-index-assetkit-models-{region}.json'))['assets']
    res, missing = {}, 0
    for a in idx:
        m = (a.get('extra') or {}).get('model')
        if a.get('isDeleted') or a.get('isTemp') or not a.get('id') or not m: continue
        i = a['id']
        if i in blocked: print('left out, source not free:', i); continue
        path = None
        for f in a.get('assetFiles', []) if region == 'sf' else []:
            q = f"{kit}/assets/models/sf/{f['filename']}"
            if f.get('isProd') and not f.get('isDeleted') and 'lod' in f and os.path.exists(q):
                to = f"{kit}/public/img2glb/sf/{i}/{i}.lod{f['lod']}.glb"
                if not os.path.exists(to) or os.path.getsize(to) != f['size']: os.makedirs(os.path.dirname(to), exist_ok=True); shutil.copyfile(q, to)
        for pat in (f'public/img2glb/webp/{i}/{i}.lod{{lod}}.glb', f'public/img2glb/sf/{i}/{i}.lod{{lod}}.glb', f'public/img2glb/paris/{i}/{i}.lod{{lod}}.glb', f'public/img2glb/guided/{i}/{i}.lod{{lod}}.glb', f'.assetmgr/modelpack/{i}.lod{{lod}}.glb'):
            if os.path.exists(f'{kit}/' + pat.replace('{lod}', '0')): path = pat; break
        if path is None: missing += 1
        e = {'front': m['front'], 'axis': m['scale']['axis'], 'metres': m['scale']['metres'], 'material': m.get('material', 'textured'),
             'lods': len(m.get('lods', [])) or 1, 'path': path}
        if 'draft' in m: e['draft'] = m['draft']
        p = m.get('plinth')
        if isinstance(p, list): e['plinthArr'] = p
        elif isinstance(p, dict): e['plinth'] = {k: p[k] for k in ('state', 'size', 'colour') if k in p}
        res[i] = e
    res.update({k: v for k, v in json.load(open(os.path.join(os.path.dirname(__file__), 'own-models.json'))).get(region, {}).items() if k not in blocked})
    json.dump({'region': region, 'models': res}, open(f'{out}/statue-models-{region}.json', 'w'), separators=(',', ':'))
    print(region, len(res), 'models,', missing, 'without a file on disk')
