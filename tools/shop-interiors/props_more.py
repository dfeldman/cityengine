# props_more.py -- furniture for the rooms that are not shops (rooms_more.py): curtains, sofas, fireplaces, school desks, stairs, lifts; and their drawn textures.
# As in props.py: a prop stands with its back at y = 0 and faces -y (the street); against a wall inside k.wall(...).
import kit
from kit import _mix, _faux, fbm, C
from props import *

# ------------------------------------------------------------------ drawn textures, registered with kit.py
def tx_map(n):   # a school map of a land that is not
    y, x = np.mgrid[0:n, 0:n] / n; e = np.clip(np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)) * 7, 0, 1); f = fbm(n, 3, 501) * (.55 + .45 * e); g = fbm(n, 4, 502, oct=3); land = f > .47; q = np.floor(g * 17) % 5
    P = [C(.86, .74, .45), C(.72, .78, .5), C(.88, .62, .5), C(.8, .7, .74), C(.93, .86, .6)]; c = np.broadcast_to(C(.55, .74, .82), (n, n, 3)).copy()
    for i, p in enumerate(P): c[land & (q == i)] = p
    c[(np.abs(f - .47) < .004)] = C(.25, .3, .35); c[land & (np.abs((g * 17) % 1 - .02) < .03)] *= .7; c[((x * 10) % 1 < .012) | ((y * 8) % 1 < .012)] *= .86; m = np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)); c[m < .035] = C(.93, .9, .82); c[(m > .02) & (m < .024)] = .25
    return c, np.ones((n, n))
def tx_carpet(n):   # a Persian carpet, 0..1
    y, x = np.mgrid[0:n, 0:n] / n; u, v = np.abs(x - .5) * 2, np.abs(y - .5) * 2; m = np.maximum(u, v); R, N, K, G = C(.5, .1, .09), C(.09, .12, .24), C(.84, .74, .56), C(.68, .46, .2); c = np.broadcast_to(R, (n, n, 3)).copy()
    k = 9; a, b = (x * k) % 1 - .5, (y * k) % 1 - .5; r, t = np.hypot(a, b), np.arctan2(b, a); fl = r < .2 + .1 * np.cos(6 * t); c[fl] = K; c[r < .11] = N; c[(np.abs(r - .4) < .025)] = G
    d = np.hypot(u, v * .8); s = .5 + .06 * np.cos(np.arctan2(v, u) * 12); c[d < s] = N; w = (d < s) & fl; c[w] = G; c[(np.abs(d - s) < .02)] = K; c[d < .2 + .03 * np.cos(np.arctan2(v, u) * 8)] = R; c[d < .1] = K
    b = m > .76; c[b] = N; q = 22; a2, b2 = (x * q) % 1 - .5, (y * q) % 1 - .5; f2 = np.hypot(a2, b2) < .3 + .12 * np.cos(4 * np.arctan2(b2, a2)); c[b & f2] = R * 1.25; c[b & (np.hypot(a2, b2) < .13)] = K
    for z, l, p in ((.76, .012, K), (.8, .006, G), (.94, .006, G), (.965, .012, K)): c[np.abs(m - z) < l] = p
    c[m > .98] = R * .6; return np.clip(c * (.8 + .4 * fbm(n, 30, 7))[..., None], 0, 1), fbm(n, 60, 8)
def tx_damask(n):   # a hall carpet, near white: tinted
    y, x = np.mgrid[0:n, 0:n] / n; k = 4; j = np.floor(y * k); a, b = (x * k + .5 * (j % 2)) % 1 - .5, (y * k) % 1 - .5; r, t = np.hypot(a, b), np.arctan2(b, a); v = np.full((n, n), .62); v[r < .3 + .12 * np.cos(8 * t)] = 1.0; v[r < .16 + .05 * np.cos(4 * t)] = .5; v[np.abs(np.abs(a) + np.abs(b) - .47) < .025] = 1.25; v *= .85 + .3 * fbm(n, 60, 9)
    g = np.repeat(v[..., None], 3, 2); m = np.abs(np.abs(a) + np.abs(b) - .47) < .025; g[m] = g[m] * C(1.0, 1.5, 1.2) * .8; return np.clip(g, 0, 1), v
