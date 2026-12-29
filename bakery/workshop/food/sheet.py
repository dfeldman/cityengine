# sheet.py : finish.py for every painted mesh not yet in webp/, look.py on it, then food1.jpg: picture, the game mesh from two sides, triangles and size
import json, os, subprocess, sys
from PIL import Image, ImageDraw
from common import *
BL = os.path.expanduser('~/apps/blender-4.5.15-linux-x64/blender'); E = {**os.environ, 'CUDA_VISIBLE_DEVICES': ''}; T = items(); os.makedirs(D + '/look', exist_ok=True); J = D + '/look/info.json'; I = json.load(open(J)) if os.path.exists(J) else {}
def best(x): return next((f for f in (f"{D}/painted/p-{x['name']}-{e}.glb" for e in (('huny', 'trel') if x['name'] in sys.argv[1:] else ('trel', 'huny'))) if os.path.exists(f)), None)
R = [(x, best(x)) for x in T]; todo = [(x, f) for x, f in R if f and (x['name'] in sys.argv[1:] or not os.path.exists(f"{D}/webp/{x['name']}.glb"))]
def run(*a): r = subprocess.run(['nice', '-n', '15', BL, '-t', '6', '-b', '-P', *a], capture_output=True, text=True, env=E); [print(l[:200]) for l in (r.stdout + r.stderr).splitlines() if 'Error' in l]; return r.stdout
if todo:
    print('\n'.join(l for l in run('finish.py', '--', D + '/webp', *[f"{x['name']}={x['h']}={f}" for x, f in todo]).splitlines() if l.startswith('GAIN')))
    for l in run('look.py', '--', D + '/look', *[f"{D}/webp/{x['name']}.glb" for x, f in todo]).splitlines():
        if l.startswith('LOOK '): k = json.loads(l[5:]); I[k['name']] = k
    json.dump(I, open(J, 'w'))
C, n = 116, 4; H = -(-len(T) // n); s = Image.new('RGB', (C * 3 * n + 6 * n, (C + 12) * H), 'white'); d = ImageDraw.Draw(s)
for i, (x, f) in enumerate(R):
    X, Y = i % n * (C * 3 + 6), i // n * (C + 12); k = I.get(x['name']); p = f"{D}/cut/p-{x['name']}.png"; d.text((X + 2, Y), f"{x['name']}  {k['tris']} tri  {os.path.getsize(D + '/webp/' + x['name'] + '.glb') // 1000} kB" if k else x['name'] + '  NONE', fill='black')
    if os.path.exists(p): c = Image.open(p).resize((C, C)); s.paste(c, (X, Y + 12), c)
    if k: [s.paste(Image.open(f"{D}/look/{x['name']}-{v}.png").convert('RGB').resize((C, C), Image.LANCZOS), (X + C * (v + 1), Y + 12)) for v in (0, 1)]
s.save(D + '/food1.jpg', quality=84); print('SHEET', len(I), 'of', len(T))
