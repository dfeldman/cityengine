# kit.py -- the parts the shop rooms are built from (Blender 5, Cycles): drawn textures, materials, a fast mesh builder, furniture and goods.
# Axes: x along the shopfront, y into the room (0 = the glass), z up; metres. A prop stands with its back at y = 0 and faces -y (the street).
import bpy, math, os, numpy as np
TAU = math.tau
MATS = os.environ.get('SHOP_SCANS') or os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../public/traced')  # m0..m7: ambientCG scans, CC0 (runtime/ASSETS.md)
TEX_PX = 1024

# ------------------------------------------------------------------ drawn textures (numpy)
def _noise(n, cells, seed, ax=1.0):
    r = np.random.default_rng(seed); cy, cx = max(1, int(cells)), max(1, int(cells * ax)); g = r.random((cy, cx))
    y, x = np.mgrid[0:n, 0:n] / n; y, x = y * cy, x * cx; iy, ix = y.astype(int), x.astype(int); fy, fx = y - iy, x - ix; fy, fx = fy * fy * (3 - 2 * fy), fx * fx * (3 - 2 * fx)
    a, b, c, d = g[iy % cy, ix % cx], g[iy % cy, (ix + 1) % cx], g[(iy + 1) % cy, ix % cx], g[(iy + 1) % cy, (ix + 1) % cx]
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy
def fbm(n, cells, seed, ax=1.0, oct=5):
    s, a, t = 0, 1.0, 0
    for o in range(oct): s = s + a * _noise(n, cells * 2 ** o, seed + o * 7, ax); t += a; a *= .55
    return s / t
def _mix(a, b, t): return a * (1 - t[..., None]) + b * t[..., None]
C = lambda *v: np.array(v, float)
def tx_wood(n):   # grain along v, near white: tinted by the vertex colour
    g = fbm(n, 3, 1, 14, 5); f = fbm(n, 6, 9, 40, 3); r = np.sin((g * 9 + np.mgrid[0:n, 0:n][1] / n * 6) * TAU) * .5 + .5
    v = .62 + .3 * g + .12 * r - .22 * (f > .62) * (f - .62) * 6; return np.repeat(np.clip(v, 0, 1)[..., None], 3, 2) * C(1, .985, .96), v
def _boards(n, rows, cols, seed, gap=.012):   # boards along v
    w, wv = tx_wood(n); r = np.random.default_rng(seed); y, x = np.mgrid[0:n, 0:n] / n; ix = (x * cols).astype(int); off = r.random(cols)[ix]; yy = (y + off) % 1 * rows; iy = yy.astype(int) % rows
    t = r.random((cols, rows)); sh = (.72 + .5 * t[ix, iy]); roll = (r.random((cols, rows)) * n).astype(int)[ix, iy]; Y, X = np.mgrid[0:n, 0:n]; w = w[(Y + roll) % n, (X + roll * 3) % n]
    e = np.minimum(np.minimum((x * cols) % 1, 1 - (x * cols) % 1) / cols, np.minimum(yy % 1, 1 - yy % 1) / rows); m = np.clip(e / gap * 4, 0, 1); return w * sh[..., None] * (.35 + .65 * m)[..., None], m
def tx_planks(n): return _boards(n, 2, 8, 3)
def _blocks(n, fn, seed):   # fn(x, y) -> (id0, id1, along, across, edge distance)
    w, _ = tx_wood(n); r = np.random.default_rng(seed); y, x = np.mgrid[0:n, 0:n] / n; a, b, u, v, e = fn(x, y); h = np.abs(np.sin(a * 12.9898 + b * 78.233) * 43758.5453) % 1; h2 = (h * 57.3) % 1
    U, V = ((u * .9 + h) % 1 * n).astype(int) % n, ((v * .5 + h2) % 1 * n).astype(int) % n; m = np.clip(e / .003, 0, 1); return w[U, V] * (.74 + .42 * h)[..., None] * (.4 + .6 * m)[..., None], m
def tx_herring(n):   # herringbone: blocks 1:4
    def f(x, y):
        k = 8; X, Y = x * k, y * k; i, j = np.floor(X), np.floor(Y); d = (i - j) % 8; hor = d < 4; fx, fy = X - i, Y - j
        a = np.where(hor, i - d, i); b = np.where(hor, j, j - (7 - d)); u = np.where(hor, X - a, Y - b) / 4; v = np.where(hor, fy, fx); e = np.minimum(np.minimum(v, 1 - v) / k, np.minimum(u, 1 - u) * 4 / k); return a % k + hor * 50, b % k, u, v, e
    return _blocks(n, f, 5)
