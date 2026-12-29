# pictures.py [NAME...] : FLUX pictures (two seeds, two more if both fail), cut-out, script test; the best goes to /scratch/bh/cut/p-NAME.png, the second to p-NAME_2.png. Runs in image mode.
import io, json, os, sys, time, urllib.request
import numpy as np; from PIL import Image; from scipy import ndimage as nd; from concurrent.futures import ThreadPoolExecutor; from rembg import remove, new_session
from common import *
P = ('Product photograph of one single %s. The whole object is in the picture with wide empty space all round, centred, three-quarter view from slightly above, '
     'even soft light from all sides, no shadow, plain pure white background, nothing else in the picture, no text, no people. Sharp, high detail.')
EDGE, GROUND, SPREAD, WHOLE, LEAST, MOST = 10, 228, 14, .93, .05, .80     # px to the frame; ground brightness; its unevenness; share of the biggest piece; share of the frame covered
os.makedirs(D + '/pic', exist_ok=True); os.makedirs(B + '/cut', exist_ok=True); S = new_session('isnet-general-use', providers=['CPUExecutionProvider'])
def draw(x, seed):
    f = f"{D}/pic/{x['name']}_{seed}.png"
    if os.path.exists(f): return
    hold('image'); t = time.time()
    try:
        q = urllib.request.Request('http://localhost:9000/api/image', json.dumps(dict(prompt=P % x['what'], width=1024, height=1024, steps=4, seed=seed, auto=False)).encode(), {'Content-Type': 'application/json'})
        b = urllib.request.urlopen(q, timeout=300).read(); assert b[:4] == b'\x89PNG'; open(f + '.part', 'wb').write(b); os.rename(f + '.part', f); print(x['name'], seed, f'{time.time() - t:.1f} s', flush=True)
    except Exception as e: print(x['name'], seed, 'FAILED', str(e)[:200], flush=True)
def test(a):
    x, seed = a; f = f"{D}/pic/{x['name']}_{seed}.png"
    if not os.path.exists(f): return None
    im = Image.open(f).convert('RGB'); A = np.asarray(im).astype(float); m = np.asarray(remove(im, session=S, only_mask=True, post_process_mask=False)).astype(float) / 255; k = m > .5; why = []
    if k.sum() < 500: return dict(name=x['name'], seed=seed, why=['empty'], score=-99)
    L, q = nd.label(nd.binary_closing(k, iterations=2) | k); sz = nd.sum(k, L, range(1, q + 1)); big = sz.max() / k.sum()
    k = np.isin(L, [i + 1 for i in range(q) if sz[i] > .05 * sz.max()]) & k; ys, xs = np.where(k); y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    g = A.mean(2)[~nd.binary_dilation(k, iterations=14)]; edge = int(min(y0, x0, 1024 - y1, 1024 - x1)); lum, sp = float(g.mean()), float(g.std()); cov = float(k.mean())
    if edge < EDGE: why.append('cut off')
    if lum < GROUND or sp > SPREAD: why.append('busy ground')
    if big < WHOLE: why.append('several objects')
    if not LEAST < cov < MOST: why.append('size')
    fz = np.minimum(m, nd.gaussian_filter(k.astype(float), 1)); fz = np.clip((fz - .25) * 2, 0, 1); o = np.dstack([A, fz * 255]).astype('uint8')[y0:y1, x0:x1]; s = int(max(o.shape[:2]) * 1.1); c = Image.new('RGBA', (s, s), (255, 255, 255, 0))
    c.paste(Image.fromarray(o), ((s - o.shape[1]) // 2, (s - o.shape[0]) // 2)); c.resize((1024, 1024), Image.LANCZOS).save(f"{D}/pic/{x['name']}_{seed}-cut.png")
    return dict(name=x['name'], seed=seed, why=why, score=-3 * len(why) + big - sp / 20, edge=edge, ground=round(lum), spread=round(sp, 1), whole=round(float(big), 3), cover=round(cov, 2))
T = items(sys.argv[1:]); R = {}
for seeds in ((100, 107), (114, 121)):
    todo = [x for x in T if not any(r and not r['why'] for r in R.get(x['name'], []))]
    with ThreadPoolExecutor(3) as ex:
        fs = []
        for x in todo:
            for s in seeds: draw(x, s); fs.append((x['name'], ex.submit(test, (x, s))))
        for n, f in fs: R.setdefault(n, []).append(f.result())
out = {}
for x in T:
    good = sorted([r for r in R[x['name']] if r and not r['why']], key=lambda r: -r['score'])
    for i, r in enumerate(good[:2]): Image.open(f"{D}/pic/{x['name']}_{r['seed']}-cut.png").save(f"{B}/cut/p-{x['name']}{'_2' if i else ''}.png")
    out[x['name']] = dict(kept=[r['seed'] for r in good[:2]], tests=[r for r in R[x['name']] if r])
    if not good: print('DROPPED', x['name'], [r and r['why'] for r in R[x['name']]], flush=True)
f = D + '/pictures.json'; old = json.load(open(f)) if os.path.exists(f) else {}; old.update(out); json.dump(old, open(f, 'w'), indent=0); print('PICTURES', len(T), 'objects,', sum(1 for v in out.values() if v['kept']), 'with a good picture', flush=True)
C = 90; n = 10; H = (len(T) + n - 1) // n; sh = Image.new('RGB', (C * n, C * H), 'white')      # one small sheet of the pictures kept
for i, x in enumerate(T):
    p = f"{B}/cut/p-{x['name']}.png"
    if os.path.exists(p): c = Image.open(p).resize((C, C)); sh.paste(c, (i % n * C, i // n * C), c)
sh.save(D + '/pictures.jpg', quality=85)
