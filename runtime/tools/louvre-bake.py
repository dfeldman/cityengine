#!/usr/bin/env python3
"""louvre-bake.py — carves the Louvre's ornament from nothing (no photograph, no download): public/traced/m10 .. m15, 512 px, for shaders/louvre-stone.gdshaderinc and geo/landmarks/paris_louvre_rich.hpp.
_n.jpg: how the carving leans (x y, 0.5 = flat) and in blue its height. _c.jpg: red the light that gets into the hollows, green the worn edges, blue a stone's own unevenness.
A module is measured in its own height (v 0..1); its width in heights: W below. All repeat along u; coffers, worms along v too.
  10 rinceau: a running scroll of acanthus (W 2)   11 swag: a garland between ribbons (W 2)   12 coffer with a rosette (W 1)   13 vermiculated block face (W 1)
  14 Corinthian capital unrolled, an eighth of it (W .42)   15 mouldings, from the foot: beads .0-.2, eggs .2-.6, leaves .6-1 (W .8)
  python3 runtime/tools/louvre-bake.py [folder] [only=10,14] [sheet=out.jpg]     (needs numpy, PIL)"""
import math, os, sys
import numpy as np
from PIL import Image
A = [a for a in sys.argv[1:] if '=' not in a]; K = dict(a.split('=', 1) for a in sys.argv[1:] if '=' in a)
OUT = A[0] if A else os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../public/traced'); N, R = 512, 1024

class Slab:
    """a height field W wide and 1 high, y up; heights in the same measure"""
    def __init__(s, W, wrapv=False): s.W, s.wv = W, wrapv; s.w = max(256, int(R * max(W, .5))); s.h = R; s.x = (np.arange(s.w) + .5) / s.w * W; s.y = (np.arange(s.h) + .5) / s.h; s.z = np.zeros((s.h, s.w))
    def put(s, x0, x1, y0, y1, f):
        """f(X, Y) -> height (nan: nothing there); laid over what is there, also across the seams"""
        for ox in (-2 * s.W, -s.W, 0, s.W, 2 * s.W):
            for oy in ((-1, 0, 1) if s.wv else (0,)):
                i0, i1 = np.searchsorted(s.x, [x0 + ox, x1 + ox]); j0, j1 = np.searchsorted(s.y, [y0 + oy, y1 + oy])
                if i1 <= i0 or j1 <= j0: continue
                X, Y = np.meshgrid(s.x[i0:i1] - ox, s.y[j0:j1] - oy); q = f(X, Y); a = s.z[j0:j1, i0:i1]; s.z[j0:j1, i0:i1] = np.where(np.isnan(q), a, np.maximum(a, q))
    def dome(s, cx, cy, rx, ry, h, base=0., a=0.):
        c, w = math.cos(a), math.sin(a); r = max(rx, ry)
        def f(X, Y): u, v = ((X - cx) * c + (Y - cy) * w) / rx, ((Y - cy) * c - (X - cx) * w) / ry; d = 1 - u * u - v * v; return np.where(d > 0, base + h * np.sqrt(np.maximum(d, 0)), np.nan)
        s.put(cx - r, cx + r, cy - r, cy + r, f)
    def along(s, pts, width, f):
        """f(t, d) for the places within `width` of a line: t 0..1 along it, d signed distance to its left"""
        P = np.asarray(pts, float); seg = np.hypot(*(P[1:] - P[:-1]).T); L = np.concatenate([[0], np.cumsum(seg)]); T = L[-1]
        def g(X, Y):
            best = np.full(X.shape, 1e9); t = np.zeros(X.shape); sd = np.zeros(X.shape)
            for i in range(len(P) - 1):
                a, b = P[i], P[i + 1] - P[i]; l2 = b @ b + 1e-12; k = np.clip(((X - a[0]) * b[0] + (Y - a[1]) * b[1]) / l2, 0, 1); ex, ey = X - a[0] - k * b[0], Y - a[1] - k * b[1]; d = np.hypot(ex, ey); m = d < best
                best = np.where(m, d, best); t = np.where(m, (L[i] + k * seg[i]) / T, t); sd = np.where(m, np.sign(b[0] * ey - b[1] * ex) * d, sd)
            return f(t, sd)
        s.put(P[:, 0].min() - width, P[:, 0].max() + width, P[:, 1].min() - width, P[:, 1].max() + width, g)
    def cord(s, pts, w0, w1, h, base=0., twist=0):
        def f(t, d): w = w0 + (w1 - w0) * t; q = 1 - (d / w) ** 2; z = base + h * np.sqrt(np.maximum(q, 0)); return np.where(q > 0, z * (1 + (.16 * np.cos(2 * np.pi * (t * twist + d / w * .35)) if twist else 0)), np.nan)
        s.along(pts, max(w0, w1), f)
    def leaf(s, pts, w, h, base=0., lobes=5, teeth=3, tip=.35, curl=0.):
        """an acanthus leaf along a line: lobes with toothed edges, a midrib, a vein to every lobe, its edge standing up, its end curling out"""
        def f(t, d):
            a = np.abs(d); lean = t - .30 * a / w; body = np.sin(np.pi * np.clip(t * .86 + .14, 0, 1)) ** .62 * (1 - .25 * t); lb = np.abs(np.sin(np.pi * np.clip(lean, 0, 1) * lobes)) ** .55; th = .90 + .10 * np.abs(np.sin(np.pi * lean * lobes * teeth))
            W = w * body * (.60 + .40 * lb) * th; q = a / np.maximum(W, 1e-5); vein = np.exp(-((np.abs(((lean * lobes) % 1) - .5)) / .10) ** 2) * np.clip(q * 1.4, 0, 1) * np.clip(1.25 - q, 0, 1); rib = np.exp(-(d / (.10 * w * (1.15 - t))) ** 2)
            fine = np.cos(2 * np.pi * lean * lobes * teeth) * .06 * np.clip(q, 0, 1)
            z = h * (.52 + .34 * np.clip(q, 0, 1) ** 1.6 * (.5 + .5 * lb) - .26 * vein + .30 * rib + fine + curl * np.clip((t - 1 + tip) / tip, 0, 1) ** 1.5) * np.clip((1.02 - q) / .16, 0, 1) ** .5
            return np.where((q < 1) & (t > 0) & (t < 1), base + z, np.nan)
        s.along(pts, w * 1.05, f)
    def rosette(s, cx, cy, r, h, base=0., n=8, rings=2):
        def f(X, Y):
            q, a = np.hypot(X - cx, Y - cy) / r, np.arctan2(Y - cy, X - cx); z = np.full(X.shape, np.nan)
            for k in range(rings):
                e = 1 - .36 * k; u = a * n / 2 + (np.pi / 2 if k % 2 else 0); p = np.abs(np.cos(u)) ** .55; edge = e * (.62 + .38 * p); m = q < edge
                pet = base + h * (.42 + .30 * k) * (.55 + .55 * (q / edge) ** 1.3 - .30 * np.exp(-(np.sin(u) / .9 - 1) ** 2 / .02) * 0 - .28 * np.exp(-(np.sin(u) / .16) ** 2)) * np.clip((edge - q) / .06, 0, 1) ** .4; z = np.where(m, pet, z)
            c = 1 - (q / .20) ** 2; return np.where(c > 0, base + h * (.85 + .35 * np.sqrt(np.maximum(c, 0)) + .05 * np.cos(q * 90)), z)
        s.put(cx - r, cx + r, cy - r, cy + r, f)

