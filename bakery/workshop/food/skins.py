# skins.py : watches the raw meshes of props -> closed skin raw/p-NAME-ENG-solid.glb, thinned game/p-NAME-ENG.glb, previews; processor only, 3 at a time. Ends when models.txt says MODELSDONE (or once: skins.py once)
import glob, json, os, struct, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from common import *
X = {x['name']: x for x in items()}; tried = set(); BL = os.path.expanduser('~/apps/blender-4.5.15-linux-x64/blender'); [os.makedirs(D + '/' + d, exist_ok=True) for d in ('game', 'view', 'log')]
def raws(): return [f for f in sorted(glob.glob(D + '/raw/p-*-1234.glb')) if f not in tried]
def one(f):
    k = os.path.basename(f)[:-9]; n, eng = k[2:].rsplit('-', 1); x = X.get(n.replace('_2', '')); 
    if not x: return
    b = open(f, 'rb'); b.seek(12); L = struct.unpack('<I', b.read(4))[0]; b.read(4); j = json.loads(b.read(L)); b.close(); rt = sum(j['accessors'][p['indices']]['count'] // 3 for m in j['meshes'] for p in m['primitives'])
    r = subprocess.run(['nice', '-n', '15', BL, '-b', '-P', D + '/skin.py', '--', f, f'{D}/raw/{k}-solid.glb', f'{D}/game/{k}.glb', x['tris'], '6' if 'o' in x['flags'] else '5', f'{D}/view/{k}'], capture_output=True, text=True, env={**os.environ, 'CUDA_VISIBLE_DEVICES': ''})
    open(f'{D}/log/{k}.txt', 'w').write(r.stdout[-6000:] + r.stderr[-3000:]); s = next((l[5:] for l in r.stdout.splitlines() if l.startswith('SKIN ')), None)
    if s: s = json.loads(s); s['raw'] = rt; json.dump(s, open(f'{D}/view/{k}.json', 'w')); print(k, s, flush=True)
    else: print(k, 'FAILED, see log/' + k + '.txt', flush=True)
    if s and s['closed'] > 1000 : os.remove(f); os.remove(f'{D}/raw/{k}-solid.glb')      # 150 MB each; the closed skin holds the shape to 3 thousandths of its size
with ThreadPoolExecutor(1) as ex:
    while True:
        end = 'once' in sys.argv or 'MODELSDONE' in open(D + '/models.txt').read(); R = raws(); tried.update(R); list(ex.map(one, R))
        if end and not raws(): break
        time.sleep(15)
subprocess.run([sys.executable, '-c', 'pass']); print('SKINSDONE', time.strftime('%H:%M'), flush=True)
