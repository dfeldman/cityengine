#!/usr/bin/env python3
"""port/assets/statue-models-<region>.json: the slim model index statues.ts reads through assets.ts modelInfo (assetkit's asset-index-assetkit-models-<region>.json,
9 MB for Paris), plus where each model's LOD files live on this disk (relative to the asset kit's public/ folder; `{lod}` is the LOD number).
Copy of downloads, not a bake stage. Run:  python3 port/tools/statue-index.py [assetkit=/Users/dfeldman/assetkit]"""
import json, os, sys
kit = next((a.split('=', 1)[1] for a in sys.argv[1:] if a.startswith('assetkit=')), '/Users/dfeldman/assetkit')
out = os.path.join(os.path.dirname(__file__), '..', 'assets')
for region in ('paris', 'sf'):
    idx = json.load(open(f'{kit}/indexes/asset-index-assetkit-models-{region}.json'))['assets']
    res, missing = {}, 0
    for a in idx:
        m = (a.get('extra') or {}).get('model')
        if a.get('isDeleted') or a.get('isTemp') or not a.get('id') or not m: continue
        i = a['id']
        path = None
        for pat in (f'public/img2glb/paris/{i}/{i}.lod{{lod}}.glb', f'public/img2glb/guided/{i}/{i}.lod{{lod}}.glb', f'.assetmgr/modelpack/{i}.lod{{lod}}.glb'):
            if os.path.exists(f'{kit}/' + pat.replace('{lod}', '0')): path = pat; break
        if path is None: missing += 1
        e = {'front': m['front'], 'axis': m['scale']['axis'], 'metres': m['scale']['metres'], 'material': m.get('material', 'textured'),
             'lods': len(m.get('lods', [])) or 1, 'path': path}
        if 'draft' in m: e['draft'] = m['draft']
        p = m.get('plinth')
        if isinstance(p, list): e['plinthArr'] = p
        elif isinstance(p, dict): e['plinth'] = {k: p[k] for k in ('state', 'size', 'colour') if k in p}
        res[i] = e
    json.dump({'region': region, 'models': res}, open(f'{out}/statue-models-{region}.json', 'w'), separators=(',', ':'))
    print(region, len(res), 'models,', missing, 'without a file on disk')