def spiral(cx, cy, r, turns, a0, way, r1=.12, n=70): t = np.linspace(0, 1, n); q = r * (1 - t) ** .8 * (1 - r1) + r * r1; a = a0 + way * 2 * np.pi * turns * t; return np.c_[cx + q * np.cos(a), cy + q * np.sin(a)]
def wave(x0, x1, f, n=50): x = np.linspace(x0, x1, n); return np.c_[x, f(x)]
def noise(h, w, seed, octs):
    g = np.random.default_rng(seed); o = np.zeros((h, w))
    for (a, b), k in octs:
        q = g.random((a, b)); y, x = np.arange(h) / h * a, np.arange(w) / w * b; i, j = y.astype(int), x.astype(int); fy, fx = y - i, x - j; fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx); i1, j1 = (i + 1) % a, (j + 1) % b
        o += k * ((q[i][:, j] * (1 - fx) + q[i][:, j1] * fx) * (1 - fy)[:, None] + (q[i1][:, j] * (1 - fx) + q[i1][:, j1] * fx) * fy[:, None])
    return o

def rinceau():
    s = Slab(2.); H = .11
    for k in (0, 1):   # a scroll above, a scroll below
        d = 1 if k == 0 else -1; X = .5 + k; cy = .5 - d * .02; stem = wave(X - .62, X + .52, lambda x: .5 - d * .40 * np.cos(np.pi * (x - X)) ** 1 * 1.0)
        s.cord(stem, .036, .030, H * .62, 0, 9); R0 = .345; sp = spiral(X, .5 + d * .04, R0, 1.35, -d * np.pi / 2 - d * .5, d, .30); s.cord(sp, .034, .020, H * .75, 0, 12)
        for j, t in enumerate((.02, .15, .28, .41, .54, .68)):   # leaves breaking out of the scroll, outward and inward
            i = int(t * 69); p, q = sp[i], sp[min(i + 2, 69)]; g = (q - p) / np.hypot(*(q - p)); o = np.array([g[1], -g[0]]) * d; L = .36 - .17 * t; e = o if j % 2 == 0 else -o * .75; u = np.linspace(0, 1, 14)[:, None]; s.leaf(p + (g * u * .75 + e * u ** 1.7 * .8) * L, .112 - .04 * t, H * 1.0, .01, 5, 3, .4, .35)
        s.rosette(X, .5 + d * .04, .135, H * 1.15, .015, 10)
        b = stem[4]; u = np.linspace(0, 1, 16)[:, None]   # the sheath each scroll grows from, and the leaves that fill the corners
        for a, l, w in ((.9 * d, .42, .13), (-.25 * d, .36, .11), (1.9 * d, .34, .11), (-1.3 * d, .30, .10), (2.7 * d, .30, .09)): v = np.array([math.cos(a), math.sin(a)]); m = np.array([-v[1], v[0]]) * d; s.leaf(np.array([X - .5, .5 + d * .0]) + (v * u + m * .45 * u ** 2) * l, w, H, .012, 5, 3, .4, .4)
        for a, w in ((.80, .10), (-.80, .10), (2.35, .09), (-2.35, .09)): o_ = np.array([X, .5 + d * .04]) + .37 * np.array([math.cos(a), math.sin(a)]); v = np.array([math.cos(a), math.sin(a) * .8]); m = np.array([-v[1], v[0]]) * (1 if a > 0 else -1); s.leaf(o_ + (v * u + m * .7 * u ** 2) * .24, w, H * .9, .0, 5, 3, .4, .4)
        for a, l in ((2.6, .20), (-2.3, .18), (.5, .19), (-.6, .17)): c = np.array([X, .5 + d * .04]) + .40 * np.array([math.cos(a), math.sin(a)]); v = np.array([math.cos(a), math.sin(a)]); m = np.array([-v[1], v[0]]); s.cord(c + (v * .5 * u + m * u ** 1.5) * l, .013, .006, H * .5)
        for a in (2.35, -2.35, .8, -.8): s.dome(X + .47 * math.cos(a), .5 + d * .04 + .47 * math.sin(a), .024, .024, H * .5)
    return s, .035
