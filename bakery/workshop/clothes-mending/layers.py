# layers.py OLD_DIR NEW_DIR   which pictures (p<layer>_c.jpg, _a.jpg) each person of two casts uses, and how far old and new pictures differ under the texture places of the old and of the new people (needs numpy, PIL)
# prints a line a layer: users old/new; mean and 99.9 % difference (of 255) under old people's triangles, under new people's; then the layers a person of the one cast could not take from the other
import sys, os, numpy as np
from PIL import Image, ImageDraw
import castfile as c
BAD = 40; S = 1024      # a texel is another picture, not compression, beyond this; the pictures' side
def load(d):
    h, p, t = c.parts(d + '/cast.bin'); use = {}
    for k, q in enumerate(p):
        for uv, lay, ix in c.meshes(np, q):
            for l in np.unique(lay[ix[:, 0]]):
                m = use.setdefault(int(l), {}).setdefault(k, Image.new('L', (S, S))); dr = ImageDraw.Draw(m)
                for t3 in uv[ix[lay[ix[:, 0]] == l]] * S: dr.polygon([tuple(x) for x in t3], fill=255, outline=255)
    return c.layers(h), use
def pic(d, l, s, mode):
    f = f'{d}/p{l}_{s}.jpg'; return np.asarray(Image.open(f).convert(mode)).astype(int) if os.path.exists(f) else None
(nl, A), (ml, B) = load(sys.argv[1]), load(sys.argv[2]); print('layers', nl, ml, 'files', *(len([f for f in os.listdir(d) if f.endswith('.jpg')]) for d in sys.argv[1:3]))
for l in range(max(nl, ml)):
    out = [f'{l:3d} old {sorted(A.get(l, {}))} new {sorted(B.get(l, {}))}']; same = all(open(f'{d}', 'rb').read() == open(f'{e}', 'rb').read() if os.path.exists(d) and os.path.exists(e) else os.path.exists(d) == os.path.exists(e) for d, e in ((f'{sys.argv[1]}/p{l}_{s}.jpg', f'{sys.argv[2]}/p{l}_{s}.jpg') for s in 'ca'))
    if same: print(*out, 'BYTE EQUAL'); continue
    for s, m in (('c', 'RGB'), ('a', 'L')):
        a, b = (pic(d, l, s, m) for d in sys.argv[1:3])
        if a is None and b is None: continue
        if a is None or b is None or a.shape != b.shape: out.append(s + ' ONLY IN ONE'); continue
        d = abs(a - b); d = d.max(2) if d.ndim == 3 else d
        for n, U in (('old', A), ('new', B)):
            for k, mask in sorted(U.get(l, {}).items()): v = d[np.asarray(mask) > 0]; out.append(f'{s}/{n}{k}: {v.mean():.1f} {np.percentile(v, 99.9):.0f} {100 * (v > BAD).mean():.2f}%')
    print(' | '.join(out))
