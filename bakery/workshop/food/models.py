# models.py [2] [NAME...] : Modly, statues of /scratch/bh/statue-queue.txt before every prop, then the props in list order. 2 = from the second pictures (p-NAME_2). What exists is skipped.
import os, shutil, sys, time
from pathlib import Path
sys.path.insert(0, '/home/OWNER/assetkit/tools/img2glb')
from lib import modly, spec
from common import *
a = sys.argv[1:]; two = '_2' if a[:1] == ['2'] else ''; T = items(a[1:] if two else a); failed = set()
SMALL = {'trellis2': dict(pipeline_type='512', remesh_resolution=512)}     # props end below 10,000 triangles; at the statues' 1024 the mossy rock's mesh was too big for the card and went to the processor (over 12 min)
last = None; LIMIT = 900     # s for one model
def go(mid, image, params):
    """one engine on the card at a time: each needs most of its 12 GB"""
    global last
    if last != mid: modly.unload_all(); time.sleep(5); last = mid
    for k in (0, 1):
        try: return modly.run(mid, image, params, 'food', timeout=LIMIT)
        except modly.ModlyError as e:
            print('   ', str(e)[-200:].replace('\n', ' '), flush=True); modly.unload_all(); time.sleep(5)
            if k or 'no result after' in str(e): raise
def make(n, m, s):
    out = Path(f'{D}/raw/{n}-{m[:4]}-{s}.glb'); done = Path(f'{D}/game/{n}-{m[:4]}.glb')
    if out.exists() or done.exists() or (n, m, s) in failed: return
    if not os.path.exists(f'{D}/cut/{n}.png'): print(n, 'no cut-out', flush=True); failed.add((n, m, s)); return
    for _ in range(20):     # the thinning frees 150 MB a mesh: wait for it 20 min at most, then end
        if shutil.disk_usage(B).free > 4.05e9: break
        print('DISK nearly full, waiting', flush=True); time.sleep(60)
    else: print('DISK full, ending', flush=True); raise SystemExit(1)
    hold('3d'); t = time.time(); g = spec.MODELS[m]
    try:
        p = go(g['modly'], Path(f'{D}/cut/{n}.png'), {**g['params'], **(SMALL.get(m, {}) if n.startswith('p-') else {}), 'seed': int(s)}); shutil.move(str(p), str(out) + '.part'); os.rename(str(out) + '.part', out); print(out.name, round(time.time() - t), 's', out.stat().st_size, flush=True)
    except Exception as e: print(n, m, s, 'FAILED', str(e)[-300:].replace('\n', ' '), flush=True); failed.add((n, m, s))
def paint(x, eng):
    """colours for the few parts one material cannot carry (flag c, and mossy rocks): Trellis's refine paints the thinned mesh from the picture -> painted/p-NAME-ENG.glb"""
    n = 'p-' + x['name'] + two; src = Path(f'{D}/game/{n}-{eng}.glb'); out = Path(f'{D}/painted/{n}-{eng}.glb')
    if out.exists(): return
    out.parent.mkdir(exist_ok=True); t = time.time()
    while not (Path(f'{D}/view/{n}-{eng}.json').exists() and src.exists()):
        if time.time() - t > 900 or os.path.exists(STOP): print(n, eng, 'no thinned mesh to paint', flush=True); return
        time.sleep(10)
    hold('3d'); t = time.time(); dst = modly.workspace() / 'food-paint' / (out.stem + '.glb'); dst.parent.mkdir(parents=True, exist_ok=True); shutil.copy(src, dst)
    try:
        p = go(spec.TEXTURE_MODEL, Path(f'{D}/cut/{n}.png'), dict(mesh_path=f'/workspace/food-paint/{dst.name}', texture_size=1024, texture_resolution=1024, seed=1234)); shutil.copy(p, out); print('painted', out.name, round(time.time() - t), 's', out.stat().st_size, flush=True)
    except Exception as e: print('paint', n, eng, 'FAILED', str(e)[-300:].replace('\n', ' '), flush=True)
    dst.unlink(missing_ok=True)
jobs = [(x, 'trellis2') for x in T] + [(x, 'hunyuan21') for x in T if 'h' in x['flags']]
have = lambda x: os.path.exists(f"{D}/cut/p-{x['name']}{two}.png")
for x, m in jobs:     # paint first what is thinned already
    if have(x) and os.path.exists(f"{D}/game/p-{x['name']}{two}-{m[:4]}.glb"): paint(x, m[:4])
for x, m in sorted(jobs, key=lambda j: j[1], reverse=True):
    if have(x): make('p-' + x['name'] + two, m, 1234)
print('SHAPES', time.strftime('%H:%M'), flush=True)
for x, m in jobs:
    if have(x): paint(x, m[:4])
print('MODELSDONE', time.strftime('%H:%M'), flush=True)
