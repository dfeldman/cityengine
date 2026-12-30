#!/usr/bin/env python3
"""materials-bake.py — the scanned surfaces of the traced renderer from the list tools/materials.txt.

  python3 -I runtime/tools/materials-bake.py SCANS [only=0,16,34] [sheet=out.jpg] [consts]     SCANS: a folder with NAME_diff.jpg, NAME_nor_gl.jpg, NAME_rough.jpg (1K, CC0: Poly Haven, ambientCG)
Writes public/traced/lib/m<k>_c.jpg (colour, evened out so that repeats do not show), m<k>_n.jpg (normal x y, roughness), m<k>_a.jpg where a paint has flaked (white: what shows there keeps its own colour), and from ALL
layers public/traced/lib/layers.txt (read by engine/src/trace.inl) and shaders/materials.gdshaderinc (names, mean colours, widths: never edit by hand). consts: only these last two.
The bottom row of a picture is its first (v grows upward), so bricks and boards are the right way up and lit from the right side. Needs numpy, PIL, scipy."""
import os, sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = os.path.join(PORT, '../public/traced/lib'); N = 1024
A = [x for x in sys.argv[1:] if '=' not in x and x != 'consts']; opt = dict(x.split('=', 1) for x in sys.argv[1:] if '=' in x)
lin = lambda c: (c * c * (0.3 + 0.7 * c)).astype(np.float32)                      # tr_lin of traced.gdshaderinc
_x = np.linspace(0, 1, 4097); unlin = lambda v: np.interp(np.clip(v, 0, 1), lin(_x), _x)
at = lambda k, c='c': f'{OUT}/m{k}_{c}.jpg' if os.path.exists(f'{OUT}/m{k}_{c}.jpg') else f'{OUT}/../m{k}_{c}.jpg'
rows = []
for l in open(PORT + '/tools/materials.txt'):
    w = l.split()
    if not w or l[0] == '#': continue
    o = dict(flat=0.85, grey=0.0, gain=1.0, nrm=1.0, paint=0, grid=0); o.update({(k := x.partition('='))[0]: float(k[2] or 1) for x in w[4:]}); rows.append((int(w[0]), w[1], w[2], float(w[3]), o))
assert [r[0] for r in rows] == list(range(len(rows))), 'layers must count up without a gap'
def pic(f, mode='RGB'):
    im = Image.open(f)
    if im.mode.startswith('I'): im = Image.fromarray((np.asarray(im).astype(np.float32) / 257).clip(0, 255).astype(np.uint8))
    return np.asarray(im.convert(mode).resize((N, N), Image.LANCZOS)).astype(np.float32)[::-1] / 255
