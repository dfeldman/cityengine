#!/usr/bin/env python3
"""lawn-bake.py — draws the two ground pictures of lawn.gdshaderinc from nothing (no photograph, no download): public/traced/m8 a lawn from above, m9 fine gravel. 512 px, they repeat.
_c.jpg: colour. _n.jpg: normal x y and, for the lawn, in blue the CLUMPS (tufts, thin places, an even spread around 0.5) that the shader lays over it at larger sizes; for gravel the roughness.
  uv run --no-project --with numpy --with pillow python runtime/tools/lawn-bake.py [folder]"""
import math, os, random, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../public/traced')
N, S = 512, 2          # picture size, drawn this much larger
LAWN_M, GRAVEL_M = 1.1, 0.8   # metres a picture covers (lawn.gdshaderinc LW_SIZE, GV_SIZE)
W = N * S
def wrap(x, y, r):     # where a thing near an edge has to be drawn again
    for ox in (-W, 0, W):
        for oy in (-W, 0, W):
            if -r < x + ox < W + r and -r < y + oy < W + r: yield x + ox, y + oy
def noise(seed, octaves):   # fractal noise that repeats; octaves: (cells across, weight)
    g = np.random.default_rng(seed); o = np.zeros((N, N)); t = np.arange(N) / N
    for n, w in octaves:
        a = g.random((n, n)); u = t * n; i = u.astype(int); f = u - i; f = f * f * (3 - 2 * f); j = (i + 1) % n
        q = a[:, i] * (1 - f) + a[:, j] * f; o += w * (q[i] * (1 - f)[:, None] + q[j] * f[:, None])
    return (o - o.mean()) / o.std()
def even(c, r):        # takes out what is broader than r px, or the repeat would show
    a = np.fft.fft2(c, axes=(0, 1)); k = np.hypot(*np.meshgrid(np.fft.fftfreq(N), np.fft.fftfreq(N))); m = 1 - np.exp(-(k * r) ** 2); m[0, 0] = 1
    return np.real(np.fft.ifft2(a * (m[..., None] if c.ndim == 3 else m), axes=(0, 1)))
def small(im): return np.asarray(im.resize((N, N), Image.BOX), float) / 255
def normals(h, k):
    dx, dy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * k, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * k; l = np.sqrt(dx * dx + dy * dy + 1); return -dx / l * .5 + .5, -dy / l * .5 + .5
def save(name, c): Image.fromarray(np.uint8(np.clip(c, 0, 1) * 255 + .5)).save(os.path.join(OUT, name), quality=88, subsampling=0)

def lawn():
    r = random.Random(4); px = W / LAWN_M; col = Image.new('RGB', (W, W), (40, 44, 24)); hgt = Image.new('L', (W, W), 20); dc, dh = ImageDraw.Draw(col), ImageDraw.Draw(hgt); n = 21000
    for k in range(n):      # blades from the lowest to the highest: the last lie on top
        up = k / n; x, y, a, l, b = r.random() * W, r.random() * W, r.random() * 6.283, px * r.uniform(.018, .052), r.uniform(-.7, .7); w = px * r.uniform(.0016, .0030)
        dry = r.random() < .075; v = (.42 + .58 * up) * r.uniform(.78, 1.16); q = r.random(); c = (172, 150, 92) if dry else (96 + 34 * q, 122 + 16 * q, 58 + 4 * q); c = tuple(int(min(255, i * v)) for i in c)
        for X, Y in wrap(x, y, l + 4):
            L, R = [], []
            for s in range(5): t = s / 4; an = a + b * t; cx, cy = X + math.cos(an) * l * t, Y + math.sin(an) * l * t; ww = w * (1 - t ** 2 * .9); L.append((cx - math.sin(an) * ww, cy + math.cos(an) * ww)); R.append((cx + math.sin(an) * ww, cy - math.cos(an) * ww))
            dc.polygon(L + R[::-1], fill=c); dc.line([((p[0] + q[0]) / 2, (p[1] + q[1]) / 2) for p, q in zip(L, R)], fill=tuple(int(i * .86) for i in c), width=1); dh.polygon(L + R[::-1], fill=int(40 + 200 * up))
    c = small(col); m = c.mean((0, 1)); c = even(c, 60); c += m - c.mean((0, 1)); h = small(hgt); nx, ny = normals(h, 1.6)
    cl = noise(9, ((5, .5), (11, .8), (23, 1), (47, 1), (97, .8), (191, .6))); save('m8_c.jpg', c); save('m8_n.jpg', np.dstack([nx, ny, np.clip(.5 + cl * .17, 0, 1)])); print('lawn mean', c.mean((0, 1)).round(3), 'linear', (c ** 2.2).mean((0, 1)).round(4))

def gravel():
    r = random.Random(7); px = W / GRAVEL_M; col = Image.new('RGB', (W, W), (168, 154, 126)); hgt = Image.new('L', (W, W), 60); dc, dh = ImageDraw.Draw(col), ImageDraw.Draw(hgt); sizes = sorted((.0011 + .0045 * r.random() ** 3.2 for _ in range(30000)))
    r.shuffle(sizes)
    for R in sizes:
        x, y, R = r.random() * W, r.random() * W, R * px; a, k, n = r.random() * 6.283, r.uniform(.6, 1), 7; v = r.uniform(.70, 1.18); t = r.random(); c = (186, 172, 142) if t < .6 else (164, 154, 138) if t < .85 else (206, 198, 178); c = tuple(int(min(255, i * v)) for i in c)
        sh = [(math.cos(a) * math.cos(q) * R - math.sin(a) * math.sin(q) * R * k, math.sin(a) * math.cos(q) * R + math.cos(a) * math.sin(q) * R * k) for q in (6.283 * (i + r.uniform(-.25, .25)) / n for i in range(n))]
        for X, Y in wrap(x, y, R + 4): dc.polygon([(X + p + R * .22, Y + q + R * .22) for p, q in sh], fill=(104, 94, 74)); dc.polygon([(X + p, Y + q) for p, q in sh], fill=c); dh.polygon([(X + p, Y + q) for p, q in sh], fill=int(min(255, 70 + R * 14))); dh.polygon([(X + p * .55, Y + q * .55) for p, q in sh], fill=int(min(255, 95 + R * 18)))
    g = np.random.default_rng(3); c = small(col); c *= 1 + g.normal(0, .035, (N, N, 1)); m = c.mean((0, 1)); c = even(c, 45); c += m - c.mean((0, 1)); h = np.asarray(hgt.filter(ImageFilter.GaussianBlur(1)).resize((N, N), Image.BOX), float) / 255; nx, ny = normals(h, 2.2)
    save('m9_c.jpg', c); save('m9_n.jpg', np.dstack([nx, ny, np.full((N, N), .93)])); print('gravel mean', c.mean((0, 1)).round(3), 'linear', (c ** 2.2).mean((0, 1)).round(4))
lawn(); gravel()