def swag():
    s = Slab(2.); H = .15; g = np.random.default_rng(5); c = lambda x: .78 - .52 * np.sqrt(np.maximum(0, 1 - ((x - 1.) / .80) ** 2)) ** 1.15
    for t in np.linspace(.03, .97, 26):   # leaves, then fruit, along the hanging bundle
        x = .2 + 1.6 * t; y = c(x); th = .06 + .075 * math.sin(math.pi * t); sl = (c(x + .01) - c(x - .01)) / .02; a = math.atan(sl)
        for sd in (-1, 1): v = np.array([math.cos(a + sd * 1.0 * (1 if t < .5 else 1)), math.sin(a + sd * 1.0)]) * (1 if t < .5 else 1); u = np.linspace(0, 1, 9)[:, None]; s.leaf(np.array([x, y]) + v * u * (th * 1.75), .042, H * .45, .0, 3, 2, .4, .3)
    for k in range(120): t = g.random(); x = .2 + 1.6 * t; th = .02 + .085 * math.sin(math.pi * t); o = g.uniform(-1, 1); r = g.uniform(.026, .046); s.dome(x, c(x) + o * th, r, r * g.uniform(.8, 1), H * .55 * r / .036, H * (.18 + .42 * (1 - o * o)))
    for X in (.0, 2.0):   # the knots, their ribbons and drops of leaves
        for d in (-1, 1):
            u = np.linspace(0, 1, 24)[:, None]; w = np.c_[X + d * (.05 + .17 * u[:, 0] + .03 * np.sin(u[:, 0] * 11)), .78 - .62 * u[:, 0] ** 1.1 + .03 * np.cos(u[:, 0] * 9)]; s.along(w, .034, lambda t, q: np.where(np.abs(q) < .033, H * (.24 + .20 * np.sin(t * 16) * np.sign(d) * q / .033 + .10 * np.abs(q / .033)), np.nan))
            s.cord(spiral(X + d * .085, .86, .062, .8, math.pi if d > 0 else 0, -d, .35), .020, .016, H * .5, .01)
        for j in range(5): y = .70 - .10 * j; [s.leaf(np.array([X, y]) + np.array([d * .085, -.075]) * np.linspace(0, 1, 8)[:, None], .035, H * .5, .0, 3, 2) for d in (-1, 1)]; s.dome(X, y - .03, .03, .034, H * .55, H * .1)
        s.rosette(X, .80, .085, H * .95, .01, 8)
    return s, .03