def soft(a, s):
    if s < 16: return gaussian_filter(a, (s, s, 0) if a.ndim == 3 else s, mode='wrap')
    q = 8; b = a.reshape(N // q, q, N // q, q, *a.shape[2:]).mean((1, 3)); b = gaussian_filter(b, (s / q, s / q, 0) if a.ndim == 3 else s / q, mode='wrap')   # (wide: worked out small)
    t = (np.arange(N, dtype=np.float32) + 0.5) / q - 0.5; i = np.floor(t).astype(int); f = (t - i).astype(np.float32); M = N // q
    b = b[i % M] * (1 - f).reshape(-1, *[1] * (b.ndim - 1)) + b[(i + 1) % M] * f.reshape(-1, *[1] * (b.ndim - 1)); g = f.reshape(1, -1, *[1] * (b.ndim - 2)); return b[:, i % M] * (1 - g) + b[:, (i + 1) % M] * g
save = lambda a, f: Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)).save(f, quality=86, subsampling=0)
only = {int(x) for x in opt['only'].split(',')} if 'only' in opt else None
def bake(row):
    k, name, src, size, o = row; f = A[0] + '/' + src.split(':')[1]; c = lin(pic(f + '_diff.jpg')); Y = c @ np.float32([.3, .59, .11]); mean = c.mean((0, 1)); mask = None
    # blotches wider than a fifth of the picture: their light, and most of their hue, is divided out
    lo = soft(Y, N * 0.09); c *= ((Y.mean() / np.maximum(lo, 1e-3)) ** o['flat'])[..., None]; hue = soft(c, N * 0.09); hue /= np.maximum(hue @ np.float32([.3, .59, .11]), 1e-3)[..., None]; hue /= hue.mean((0, 1)); c /= hue ** (0.8 * o['flat']); c *= mean / c.mean((0, 1))
    if o['paint']:   # the commonest hue is the paint: it turns grey, whatever is far from it keeps its colour
        g = c.sum(2, keepdims=True); h = c / np.maximum(g, 1e-3); H, e1, e2 = np.histogram2d(h[..., 0].ravel(), h[..., 1].ravel(), 48, ((0, 1), (0, 1)), weights=g.ravel()); H = gaussian_filter(H, 1); i, j = np.unravel_index(H.argmax(), H.shape); p = np.array([e1[i] + e1[1] / 2, e2[j] + e2[1] / 2]); d = np.hypot(h[..., 0] - p[0], h[..., 1] - p[1])
        mask = soft(np.clip((d - 0.055) / 0.05, 0, 1), 1.2); y = c @ np.float32([.3, .59, .11]); wt = 1 - mask; pm = (y * wt).sum() / max(wt.sum(), 1); y = y * (0.42 / pm) if pm > 0 else y; c = c * mask[..., None] + y[..., None] * wt[..., None]
    y = (c @ np.float32([.3, .59, .11]))[..., None]; c = c + (y - c) * o['grey']; m = c.mean((0, 1)); c = m * (np.maximum(c, 1e-4) / m) ** o['gain']; save(unlin(c), f'{OUT}/m{k}_c.jpg')
    n = pic(f + '_nor_gl.jpg'); r = pic(f + '_rough.jpg', 'L') if os.path.exists(f + '_rough.jpg') else np.full((N, N), .8, np.float32); xy = (n[..., :2] - 0.5); xy -= xy.mean((0, 1)); xy -= soft(xy, N * 0.12); save(np.dstack([xy * o['nrm'] + 0.5, r]), f'{OUT}/m{k}_n.jpg')
    a = f'{OUT}/m{k}_a.jpg'
    if mask is not None: save(mask, a)
    elif os.path.exists(a): os.remove(a)
    print(k, name, 'spread %.2f' % (c.mean(2).std() / c.mean()), '' if mask is None else 'bare %.2f' % mask.mean(), flush=True)
todo = [r for r in rows if r[2] != '-' and 'consts' not in sys.argv and not (only and r[0] not in only)]
if todo:
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(4) as x: list(x.map(bake, todo))
# the constants, from the pictures as they are
means = []
for k, name, src, size, o in rows:
    im = lin(np.asarray(Image.open(at(k)).convert('RGB')).astype(np.float32) / 255); a = f'{OUT}/m{k}_a.jpg'
    if os.path.exists(a): w = 1 - np.asarray(Image.open(a).convert('L')).astype(np.float32)[..., None] / 255; means.append((im * w).sum((0, 1)) / w.sum())   # (paint: the mean of the paint alone)
    else: means.append(im.mean((0, 1)))
with open(OUT + '/layers.txt', 'w') as f: f.writelines('%d %s %.3f %.4f %.4f %.4f\n' % (k, n, s, *means[k]) for k, n, _, s, _ in rows)
with open(PORT + '/shaders/materials.gdshaderinc', 'w') as f:
    f.write('// materials.gdshaderinc — made by tools/materials-bake.py from tools/materials.txt: do not edit. The layers of tr_matC and tr_matN: their names, mean colour (linear) and how many metres one picture is wide (negative: courses, boards, tiles)\n')
    for k, n, *_ in rows: f.write('const int M_%s = %d;\n' % (n, k))
    f.write('const vec4 TR_M[%d] = vec4[%d](%s);\n' % (len(rows), len(rows), ', '.join('vec4(%.3f, %.3f, %.3f, %.2f)' % (*means[k], -s if o['grid'] else s) for k, _, _, s, o in rows)))
if 'sheet' in opt:
    from PIL import ImageDraw
    z, W = 96, 14; q = [r for r in rows if not only or r[0] in only]; s = Image.new('RGB', (W * z, (len(q) + W - 1) // W * (z + 11))); d = ImageDraw.Draw(s)
    for i, (k, n, *_) in enumerate(q):
        x, y = i % W * z, i // W * (z + 11); im = Image.open(at(k)).transpose(Image.FLIP_TOP_BOTTOM).resize((z // 2, z // 2), Image.LANCZOS)
        for a in range(4): s.paste(im, (x + a % 2 * z // 2, y + a // 2 * z // 2))
        d.text((x + 1, y + z - 1), f'{k} {n}'[:16], fill='white')
    s.save(opt['sheet'], quality=82)
