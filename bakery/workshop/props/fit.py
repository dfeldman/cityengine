#!/usr/bin/env python3
"""fit.py NAME:huny|trel[:YAW[:TRIANGLES]] ... (on the Mac) : a judged part -> game file. Height, colours and triangles come from list.txt; ml1's processor bakes (scripts/make.py of the statues), three levels, WebP.
YAW: degrees that turn the front to +z; 180 if the first view on the sheet shows the front (as with the statues), 180 + 120 = 300 if the second does, 60 if the third (the half turn between the two engines is dealt with here).  NAME_2 = made from the second picture.
Output: ~/assetkit/public/img2glb/webp/part-NAME/part-NAME.lod0.glb to .lod2.glb, and a row in tools/own-models.json (both cities' tables, by the city column)."""
import json, os, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); P = os.path.abspath(H + '/../../..'); R = P + '/build/statues-recipe'; B = '/scratch/bh'; KIT = os.path.expanduser('~/assetkit/public/img2glb/webp'); BL = '~/apps/blender-4.5.15-linux-x64/blender'
# material: base colour, colour of the crevices, metal share. The renderer brightens pictures by 1.6, so these are darker than they look in the game
MAT = {'limestone': ([.57, .53, .45], [.20, .185, .15], 0), 'marble': ([.62, .61, .58], [.25, .24, .225], 0), 'granite': ([.40, .40, .39], [.13, .13, .12], 0), 'sandstone': ([.50, .43, .33], [.17, .14, .10], 0), 'concrete': ([.46, .45, .43], [.17, .165, .155], 0),
 'bronze': ([.35, .25, .17], [.07, .05, .035], .35), 'castiron-black': ([.045, .047, .05], [.015, .015, .016], .1), 'castiron-green': ([.05, .10, .075], [.015, .03, .023], .1), 'castiron-white': ([.58, .58, .55], [.22, .19, .15], 0), 'zinc': ([.40, .42, .44], [.14, .145, .15], .5),
 'terracotta': ([.48, .23, .13], [.17, .08, .05], 0), 'glaze-blue': ([.05, .11, .34], [.02, .035, .11], 0), 'glaze-green': ([.24, .38, .30], [.08, .13, .10], 0), 'glaze-brown': ([.20, .11, .055], [.06, .035, .02], 0), 'oak': ([.36, .25, .15], [.11, .075, .045], 0), 'redwood': ([.33, .17, .10], [.10, .05, .03], 0),
 'bark': ([.22, .17, .12], [.06, .045, .03], 0), 'driftwood': ([.45, .42, .37], [.16, .145, .125], 0), 'wicker': ([.42, .29, .16], [.12, .08, .045], 0), 'sack': ([.44, .35, .23], [.16, .125, .08], 0), 'leaf': ([.10, .17, .055], [.03, .055, .018], 0), 'serpentine': ([.22, .30, .25], [.07, .10, .08], 0), 'chert': ([.34, .14, .10], [.11, .05, .035], 0),
 'mossy': ([.33, .33, .28], [.10, .12, .06], 0), 'paint-green': ([.04, .10, .07], [.015, .035, .025], 0), 'paint-red': ([.42, .04, .03], [.14, .015, .012], 0), 'paint-white': ([.60, .60, .57], [.24, .22, .19], 0)}
X = {l.split('|')[0]: l.rstrip('\n').split('|') for l in open(H + '/list.txt') if l[0] not in '#\n'}; ssh = lambda c: subprocess.run(['ssh', 'ml1.internal', c], capture_output=True, text=True).stdout; own = json.load(open(P + '/tools/own-models.json')); W = H + '/mk'; os.makedirs(W, exist_ok=True); lst, ids = [], []
for a in [q for q in sys.argv[1:] if q[0] != '-']:
    n, eng, *y = a.split(':'); base = n.replace('_2', ''); _, city, kind, h, tris, mat, flags, what = X[base]; h = float(h); tris = int(y[1]) if len(y) > 1 else int(tris)
    if mat not in MAT: print(n, 'has its own colours: use painted/p-%s-%s.glb (props.md)' % (n, eng)); continue
    yaw = ((float(y[0]) if y and y[0] else 180) + (180 if eng == 'huny' else 0)) % 360; deep = 0 if 'w' in flags else float(ssh(f'~/assetkit/tools/img2glb/.venv/bin/python {B}/props/depth.py {B}/props/game/p-{n}-{eng}.glb {yaw} {h}'))     # against a wall: the back at 0; else the middle
    i = 'part-' + base; c, d, metal = MAT[mat]; ids.append((i, metal)); json.dump([dict(id=i, colour=c, dark=d, ao_floor=.05, ao_pow=.9, ao=1.0, mottle=.10, lods=[[tris, 512], [max(300, tris // 4), 256], [max(120, tris // 14), 128]], parts=[dict(raw=f'p-{n}-{eng}-solid', yaw=yaw, h=h, x=0, y=-deep / 2)])], open(f'{W}/{i}.json', 'w'))
    for t in (['paris'] if city == 'pa' else ['sf'] if city == 'sf' else ['paris', 'sf']): own.setdefault(t, {})[i] = dict(front='+z', axis='y', metres=h, material='textured', lods=3, path=f'public/img2glb/webp/{i}/{i}.lod{{lod}}.glb', plinth=dict(state='none'))
if ids:
    subprocess.run(['rsync', '-a', W + '/', f'ml1.internal:{B}/mk/'])
    print(ssh(f"cd {B}; export CUDA_VISIBLE_DEVICES=; echo {' '.join(i for i, _ in ids)} | tr ' ' '\\n' | xargs -P 4 -I@ sh -c 'mkdir -p mk/@; UVDIR={B}/mk/@ nice -n 15 {BL} -b -P make.py -- mk/@.json > mk/@.txt 2>&1; echo @ $(grep -hE \"SIZE|rror\" mk/@.txt | head -2)'"))
    for i, metal in ids:
        t = f'{H}/out/{i}'; os.makedirs(t, exist_ok=True); subprocess.run(['rsync', '-a', f'ml1.internal:{B}/out/{i}/', t + '/']); lst += [f'{t}/{i}.lod{k}.glb\t{KIT}/{i}/{i}.lod{k}.glb\t{metal}' for k in (0, 1, 2)]
    open(W + '/list.txt', 'w').write('\n'.join(lst)); subprocess.run(['node', 'ktx2webp.mjs', W + '/list.txt'], cwd=R)
    if '--dry' not in sys.argv: json.dump(own, open(P + '/tools/own-models.json.part', 'w'), ensure_ascii=False, indent=1); os.replace(P + '/tools/own-models.json.part', P + '/tools/own-models.json')