def tx_chevron(n):   # point de Hongrie
    def f(x, y):
        c = 4; X = x * c; i = np.floor(X); fx = X - i; s = np.where(i % 2 == 0, fx, 1 - fx); Y = (y * 12 + s * 1.5); j = np.floor(Y); fy = Y - j; return i, j % 12, fx, fy, np.minimum(np.minimum(fy, 1 - fy) / 12 * .8, np.minimum(fx, 1 - fx) / c)
    return _blocks(n, f, 6)
def _tiles(n, nx, ny, shift, a, b, grout, g=.003, var=.12, seed=2, pick=None):
    y, x = np.mgrid[0:n, 0:n] / n; Y = y * ny; j = np.floor(Y); X = x * nx + shift * (j % 2); i = np.floor(X) % nx; fx, fy = X % 1, Y % 1; r = np.random.default_rng(seed).random((ny, nx))[j.astype(int), i.astype(int)]
    e = np.minimum(np.minimum(fx, 1 - fx) / nx, np.minimum(fy, 1 - fy) / ny); m = np.clip((e - g) / .003, 0, 1); q = pick(i, j, fx, fy) if pick else np.zeros_like(x); c = _mix(a, b, q) * (1 - var / 2 + var * r)[..., None]; return _mix(np.broadcast_to(grout, c.shape), c, m), m
def tx_checker(n): return _tiles(n, 6, 6, 0, C(.86, .84, .78), C(.1, .1, .11), C(.35, .34, .32), pick=lambda i, j, a, b: ((i + j) % 2))
def tx_metro(n): return _tiles(n, 5, 10, .5, C(.93, .92, .88), C(1, 1, 1), C(.6, .59, .56), .002, .06)
def tx_square(n): return _tiles(n, 5, 5, 0, C(.9, .9, .88), C(1, 1, 1), C(.62, .61, .6), .0025, .08)
def tx_cement(n):   # patterned cement tiles
    def p(i, j, a, b):
        u, v = np.abs(a - .5) * 2, np.abs(b - .5) * 2; r = np.hypot(u, v); s = np.hypot(1 - u, 1 - v); return np.clip(((r < .32) | ((r > .5) & (r < .62)) | (s < .36) | (np.abs(u - v) < .07)) * 1.0, 0, 1)
    return _tiles(n, 5, 5, 0, C(.82, .78, .7), C(.22, .27, .32), C(.5, .48, .44), .001, .14, pick=p)
def tx_hex(n):
    y, x = np.mgrid[0:n, 0:n] / n; k = 12; r3 = math.sqrt(3); p = np.stack([x * k, y * round(k / r3) * r3], -1); s = C(1, r3); a = p % s - s / 2; b = (p - s / 2) % s - s / 2; g = np.where((np.hypot(a[..., 0], a[..., 1]) < np.hypot(b[..., 0], b[..., 1]))[..., None], a, b)
    d = np.maximum(np.abs(g[..., 0]), np.abs(g[..., 0]) * .5 + np.abs(g[..., 1]) * r3 / 2); m = np.clip((.46 - d) / .04, 0, 1); q = np.round((p - g) * 2).astype(int); h = np.abs(np.sin(q[..., 0] % (2 * k) * 12.9 + q[..., 1] * 78.2) * 43758.5) % 1; c = np.where((h > .86)[..., None], C(.13, .14, .16), C(.88, .87, .84)); return _mix(np.broadcast_to(C(.42, .41, .4), c.shape), c, m), m
def tx_marble(n):
    w = fbm(n, 3, 21); v = np.abs(fbm(n, 4, 33) + .35 * w - .62); q = np.clip(1 - v / .035, 0, 1) ** 1.5; c = _mix(np.broadcast_to(C(.93, .92, .9), (n, n, 3)), C(.45, .45, .47), q * .7); return c * (.9 + .16 * w)[..., None], np.ones((n, n))
def tx_terrazzo(n):
    c = np.broadcast_to(C(.8, .78, .74), (n, n, 3)).copy(); r = np.random.default_rng(8); y, x = np.mgrid[0:n, 0:n]; P = [C(.5, .45, .4), C(.25, .26, .28), C(.75, .5, .38), C(.95, .94, .9), C(.45, .52, .48)]
    for k in range(1500):
        cx, cy, a = r.random() * n, r.random() * n, 3 + r.random() * 9; x0, x1, y0, y1 = int(max(cx - a, 0)), int(cx + a), int(max(cy - a, 0)), int(cy + a); s = c[y0:y1, x0:x1]; yy, xx = y[y0:y1, x0:x1] - cy, x[y0:y1, x0:x1] - cx; t = r.random() * TAU; s[(np.abs(xx * math.cos(t) + yy * math.sin(t)) < a * .8) & (np.abs(yy * math.cos(t) - xx * math.sin(t)) < a * .45)] = P[k % 5]
    return c, np.ones((n, n))