def coffer():
    s = Slab(1., True)
    def f(X, Y): m = np.minimum(np.minimum(X, 1 - X), np.minimum(Y, 1 - Y)); a = .20 * np.clip((.115 - m) / .008, 0, 1); b = .155 * np.exp(-((m - .145) / .017) ** 2) ; c = .12 * np.clip((.215 - m) / .03, 0, 1); return np.maximum(a, np.maximum(b, c))
    s.put(0, 1, 0, 1, f)
    for k in range(11):   # eggs round the frame
        t = .20 + .6 * k / 10
        for x, y in ((t, .185), (t, .815), (.185, t), (.815, t)): s.dome(x, y, .021, .021, .035, .11)
    for a in range(4): v = a * math.pi / 2 + math.pi / 4; s.leaf(np.array([.5, .5]) + np.array([math.cos(v), math.sin(v)]) * np.linspace(.08, .36, 10)[:, None], .075, .10, .0, 5, 3, .4, .4)
    s.rosette(.5, .5, .255, .20, .02, 12, 3); return s, .0
def worms():
    s = Slab(1., True); z = noise(R, R, 3, (((9, 9), 1.), ((17, 17), .55))); e = noise(R, R, 8, (((31, 31), 1.), ((63, 63), .6))); q = (z * 3.1 + e * .10) % 1; d = np.abs(q - .5) * 2; gx, gy = np.gradient(z * 3.1 * 2, 1 / R); gm = np.maximum(np.hypot(gx, gy), 8.); w = (1 - d) / gm   # half the way across a worm's track, in tiles
    s.z = .030 * np.clip((w - .011) / .010, 0, 1) ** .6 + .004 * noise(R, R, 5, (((41, 41), 1.), ((97, 97), .8))); return s, .0
def capital():
    W = .42; s = Slab(W); H = .085; u = np.linspace(0, 1, 18)[:, None]
    def bell(X, Y): return .02 + .05 * np.clip((Y - .55) / .4, 0, 1) ** 2 + np.where(Y > .885, .075 - .02 * np.exp(-((Y - .935) / .010) ** 2), 0) + np.where(Y < .035, .06 * np.sqrt(np.maximum(0, 1 - ((Y - .0175) / .0175) ** 2)), 0)
    s.put(0, W, 0, 1, bell)
    for x in (0.,): s.leaf(np.c_[np.full(18, x), .04 + .60 * u[:, 0]], .140, H * .95, .03, 7, 3, .30, 1.1)
    for d in (-1, 1):   # the scrolls that rise between the leaves to the corners and the middle
        st = np.c_[W / 2 + d * (.012 + .075 * u[:, 0] ** 1.4), .42 + .36 * u[:, 0]]; s.cord(st, .016, .020, H * .7, .045, 0); s.cord(spiral(W / 2 + d * .118, .785, .070, 1.5, math.pi if d > 0 else 0, -d, .15), .017, .011, H * .85, .06)
        s.leaf(np.array([W / 2 + d * .02, .50]) + np.c_[d * .115 * u[:, 0], .22 * u[:, 0]], .036, H * .7, .05, 4, 2)
    s.leaf(np.c_[np.full(18, W / 2), .03 + .345 * u[:, 0]], .128, H * 1.15, .05, 7, 3, .34, 1.2); s.rosette(0, .925, .062, H * .9, .07, 6)
    return s, .0
def mould():
    W = .8; s = Slab(W); P = .4
    def b(X, Y): return np.where(Y < .2, .02, np.where(Y < .23, .10, np.where(Y < .58, .02 + .12 * np.sqrt(np.clip((Y - .23) / .35, 0, 1)), np.where(Y < .63, .15, .04 + .10 * np.clip((Y - .63) / .34, 0, 1)))))
    s.put(0, W, 0, 1, b)
    for k in range(4): s.dome(.05 + .2 * k, .10, .062, .062, .075, .02); [s.dome(.05 + .2 * k + o, .10, .014, .052, .055, .02) for o in (.083, .117)]
    for k in range(2):
        x = .2 + P * k; s.dome(x, .425, .100, .150, .13, .07)
        s.along(np.c_[x + .148 * np.cos(np.linspace(-.25, math.pi + .25, 30) + math.pi), .47 + .215 * np.sin(np.linspace(-.25, math.pi + .25, 30) + math.pi)], .022, lambda t, d: np.where(np.abs(d) < .021, .17 * np.sqrt(np.maximum(0, 1 - (d / .021) ** 2)) + .02, np.nan)); s.leaf(np.c_[np.full(8, x + P / 2), np.linspace(.57, .25, 8)], .030, .10, .06, 2, 1)
        s.leaf(np.c_[np.full(12, x), np.linspace(.98, .625, 12)], .098, .09, .08, 5, 2, .3, .5); s.leaf(np.c_[np.full(12, x + P / 2), np.linspace(.98, .625, 12)], .070, .07, .07, 3, 2, .3, .4)
    return s, .0