def tx_poster(n):   # 4x4 bills: shapes, and print that says nothing
    c = np.zeros((n, n, 3)); r = np.random.default_rng(77); k = n // 4; y, x = np.mgrid[0:k, 0:k] / k
    H_ = [C(.08, .09, .16), C(.75, .13, .1), C(.94, .88, .74), C(.93, .62, .14), C(.12, .38, .42), C(.42, .12, .28), C(.86, .42, .3), C(.2, .24, .5)]
    for j in range(4):
        for i in range(4):
            a, b, d = [H_[q] for q in r.choice(8, 3, False)]; t = (j * 4 + i) % 8; g = y[..., None]; p = a * (1 - g * .5) + b * g * .5
            if t == 0: p = _mix(p, d, (np.hypot(x - .5, y - .36) < .24) * 1.); p = _mix(p, a * .3, ((y > .5 + .1 * np.sin(x * 7)) & (y < .74)) * 1.)
            elif t == 1: s = np.abs(np.sin(x * 26)) * .5 + .5; p = C(.6, .05, .06) * s[..., None] * np.where(np.abs(x - .5) < .24 * np.clip(y * 1.8, .15, 1), .12, 1)[..., None]; p = _mix(p, C(1, .9, .6), (np.hypot(x - .5, (y - .62) * 2) < .13) * 1.)
            elif t == 2: q = ((np.arctan2(y - .7, x - .5) * 8 / math.pi) % 1 < .5) * 1.; p = _mix(p, d, q); p = _mix(p, a, (np.hypot(x - .5, y - .7) < .2) * 1.)
            elif t == 3: p = _mix(p, d, ((np.abs(x - .36) < .1) & (y > .2) & (y < .7)) * 1.); p = _mix(p, b, ((np.abs(x - .64) < .1) & (y > .34) & (y < .7)) * 1.); p = _mix(p, d, (np.hypot(x - .36, y - .17) < .075) * 1.); p = _mix(p, b, (np.hypot(x - .64, y - .3) < .075) * 1.)
            elif t == 4: p = _mix(p, d, (((x * 5).astype(int) + (y * 7).astype(int)) % 2 == 0) * (y < .7) * .8)
            elif t == 5: m = (np.hypot((x - .5) * 1.25, y - .4) < .25) * 1.; p = _mix(p, d, m); p = _mix(p, a * .2, ((np.hypot(np.abs(x - .5) - .09, (y - .36) * 1.6) < .045) | ((np.abs(np.hypot(x - .5, y - .42) - .1) < .014) & (y > .45))) * 1.)
            elif t == 6: f = fbm(k, 3, 300 + j * 4 + i); p = _mix(p, d, np.clip((f - .5) * 14, 0, 1)); p = _mix(p, a * .3, (y > .55 + .3 * np.abs(x - .5)) * .8)
            else: p = _mix(p, d, (np.abs(np.hypot(x - .5, y - .4) % .09 - .045) < .015) * (np.hypot(x - .5, y - .4) < .36) * 1.)
            p = np.array(np.broadcast_to(p, (k, k, 3))); L = C(.96, .92, .82) if p[int(k * .85)].mean() < .5 else C(.08, .08, .1); _faux(p, k * .12, k * .95, k * .05, k * .1, L, r, k // 28); _faux(p, k * .1, k * 1.05, k * .77, k * .88, L, r, k // 13); _faux(p, k * .12, k * .95, k * .9, k * .97, L, r, k // 40)
            c[j * k:(j + 1) * k, i * k:(i + 1) * k] = p
    return np.clip(c, 0, 1), np.ones((n, n))
def tx_kid(n):   # 4x4 children's drawings
    c = np.zeros((n, n, 3)); r = np.random.default_rng(5); k = n // 4; y, x = np.mgrid[0:k, 0:k] / k; Y, B, G, R, O, V = C(.98, .8, .1), C(.2, .45, .9), C(.25, .65, .25), C(.9, .2, .18), C(.98, .5, .1), C(.55, .25, .7)
    for j in range(4):
        for i in range(4):
            t = (j * 4 + i * 3) % 6; p = np.broadcast_to([C(.97, .96, .92), C(.8, .9, .98), C(.98, .95, .8), C(.95, .97, .95)][(i + j) % 4], (k, k, 3)).copy(); w = .02 * (fbm(k, 6, 600 + j * 4 + i) - .5) * 3; X, Z = x + w, y + w * .8; gr = Z > .78; p[gr] = G * (.8 + .4 * ((x[gr] * 60) % 1 > .5))[:, None]
            if t in (0, 1): p[np.hypot(X - .2, Z - .2) < .11] = Y; p[(np.abs(X - .6) < .18) & (Z > .48) & (Z < .8)] = [R, B][t]; p[(np.abs(X - .6) < (Z - .24) * .95) & (Z > .24) & (Z < .49)] = [V, O][t]; p[(np.abs(X - .6) < .045) & (Z > .62) & (Z < .8)] = C(.35, .2, .1)
            elif t == 2:
                for q, e in enumerate((R, O, Y, G, B, V)): p[(np.abs(np.hypot(X - .5, Z - .78) - (.58 - q * .06)) < .03) & ~gr] = e
            elif t == 3: p[(np.abs(X - .4) < .05) & (Z > .45) & (Z < .8)] = C(.4, .25, .12); p[np.hypot(X - .4, Z - .34) < .2] = G; [p.__setitem__(np.hypot(X - a, Z - b) < .03, R) for a, b in ((.33, .3), (.45, .26), (.42, .42), (.5, .37))]; p[np.hypot(X - .82, Z - .18) < .1] = Y
            elif t == 4: p[:] = C(.45, .72, .92); p[np.hypot((X - .45) * .75, (Z - .5) * 1.3) < .2] = O; p[(X > .65) & (X < .86) & (np.abs(Z - .5) < (X - .64) * .8)] = R; p[np.hypot(X - .32, Z - .46) < .025] = .05
            else:
                for a, e in ((.25, R), (.5, B), (.76, V)): p[np.hypot(X - a, Z - .36) < .075] = C(.93, .72, .56); p[(np.abs(X - a) < .03 + (Z - .43) * .28) & (Z > .43) & (Z < .74)] = e
            c[j * k:(j + 1) * k, i * k:(i + 1) * k] = p
    return np.clip(c, 0, 1), np.ones((n, n))
def tx_chalk(n):   # a school board, written on
    c = np.broadcast_to(C(.09, .2, .15), (n, n, 3)).copy(); c += (fbm(n, 4, 171) * .1)[..., None]; r = np.random.default_rng(32); W = C(.86, .88, .84); y, x = np.mgrid[0:n, 0:n] / n
    _faux(c, n * .05, n * .42, n * .08, n * .17, C(.92, .8, .45), r, n // 18); _faux(c, n * .05, n * .4, n * .25, n * .9, W, r, n // 26); _faux(c, n * .72, n * .96, n * .1, n * .5, W, r, n // 24)
    for q, e in ((np.abs(np.hypot((x - .56) * 2.2, y - .35) - .2), W), (np.abs(np.hypot((x - .56) * 2.2, y - .35) - .1), C(.9, .6, .6))): c[q < .006] = e
    m = np.maximum(.62 - y + 0 * x, np.abs(x - .82) * 1.6 - (y - .62)); c[(np.abs(m) < .006) & (y < .92)] = W; c[(np.abs(y - .92) < .005) & (np.abs(x - .82) < .19)] = W; return c, np.ones((n, n))
for _n, _s, _r in (('map', 0, .6), ('carpet', 0, .95), ('damask', 1.4, .95), ('poster', 0, .3), ('kid', 0, .8), ('chalk', 0, .8)): setattr(kit, 'tx_' + _n, globals()['tx_' + _n]); kit.M[_n] = (_n, _s, _r, 0, 0)

def tx_work(n):   # what stands on an office screen
    c = np.broadcast_to(C(.88, .9, .92), (n, n, 3)).copy(); r = np.random.default_rng(3); c[:n // 14] = C(.2, .28, .4); c[:, :n // 6] = C(.32, .38, .46); _faux(c, n * .02, n * .15, n * .12, n * .9, C(.7, .75, .8), r, n // 40); _faux(c, n * .2, n * .62, n * .12, n * .95, C(.3, .33, .38), r, n // 44)
    for i in range(6): h = int(n * (.08 + .2 * r.random())); a = int(n * (.68 + i * .045)); c[int(n * .42) - h:int(n * .42), a:a + n // 34] = [C(.2, .5, .7), C(.9, .55, .2)][i % 2]
    c[int(n * .5):int(n * .9), int(n * .67):int(n * .95)] = C(.75, .84, .8); return c, np.ones((n, n))
kit.tx_work = tx_work; kit.M['work'] = ('work', 0, .15, 0, 0); kit.M['drape'] = (None, 1, 1, 0, 0)
_mat = kit.material
def _material(name):
    import bpy
    if name == 'drape':   # cloth the light comes through
        m = bpy.data.materials.new(name)
        if not m.node_tree: m.use_nodes = True
        t = m.node_tree; N, L = t.nodes, t.links; N.clear(); o, c, d, q, x = [N.new('ShaderNode' + z) for z in ('OutputMaterial', 'VertexColor', 'BsdfDiffuse', 'BsdfTranslucent', 'MixShader')]; c.layer_name = 'Col'; x.inputs[0].default_value = .45
        L.new(c.outputs[0], d.inputs[0]); L.new(c.outputs[0], q.inputs[0]); L.new(d.outputs[0], x.inputs[1]); L.new(q.outputs[0], x.inputs[2]); L.new(x.outputs[0], o.inputs[0]); return m
    m = _mat(name)
    if name == 'work': p = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); m.node_tree.links.new(p.inputs['Base Color'].links[0].from_socket, p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value = 1.4
    return m
kit.material = _material
def frame(k, x0, x1, z0, z1, c, m='satin', w=.03, d=.02, y=0): k.box(m, x0, x1, y - d, y, z0, z0 + w, c); k.box(m, x0, x1, y - d, y, z1 - w, z1, c); k.box(m, x0, x0 + w, y - d, y, z0 + w, z1 - w, c); k.box(m, x1 - w, x1, y - d, y, z0 + w, z1 - w, c)   # (its corners do not lie twice in one place: that renders black)
def case(k, w, h, d, n, c, m='wood', fill=None, z0=.45, backc=None):   # a bookcase to the ceiling with closed ends
    shelves(k, w, h, d, n, c, m, fill, z0, backc=backc, crown=True); [k.box(m, s * w / 2 - .012 + s * .012, s * w / 2 + .012 + s * .012, -d - .045, 0, 0, h, c) for s in (-1, 1)]
GILT, PLASTER, RED, FOREST = H('c79a4a'), H('efe9dc'), H('8c1c1c'), H('2f4a3a')
def quadw(k, mat, x, z, w, h, cell=(0, 0, 1, 1), y=-.03, col=(1, 1, 1)): k.quad(mat, (x - w / 2, y, z), (x + w / 2, y, z), (x + w / 2, y, z + h), (x - w / 2, y, z + h), col, cell)

# ------------------------------------------------------------------ at the window (layer 2). An upper window looks into the middle of the glass: its edges lie near x = +-.75, its sill at z = SILL
SILL = .9
def curtain(k, x0, x1, c, z0=.05, z1=3.12, y=.17, folds=None, amp=.032, mat='drape', tie=0, rod=None):   # tie: -1 / 1 gathered to the left / right at hip height
    n = folds or max(3, round((x1 - x0) / .085)); p = k.rnd(0, 6)
    def f(u, v):
        s = 0 if not tie else np.exp(-((v - .62) / .2) ** 2) * .55 + .12 * np.clip((v - .62) * 3, 0, 1); q = u if not tie else (u * (1 - s) if tie < 0 else 1 - (1 - u) * (1 - s)); return x0 + (x1 - x0) * q + .012 * np.sin(v * 5 + u * 9 + p) * v, y + amp * (.75 + .4 * v) * np.sin(u * n * TAU + .7 * np.sin(v * 3 + p)) + .01 * np.sin(u * 5 + p), z1 - (z1 - z0) * v
    k.sheet(mat, f, n * 9, 14, c)
    if rod is not None: k.tube('brass' if rod is BRASS else 'satin', [(-2.35, y, z1 + .03), (2.35, y, z1 + .03)], .014, 8, rod)
def curtains(k, a, b, c, **kw): curtain(k, a - k.rnd(.5, .8), a, c, **kw); curtain(k, b, b + k.rnd(.5, .8), c, rod=kw.pop('rod', BRASS), **kw)   # open between a and b
def venetian(k, x0, x1, z0, z1=3.1, c=WHITEW, y=.14, tilt=35, gap=.045, mat='satin'):
    k.box(mat, x0, x1, y - .025, y + .025, z1, z1 + .05, c); n = int((z1 - z0) / gap)
    for i in range(n):
        with k.at((x0 + x1) / 2, y, z1 - (i + .5) * gap, 0, 1, tilt): k.box(mat, -(x1 - x0) / 2, (x1 - x0) / 2, -.024, .024, -.0012, .0012, c)
    k.box(mat, x0, x1, y - .025, y + .025, z0 - .02, z0, c); [k.tube('satin', [(x, y - .03, z0), (x, y - .03, z1)], .002, 4, c * .8) for x in (x0 + .15, x1 - .15)]
def roller(k, x0, x1, z0, c, z1=3.2, y=.13): k.quad('drape', (x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1), c); k.box('fabric', x0, x1, y - .012, y + .012, z0 - .03, z0, c * .8)
def sill(k, c=WHITEW, d=.34, x=1.5):   # (short of the walls: what stands inside it would render black)
    k.box('satin', -x, x, .03, d, SILL - .05, SILL, c); k.box('satin', -x, x, .05, d - .06, SILL - .1, SILL - .05, c * .9)
def cat(k, x, y, z, c=H('3a332e'), rot=0, s=1.0, chest=None):   # sitting
    with k.at(x, y, z, rot, s):
        with k.at(0, .02, 0, 0, (.85, 1.15, 1)): k.lathe('velvet', [(0, 0), (.095, .0), (.112, .05), (.1, .12), (.075, .19), (.055, .245), (0, .27)], 18, c)
        k.ball('velvet', 0, -.045, .305, .058, .056, .052, c, 14); k.ball('velvet', 0, -.095, .292, .026, .02, .018, c if chest is None else chest, 10); k.ball('velvet', 0, -.05, .17, .05, .045, .08, c if chest is None else chest, 10)
        for q in (-1, 1):
            with k.at(q * .036, -.035, .335, 0, (1, .55, 1), 0, q * 14): k.lathe('velvet', [(.026, 0), (.014, .035), (0, .06)], 8, c)
            k.ball('gloss', q * .023, -.094, .315, .009, col=H('c8b030'), seg=8); k.tube('velvet', [(q * .035, -.06, .17), (q * .034, -.095, .06), (q * .034, -.1, .012)], .02, 8, c, 0, [1.1, .85, 1]); k.ball('velvet', q * .034, -.115, .014, .022, .03, .014, c if chest is None else chest, 8)
        k.tube('velvet', [(.03, .12, .02), (.13, .1, .02), (.16, -.02, .02), (.1, -.1, .02)], .018, 8, c, 2, [1, 1, .8])

# ------------------------------------------------------------------ at home
def sofa(k, x, y, rot=0, w=2.0, c=FOREST, m='velvet', cush=(), legs=WALNUT, tuft=False, d=.9):   # its sitters face -y
    with k.at(x, y, 0, rot):
        k.rbox(m, -w / 2 + .08, w / 2 - .08, -d / 2 + .02, d / 2 - .05, .14, .3, .04, c * .92); n = 3 if w > 1.8 else 2; q = (w - .36) / n
        for i in range(n): a = -w / 2 + .18 + i * q; k.rbox(m, a + .005, a + q - .005, -d / 2, d / 2 - .24, .29, .45, .055, c); k.rbox(m, a + .008, a + q - .008, d / 2 - .34, d / 2 - .1, .42, .82, .085, c)
        k.rbox(m, -w / 2 + .05, w / 2 - .05, d / 2 - .16, d / 2, .14, .84, .06, c * .95)
        for s in (-1, 1): k.rbox(m, s * (w / 2 - .09) - .09, s * (w / 2 - .09) + .09, -d / 2 + .02, d / 2 - .02, .14, .62, .075, c); [k.box('wood', s * (w / 2 - .12) - .02, s * (w / 2 - .12) + .02, b - .02, b + .02, 0, .15, legs) for b in (-d / 2 + .08, d / 2 - .08)]
        if tuft: [k.ball('brass', -w / 2 + .3 + (w - .6) * i / 8, d / 2 - .345, z, .009, col=BRASS, seg=6) for i in range(9) for z in (.58, .7)]
        for i, e in enumerate(cush):
            with k.at((-1 if i % 2 else 1) * (w / 2 - .36 - .3 * (i // 2)), .02 + .02 * i, .45, 0, 1, -18, (8, -11, 5)[i % 3]): k.rbox('fabric', -.2, .2, -.06, .06, 0, .38, .055, e)
def throw(k, x, y, z, w, d, c): k.rbox('knit', x - w / 2, x + w / 2, y - d / 2, y + d / 2, z, z + .025, .012, c)
def floorlamp(k, x, y, h=1.6, kind='drum', c=BRASS, w=26, shade=None):
    with k.at(x, y):
        k.lathe('brass' if c is BRASS else 'satin', [(0, 0), (.15, 0), (.15, .02), (.016, .035), (.012, h - .2)], 20, c)
        if kind == 'drum': k.lathe('shade', [(.23, h - .22), (.17, h + .08)], 28, (np.array(WARM) if shade is None else shade) * .85); k.light(0, 0, h - .2, w, .25, WARM)
        elif kind == 'arc': k.tube('steel', [(0, 0, h - .3), (.0, 0, h + .3), (-.5, 0, h + .55), (-1.0, 0, h + .3), (-1.05, 0, h + .12)], .013, 8, STEEL, 2); k.at(-1.05, 0, h).__enter__(); k.lathe('chrome', [(.19, -.08), (.16, .05), (.05, .13), (0, .14)], 24, STEEL); k.ball('lamp', 0, 0, -.03, .05, col=WARM); k.light(0, 0, -.12, w * 1.3, .25, WARM); k.T.pop()
        elif kind == 'glass': [k.lathe('shade', [(.24 - j * .055, h - .12 + j * .05), (.24 - (j + 1) * .055, h - .12 + (j + 1) * .05)], 16, q) for j, q in enumerate((H('d8742a') * .9, H('6a8a3a') * .8, H('e0b04a'), H('b8402a') * .8))]; k.light(0, 0, h - .16, w, .25, WARM)
def tablelamp(k, x, y, z, c=WHITE, s=1.0, w=14, shade=None):
    with k.at(x, y, z, 0, s): k.lathe('gloss', [(0, 0), (.055, 0), (.05, .02), (.085, .1), (.07, .19), (.02, .25), (.012, .3)], 18, c); k.lathe('shade', [(.16, .27), (.1, .48)], 24, (np.array(WARM) if shade is None else shade)); k.light(0, 0, .27, w, .15, WARM); k.light(0, 0, .5, w * .3, .12, WARM, (0, 0, 9))
def candlestick(k, x, y, z, h=.26, c=BRASS):
    with k.at(x, y, z): k.lathe('brass', [(0, 0), (.05, 0), (.045, .012), (.012, .03), (.016, h * .5), (.01, h * .8), (.02, h)], 14, c); k.cyl('satin', .0105, h, h + .16, 8, CREAM)
def fireplace(k, c=WHITE, w=1.5, h=1.08, inner=H('5a3428'), dark=False, gilt=True, mat='marble'):   # a French mantelpiece
    a = w * .29; k.box(mat, -w / 2, -a, -.22, 0, 0, h - .06, c); k.box(mat, a, w / 2, -.22, 0, 0, h - .06, c); k.box(mat, -a, a, -.22, 0, h * .7, h - .06, c); k.box(mat, -w / 2 - .09, w / 2 + .09, -.34, 0, h - .06, h, c); k.box(mat, -w / 2 - .05, w / 2 + .05, -.29, 0, h - .1, h - .06, c * .95)
    for s in (-1, 1): k.box(mat, s * (w / 2 - .1) - .085, s * (w / 2 - .1) + .085, -.27, 0, 0, h - .1, c); frame(k, s * (w / 2 - .1) - .06, s * (w / 2 - .1) + .06, .16, h - .2, c * .85, mat, .012, .012, -.27)
    frame(k, -a + .06, a - .06, h * .73, h - .13, c * .85, mat, .012, .012, -.22)
    k.quad('brick', (-a, -.03, 0), (a, -.03, 0), (a, -.03, h * .7), (-a, -.03, h * .7), inner * .8); k.box('iron', -a, a, -.225, -.2, h * .66, h * .7, IRON); k.box('marble', -w / 2 - .1, w / 2 + .1, -.62, -.2, 0, .02, H('3a3a3a') if dark else c * .8)
    [k.tube('wood', [(-a * .55 + .06 * i, -.13 - .03 * i, .1 + .045 * i), (a * .55 - .04 * i, -.11, .1 + .05 * i)], .035, 8, H('6a4a30')) for i in range(3)]; [k.tube('iron', [(q, -.2, 0), (q, -.2, .22)], .012, 6, IRON) for q in (-a * .5, a * .5)]
def panelwall(k, a, b, zs, n, c, m='satin', w=.03, d=.018, gap=.09):   # framed fields between a and b, in bands (z0, z1)
    for z0, z1 in zs:
        for i in range(n): u0, u1 = a + (b - a) * i / n + gap, a + (b - a) * (i + 1) / n - gap; frame(k, u0, u1, z0, z1, c, m, w, d); frame(k, u0 + .045, u1 - .045, z0 + .045, z1 - .045, c * .96, m, .012, .01)
def doubledoor(k, c=WHITEW, w=1.5, h=2.5, glass=True, gilt=False):
    frame(k, -w / 2 - .12, w / 2 + .12, -.1, h + .12, c, w=.11, d=.05)
    for s in (-1, 1):
        a, b = (min(0, s * w / 2) + .005, max(0, s * w / 2) - .005); k.box('satin', a, b, -.045, -.01, 0, h, c); frame(k, a + .1, b - .1, .15, .8, c * .92, d=.015, y=-.045)
        if glass: k.box('gloss', a + .1, b - .1, -.05, -.04, .95, h - .12, H('4a4438')); [k.box('satin', a + .1, b - .1, -.058, -.045, z - .012, z + .012, c) for z in np.linspace(.95, h - .12, 5)]; k.box('satin', (a + b) / 2 - .012, (a + b) / 2 + .012, -.058, -.045, .95, h - .12, c)
        else: frame(k, a + .1, b - .1, .95, h - .14, c * .92, d=.015, y=-.045)
        k.ball('brass', -s * -.05, -.08, 1.02, .025, col=BRASS)
def sideboard(k, w=1.6, h=.75, d=.42, c=WALNUT, legs=.16, n=3): k.box('wood', -w / 2, w / 2, -d, 0, legs, h, c); [k.box('wood', -w / 2 + (i + .5) * w / n - w / n * .47, -w / 2 + (i + .5) * w / n + w / n * .47, -d - .012, -d, legs + .03, h - .04, c * k.rnd(.9, 1.1)) or k.box('brass', -w / 2 + (i + .5) * w / n - .04, -w / 2 + (i + .5) * w / n + .04, -d - .025, -d - .012, h - .12, h - .108, BRASS) for i in range(n)]; [k.box('wood', s * (w / 2 - .08) - .018, s * (w / 2 - .08) + .018, b, b + .036, 0, legs, c * .8) for s in (-1, 1) for b in (-d + .05, -.09)]
def lowtable(k, x, y, w=1.0, d=.6, h=.38, c=WALNUT, rot=0, top='wood', round_=False):
    with k.at(x, y, 0, rot):
        if round_: k.cyl(top, w / 2, h - .03, h, 32, c); [k.tube('wood', [(.7 * w / 2 * math.cos(a), .7 * w / 2 * math.sin(a), h - .03), (.85 * w / 2 * math.cos(a), .85 * w / 2 * math.sin(a), 0)], .016, 7, c * .8) for a in np.arange(3) / 3 * TAU]
        else: k.box(top, -w / 2, w / 2, -d / 2, d / 2, h - .035, h, c); [k.box('wood', s * (w / 2 - .05) - .02, s * (w / 2 - .05) + .02, b * (d / 2 - .05) - .02, b * (d / 2 - .05) + .02, 0, h - .03, c * .85) for s in (-1, 1) for b in (-1, 1)]
def bookpile(k, x, y, z, n=4, s=1.0):
    q = z
    for i in range(n): w, d, h = k.rnd(.2, .28) * s, k.rnd(.15, .2) * s, k.rnd(.015, .035); e = k.rnd(-.015, .015); k.box('matte', x - w / 2 + e, x + w / 2 + e, y - d / 2, y + d / 2, q, q + h, k.pick(BOOKC)); k.box('matte', x - w / 2 + e + .004, x + w / 2 + e + .002, y - d / 2 - .0015, y + d / 2 - .004, q + .003, q + h - .003, CREAM); q += h
    return q
def vase(k, x, y, z, c=WHITE, h=.24, fl=None, n=14):
    with k.at(x, y, z): k.lathe('gloss', [(0, 0), (.04, 0), (.07, h * .35), (.055, h * .7), (.028, h * .88), (.036, h), (.03, h), (.022, h * .85), (0, h * .8)], 20, c)
    if fl is not None:
        leafy(k, x, y, z + h * .9, .2, 9, H('4a7a35'), 1)
        for i in range(n): a, q = k.rnd(0, TAU), .13 * math.sqrt(k.rnd()); hz = z + h + k.rnd(.12, .28) - q * .4; k.tube('leaf', [(x, y, z + h * .9), (x + q * math.cos(a), y + q * math.sin(a), hz)], .0025, 4, H('4a7a35')); k.ball('satin', x + q * math.cos(a), y + q * math.sin(a), hz, .03, .03, .024, fl * k.rnd(.8, 1.15), 8, .15)
def bike(k, x, y, rot=0, c=H('2a6a7a'), lean=8):
    with k.at(x, y, 0, rot, 1, lean):
        for q in (-.52, .5):
            with k.at(q, 0, .34, 0, 1, 90): k.lathe('matte', [(.315, -.012), (.34, -.012), (.34, .012), (.315, .012)], 36, BLACK); k.lathe('steel', [(.3, -.008), (.315, -.008), (.315, .008), (.3, .008)], 36, STEEL); [k.tube('steel', [(0, 0, 0), (.3 * math.cos(a), .3 * math.sin(a), 0)], .0016, 3, STEEL) for a in np.arange(16) / 16 * TAU]
        for a, b in (((-.52, 0, .34), (-.08, 0, .29)), ((-.08, 0, .29), (-.2, 0, .82)), ((-.52, 0, .34), (-.18, 0, .74)), ((-.18, 0, .74), (.36, 0, .8)), ((-.08, 0, .29), (.38, 0, .7)), ((.34, 0, .88), (.5, 0, .34))): k.tube('gloss', [a, b], .016, 8, c)
        k.rbox('leather', -.33, -.08, -.06, .06, .83, .88, .02, H('6a3a20')); k.tube('satin', [(.42, -.26, .92), (.36, -.1, .96), (.36, .1, .96), (.42, .26, .92)], .013, 7, BLACK, 1)

# ------------------------------------------------------------------ in the hall
def balustrade(k, x0, x1, y, z, h=1.0, kind='glass', c=BRASS):   # along x
    if kind == 'glass': k.quad('glass', (x0, y, z), (x1, y, z), (x1, y, z + h - .04), (x0, y, z + h - .04)); [k.box('steel', x - .015, x + .015, y - .02, y + .02, z, z + h, STEEL) for x in np.linspace(x0, x1, max(2, round((x1 - x0) / 1.5) + 1))]; k.tube('steel', [(x0, y, z + h), (x1, y, z + h)], .032, 8, STEEL)
    else:
        n = max(2, round((x1 - x0) / .22))
        for i in range(n):
            with k.at(x0 + (i + .5) * (x1 - x0) / n, y, z): k.lathe('satin', [(.05, 0), (.05, .06), (.022, .1), (.055, .3), (.03, .5), (.022, .72), (.05, .8), (.05, h - .08)], 10, c)
        k.box('marble', x0, x1, y - .09, y + .09, z + h - .08, z + h, WHITE)
def liftdoor(k, w=1.3, h=2.5, c=STEEL, trim=STEEL, lit=WARM):
    k.box('steel', -w / 2 - .12, w / 2 + .12, -.05, 0, 0, h + .14, trim * .7); k.box('steel', -w / 2, -.004, -.045, -.02, 0, h, c); k.box('steel', .004, w / 2, -.045, -.02, 0, h, c); k.box('steel', -w / 2, -.004, -.054, -.05, 0, h, c); k.box('steel', .004, w / 2, -.054, -.05, 0, h, c); k.box('matte', -.006, .006, -.056, -.052, 0, h, BLACK)
    k.box('gloss', -.22, .22, -.07, -.05, h + .2, h + .36, BLACK); k.box('neon', -.05, .05, -.075, -.07, h + .24, h + .32, np.array(lit) * .5); k.box('steel', w / 2 + .24, w / 2 + .34, -.02, 0, 1.0, 1.3, STEEL); k.ball('neon', w / 2 + .29, -.022, 1.16, .018, col=np.array(lit) * .5)
def ringlamp(k, x, y, z, r=1.2, w=200, col=NEUT):   # a hoop of light on wires
    a = np.linspace(0, TAU, 49); k.tube('shade', [(x + r * math.cos(q), y + r * math.sin(q), z) for q in a], .045, 8, np.array(col) * 1.6); k.tube('satin', [(x + r * math.cos(q), y + r * math.sin(q), z + .05) for q in a], .04, 8, BLACK); [k.tube('satin', [(x + r * math.cos(q), y + r * math.sin(q), z), (x, y, k.H)], .006, 4, BLACK) for q in np.arange(4) / 4 * TAU + .4]; k.light(x, y, z - .12, w, r * 1.6, col); k.light(x, y, z + .1, w * .3, r, col, (x, y, 99))
def crystal(k, x, y, z, r=1.1, w=600, tiers=3):   # a great chandelier
    k.tube('brass', [(x, y, k.H), (x, y, z - .3)], .025, 8, BRASS); k.at(x, y, k.H, 0, (1, 1, -1)).__enter__(); k.lathe('brass', [(.3, 0), (.24, .08), (.06, .16)], 18, GILT); k.T.pop()
    for t in range(tiers):
        q, h = r * (1 - t * .27), z + t * .5; k.tube('brass', [(x + q * math.cos(a), y + q * math.sin(a), h) for a in np.linspace(0, TAU, 41)], .028, 8, GILT); n = int(22 * q / r) + 4
        for i in range(n):
            a = i / n * TAU; X, Y = x + q * math.cos(a), y + q * math.sin(a); k.ball('lamp', X, Y, h + .14, .035, .035, .055, np.array(WARM) * .55, 8); k.tube('brass', [(X, Y, h), (X, Y, h + .1)], .014, 6, GILT)
            k.tube('gloss', [(X, Y, h), (x + q * .55 * math.cos(a), y + q * .55 * math.sin(a), h - .42 + t * .05), (x, y, h - .62 + t * .12)], .016, 5, H('f4ead2'), 1); [k.ball('gloss', X, Y, h - .06 - .06 * j, .018 - .003 * j, .018 - .003 * j, .028, WHITE, 6) for j in range(3)]
    k.light(x, y, z - .7, w, r * 1.5, WARM); k.light(x, y, z + tiers * .5, w * .45, r, WARM, (x, y, 99))
def stanchion(k, pts, c=RED, m=BRASS):
    for x, y in pts:
        with k.at(x, y): k.lathe('brass', [(0, 0), (.16, 0), (.15, .02), (.025, .05), (.022, .92), (.04, .95), (.035, 1.0), (0, 1.02)], 18, m)
    for (a, b), (d, e) in zip(pts, pts[1:]): k.tube('velvet', [(a + (d - a) * t, b + (e - b) * t, .9 - .26 * math.sin(t * math.pi)) for t in np.linspace(0, 1, 14)], .024, 8, c)
def benches(k, x, y, w=1.8, rot=0, c=OAK):
    with k.at(x, y, 0, rot): [k.box('wood', -w / 2, w / 2, -.25 + i * .13, -.14 + i * .13, .42, .46, c) for i in range(4)]; [k.box('iron', s * (w / 2 - .2) - .03, s * (w / 2 - .2) + .03, -.22, .22, 0, .42, IRON) for s in (-1, 1)]
def tree(k, x, y, h=3.2, s=1.4, pot=WHITE, c=H('4a7a34')):   # an indoor tree in a tub
    with k.at(x, y): k.lathe('satin', [(0, 0), (.42, 0), (.5, .62), (.46, .62), (.44, .56), (0, .56)], 28, pot)
    k.tube('wood', [(x, y, .5), (x + .04, y, h * .5), (x - .03, y + .03, h)], .05, 8, H('7a6248'), 1)
    for i in range(9): a = i * 2.4; q = s * .3 * (i % 3) / 2; leafy(k, x + q * math.cos(a), y + q * math.sin(a), h + s * .25 * k.rnd(-.8, 1), s * .55, 34, c)

# ------------------------------------------------------------------ at school
def schooldesk(k, x, y, w=1.15, c=H('d8b07a'), m=H('3a5a6a'), stuff=True):   # for two; they face +y
    with k.at(x, y):
        k.rbox('wood', -w / 2, w / 2, -.24, .24, .69, .715, .01, c); k.box('satin', -w / 2 + .06, w / 2 - .06, -.2, .2, .57, .58, m); [k.tube('gloss', [(s * (w / 2 - .06), -.19, 0), (s * (w / 2 - .06), -.19, .69), (s * (w / 2 - .06), .19, .69), (s * (w / 2 - .06), .19, 0)], .013, 6, m) for s in (-1, 1)]
        if stuff:
            for s in (-1, 1): e = k.rnd(-10, 10); k.at(s * w * .25, -.03, .717, e).__enter__(); k.box('matte', -.15, .15, -.1, .1, 0, .006, WHITE); k.box('pack', -.13, .0, .12, .2, 0, .02, (1, 1, 1), cellof(int(k.r.integers(64)), 8)); k.box('satin', .06, .22, .13, .17, 0, .035, k.pick(BRIGHT)); k.T.pop()
def schoolchair(k, x, y, rot=180, c=H('d8b07a'), m=H('3a5a6a')):
    with k.at(x, y, 0, rot): k.rbox('wood', -.18, .18, -.18, .17, .4, .42, .009, c); k.sheet('wood', lambda u, v: ((u - .5) * .36, .2 + .03 * v - .03 * (np.abs(u - .5) * 2) ** 2, .62 + .18 * v), 8, 4, c); [k.tube('gloss', [(s * .15, -.16, 0), (s * .15, -.15, .4), (s * .15, .16, .4), (s * .165, .2, .76)], .011, 6, m) or k.tube('gloss', [(s * .15, .16, .4), (s * .16, .2, 0)], .011, 6, m) for s in (-1, 1)]
def globe(k, x, y, z, r=.15):
    with k.at(x, y, z): k.lathe('wood', [(0, 0), (r * .75, 0), (r * .7, .02), (.015, .04), (.012, .08)], 18, WALNUT); k.tube('brass', [(r * 1.08 * math.cos(a), 0, .08 + r * 1.08 + r * 1.08 * math.sin(a)) for a in np.linspace(-1.9, 1.3, 16)], .006, 6, BRASS)
    P = np.linspace(-math.pi / 2, math.pi / 2, 14); k.sheet('map', lambda u, v: (x + r * np.cos((v - .5) * math.pi) * np.cos(u * TAU), y + r * np.cos((v - .5) * math.pi) * np.sin(u * TAU), z + .08 + r * 1.08 + r * np.sin((v - .5) * math.pi)), 28, 15, (1, 1, 1), True, (.05, .06, .95, .94))
def banker(k, x, y, z, rot=0, w=12):   # a green reading lamp
    with k.at(x, y, z, rot):
        k.lathe('brass', [(0, 0), (.09, 0), (.085, .015), (.012, .03), (.01, .3)], 18, BRASS)
        k.sheet('gloss', lambda u, v: ((u - .5) * .3, -.07 * np.cos(v * math.pi), .29 + .075 * np.sin(v * math.pi)), 4, 12, H('1f6a44')); k.sheet('shade', lambda u, v: ((u - .5) * .28, -.062 * np.cos(v * math.pi), .285 + .066 * np.sin(v * math.pi)), 4, 12, np.array(WARM) * .5); k.light(0, 0, .28, w, .16, WARM)