def tx_brick(n):
    c, m = _tiles(n, 4, 12, .5, C(.55, .26, .18), C(.36, .17, .13), C(.55, .52, .48), .0035, .5, 4, pick=lambda i, j, a, b: np.abs(np.sin(i * 7.7 + j * 3.3)) * .7); return c * (.75 + .5 * fbm(n, 24, 5))[..., None], m
def _faux(c, x0, x1, y0, y1, col, r, h=5):   # lines that look like print and say nothing
    y = y0
    while y + h < y1:
        x = x0; end = x1 - r.random() * (x1 - x0) * .4
        while x < end: w = int(3 + r.random() * h * 2.2); c[int(y):int(y + h * .6), int(x):int(min(x + w, x1))] = col; x += w + h * .5
        y += h * 1.5
def tx_pack(n):   # 8x8 fronts of boxes and packets
    c = np.zeros((n, n, 3)); r = np.random.default_rng(14); k = n // 8
    H = [C(.9, .88, .82), C(.75, .1, .09), C(.1, .22, .5), C(.95, .7, .1), C(.1, .4, .2), C(.92, .92, .94), C(.5, .15, .35), C(.9, .45, .12), C(.35, .65, .8), C(.2, .16, .13), C(.85, .75, .6), C(.65, .75, .35)]
    for j in range(8):
        for i in range(8):
            a, b, d = [H[q] for q in r.choice(12, 3, False)]; s = c[j * k:(j + 1) * k, i * k:(i + 1) * k]; s[:] = a; t = r.integers(5); y, x = np.mgrid[0:k, 0:k] / k
            if t == 0: s[int(k * .3):int(k * .62)] = b
            elif t == 1: s[(x + y * .5) % .5 < .2] = b
            elif t == 2: s[np.hypot(x - .5, y - .42) < .3] = b; s[np.hypot(x - .5, y - .42) < .2] = d
            elif t == 3: s[y > .55 + .12 * np.sin(x * 6)] = b
            else: s[:int(k * .2)] = b; s[int(k * .8):] = d
            _faux(s, k * .16, k * .84, k * (.38 if t == 0 else .68), k * .9, d if t != 4 else b, r, max(4, k // 14))
            if r.random() < .7: _faux(s, k * .2, k * .8, k * .08, k * .2, b if t not in (4,) else a, r, k // 9)
    return c, np.ones((n, n))
def tx_spine(n):   # 32 book spines across, tinted by the vertex colour
    c = np.ones((n, n, 3)); r = np.random.default_rng(15); k = n // 32
    for i in range(32):
        s = c[:, i * k:(i + 1) * k]; q = C(.12, .1, .1) if r.random() < .55 else C(1.6, 1.5, 1.2)
        for b in r.random(int(r.integers(1, 4))): s[int(b * n * .9):int(b * n * .9 + n * .012)] = q
        y = n * (.15 + r.random() * .1); e = n * (.55 + .3 * r.random())
        while y < e: h = n * (.012 + .02 * r.random()); s[int(y):int(y + h), int(k * .3):int(k * .72)] = q; y += h + n * .008
    return np.clip(c, 0, 1.6) / 1.6, np.ones((n, n))
def tx_art(n):   # 4x4 pictures
    c = np.zeros((n, n, 3)); r = np.random.default_rng(23); k = n // 4; y, x = np.mgrid[0:k, 0:k] / k
    P = lambda: C(*r.random(3)) * .7 + C(*r.random(3)) * .25
    for j in range(4):
        for i in range(4):
            t = (j * 4 + i) % 8; f, g = fbm(k, 3, 40 + j * 4 + i), fbm(k, 5, 80 + j * 4 + i); a, b, d = P(), P(), P()
            if t == 0: p = _mix(_mix(np.broadcast_to(C(.75, .82, .88), (k, k, 3)), C(.35, .42, .28), (y > .55 + .18 * (f - .5)) * 1.), C(.2, .24, .16), (y > .72 + .2 * (g - .5)) * 1.)
            elif t == 1: p = _mix(_mix(np.broadcast_to(C(.92, .9, .85), (k, k, 3)), a, (np.hypot(x - .4, y - .45) < .24) * 1.), b, (np.hypot(x - .62, y - .6) < .17) * 1.)
            elif t == 2: p = _mix(_mix(np.broadcast_to(a, (k, k, 3)), b, np.clip((f - .4) * 5, 0, 1)), d, np.clip((g - .55) * 9, 0, 1))
            elif t == 3: p = np.broadcast_to(C(.93, .92, .88), (k, k, 3)).copy(); p[(np.abs(np.sin(x * 9 + f * 9) * .3 + .5 - y) < .012)] = .08; p[np.abs(np.sin(x * 5 + g * 7) * .25 + .55 - y) < .01] = a
            elif t == 4: p = _mix(np.broadcast_to(C(.08, .1, .15), (k, k, 3)), C(.9, .6, .3), np.clip(1 - np.hypot(x - .5, y - .5) * 2.4 + (f - .5), 0, 1))
            elif t == 5: p = np.where(((x * 4).astype(int) + (y * 4).astype(int) * 3)[..., None] % 3 == 0, a, np.where(((x * 4).astype(int) * 2 + (y * 4).astype(int))[..., None] % 5 == 1, b, C(.9, .88, .82)))
            elif t == 6: v = np.clip(.15 + .9 * f * (1 - np.abs(x - .5)), 0, 1); p = np.repeat(v[..., None], 3, 2)
            else: p = _mix(np.broadcast_to(C(.86, .8, .7), (k, k, 3)), a, (np.abs(x - .5) < .16 * np.sqrt(np.clip(1 - ((y - .4) / .28) ** 2, 0, 1))) * 1.); p[(y > .68) & (np.abs(x - .5) < .3)] = b
            c[j * k:(j + 1) * k, i * k:(i + 1) * k] = p
    return c, np.ones((n, n))
def tx_board(n):   # a chalk menu, unreadable
    c = np.broadcast_to(C(.045, .05, .05), (n, n, 3)).copy(); c += (fbm(n, 5, 71) * .05)[..., None]; r = np.random.default_rng(31)
    for q in range(3):
        x0, x1 = n * (.05 + .32 * q), n * (.31 + .32 * q); _faux(c, x0, x1, n * .07, n * .14, C(.85, .75, .45), r, n // 26); _faux(c, x0, x1, n * .2, n * .92, C(.72, .72, .69), r, n // 42)
    return c, np.ones((n, n))
def tx_screen(n):   # a phone or till screen
    y, x = np.mgrid[0:n, 0:n] / n; f = fbm(n, 3, 91); c = _mix(np.broadcast_to(C(.1, .25, .6), (n, n, 3)), C(.9, .4, .5), np.clip(f * 1.5 - .3, 0, 1)); c[((x * 5) % 1 > .3) & ((y * 8) % 1 > .35) & (y > .3)] *= 1.6; return np.clip(c, 0, 1), np.ones((n, n))
def tx_paper(n):   # striped or flowered wallpaper, tinted
    y, x = np.mgrid[0:n, 0:n] / n; k = 6; i = np.floor(y * k); a, b = (x * k + .5 * (i % 2)) % 1 - .5, (y * k) % 1 - .5; t = np.arctan2(b, a); r = np.hypot(a, b); m = r < .28 + .1 * np.cos(5 * t); q = np.where(m, .66, 1.0); q = np.where(r < .07, 1.1, q); return np.repeat(q[..., None], 3, 2) * .9, np.ones((n, n))
def tx_fabric(n):
    y, x = np.mgrid[0:n, 0:n] / n; v = .78 + .11 * np.sin(x * 160 * TAU) * np.sin(y * 160 * TAU) + .2 * (fbm(n, 12, 3) - .5); return np.repeat(v[..., None], 3, 2), v
def tx_knit(n):
    y, x = np.mgrid[0:n, 0:n] / n; s = np.sin(x * 40 * TAU) * .5 + .5; v = .6 + .35 * s * (.7 + .3 * np.sin((y * 60 + np.abs((x * 40) % 1 - .5) * 2) * TAU)); return np.repeat(v[..., None], 3, 2), v
def tx_crust(n):
    f, g = fbm(n, 5, 61), fbm(n, 30, 62); return _mix(np.broadcast_to(C(.86, .6, .3), (n, n, 3)), C(.38, .17, .06), np.clip(f * 1.7 - .5 + .3 * (g - .5), 0, 1)) , g
def tx_peg(n):
    y, x = np.mgrid[0:n, 0:n] / n; m = np.hypot((x * 24) % 1 - .5, (y * 24) % 1 - .5) > .17; return np.repeat(np.where(m, .95, .12)[..., None], 3, 2), m * 1.
_img = {}
def image(name):
    if name in _img:
        try: _img[name][0].name; return _img[name]
        except ReferenceError: pass
    if name[0] == 'm' and name[1:].isdigit():
        a = bpy.data.images.load(f'{MATS}/{name}_c.jpg'); b = bpy.data.images.load(f'{MATS}/{name}_n.jpg'); b.colorspace_settings.name = 'Non-Color'; _img[name] = (a, b); return _img[name]
    c, h = globals()['tx_' + name](TEX_PX); out = []
    for s, q in (('c', c), ('h', np.repeat(np.asarray(h, float)[..., None], 3, 2))):
        im = bpy.data.images.new(name + s, TEX_PX, TEX_PX, float_buffer=False); im.colorspace_settings.name = 'sRGB' if s == 'c' else 'Non-Color'
        im.pixels.foreach_set(np.concatenate([np.clip(q, 0, 1)[::-1], np.ones((TEX_PX, TEX_PX, 1))], 2).astype(np.float32).ravel()); im.pack(); out.append(im)
    _img[name] = tuple(out); return _img[name]

# ------------------------------------------------------------------ materials: name -> texture, metres a picture covers, roughness, ...
M = {   # tex, size (m; 0 = the face's own 0..1), rough, metal, bump, more
    'paint': ('m1', 1.6, .55, 0, .25), 'gloss': (None, 1, .25, 0, 0), 'matte': (None, 1, .8, 0, 0), 'satin': (None, 1, .45, 0, 0), 'stone': ('m0', 1.8, .6, 0, .3), 'concrete': ('m6', 2.2, .7, 0, .4), 'zinc': ('m3', 1.2, .3, 1, .2),
    'wood': ('wood', 1.1, .38, 0, .08), 'planks': ('planks', 1.3, .36, 0, .25), 'herring': ('herring', 1.0, .3, 0, .2), 'chevron': ('chevron', 1.5, .3, 0, .2), 'checker': ('checker', 1.8, .2, 0, .2), 'metro': ('metro', .8, .12, 0, .5), 'square': ('square', .75, .15, 0, .4),
    'cement': ('cement', 1.0, .4, 0, .15), 'hex': ('hex', .7, .25, 0, .3), 'marble': ('marble', 1.4, .12, 0, 0), 'terrazzo': ('terrazzo', 1.0, .25, 0, 0), 'brick': ('brick', .95, .85, 0, .8), 'paper': ('paper', .9, .7, 0, 0),
    'pack': ('pack', 0, .4, 0, 0), 'spine': ('spine', 0, .5, 0, 0), 'art': ('art', 0, .5, 0, 0), 'board': ('board', 0, .7, 0, 0), 'fabric': ('fabric', .5, .85, 0, .2), 'knit': ('knit', .35, .9, 0, .3), 'crust': ('crust', .3, .6, 0, .4), 'peg': ('peg', .6, .6, 0, 0),
    'leather': ('m1', .5, .32, 0, .25), 'velvet': ('fabric', .6, .75, 0, .1), 'brass': (None, 1, .22, 1, 0), 'steel': (None, 1, .25, 1, 0), 'chrome': (None, 1, .06, 1, 0), 'iron': (None, 1, .5, .6, 0), 'mirror': (None, 1, .01, 1, 0), 'ice': ('m1', .2, .3, 0, 1), 'leaf': (None, 1, .45, 0, 0), 'skin': (None, 1, .35, 0, 0),
    'bottle': (None, 1, .05, 0, 0), 'glass': (None, 1, .02, 0, 0), 'screen': ('screen', 0, .1, 0, 0), 'lamp': (None, 1, 1, 0, 0), 'neon': (None, 1, 1, 0, 0), 'shade': (None, 1, 1, 0, 0)}
LAMP_W, NEON_W, SHADE_W, SCREEN_W = 14.0, 6.0, 3.2, 2.0   # how hard each shines (times the vertex colour)
def material(name):
    tex, size, rough, metal, bump = M[name]; m = bpy.data.materials.new(name)
    if not m.node_tree: m.use_nodes = True
    t = m.node_tree; N, L = t.nodes, t.links; N.clear(); out = N.new('ShaderNodeOutputMaterial'); col = N.new('ShaderNodeVertexColor'); col.layer_name = 'Col'
    if name in ('lamp', 'neon', 'shade'): e = N.new('ShaderNodeEmission'); e.inputs[1].default_value = {'lamp': LAMP_W, 'neon': NEON_W, 'shade': SHADE_W}[name]; L.new(col.outputs[0], e.inputs[0]); L.new(e.outputs[0], out.inputs[0]); return m
    if name == 'glass':
        a, g, f, x = N.new('ShaderNodeBsdfTransparent'), N.new('ShaderNodeBsdfGlossy'), N.new('ShaderNodeFresnel'), N.new('ShaderNodeMixShader'); a.inputs[0].default_value = (.95, .97, .96, 1); g.inputs['Roughness'].default_value = .02; f.inputs[0].default_value = 1.45; L.new(f.outputs[0], x.inputs[0]); L.new(a.outputs[0], x.inputs[1]); L.new(g.outputs[0], x.inputs[2]); L.new(x.outputs[0], out.inputs[0]); return m
    p = N.new('ShaderNodeBsdfPrincipled'); p.inputs['Roughness'].default_value = rough; p.inputs['Metallic'].default_value = metal; L.new(p.outputs[0], out.inputs[0]); c = col.outputs[0]
    if tex:
        im = image(tex); uv = N.new('ShaderNodeUVMap'); uv.uv_map = 'UV'; v = uv.outputs[0]
        if size: s = N.new('ShaderNodeVectorMath'); s.operation = 'SCALE'; s.inputs['Scale'].default_value = 1 / size; L.new(v, s.inputs[0]); v = s.outputs[0]
        i = N.new('ShaderNodeTexImage'); i.image = im[0]; L.new(v, i.inputs[0]); q = i.outputs[0]
        if tex in ('m1', 'm6', 'm0', 'm3'): b = N.new('ShaderNodeBrightContrast'); b.inputs[1].default_value = {'m1': .25, 'm6': .35, 'm0': .15, 'm3': .5}[tex]; L.new(q, b.inputs[0]); q = b.outputs[0]
        x = N.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; L.new(q, x.inputs[6]); L.new(c, x.inputs[7]); c = x.outputs[2]
        if bump: h = N.new('ShaderNodeTexImage'); h.image = im[1]; L.new(v, h.inputs[0]); b = N.new('ShaderNodeBump'); b.inputs['Strength'].default_value = bump; b.inputs['Distance'].default_value = .01; L.new(h.outputs[0], b.inputs['Height']); L.new(b.outputs[0], p.inputs['Normal'])
    L.new(c, p.inputs['Base Color'])
    if name in ('screen',): L.new(c, p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value = SCREEN_W
    if name in ('bottle',): p.inputs['Transmission Weight'].default_value = .35; p.inputs['IOR'].default_value = 1.3
    if name in ('leaf', 'velvet', 'fabric'): p.inputs['Sheen Weight'].default_value = .3
    if name in ('wood', 'herring', 'chevron', 'planks', 'leather'): p.inputs['Coat Weight'].default_value = .25; p.inputs['Coat Roughness'].default_value = .2
    return m

# ------------------------------------------------------------------ the mesh builder: everything of one layer and one material is one mesh
class Kit:
    def __init__(s, seed, W=5.0, H=3.4, D=6.0): s.b = {}; s.layer = 0; s.T = [np.eye(4)]; s.r = np.random.default_rng(seed); s.W, s.H, s.D = W, H, D; s.lights = []
    # transforms:  with k.at(x, y, z, turn in degrees, scale): ...
    def at(s, x=0, y=0, z=0, rot=0, k=1, tilt=0, roll=0):
        def R(a, i, j): m = np.eye(4); c, q = math.cos(math.radians(a)), math.sin(math.radians(a)); m[i, i] = m[j, j] = c; m[i, j] = -q; m[j, i] = q; return m
        m = np.eye(4); m[:3, 3] = x, y, z; S = np.diag([*(k if hasattr(k, '__len__') else (k, k, k)), 1.0]); return _At(s, m @ R(rot, 0, 1) @ R(tilt, 1, 2) @ R(roll, 0, 2) @ S)
    def wall(s, w, u=0, z=0): return s.at(u, s.D, z) if w == 'B' else s.at(-s.W / 2, u, z, 90) if w == 'L' else s.at(s.W / 2, -u, z, -90)   # u: along the wall (x at the back, y at the sides)
    def on(s, layer): return _On(s, layer)
    def rnd(s, a=0.0, b=1.0): return float(s.r.uniform(a, b))
    def pick(s, l): return l[int(s.r.integers(len(l)))]
    def add(s, mat, V, F, UV=None, col=(1, 1, 1), smooth=False):
        V = np.asarray(V, float); F = np.asarray(F, np.int32); V = V @ s.T[-1][:3, :3].T + s.T[-1][:3, 3]; UV = np.zeros((len(F), 4, 2)) if UV is None else np.asarray(UV, float); c = np.asarray(col, float); c = np.broadcast_to(c, (len(F), 3)) if c.ndim < 2 else c
        if np.linalg.det(s.T[-1][:3, :3]) < 0: F, UV = F[:, ::-1], UV[:, ::-1]
        s.b.setdefault((s.layer, mat), []).append((V, F, UV, c, smooth))
    def box(s, mat, x0, x1, y0, y1, z0, z1, col=(1, 1, 1), cell=None, shift=True):
        V = [(x, y, z) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]; F = [(0, 1, 5, 4), (3, 2, 6, 7), (2, 0, 4, 6), (1, 3, 7, 5), (4, 5, 7, 6), (2, 3, 1, 0)]; dx, dy, dz = x1 - x0, y1 - y0, z1 - z0; o = s.r.random(2) * (3 if shift else 0); UV = []
        for a, b in ((dx, dz), (dx, dz), (dy, dz), (dy, dz), (dx, dy), (dx, dy)):
            if cell is not None: u0, v0, u1, v1 = cell; q = [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]
            elif a > b and mat == 'wood': q = [(0, 0), (0, a), (b, a), (b, 0)]
            else: q = [(0, 0), (a, 0), (a, b), (0, b)]
            UV.append([(p[0] + (0 if cell is not None else o[0]), p[1] + (0 if cell is not None else o[1])) for p in q])
        s.add(mat, V, F, UV, col)
    def rbox(s, mat, x0, x1, y0, y1, z0, z1, r=.03, col=(1, 1, 1), n=3):   # rounded: cushions, folded cloth
        def ax(a, b): q = min(r, (b - a) * .49); t = np.linspace(0, math.pi / 2, n); return np.concatenate([a + q - q * np.cos(t), b - q + q * np.sin(t)])
        k = 2 * n; X, Y, Z = ax(x0, x1), ax(y0, y1), ax(z0, z1); c = np.array([(x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2]); h = np.array([x1 - x0, y1 - y0, z1 - z0]) / 2; q = np.minimum(r, h * .98)
        for f, (A, B) in enumerate(((X, Z), (X, Z), (Y, Z), (Y, Z), (X, Y), (X, Y))):
            a, b = np.meshgrid(A, B); e = [y0, y1, x0, x1, z0, z1][f]; P = np.stack([a, np.full_like(a, e), b] if f < 2 else [np.full_like(a, e), a, b] if f < 4 else [a, b, np.full_like(a, e)], -1).reshape(-1, 3)
            i = np.clip(P, c - h + q, c + h - q); d = P - i; L = np.linalg.norm(d / q, axis=1, keepdims=True); P = i + d / np.maximum(L, 1e-9) * (L > 1e-9); g = np.arange(k * k).reshape(k, k); F = np.stack([g[:-1, :-1], g[:-1, 1:], g[1:, 1:], g[1:, :-1]], -1).reshape(-1, 4); F = F if f in (0, 3, 4) else F[:, ::-1]; uv = np.stack([a, b], -1).reshape(-1, 2)
            s.add(mat, P, F, uv[F], col, True)
    def lathe(s, mat, prof, seg=16, col=(1, 1, 1), smooth=True, lobes=0, amp=0, cell=None):   # prof: (radius, z) from the bottom up
        p = np.asarray(prof, float); a = np.arange(seg + 1) / seg * TAU; k = 1 + amp * np.cos(a * lobes) if lobes else np.ones_like(a); V = np.stack([p[:, None, 0] * np.cos(a) * k, p[:, None, 0] * np.sin(a) * k, np.repeat(p[:, 1:2], seg + 1, 1)], -1).reshape(-1, 3); n = len(p); g = np.arange(n * (seg + 1)).reshape(n, seg + 1); F = np.stack([g[:-1, :-1], g[:-1, 1:], g[1:, 1:], g[1:, :-1]], -1).reshape(-1, 4)
        l = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(p, axis=0).T))]); U = np.stack(np.meshgrid(a / TAU * max(p[:, 0].max(), .01) * TAU, l), -1).reshape(-1, 2)
        if cell: u0, v0, u1, v1 = cell; U = np.stack(np.meshgrid(u0 + (u1 - u0) * (a / TAU * 2 % 1), v0 + (v1 - v0) * l / l[-1]), -1).reshape(-1, 2)
        s.add(mat, V, F, U[F], col, smooth)
    def cyl(s, mat, r, z0, z1, seg=16, col=(1, 1, 1)): s.lathe(mat, [(0, z0), (r, z0)], seg, col, False); s.lathe(mat, [(r, z0), (r, z1)], seg, col); s.lathe(mat, [(r, z1), (0, z1)], seg, col, False)
    def ball(s, mat, x, y, z, rx, ry=None, rz=None, col=(1, 1, 1), seg=10, rough=0):
        ry, rz = ry or rx, rz or rx; t = np.linspace(-math.pi / 2, math.pi / 2, seg // 2 + 2); a = np.arange(seg + 1) / seg * TAU; T, A = np.meshgrid(t, a, indexing='ij'); P = np.stack([np.cos(T) * np.cos(A), np.cos(T) * np.sin(A), np.sin(T)], -1)
        if rough: w = s.r.random(6) * TAU; P = P * (1 + rough * (np.sin(P[..., 0:1] * 4 + w[0]) * np.sin(P[..., 1:2] * 5 + w[1]) + .5 * np.sin(P[..., 2:3] * 7 + w[2])))
        g = np.arange(P.shape[0] * P.shape[1]).reshape(P.shape[:2]); F = np.stack([g[:-1, :-1], g[:-1, 1:], g[1:, 1:], g[1:, :-1]], -1).reshape(-1, 4); s.add(mat, P.reshape(-1, 3) * (rx, ry, rz) + (x, y, z), F, (np.stack([A * rx, T * rz], -1).reshape(-1, 2))[F], col, True)
    def tube(s, mat, pts, r, seg=8, col=(1, 1, 1), smooth_path=0, rs=None):
        p = np.asarray(pts, float)
        for _ in range(smooth_path): q = np.empty((len(p) * 2 - 2 + 2, 3)); q[0] = p[0]; q[-1] = p[-1]; q[1:-1:2] = p[:-1] * .75 + p[1:] * .25; q[2:-1:2] = p[:-1] * .25 + p[1:] * .75; p = q
        n = len(p); d = np.gradient(p, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True) + 1e-9; up = np.array([0, 0, 1.0]) if abs(d[0, 2]) < .9 else np.array([1.0, 0, 0]); a = np.arange(seg + 1) / seg * TAU; V = []; R = np.full(n, r) if rs is None else np.interp(np.linspace(0, 1, n), np.linspace(0, 1, len(rs)), rs) * r
        for i in range(n): u = up - d[i] * (up @ d[i]); u /= np.linalg.norm(u) + 1e-9; w = np.cross(d[i], u); up = u; V.append(p[i] + R[i] * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * w))
        g = np.arange(n * (seg + 1)).reshape(n, seg + 1); F = np.stack([g[:-1, 1:], g[:-1, :-1], g[1:, :-1], g[1:, 1:]], -1).reshape(-1, 4)[:, ::-1]; l = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]); U = np.stack(np.meshgrid(a / TAU * r * 6, l), -1).reshape(-1, 2); s.add(mat, np.concatenate(V), F, U[F], col, True)
    def sheet(s, mat, f, nu=12, nv=12, col=(1, 1, 1), smooth=True, cell=None):   # f(u, v) -> x, y, z arrays, u, v in 0..1
        u, v = np.meshgrid(np.linspace(0, 1, nu), np.linspace(0, 1, nv)); P = np.stack([np.broadcast_to(q, u.shape) for q in f(u, v)], -1).reshape(-1, 3); g = np.arange(nu * nv).reshape(nv, nu); F = np.stack([g[:-1, :-1], g[:-1, 1:], g[1:, 1:], g[1:, :-1]], -1).reshape(-1, 4)
        U = np.stack([u, v], -1).reshape(-1, 2); w = np.linalg.norm(P[nu - 1] - P[0]) or 1, np.linalg.norm(P[-nu] - P[0]) or 1; U = U * w if cell is None else U * (cell[2] - cell[0], cell[3] - cell[1]) + (cell[0], cell[1]); s.add(mat, P, F, U[F], col, smooth)
    def quad(s, mat, a, b, c, d, col=(1, 1, 1), cell=None): w, h = math.dist(a, b), math.dist(a, d); u0, v0, u1, v1 = cell or (0, 0, w, h); s.add(mat, [a, b, c, d], [(0, 1, 2, 3)], [[(u0, v0), (u1, v0), (u1, v1), (u0, v1)]], col)
    def light(s, x, y, z, w, size=.3, col=(1, .78, .55), aim=None, sy=None): s.lights.append((s.T[-1] @ (x, y, z, 1), w, size, col, aim, sy))   # shines down, seen by nobody
    def bake(s):   # the meshes, one an (layer, material)
        root = bpy.context.scene.collection
        for (layer, mat), parts in s.b.items():
            nv = np.cumsum([0] + [len(p[0]) for p in parts]); V = np.concatenate([p[0] for p in parts]); F = np.concatenate([p[1] + o for p, o in zip(parts, nv)]); UV = np.concatenate([p[2] for p in parts]); K = np.concatenate([p[3] for p in parts]); S = np.concatenate([np.full(len(p[1]), p[4]) for p in parts])
            me = bpy.data.meshes.new(mat); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.astype(np.float32).ravel()); me.loops.add(len(F) * 4); me.loops.foreach_set('vertex_index', F.ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(len(F), dtype=np.int32) * 4); me.polygons.foreach_set('use_smooth', S)
            me.uv_layers.new(name='UV').data.foreach_set('uv', UV.astype(np.float32).ravel()); a = me.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER'); a.data.foreach_set('color', np.repeat(np.concatenate([K, np.ones((len(K), 1))], 1), 4, 0).astype(np.float32).ravel()); me.update(calc_edges=True)
            m = bpy.data.materials.get(mat) or material(mat); me.materials.append(m); o = bpy.data.objects.new(f'{mat}.{layer}', me); o['layer'] = layer; root.objects.link(o) if hasattr(root.objects, 'link') else None; o.lightgroup = 'lamp'
class _At:
    def __init__(s, k, m): s.k, s.m = k, m
    def __enter__(s): s.k.T.append(s.k.T[-1] @ s.m); return s.k
    def __exit__(s, *a): s.k.T.pop()
class _On:
    def __init__(s, k, l): s.k, s.l = k, l
    def __enter__(s): s.o = s.k.layer; s.k.layer = s.l; return s.k
    def __exit__(s, *a): s.k.layer = s.o
def cellof(i, n): return ((i % n) / n + .004, 1 - (i // n + 1) / n + .004, (i % n + 1) / n - .004, 1 - (i // n) / n - .004)