def blur(z, r, wv):   # gaussian, r in the slab's measure (x repeats; y is mirrored unless it repeats too)
    q = z if wv else np.concatenate([z, z[::-1]]); return q, r
def finish(k, s, ground):
    z = s.z; h, w = z.shape; g = noise(h, w, k, (((23, 23), 1.), ((61, 61), .7), ((151, 151), .5))) - 1.1; z = z + .0035 * g; q = z if s.wv else np.concatenate([z, z[::-1]]); fy, fx = np.meshgrid(np.fft.fftfreq(q.shape[0], 1 / R), np.fft.fftfreq(w, s.W / w), indexing='ij'); F = np.fft.fft2(q); gauss = lambda r: np.real(np.fft.ifft2(F * np.exp(-2 * (np.pi * r) ** 2 * (fx ** 2 + fy ** 2))))[:h]
    z = gauss(.0022); far, near = gauss(.045), gauss(.012); ao = np.clip(1 - np.maximum(far - z, 0) * 9 - np.maximum(near - z, 0) * 12, .12, 1); edge = np.clip(.5 + (z - near) * 22, 0, 1)
    dx = (np.roll(z, -1, 1) - np.roll(z, 1, 1)) / (2 * s.W / w); up = np.vstack([z[1:], z[:1] if s.wv else z[-1:]]); dn = np.vstack([z[-1:] if s.wv else z[:1], z[:-1]]); dy = (up - dn) / (2 / R); l = np.sqrt(dx * dx + dy * dy + 1); top = max(z.max(), 1e-3); lo = min(z.min(), 0)
    sm = lambda a: np.asarray(Image.fromarray(a[::-1].astype(np.float32)).resize((N, N), Image.BOX)); n = np.dstack([sm(-dx / l) * .5 + .5, sm(-dy / l) * .5 + .5, sm((z - lo) / (top - lo))]); c = np.dstack([sm(ao), sm(edge), sm(np.clip(.5 + g * .25, 0, 1))])
    # (row 0 of a picture is v = 0 on the GPU: the foot of the module comes first)
    n, c = n[::-1], c[::-1]
    for nm, a in (('n', n), ('c', c)): Image.fromarray(np.uint8(np.clip(a, 0, 1) * 255 + .5)).save(os.path.join(OUT, f'm{k}_{nm}.jpg'), quality=90, subsampling=0)
    print(f'm{k}: W {s.W}, depth {top - lo:.3f} of its height, mean ao {c[..., 0].mean():.3f}, mean height {n[..., 2].mean():.3f}'); return n, c, s.W
ALL = {10: rinceau, 11: swag, 12: coffer, 13: worms, 14: capital, 15: mould}; only = [int(i) for i in K['only'].split(',')] if 'only' in K else list(ALL); tiles = []
for k in only:
    n, c, W = finish(k, *ALL[k]()); L = np.array([-.55, .62, .56]); nx, ny = n[..., 0] * 2 - 1, n[..., 1] * 2 - 1; nz = np.sqrt(np.maximum(0, 1 - nx ** 2 - ny ** 2)); v = np.clip(nx * L[0] + ny * L[1] + nz * L[2], 0, 1) * .8 + .28 * c[..., 0]
    im = Image.fromarray(np.uint8(np.clip(v[::-1, :, None] * np.array([.93, .84, .67]), 0, 1) ** .8 * 255)); im = im.resize((int(300 * W), 300), Image.LANCZOS); two = Image.new('RGB', (im.width * 2, 300)); two.paste(im, (0, 0)); two.paste(im, (im.width, 0)); tiles.append(two)
if 'sheet' in K:
    W = 1200; x = y = 0; sh = Image.new('RGB', (W, 1800))
    for t in tiles:
        if x + t.width > W: x = 0; y += 306
        sh.paste(t, (x, y)); x += t.width + 6
    sh.crop((0, 0, W, y + 300)).save(K['sheet'], quality=88)
