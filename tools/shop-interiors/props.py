# props.py -- furniture, lamps and goods for the shop rooms, out of kit.py's shapes. Props stand with their back at y = 0 and face -y.
import math, numpy as np
from kit import Kit, cellof, TAU
def H(x): v = np.array([int(x[i:i + 2], 16) / 255 for i in (0, 2, 4)]); return np.where(v <= .04045, v / 12.92, ((v + .055) / 1.055) ** 2.4)
OAK, WALNUT, PINE, EBONY, CHERRY, WHITEW = H('b98a58'), H('6d4429'), H('d9b27c'), H('2a1f1a'), H('8d4a2b'), H('e8e4da')
BRASS, STEEL, IRON, WHITE, BLACK, CREAM = H('d6a552'), H('c4c6c8'), H('1c1d1f'), H('f1efe9'), H('151515'), H('ece0c4')
WARM, NEUT, COOL = np.array([1, .72, .42]), np.array([1, .86, .7]), np.array([.93, .97, 1.0])
BRIGHT = [H(x) for x in ('c8362b', '2a5a9a', 'e0a02a', '2f7a4a', 'd8d3c5', '7a3b6b', 'e27a3a', '5aa0b4', '222428', 'b9b2a0', 'e6c9c0', '8a9a5b')]
SOFT = [H(x) for x in ('d9cbb3', 'b8a58a', '8f9a92', '5b6670', '2d3138', 'c9b8b0', 'e9e4da', '7a5c48', 'a5583f', '46543f', '9aa8b5', 'c79a5a')]
BOOKC = [H(x) for x in ('8c2f27', '27405f', 'c9a35a', '2f4f3c', 'e4ddcc', 'd8d2c2', '3a2f33', 'bb5a2c', '5b7d91', 'efe9dc', '161616', 'd9cfae', '7b8f6a', 'c94f4f')]

# ------------------------------------------------------------------ room
def shell(k, floor='herring', fc=OAK, wall=('paint', H('e9e2d2')), dado=None, dh=1.05, ceil=H('f2eee4'), cornice=True, back=None, left=None, right=None, skirting=None, panels=None, beams=None, rose=False):
    W, HH, D = k.W, k.H, k.D; w2 = W / 2
    k.quad(floor, (-w2, -1.2, 0), (w2, -1.2, 0), (w2, D, 0), (-w2, D, 0), fc); k.quad('paint', (-w2, D, HH), (w2, D, HH), (w2, 0, HH), (-w2, 0, HH), ceil)
    for w, L in (('B', W), ('L', D), ('R', D)):
        m, c = {'B': back, 'L': left, 'R': right}[w] or wall
        with k.wall(w):
            a, b = (-w2, w2) if w == 'B' else (0, D) if w == 'L' else (-D, 0)
            k.quad(m, (a, 0, 0), (b, 0, 0), (b, 0, HH), (a, 0, HH), c)
            if dado:
                dm, dc = dado; k.box(dm, a, b, -.025, 0, 0, dh, dc); k.box(dm, a, b, -.05, 0, dh, dh + .05, dc)
                n = max(2, round(L / .62))
                for i in range(n): u = a + (i + .5) * L / n; q = L / n * .36; frame(k, u - q, u + q, .2, dh - .12, dc, dm, .028, .02, y=-.025)
            if panels is not None:
                n = max(2, round(L / 1.3))
                for i in range(n): u = a + (i + .5) * L / n; q = L / n * .42; frame(k, u - q, u + q, (dh if dado else .2) + .16, HH - .42, panels, 'satin', .035, .022)
            sk = skirting if skirting is not None else (None if dado else c); 
            if sk is not None: k.box('satin', a, b, -.02, 0, 0, .14, sk)
            if cornice:
                for i, (d, h) in enumerate(((.16, .05), (.11, .1), (.06, .17), (.03, .22))): k.box('satin', a, b, -d, 0, HH - h, HH - (0 if i == 0 else (.05, .1, .17)[i - 1]), ceil)
    if beams is not None:
        for i in range(5): y = D * (i + .5) / 5; k.box('wood', -w2, w2, y - .09, y + .09, HH - .2, HH, beams)
    if rose:
        with k.at(0, D * .5, HH, 0, (1, 1, -1)): k.lathe('satin', [(.45, 0), (.42, .03), (.33, .035), (.3, .06), (.12, .06), (.08, .1), (0, .1)], 28, ceil, True, 12, .04)
def frame(k, x0, x1, z0, z1, c, m='satin', w=.03, d=.02, y=0): k.box(m, x0, x1, y - d, y, z0, z0 + w, c); k.box(m, x0, x1, y - d, y, z1 - w, z1, c); k.box(m, x0, x0 + w, y - d, y, z0, z1, c); k.box(m, x1 - w, x1, y - d, y, z0, z1, c)
def door(k, c=WHITEW, w=.85, h=2.1, glass=False):
    k.box('satin', -w / 2 - .09, w / 2 + .09, -.05, 0, 0, h + .09, c * .92); k.box('satin', -w / 2, w / 2, -.06, -.02, 0, h, c)
    if glass: k.box('gloss', -w / 2 + .12, w / 2 - .12, -.065, -.05, .9, h - .12, H('20262a'))
    else: frame(k, -w / 2 + .12, w / 2 - .12, 1.05, h - .13, c * .9, d=.015, y=-.06)
    frame(k, -w / 2 + .12, w / 2 - .12, .15, .85, c * .9, d=.015, y=-.06); k.ball('brass', w / 2 - .07, -.1, 1.02, .028, col=BRASS)
def doorway(k, w=1.1, h=2.2, trim=WHITEW, glow=.12):   # into a dim back room
    k.box('matte', -w / 2, w / 2, -.012, 0, 0, h, H('3a332b')); k.box('shade', -w / 2 + .25, w / 2 - .3, -.014, -.012, .9, h - .25, np.array(WARM) * glow); frame(k, -w / 2 - .09, w / 2 + .09, -.05, h + .09, trim, w=.09, d=.045)
def mirror(k, x, z, w, h, gilt=True, arch=False):
    k.box('mirror', x - w / 2, x + w / 2, -.03, -.01, z, z + h, H('e6ecea')); c, m = (BRASS * .8, 'brass') if gilt else (EBONY, 'wood')
    frame(k, x - w / 2 - .05, x + w / 2 + .05, z - .05, z + h + .05, c, m, .06, .06); frame(k, x - w / 2, x + w / 2, z, z + h, c * .7, m, .015, .07)
    if arch: k.box(m, x - w * .2, x + w * .2, -.07, 0, z + h + .05, z + h + .17, c); k.ball(m, x, -.05, z + h + .2, .08, .04, .08, c)
def picture(k, x, z, w, h, i=None, c=EBONY, mat_=True):
    i = int(k.r.integers(16)) if i is None else i; k.box('wood', x - w / 2, x + w / 2, -.035, 0, z, z + h, c); e = .03
    if mat_: k.box('matte', x - w / 2 + e, x + w / 2 - e, -.038, -.03, z + e, z + h - e, WHITE); e = .03 + min(w, h) * .13
    k.quad('art', (x - w / 2 + e, -.04, z + e), (x + w / 2 - e, -.04, z + e), (x + w / 2 - e, -.04, z + h - e), (x - w / 2 + e, -.04, z + h - e), (1, 1, 1), cellof(i, 4))
def board(k, x, z, w, h, c=WALNUT): k.box('wood', x - w / 2 - .04, x + w / 2 + .04, -.03, 0, z - .04, z + h + .04, c); k.quad('board', (x - w / 2, -.035, z), (x + w / 2, -.035, z), (x + w / 2, -.035, z + h), (x - w / 2, -.035, z + h), (1, 1, 1), (0, 0, 1, 1))
def clock(k, x, z, r=.17):
    with k.at(x, -.03, z, 0, 1, 90): k.cyl('satin', r, -.03, .02, 28, BLACK); k.cyl('gloss', r * .9, .02, .025, 28, WHITE); k.box('matte', -.008, .008, 0, r * .7, .025, .03, BLACK); k.box('matte', 0, r * .5, -.008, .008, .025, .03, BLACK)
def column(k, x, y, r=.09, c=H('2c3a34'), h=None): 
    h = h or k.H
    with k.at(x, y): k.lathe('gloss', [(r * 2, 0), (r * 2, .12), (r * 1.4, .18), (r * 1.1, .3), (r, .5), (r * .9, h - .5), (r * 1.3, h - .42), (r * 1.1, h - .36), (r * 2.2, h - .08), (r * 2.2, h)], 18, c)

# ------------------------------------------------------------------ lamps (what shines) -- w: watts of the hidden light under each
def pendant(k, x, y, z, kind='dome', c=BLACK, w=26, warm=WARM, s=1.0):
    k.tube('satin', [(x, y, k.H), (x, y, z + .1)], .006, 5, BLACK)
    with k.at(x, y, z, 0, s):
        if kind == 'dome': k.lathe('gloss', [(.24, -.06), (.235, 0), (.18, .1), (.07, .16), (.04, .24), (0, .25)], 24, c); k.lathe('satin', [(.232, -.055), (.225, 0), (.17, .09), (0, .13)], 24, WHITE); k.ball('lamp', 0, 0, -.01, .055, col=warm)
        elif kind == 'globe': k.ball('shade', 0, 0, 0, .15, col=np.array(warm) * 1.5, seg=18); k.cyl('brass', .04, .13, .2, 12, BRASS)
        elif kind == 'cone': k.lathe('gloss', [(.17, -.1), (.05, .14), (.02, .2)], 24, c); k.ball('lamp', 0, 0, -.06, .045, col=warm)
        elif kind == 'bulb': k.lathe('lamp', [(0, -.07), (.03, -.05), (.04, 0), (.02, .05)], 12, np.array(warm) * .6); k.cyl('brass', .02, .05, .12, 10, BRASS)
        elif kind == 'drum': k.lathe('shade', [(.22, -.12), (.2, .13)], 26, np.array(warm) * .9); k.lathe('shade', [(0, -.11), (.215, -.11)], 26, warm)
        elif kind == 'rattan': k.lathe('wood', [(.1, -.16), (.25, -.08), (.27, .02), (.16, .14), (.04, .18)], 20, PINE, True, 10, .04); k.ball('lamp', 0, 0, -.06, .06, col=warm)
        elif kind == 'paper': k.ball('shade', 0, 0, 0, .27, .27, .23, np.array(warm) * .9, 20)
    k.light(x, y, z - .2 * s, w, .25, warm)
def chandelier(k, x, y, z, n=8, r=.42, w=70):
    k.tube('brass', [(x, y, k.H), (x, y, z - .1)], .012, 6, BRASS)
    with k.at(x, y, z):
        k.lathe('brass', [(0, -.18), (.05, -.12), (.03, -.04), (.07, .02), (.02, .1), (.03, .3), (0, .34)], 14, BRASS)
        for i in range(n):
            a = i / n * TAU; c, q = math.cos(a), math.sin(a); k.tube('brass', [(0, 0, 0), (c * r * .5, q * r * .5, -.12), (c * r, q * r, -.03), (c * r, q * r, .03)], .009, 6, BRASS, 2); pass
            with k.at(c * r, q * r, .05): k.lathe('shade', [(.055, 0), (.035, .09)], 10, np.array(WARM) * 1.6); 
            for j in range(3): k.ball('gloss', c * r * (.5 + .25 * j), q * r * (.5 + .25 * j), -.17 + .03 * j, .014, col=WHITE, seg=6)
    k.light(x, y, z - .25, w, .5, WARM)
def sconce(k, x, z, w=9): k.box('brass', x - .03, x + .03, -.05, 0, z - .08, z + .05, BRASS); k.ball('shade', x, -.11, z + .07, .07, col=np.array(WARM) * 1.3, seg=14); k.light(x, -.16, z + .05, w, .15, WARM)
def track(k, y, n=5, w=16, col=NEUT, c=BLACK, x0=None, x1=None, aim=(0, .5)):   # spots on a rail
    x0 = -k.W / 2 + .4 if x0 is None else x0; x1 = -x0 if x1 is None else x1; z = k.H - .12; k.box('satin', x0 - .15, x1 + .15, y - .015, y + .015, z, z + .03, c)
    for i in range(n):
        x = x0 + (x1 - x0) * (i + .5) / n
        with k.at(x, y, z - .1, 0, 1, 30 if aim[1] > 0 else -30): k.cyl('satin', .045, -.09, .07, 14, c); k.cyl('lamp', .036, -.095, -.09, 14, np.array(col))
        k.light(x, y, z - .22, w, .12, col, (x + aim[0], y + aim[1], .9))
def _ring(k, x, y, z, r, col): 
    with k.at(x, y, 0): k.lathe('gloss', [(r + .02, z - .008), (r, z - .004)], 18, WHITE); k.lathe('lamp', [(0, z - .003), (r, z - .003)], 18, col)
def spots(k, nx=3, ny=4, w=14, col=NEUT):   # let into the ceiling
    for i in range(nx):
        for j in range(ny): x, y = k.W * ((i + .5) / nx - .5), k.D * (j + .5) / ny; _ring(k, x, y, k.H, .05, col); k.light(x, y, k.H - .05, w, .12, col)
def panels(k, nx=3, ny=4, w=26, col=COOL):   # a grid ceiling with light panels
    n, m = nx * 3 - 1, ny * 2; a, b = k.W / n, k.D / m; z = k.H - .02
    for i in range(n + 1): k.box('satin', -k.W / 2 + i * a - .012, -k.W / 2 + i * a + .012, 0, k.D, z, z + .02, WHITE)
    for j in range(m + 1): k.box('satin', -k.W / 2, k.W / 2, j * b - .012, j * b + .012, z, z + .02, WHITE)
    for i in range(nx):
        for j in range(ny): x, y = -k.W / 2 + (i * 3 + 1) * a, (j * 2 + .5) * b + b * .5; k.box('shade', x - a / 2 + .02, x + a / 2 - .02, y - b / 2 + .02, y + b / 2 - .02, z + .005, z + .015, np.array(col) * 1.3); k.light(x, y, z - .04, w, a * .8, col, None, b * .8)
def tubes(k, xs=(-1.2, 1.2), w=60, col=COOL):   # bare battens
    for x in xs:
        for j in range(2): y = k.D * (.27 + .46 * j); k.box('satin', x - .05, x + .05, y - .75, y + .75, k.H - .08, k.H, WHITE); k.box('lamp', x - .018, x + .018, y - .72, y + .72, k.H - .115, k.H - .08, np.array(col) * .7); k.light(x, y, k.H - .15, w, .1, col, None, 1.4)
def string_lights(k, y, n=11, z=2.75, w=2.5):
    p = [(k.W * (i / (n - 1) - .5), y, z - .18 * math.sin(i / (n - 1) * math.pi * 2) ** 2) for i in range(n)]; k.tube('satin', p, .005, 4, BLACK)
    for x, y, q in p[1:-1]: k.ball('lamp', x, y, q - .05, .025, col=np.array(WARM) * .7, seg=8)
    k.light(0, y, z - .1, w * n, 1.5, WARM)
def neon(k, x, z, w, h, col, kind=0):   # a glowing sign that says nothing
    y = -.05; q = {0: [(x + w / 2 * math.cos(a) * (1 - .3 * math.sin(a)), y, z + h / 2 * math.sin(a)) for a in np.linspace(0, TAU, 30)], 1: [(x - w / 2 + w * t, y, z + h * .5 * math.sin(t * 11)) for t in np.linspace(0, 1, 40)], 2: [(x - w / 2, y, z - h / 2), (x + w / 2, y, z - h / 2), (x + w / 2, y, z + h / 2), (x - w / 2, y, z + h / 2), (x - w / 2, y, z - h / 2)]}[kind]
    k.tube('neon', q, .012, 6, col); k.light(x, -.15, z, 6, .3, col)

# ------------------------------------------------------------------ goods: each lays things on a board from x0 to x1, y from -d (front) to 0, on z, with headroom h
def books(k, x0, x1, d, z, h, face=.1):
    x = x0 + .01
    while x < x1 - .03:
        if k.rnd() < face and x1 - x > .25: w = k.rnd(.12, .18); q = min(h * .9, k.rnd(.2, .27)); k.box('pack', x, x + w, -d * .5, -d * .5 + .02, z, z + q, (1, 1, 1), cellof(int(k.r.integers(64)), 8)); x += w + .02; continue
        n = int(k.r.integers(4, 14)); c = k.pick(BOOKC); hh = k.rnd(.17, .28); same = k.rnd() < .4; q = 0
        for _ in range(n):
            w = k.rnd(.012, .04); q = min(h * .95, hh * k.rnd(.9, 1.05)); dd = k.rnd(.7, .95) * d
            if x + w > x1: return
            i = int(k.r.integers(32)); k.box('spine', x, x + w - .001, -dd, -.01, z, z + q, c if same else k.pick(BOOKC), (i / 32 + .003, .05, (i + 1) / 32 - .003, .95)); x += w
        if k.rnd() < .15: x += k.rnd(.03, .15)
def packs(k, x0, x1, d, z, h, s=(.08, .16), hs=(.12, .26), cells=None, deep=2):
    x = x0 + .01
    while x < x1 - s[0]:
        w, q = k.rnd(*s), min(h * .92, k.rnd(*hs)); n = int(k.r.integers(1, 5)); c = cellof(int(k.r.integers(64)) if cells is None else k.pick(cells), 8); t = k.rnd(.85, 1.05)
        for _ in range(n):
            if x + w > x1: return
            for j in range(deep if k.rnd() < .9 else 1): y = -d + .02 + j * d * .45; m = max(1, int(h * .92 / q)) if q < .12 else 1; [k.box('pack', x, x + w - .006, y, y + d * .38, z + i * q, z + (i + 1) * q - .002, np.ones(3) * t, c) for i in range(m)]
            x += w
def cans(k, x0, x1, d, z, h, r=.036, q=.11):
    x = x0 + r
    while x < x1 - r:
        c = cellof(int(k.r.integers(64)), 8)
        for _ in range(int(k.r.integers(2, 7))):
            if x > x1 - r: return
            for i in range(max(1, int(h * .9 / q))):
                with k.at(x, -d + r + .01, z + i * q): k.lathe('pack', [(r, 0), (r, q - .004)], 10, (1, 1, 1), True, cell=c); k.lathe('steel', [(r, q - .004), (0, q - .004)], 10, STEEL)
            x += r * 2.05
BOT = [(0, 0), (.037, 0), (.038, .02), (.038, .19), (.034, .215), (.016, .25), (.0145, .30), (.0165, .302), (.0165, .315), (0, .315)]
SPIRIT = [(0, 0), (.042, 0), (.042, .17), (.035, .2), (.015, .22), (.015, .26), (.02, .262), (.02, .29), (0, .29)]
GLASSC = [H(x) for x in ('1d3a1e', '18301b', '2b2410', '3a0f14', '6f7f3c', '101512')]
SPC = [H(x) for x in ('a65a1c', 'c98a3a', 'd8dcd6', '3d1a0c', '2f6a4a', '8a1f1a', 'c9c3a2', '27508a', 'e0b04a')]
def bottle(k, x, y, z, c, prof=BOT, s=1.0, label=WHITE, cap=None):
    with k.at(x, y, z, 0, s): k.lathe('bottle', prof, 10, c); t = prof[2][1] + .05; k.lathe('satin', [(prof[2][0] + .001, t), (prof[2][0] + .001, t + .075)], 10, label); k.lathe('satin', [(prof[-2][0] + .001, prof[-1][1] - .05), (prof[-2][0] + .001, prof[-1][1]), (0, prof[-1][1] + .001)], 8, label * .5 if cap is None else cap)
def bottles(k, x0, x1, d, z, h, kind='wine', gap=.085):
    x = x0 + .045
    while x < x1 - .04:
        c = k.pick(GLASSC if kind == 'wine' else SPC); l = k.pick([WHITE, CREAM, BLACK, H('8a2a22'), BRASS]); cp = k.pick([BLACK, H('7a1c1c'), BRASS, H('2b3a60')]); s = k.rnd(.92, 1.05) * min(1, h * .95 / .33); p = BOT if kind == 'wine' or k.rnd() < .3 else SPIRIT
        for _ in range(int(k.r.integers(1, 6))):
            if x > x1 - .04: return
            for j in range(2 if d > .22 else 1): bottle(k, x, -d + .05 + j * .1, z, c, p, s, l, cp)
            x += gap
def winerack(k, w, h, d=.32, c=WALNUT, s=.115):   # bottles lying in a lattice
    k.box('wood', 0, w, -d, 0, 0, .04, c); nx, nz = int(w / s), int(h / s)
    for i in range(nx + 1): k.box('wood', i * w / nx - .006, i * w / nx + .006, -d, 0, 0, h, c)
    for j in range(nz + 1): k.box('wood', 0, w, -d, 0, j * h / nz - .006, j * h / nz + .006, c)
    k.quad('matte', (0, -.005, 0), (w, -.005, 0), (w, -.005, h), (0, -.005, h), EBONY * .5)
    for i in range(nx):
        for j in range(nz):
            if k.rnd() < .9:
                with k.at((i + .5) * w / nx, -d + .03, (j + .38) * h / nz + .006): 
                    with k.at(0, 0, 0, 0, 1, -90): k.lathe('bottle', [(0, 0), (.036, .005), (.036, .24)], 8, k.pick(GLASSC)) if k.rnd() < .4 else k.lathe('satin', [(0, -.02), (.0155, -.02), (.0155, .05), (.03, .1), (.036, .15)], 8, k.pick([H('7a1c1c'), BLACK, BRASS, H('2b3a60'), H('3a5a34')]))
def jars(k, x0, x1, d, z, h, fill=None, r=.055, q=.17):
    fill = fill or [H(x) for x in ('c98a3a', 'd8c49a', '8c2f27', '4b2a18', 'e8dcc0', '6b7a3a', 'd65f2a')]; x = x0 + r + .01; q = min(q, h * .8)
    while x < x1 - r: 
        with k.at(x, -d * .55, z): k.lathe('gloss', [(0, 0), (r, 0), (r, q * .75), (r * .8, q * .86)], 14, k.pick(fill)); k.lathe('steel', [(r * .85, q * .84), (r * .85, q), (0, q)], 14, k.pick([BRASS, STEEL, BLACK]))
        x += r * 2.15
def pots(k, x0, x1, d, z, h, cols=None):   # ceramics
    cols = cols or [WHITE, CREAM, H('7a94a0'), H('b5694a'), H('3b4a4a'), H('d9cdb8')]; x = x0 + .08
    while x < x1 - .08:
        r, q = k.rnd(.05, .11), min(h * .85, k.rnd(.08, .3)); c = k.pick(cols); a, b = k.rnd(.6, 1.1), k.rnd(.35, .8)
        with k.at(x, -d * .5, z): k.lathe('gloss', [(0, 0), (r * .6, 0), (r * a, q * .35), (r * .9 * b, q * .8), (r * b, q), (r * b * .85, q), (r * b * .7, q * .5), (0, q * .4)] if q > .13 else [(0, 0), (r * .5, 0), (r * 1.1, q), (r, q), (r * .4, .01), (0, .01)], 18, c)
        x += r * 2.3 + .02
def folded(k, x0, x1, d, z, h, cols=SOFT, w=.27):
    x = x0 + .02
    while x + w < x1:
        n = int(min(h * .85 / .034, k.r.integers(4, 9))); c = k.pick(cols)
        for i in range(n):
            if k.rnd() < .25: c = k.pick(cols)
            e = k.rnd(-.008, .008); k.rbox('knit' if k.rnd() < .5 else 'fabric', x + e, x + w - .02 + e, -d + .03 + e, -.03, z + i * .034, z + (i + 1) * .034 - .002, .014, c, 2)
        x += w + .02
SHOEC = [H(x) for x in ('16130f', '5a2f1a', '8a5a34', 'd8d2c4', 'e9e7e2', '26324a', 'b03a2a', '9c958a', 'c7a06a', '3c4a38')]
def shoe(k, x, y, z, c, rot=0, kind=0, s=1.0):   # toe toward -y
    with k.at(x, y, z, rot, s):
        t = np.linspace(0, 1, 11); heel = .055 if kind == 2 else .012; w = np.interp(t, [0, .12, .3, .5, .75, 1], [.03, .036, .034, .032, .036, .028]); ln = -.13 + .26 * t; lift = np.where(t > .72, heel * np.minimum((t - .72) / .2, 1), 0) + (heel * .0)
        top = np.interp(t, [0, .1, .3, .5, .7, .9, 1], {0: [.03, .045, .06, .085, .085, .095, .08], 1: [.03, .05, .065, .1, .19, .2, .2], 2: [.02, .03, .035, .03, .03, .06, .05], 3: [.04, .055, .07, .095, .1, .105, .09]}[kind]); V = []; a = np.linspace(0, TAU, 11)
        for i in range(11): hh = top[i] - .01; e = .75; V.append(np.stack([w[i] * np.sign(np.cos(a)) * np.abs(np.cos(a)) ** e, np.full(11, ln[i]), .012 + lift[i] + hh * (.5 + .5 * np.sin(a))], -1))
        g = np.arange(121).reshape(11, 11); F = np.stack([g[:-1, 1:], g[:-1, :-1], g[1:, :-1], g[1:, 1:]], -1).reshape(-1, 4); k.add('leather', np.concatenate(V), F, None, c, True); k.quad('matte', *[(q * .024, l, zz) for q, l, zz in ((-1, .03, top[6] + .006), (1, .03, top[6] + .006), (1, .115, top[9] + lift[9]), (-1, .115, top[9] + lift[9]))], H('2a211b'))
        sole = WHITE if kind == 3 or k.rnd() < .2 else BLACK; k.sheet('satin', lambda u, v: ((u - .5) * 2 * np.interp(v, t, w) * 1.08, -.135 + .27 * v, .006 + np.interp(v, t, lift)), 3, 11, sole); th = .022 if kind == 3 else .012; k.sheet('satin', lambda u, v: (np.where(u < .5, -1, 1) * np.interp(v, t, w) * 1.08, -.135 + .27 * v, np.interp(v, t, lift) + th * (np.abs(u - .5) * 2 if False else (u * 2 % 1))), 4, 11, sole)
        if kind == 2: k.box('satin', -.008, .008, .1, .118, 0, heel + .01, c)
        if kind == 3:
            for i in range(4): k.box('satin', -.02, .02, -.045 + i * .018, -.04 + i * .018, .078 + i * .008, .082 + i * .008, WHITE)
def shoes(k, x0, x1, d, z, h, kinds=(0, 1, 2, 3), gap=.23):
    x = x0 + .1
    while x < x1 - .1: c = k.pick(SHOEC); t = k.pick(kinds) if h > .24 else k.pick([q for q in kinds if q != 1] or [0]); a = k.pick((-12, 0, 15)); shoe(k, x - .045, -d * .5, z, c, a, t); shoe(k, x + .045, -d * .5 + .02, z, c, a, t); x += gap
def handbag(k, x, y, z, c, s=1.0, rot=0):
    with k.at(x, y, z, rot, s):
        k.sheet('leather', lambda u, v: ((u - .5) * (.32 - .06 * v), -.06 + .03 * v - .012 * np.sin(u * math.pi), .22 * v), 8, 6, c); k.sheet('leather', lambda u, v: ((.5 - u) * (.32 - .06 * v), .06 - .03 * v, .22 * v), 8, 6, c); k.quad('leather', (-.16, .06, 0), (-.16, -.06, 0), (-.13, -.03, .22), (-.13, .03, .22), c * .8); k.quad('leather', (.16, -.06, 0), (.16, .06, 0), (.13, .03, .22), (.13, -.03, .22), c * .8); k.quad('leather', (-.13, -.03, .22), (.13, -.03, .22), (.13, .03, .22), (-.13, .03, .22), c * .6)
        k.tube('leather', [(-.08, -.03, .2), (-.075, -.03, .34), (.075, -.03, .34), (.08, -.03, .2)], .007, 6, c * .8, 2); k.box('brass', -.02, .02, -.052, -.04, .13, .16, BRASS)
def bags(k, x0, x1, d, z, h):
    x = x0 + .2
    while x < x1 - .15: handbag(k, x, -d * .5, z, k.pick([H('7a3b20'), H('16130f'), H('b98a5a'), H('8c2f27'), H('2c4a3a'), H('e0d6c6'), H('394a66')]), min(1.0, h * .95 / .33) * k.rnd(.85, 1), k.rnd(-12, 12)); x += .4
def garment(k, x, y, z, c, kind=0, rot=90, mat='fabric', s=1.0):   # on a hanger; z: the rail
    L, wd = {0: (.72, .44), 1: (1.05, .46), 2: (1.0, .3), 3: (1.3, .42)}[kind]; p = k.rnd() * 6
    with k.at(x, y, z, rot, s):
        k.tube('steel', [(0, 0, -.1), (0, 0, -.02), (.018, 0, .01), (0, 0, .025)], .0025, 5, STEEL, 1)
        for sg in (-1, 1):
            f = lambda u, v: ((u - .5) * wd * np.interp(v, [0, .06, .25, 1], [.35, .92, .84, 1.0 if kind != 2 else 1.1]), sg * (.022 + .018 * np.sin(v * 2.5)) * np.sin(np.clip(u, .02, .98) * math.pi) ** .5 + .013 * np.sin(u * 21 + p) * v, -.09 - .05 * np.abs(u - .5) * 2 * (v < .2) - v * L)
            k.sheet(mat, f, 14, 9, c)
            if kind in (0, 1): k.tube(mat, [(wd * .4 * sg, 0, -.14), (wd * .52 * sg, 0, -.35), (wd * .5 * sg, .01, -.66)], .045, 7, c * .93, 1)
def rail(k, L, z=1.55, cols=SOFT, kinds=(0, 1, 3), base=True, gap=.055, m='steel', mc=STEEL):   # a clothes rail along x, garments edge on
    if base:
        for x in (0, L): k.tube(m, [(x, 0, 0), (x, 0, z)], .014, 8, mc); k.tube(m, [(x, -.25, .02), (x, .25, .02)], .014, 8, mc)
    k.tube(m, [(0, 0, z), (L, 0, z)], .014, 8, mc); x = .06; c = k.pick(cols); t = k.pick(kinds)
    while x < L - .05:
        if k.rnd() < .3: c = k.pick(cols)
        if k.rnd() < .15: t = k.pick(kinds)
        garment(k, x, 0, z, c * k.rnd(.9, 1.08), t, 90 + k.rnd(-9, 9), k.pick(['fabric', 'fabric', 'knit'])); x += gap * k.rnd(.8, 1.3)
def mannequin(k, x, y, c, legs=None, rot=0, skin=WHITE, kind=3):   # a tailor's form in clothes, no head
    with k.at(x, y, 0, rot):
        k.lathe('steel', [(0, 0), (.16, 0), (.16, .012), (.012, .02), (.012, .8), (0, .8)], 20, STEEL); k.lathe('fabric', [(.03, 1.5), (.045, 1.44), (.05, 1.4)], 14, skin); k.ball('wood', 0, 0, 1.51, .04, .04, .025, WALNUT)
        P = [(.0, .78), (.15, .8), (.165, .88), (.155, .96), (.115, 1.08), (.125, 1.18), (.155, 1.28), (.165, 1.34), (.12, 1.4), (.05, 1.43)]
        with k.at(0, 0, 0, 0, (1.12, .72, 1)): k.lathe('fabric', P, 22, c)
        for q in (-1, 1): k.tube('fabric', [(.17 * q, 0, 1.35), (.225 * q, 0, 1.18), (.23 * q, -.03, .98), (.2 * q, -.07, .84)], .043, 9, c, 1, [1.1, .95, .8, .7])
        if kind == 3:
            with k.at(0, 0, 0, 0, (1.1, .85, 1)): k.lathe('fabric', [(.32, .42), (.27, .6), (.2, .8), (.15, .95), (.118, 1.08)], 40, legs if legs is not None else c * .8, True, 13, .05)
        else:
            for q in (-1, 1): k.tube('fabric', [(.08 * q, 0, .9), (.09 * q, 0, .5), (.09 * q, 0, .06)], .078, 10, legs if legs is not None else c * .5, 0, [1.1, .85, .75])
def leafy(k, x, y, z, s=.4, n=26, c=H('3d6a2c'), kind=0):   # a pot plant's leaves
    for i in range(n):
        a, e, l = k.rnd(0, TAU), k.rnd(.25, 1.35), s * k.rnd(.6, 1); w = l * (.09 if kind == 1 else .22); q = c * k.rnd(.6, 1.3); dx, dy = math.cos(a), math.sin(a)
        f = lambda u, v: (x + dx * l * v * math.cos(e) - dy * w * (u - .5) * 2 * np.sin(np.clip(v, .03, 1) * math.pi) ** .7, y + dy * l * v * math.cos(e) + dx * w * (u - .5) * 2 * np.sin(np.clip(v, .03, 1) * math.pi) ** .7, z + l * v * math.sin(e) - l * .55 * v ** 2.4 * (1.2 - .5 * math.sin(e)) + np.abs(u - .5) * w * .3); k.sheet('leaf', f, 3, 6, q)
def plant(k, x, y, z=0, s=.6, pot=None, kind=0):
    r = .16 * s / .6; pot = k.pick([H('b5694a'), WHITE, H('3b3b3b'), H('c9b79a')]) if pot is None else pot
    with k.at(x, y, z): k.lathe('satin', [(0, 0), (r * .7, 0), (r, r * 1.7), (r * .92, r * 1.7), (r * .88, r * 1.5), (0, r * 1.5)], 18, pot)
    leafy(k, x, y, z + r * 1.5, s, 30, kind=kind)
FLOW = [H(x) for x in ('d4263c', 'f1b6c4', 'f4efe2', 'f0b51e', 'e8702a', '8a3f98', 'c9d8f0', 'f7dfd0', 'b01848', 'f6e46a', '5868c0')]
def bunch(k, x, y, z, c, r=.16, h=.42, n=20, kind=0):   # flowers in a bucket
    with k.at(x, y, z): k.lathe('zinc', [(0, 0), (.085, 0), (.12, .26), (.112, .26), (.1, .2), (0, .2)], 16, STEEL * .8)
    leafy(k, x, y, z + .2, h * .8, 14, H('4a7a35'), 1)
    for i in range(n):
        a, q = k.rnd(0, TAU), r * math.sqrt(k.rnd()); hx, hy, hz = x + q * math.cos(a), y + q * math.sin(a), z + h * k.rnd(.9, 1.15) + .06 - q * .5; k.tube('leaf', [(x + (hx - x) * .4, y + (hy - y) * .4, z + .2), (hx, hy, hz)], .003, 4, H('4a7a35')); cc = c * k.rnd(.85, 1.1)
        with k.at(hx, hy, hz, k.rnd(0, 360), 1, k.rnd(-25, 25), k.rnd(-25, 25)):
            if kind == 0: s = k.rnd(.028, .04); k.lathe('fabric', [(0, -s), (s, -s * .3), (s * .95, s * .5), (s * .5, s * .7), (s * .55, s * .5), (0, s * .2)], 10, cc, True, 5, .12)
            elif kind == 1: s = k.rnd(.04, .055); k.lathe('leaf', [(.008, .012), (s * .6, .01), (s, .0)], 16, cc, True, 8, .22); k.ball('matte', 0, 0, .01, .013, col=H('d9a020'), seg=6)
            else: [k.ball('fabric', *(k.r.normal(0, .025, 3)), .016, col=cc * k.rnd(.85, 1.1), seg=5) for _ in range(9)]
def bread(k, kind, x, y, z, rot=0, s=1.0):
    t = k.rnd(.85, 1.12); c = np.ones(3) * t
    with k.at(x, y, z, rot, s):
        if kind == 'baguette':
            k.tube('crust', [(0, -.29, .028), (0, -.1, .03), (0, .1, .03), (0, .29, .028)], .032, 9, c, 1, [.15, .75, 1, 1, 1, .75, .15]); [k.box('matte', -.012, .012, q - .028, q + .028, .058, .0625, H('f0d9a8') * t) for q in np.linspace(-.2, .2, 5)]
        elif kind == 'boule': k.ball('crust', 0, 0, .06, .125, .125, .075, c, 14, .04); [k.box('matte', q - .006, q + .006, -.07, .07, .127, .134, H('f0dcb4')) for q in (-.035, .035)]
        elif kind == 'loaf': k.ball('crust', 0, 0, .055, .07, .15, .065, c, 12, .03)
        elif kind == 'croissant': k.tube('crust', [(-.075, .035, .012), (-.05, -.005, .022), (0, -.025, .028), (.05, -.005, .022), (.075, .035, .012)], .03, 9, c * 1.1, 1, [.25, .6, .8, .95, 1, .95, .8, .6, .25]); [k.tube('crust', [(q, -.05 + abs(q) * .5, .02), (q, -.02 + abs(q) * .5, .058 - abs(q) * .25), (q, .012 + abs(q) * .5, .02)], .006, 5, c * .7) for q in (-.036, -.012, .012, .036)]
        elif kind == 'roll': k.ball('crust', 0, 0, .03, .045, .045, .032, c * 1.15, 10, .04)
        elif kind == 'choc': k.rbox('crust', -.035, .035, -.055, .055, 0, .042, .018, c * 1.1); [k.box('matte', -.022 + .03 * j, -.008 + .03 * j, -.0565, .0565, .012, .024, H('2b1408')) for j in range(2)]
CAKEC = [H(x) for x in ('c42a3a', 'f3e6cc', '3a1a0e', '8fae4a', 'f0c040', 'e78aa0', 'fbf6ea', '6a2f1c', 'e2762a', '3f1f4f')]
def pastry(k, x, y, z, kind=None, c=None, s=1.0):
    kind = int(k.r.integers(7)) if kind is None else kind; c = k.pick(CAKEC) if c is None else c; crust = np.ones(3)
    with k.at(x, y, z, k.rnd(-8, 8), s):
        if kind == 0: k.lathe('crust', [(0, 0), (.034, 0), (.04, .022), (.037, .022)], 14, crust, True, 14, .04); k.lathe('gloss', [(.037, .018), (.03, .026), (0, .03)], 14, c); [k.ball('gloss', .02 * math.cos(a), .02 * math.sin(a), .034, .011, col=c * .8, seg=7) for a in np.arange(5) / 5 * TAU]
        elif kind == 1: k.tube('crust', [(0, -.065, .02), (0, .065, .02)], .021, 9, crust * 1.1, 0, [.6, 1, 1, .6]); k.rbox('gloss', -.017, .017, -.055, .055, .032, .043, .006, c)
        elif kind == 2: [k.box('satin', -.028, .028, -.045, .045, i * .011, i * .011 + .0105, (H('4a2413'), H('f0dcb8'), c)[i % 3]) for i in range(5)]; k.box('gloss', -.028, .028, -.045, .045, .055, .06, c)
        elif kind == 3: k.lathe('gloss', [(0, 0), (.036, 0), (.038, .02), (.03, .04), (.012, .052), (0, .053)], 16, c); k.ball('gloss', 0, 0, .058, .009, col=H('c42a3a'), seg=8)
        elif kind == 4: [(k.lathe('satin', [(0, q), (.021, q), (.023, q + .006), (.018, q + .012), (0, q + .012)], 14, c), ) for q in (0, .018)]; k.lathe('matte', [(.019, .011), (.019, .019)], 12, c * .6 + .25)
        elif kind == 5: k.lathe('satin', [(0, 0), (.026, 0), (.034, .035)], 14, H('8a5a34'), True, 14, .05); k.lathe('satin', [(.034, .035), (.03, .05), (.02, .062), (.008, .074), (0, .078)], 14, c, True, 5, .08)
        else: k.ball('crust', 0, 0, .025, .034, .034, .027, crust * 1.1, 10, .05); k.lathe('gloss', [(.026, .043), (.012, .054), (0, .055)], 10, c)
def cake(k, x, y, z, r=.11, h=.08, c=None, stand=True):
    c = k.pick(CAKEC) if c is None else c; q = .12 if stand else 0
    with k.at(x, y, z):
        if stand: k.lathe('gloss', [(0, 0), (.07, 0), (.02, .02), (.02, .09), (r * 1.25, .11), (r * 1.25, .12), (0, .12)], 24, WHITE)
        k.lathe('satin', [(0, q), (r, q), (r, q + h), (r * .97, q + h + .008), (0, q + h + .008)], 28, c); [k.ball('gloss', r * .82 * math.cos(a), r * .82 * math.sin(a), q + h + .018, .013, col=H('c42a3a'), seg=7) for a in np.arange(10) / 10 * TAU]; k.lathe('satin', [(r * 1.01, q), (r * 1.03, q + .012), (r * 1.01, q + .02)], 28, c * .5 + .45, True, 24, .015)
FRUIT = {'orange': (H('ee8a1a'), .038), 'lemon': (H('f2cf2e'), .032), 'apple': (H('c12a20'), .037), 'green': (H('8fb83a'), .037), 'tomato': (H('d8301c'), .034), 'aubergine': (H('2c1030'), .036), 'plum': (H('4a1f45'), .024), 'peach': (H('f0a060'), .036), 'potato': (H('b8945a'), .036), 'onion': (H('c98a4a'), .034), 'cherry': (H('8a0f1a'), .014), 'lime': (H('5a9a2a'), .027), 'pepper': (H('e8a818'), .042), 'straw': (H('d62a26'), .018), 'cabbage': (H('8fb06a'), .085), 'lettuce': (H('6fa83a'), .1), 'carrot': (H('ea7418'), .018), 'leek': (H('b8cc8a'), .016), 'banana': (H('f2cc34'), .02), 'melon': (H('d6c88a'), .075), 'broccoli': (H('3a6a2c'), .065)}
def crate(k, x0, x1, y0, y1, z, kind, h=.12, wood=PINE, tilt=0, green=False):   # a crate heaped with one fruit
    with k.at(x0, y0, z, 0, 1, tilt):
        w, d = x1 - x0, y1 - y0; k.box('wood', 0, w, 0, d, 0, .01, wood); m, wc = ('satin', H('2f6a3a')) if green else ('wood', wood)
        for a in (0, h * .52): [k.box(m, *q, a + .005, a + h * .42, wc) for q in ((0, w, 0, .008), (0, w, d - .008, d), (0, .008, 0, d), (w - .008, w, 0, d))]
        c, r = FRUIT[kind]; long = kind in ('carrot', 'leek', 'banana'); k.quad('matte', (0, 0, h * .55), (w, 0, h * .55), (w, d, h * .55), (0, d, h * .55), c * .35); nx = max(1, int(w / (r * (6 if long else 1.9))));  ny = max(1, int(d / (r * 1.9)))
        for lay in range(2 if r < .06 else 1):
            for i in range(nx - (0 if long else lay)):
                for j in range(ny - lay):
                    x, y = (i + .5 + lay * .5 * (not long)) * w / nx + k.rnd(-.15, .15) * r, (j + .5 + lay * .5) * d / ny + k.rnd(-.15, .15) * r; q = h * .6 + r * .6 + lay * r * 1.35 + k.rnd(-.1, .2) * r; cc = c * k.rnd(.78, 1.15)
                    if long: k.tube('skin', [(x - r * 2.8, y, q), (x, y + r * .5, q + (r * .9 if kind == 'banana' else 0)), (x + r * 2.8, y, q)], r, 6, cc, 1, [.5, 1, 1, .6 if kind != 'carrot' else .2])
                    elif kind in ('lettuce', 'cabbage', 'broccoli'): k.ball('leaf', x, y, q, r, r, r * .8, cc, 12, .16)
                    else: k.ball('skin', x, y, q, r, r, r * (.92 if kind != 'aubergine' else 1), cc, 7 if r < .03 else 9)
def cheese(k, x, y, z, kind=None):
    kind = int(k.r.integers(6)) if kind is None else kind; rind = k.pick([H('d9b060'), H('e8dcb8'), H('b5763a'), H('efe8d6'), H('8a7a5a')])
    with k.at(x, y, z, k.rnd(0, 360)):
        if kind == 0: k.cyl('satin', .15, 0, .09, 26, rind)
        elif kind == 1: k.cyl('matte', .07, 0, .035, 20, H('f4efe2'))
        elif kind == 2:   # a wedge out of a wheel
            a = np.linspace(0, .9, 7); P = [(0, 0)] + [(.17 * math.cos(q), .17 * math.sin(q)) for q in a]; h = .1; f = H('f0d58a')
            for i in range(1, 7): k.quad('satin', (*P[i], 0), (*P[i + 1], 0), (*P[i + 1], h), (*P[i], h), rind); k.quad('satin', (0, 0, h), (*P[i], h), (*P[i + 1], h), (0, 0, h), rind)
            k.quad('satin', (0, 0, 0), (*P[1], 0), (*P[1], h), (0, 0, h), f); k.quad('satin', (*P[7], 0), (0, 0, 0), (0, 0, h), (*P[7], h), f)
        elif kind == 3: k.lathe('matte', [(0, 0), (.035, 0), (.03, .05), (.012, .06), (0, .06)], 4, H('e9e4d6'), False)
        elif kind == 4: k.cyl('satin', .09, 0, .06, 22, H('d98a2a'))
        else: k.rbox('satin', -.06, .06, -.04, .04, 0, .04, .008, H('f1e2b0'))
def meat(k, x, y, z, kind=None):
    kind = int(k.r.integers(4)) if kind is None else kind; red = k.pick([H('8c1f1c'), H('b0302a'), H('c9605a')])
    with k.at(x, y, z, k.rnd(-15, 15)):
        k.box('satin', -.12, .12, -.09, .09, 0, .008, WHITE)
        if kind == 0: [k.rbox('skin', -.1, .1, -.075 + .05 * i, -.04 + .05 * i, .01, .05, .014, red) for i in range(3)]; [k.box('matte', -.1, .1, -.078 + .05 * i, -.074 + .05 * i, .014, .046, H('f0ddd0')) for i in range(3)]
        elif kind == 1: [k.tube('skin', [(-.1, -.06 + .03 * i, .025), (0, -.055 + .03 * i, .025), (.1, -.06 + .03 * i, .025)], .014, 7, H('b5564a'), 1) for i in range(5)]
        elif kind == 2: k.ball('skin', 0, 0, .06, .1, .07, .055, red, 12, .06); [k.box('matte', q - .002, q + .002, -.06, .06, .02, .112, H('efe6d4')) for q in (-.05, 0, .05)]
        else: k.ball('skin', 0, 0, .05, .085, .06, .05, H('e8c49a'), 12, .08); [k.ball('skin', .06, q, .04, .045, .02, .02, H('e8c49a'), 8) for q in (-.045, .045)]
def salami(k, x, y, z, L=.35): k.tube('satin', [(x, y, z), (x, y, z - .06)], .002, 4, PINE); k.tube('leather', [(x, y, z - .06 - L * q) for q in (0, .06, .3, .7, .94, 1)], .032, 9, k.pick([H('6a2a20'), H('a08a7a'), H('8c4a34')]), 0, [.2, .9, 1, 1, .9, .2])
def fish(k, x, y, z, L=.3, c=None, rot=0):
    c = k.pick([H('8a98a5'), H('d88a78'), H('5a6a78'), H('c0b8a8')]) if c is None else c
    with k.at(x, y, z, rot): k.ball('gloss', 0, 0, .025, L * .42, L * .1, .03, c, 12); k.quad('satin', (L * .38, -.005, .02), (L * .56, -L * .12, .02), (L * .5, 0, .025), (L * .56, L * .12, .02), c * .7); k.ball('gloss', -L * .33, -L * .04, .042, .006, col=BLACK, seg=6)
def frames_(k, x, y, z, c, s=1.0):   # spectacles
    with k.at(x, y, z, 0, s):
        for q in (-1, 1): k.tube('gloss', [(q * .034 + .026 * math.cos(a), 0, .022 * math.sin(a)) for a in np.linspace(0, TAU, 13)], .0032, 5, c); k.tube('gloss', [(q * .06, 0, .008), (q * .064, .06, .008), (q * .06, .12, -.012)], .0025, 5, c)
        k.tube('gloss', [(-.009, 0, .004), (.009, 0, .004)], .003, 5, c)
def bust(k, x, y, z, s=1.0, c=None, gem=None):   # a jeweller's neck with a chain
    with k.at(x, y, z, 0, s): k.lathe('velvet', [(.0, 0), (.05, 0), (.075, .06), (.07, .12), (.03, .16), (.026, .22), (0, .225)], 18, H('26222a') if c is None else c); k.tube('brass', [(.055 * math.cos(a) * (1 if abs(a - 4.71) > .1 else 1), -.012 + .06 * math.sin(a) , .15 + .055 * math.sin(a)) for a in np.linspace(math.pi, TAU, 12)], .003, 5, BRASS); k.ball('gloss', 0, -.078, .09, .009, col=gem if gem is not None else H('1a4ab0'), seg=7)
def phone(k, x, y, z, big=False): w, h = (.13, .19) if big else (.04, .085); k.box('gloss', x - w, x + w, y - .004, y + .004, z, z + h * 2, BLACK); k.quad('screen', (x - w * .92, y - .005, z + .006), (x + w * .92, y - .005, z + .006), (x + w * .92, y - .005, z + h * 2 - .006), (x - w * .92, y - .005, z + h * 2 - .006), (1, 1, 1), (0, 0, 1, 1))

# ------------------------------------------------------------------ furniture
def shelves(k, w, h, d=.3, n=5, c=OAK, m='wood', fill=None, z0=.1, back=True, side=.025, backc=None, lit=False, crown=False):   # fill: fn(k, x0, x1, d, z, headroom) or a list, one a board from below
    for x in (-w / 2, w / 2 - side): k.box(m, x, x + side, -d, 0, 0, h, c)
    if back: k.box(m, -w / 2, w / 2, -.012, 0, 0, h, c * .75 if backc is None else backc)
    if z0 > .15: k.box(m, -w / 2, w / 2, -d - .04, 0, 0, z0, c); [frame(k, -w / 2 + i * w / 3 + .03, -w / 2 + (i + 1) * w / 3 - .03, .06, z0 - .06, c * .85, m, .03, .015, -d - .04) for i in range(3)]
    for i in range(n + 1):
        z = z0 + (h - z0 - .03) * i / n; k.box(m, -w / 2, w / 2, -d, 0, z, z + .025, c)
        if lit and i > 0: k.box('shade', -w / 2 + .04, w / 2 - .04, -d + .02, -d + .035, z - .008, z, np.array(NEUT)); k.light(0, -d * .5, z - .02, w * 5, .05, NEUT, None) if i == n else None
        f = (fill[i % len(fill)] if isinstance(fill, (list, tuple)) else fill) if i < n else None
        if f: f(k, -w / 2 + side, w / 2 - side, d, z + .025, (h - z0) / n - .04)
    if crown: k.box(m, -w / 2 - .04, w / 2 + .04, -d - .05, 0, h, h + .05, c); k.box(m, -w / 2 - .07, w / 2 + .07, -d - .08, 0, h + .05, h + .09, c)
def boards(k, w, zs, d=.25, c=OAK, m='wood', fill=None, bracket=IRON):   # shelves on brackets
    for i, z in enumerate(zs):
        k.box(m, -w / 2, w / 2, -d, 0, z, z + .03, c); [k.box('satin', x - .01, x + .01, -d * .8, 0, z - .02, z, bracket) or k.box('satin', x - .01, x + .01, -.015, 0, z - .18, z, bracket) for x in (-w / 2 + .2, w / 2 - .2)]; f = fill[i % len(fill)] if isinstance(fill, (list, tuple)) else fill
        if f: f(k, -w / 2, w / 2, d, z + .03, (zs[i + 1] - z - .06) if i + 1 < len(zs) else .4)
def counter(k, w, h=1.05, d=.6, front='wood', c=WALNUT, top='marble', tc=WHITE, panel=True, kick=True):   # centred on x, its front at y = -d
    k.box(front, -w / 2, w / 2, -d + .04, 0, .1 if kick else 0, h - .04, c); k.box('satin', -w / 2 + .03, w / 2 - .03, -d + .09, 0, 0, .1, BLACK) if kick else None; k.box(top, -w / 2 - .03, w / 2 + .03, -d, .03, h - .04, h, tc)
    if panel: n = max(1, round(w / .6)); [frame(k, -w / 2 + (i + .08) * w / n, -w / 2 + (i + .92) * w / n, .2, h - .14, c * .85, 'wood' if front == 'wood' else 'satin', .035, .02, -d + .04) for i in range(n)]
def vitrine(k, w, h=1.25, d=.75, fill=None, base=.45, c=WALNUT, m='wood', n=2, lit=True, curved=False):   # a counter case: base, glass above, shelves inside
    k.box(m, -w / 2, w / 2, -d, 0, .08, base, c); k.box('satin', -w / 2 + .03, w / 2 - .03, -d + .05, 0, 0, .08, BLACK); k.box('steel', -w / 2, w / 2, -d - .005, 0, base, base + .03, STEEL)
    k.quad('glass', (-w / 2, -d, base + .03), (w / 2, -d, base + .03), (w / 2, -d + (.12 if curved else 0), h), (-w / 2, -d + (.12 if curved else 0), h)); [k.quad('glass', (x, -d, base), (x, 0, base), (x, 0, h), (x, -d + (.12 if curved else 0), h)) for x in (-w / 2, w / 2)]
    k.box('gloss', -w / 2, w / 2, -d + (.12 if curved else 0), 0, h, h + .025, WHITE if m != 'wood' else c); k.box('steel', -w / 2, w / 2, -d + (.12 if curved else 0), -d + (.14 if curved else .015), h - .02, h, STEEL)
    k.box('gloss', -w / 2, w / 2, -.02, 0, base, h, WHITE * .7)
    for i in range(n):
        z = base + .04 + (h - base - .06) * i / n; dd = d - .06 - i * .12
        if i: k.box('glass', -w / 2 + .01, w / 2 - .01, -dd, -.02, z - .008, z)
        if fill: f = fill[i % len(fill)] if isinstance(fill, (list, tuple)) else fill; f(k, -w / 2 + .03, w / 2 - .03, dd, z, (h - base) / n - .05)
    if lit: k.box('lamp', -w / 2 + .05, w / 2 - .05, -d + .15, -d + .165, h - .015, h - .003, np.array(NEUT) * .5); k.light(0, -d + .2, h - .03, w * 9, .06, NEUT, None, None)
def table(k, x, y, r=.35, h=.73, top='marble', tc=WHITE, m='satin', c=IRON, square=False, z=0):
    with k.at(x, y, z):
        k.box(top, -r, r, -r, r, h - .03, h, tc) if square else (k.cyl(top, r, h - .025, h, 26, tc), k.lathe('brass', [(r + .004, h - .026), (r + .004, h + .001)], 26, BRASS)); k.lathe(m, [(.022, .06), (.022, h - .12), (.05, h - .05), (.12, h - .03)], 12, c); [k.tube(m, [(0, 0, .16), (.12 * math.cos(a), .12 * math.sin(a), .07), (.27 * math.cos(a), .27 * math.sin(a), .015)], .017, 6, c, 1) for a in np.arange(4) / 4 * TAU + .78]
def bigtable(k, x, y, w, d, h=.75, c=OAK, rot=0, lc=None):
    with k.at(x, y, 0, rot): k.box('wood', -w / 2, w / 2, -d / 2, d / 2, h - .045, h, c); k.box('wood', -w / 2 + .06, w / 2 - .06, -d / 2 + .06, d / 2 - .06, h - .12, h - .045, c * .9); [k.box('wood', a * (w / 2 - .09) - .035, a * (w / 2 - .09) + .035, b * (d / 2 - .09) - .035, b * (d / 2 - .09) + .035, 0, h - .05, c * .9 if lc is None else lc) for a in (-1, 1) for b in (-1, 1)]
def chair(k, x, y, rot=0, kind='bentwood', c=WALNUT, seat=None):   # its sitter faces -y at rot 0
    with k.at(x, y, 0, rot):
        if kind == 'bentwood':
            k.cyl('wood', .2, .43, .455, 22, c if seat is None else seat); [k.tube('wood', [(a * .13, b * .13, .43), (a * .17, b * .18, .0)], .014, 6, c) for a in (-1, 1) for b in (-1, 1)]; k.tube('wood', [(-.17, .15, .44), (-.18, .2, .7), (-.13, .24, .88), (0, .25, .93), (.13, .24, .88), (.18, .2, .7), (.17, .15, .44)], .014, 7, c, 2); k.tube('wood', [(-.09, .17, .45), (-.09, .22, .68), (0, .235, .8), (.09, .22, .68), (.09, .17, .45)], .01, 6, c, 2); k.tube('wood', [(.15 * math.cos(a), .15 * math.sin(a), .24) for a in np.linspace(0, TAU, 14)], .009, 5, c)
        elif kind == 'rattan':
            k.rbox('fabric', -.21, .21, -.2, .2, .42, .46, .02, seat if seat is not None else H('b8c4b0')); [k.tube('wood', [(a * .18, b * .18, .43), (a * .19, b * .2, 0)], .014, 6, PINE) for a in (-1, 1) for b in (-1, 1)]; k.tube('wood', [(-.2, .18, .44), (-.2, .23, .75), (0, .26, .9), (.2, .23, .75), (.2, .18, .44)], .015, 7, PINE, 2); k.sheet('fabric', lambda u, v: ((u - .5) * .36 * (1 - .3 * v ** 3), .2 + .05 * v, .47 + .38 * v), 6, 6, seat if seat is not None else H('b8c4b0'))
        elif kind == 'metal':
            k.rbox('gloss', -.19, .19, -.18, .18, .43, .45, .008, c); [k.tube('gloss', [(a * .15, b * .15, .43), (a * .2, b * .21, 0)], .012, 6, c) for a in (-1, 1) for b in (-1, 1)]; k.tube('gloss', [(-.18, .16, .44), (-.17, .22, .8), (.17, .22, .8), (.18, .16, .44)], .012, 7, c, 1); k.box('gloss', -.05, .05, .19, .2, .45, .8, c)
        elif kind == 'shell':
            k.sheet('satin', lambda u, v: ((u - .5) * .46 * (1 - .15 * v), -.2 + .4 * np.clip(v * 2, 0, 1) + .06 * np.clip(v * 2 - 1, 0, 1), .44 + .04 * (np.abs(u - .5) * 2) ** 2 + .42 * np.clip(v * 2 - .9, 0, 1.1) ** 1.2 / 1.1), 9, 12, c); [k.tube('wood', [(a * .1, b * .1, .43), (a * .2, b * .21, 0)], .013, 6, OAK) for a in (-1, 1) for b in (-1, 1)]
        else:
            k.rbox('leather', -.2, .2, -.2, .2, .42, .48, .025, seat if seat is not None else c); [k.box('wood', a * .17 - .018, a * .17 + .018, b * .17 - .018, b * .17 + .018, 0, .43, c) for a in (-1, 1) for b in (-1, 1)]; [k.box('wood', a * .17 - .018, a * .17 + .018, .16, .19, .43, .9, c) for a in (-1, 1)]; [k.box('wood', -.17, .17, .165, .185, q, q + .06, c) for q in (.6, .72, .84)]
def stool(k, x, y, h=.75, c=WALNUT, m='wood', seat=None):
    with k.at(x, y): (k.lathe('leather', [(0, h - .05), (.17, h - .05), (.18, h - .02), (.16, h), (0, h + .008)], 20, seat) if seat is not None else k.cyl('wood' if m == 'wood' else 'gloss', .165, h - .035, h, 20, c)); [k.tube('gloss' if m != 'wood' else 'wood', [(a * .1, b * .1, h - .03), (a * .17, b * .17, 0)], .013, 6, c) for a in (-1, 1) for b in (-1, 1)]; k.tube('gloss' if m != 'wood' else 'wood', [(.2 * math.cos(a), .2 * math.sin(a), .25) for a in np.linspace(0, TAU, 17)], .009, 5, c)
def banquette(k, w, c=H('6a1f1c'), h=1.05, wood=WALNUT):
    k.box('wood', -w / 2, w / 2, -.5, 0, 0, .32, wood); n = max(1, round(w / .55)); q = w / n
    for i in range(n): x = -w / 2 + i * q; k.rbox('leather', x + .005, x + q - .005, -.54, -.12, .32, .47, .04, c); k.rbox('leather', x + .005, x + q - .005, -.16, -.02, .47, h - .06, .05, c); [k.ball('brass', x + q * f, -.158, z, .008, col=BRASS, seg=6) for f in (.25, .5, .75) for z in (.62, .82)] if h > .9 else None
    k.box('wood', -w / 2, w / 2, -.12, 0, h - .06, h, wood); k.tube('brass', [(-w / 2, -.08, h + .1), (w / 2, -.08, h + .1)], .012, 8, BRASS)
def armchair(k, x, y, rot=0, c=H('7a5a3a'), w=.75, m='leather'):
    with k.at(x, y, 0, rot): k.rbox(m, -w / 2 + .12, w / 2 - .12, -.38, .2, .2, .44, .06, c); k.rbox(m, -w / 2 + .08, w / 2 - .08, .12, .36, .2, .86, .09, c); [k.rbox(m, q * (w / 2 - .08) - .08, q * (w / 2 - .08) + .08, -.38, .32, .14, .62, .07, c * .95) for q in (-1, 1)]; [k.box('wood', a * (w / 2 - .08) - .02, a * (w / 2 - .08) + .02, b, b + .04, 0, .15, EBONY) for a in (-1, 1) for b in (-.34, .26)]
def cup(k, x, y, z, c=WHITE):
    with k.at(x, y, z): k.lathe('gloss', [(0, 0), (.055, .003), (.062, .012)], 16, c); k.lathe('gloss', [(.02, .006), (.034, .045), (.037, .06), (.033, .06), (.028, .045), (0, .044)], 14, c); k.lathe('satin', [(0, .05), (.031, .05)], 12, H('3a2010'))
def glassw(k, x, y, z, wine=True, red=True):
    with k.at(x, y, z): (k.lathe('glass', [(.032, 0), (.004, .006), (.004, .09), (.03, .12), (.038, .15), (.03, .2)], 12), k.lathe('gloss', [(0, .115), (.034, .14), (0, .141)], 10, H('5a0f18')) if red else None) if wine else k.lathe('glass', [(0, 0), (.032, 0), (.036, .1)], 12)
def setting(k, x, y, z, rot=0):
    with k.at(x, y, z, rot): k.lathe('gloss', [(0, .004), (.08, .004), (.125, .018), (.128, .018)], 22, WHITE); k.lathe('gloss', [(0, .01), (.06, .01), (.09, .022)], 18, WHITE * .95); k.box('steel', -.16, -.145, -.09, .09, 0, .004, STEEL); k.box('steel', .145, .16, -.09, .09, 0, .004, STEEL); k.rbox('fabric', -.035, .035, -.05, .05, .012, .03, .008, WHITE)
def coffee_machine(k, w=.8, c=STEEL, m='steel'):
    k.box(m, -w / 2, w / 2, -.5, -.05, .06, .44, c); k.box('gloss', -w / 2 + .03, w / 2 - .03, -.52, -.38, .3, .44, c * .5); k.box('steel', -w / 2, w / 2, -.55, -.1, 0, .07, STEEL * .6)
    for q in (-.22, .05, .3)[:2 + (w > .7)]:
        with k.at(q, -.46): k.cyl('chrome', .036, .2, .31, 14, STEEL); k.tube('satin', [(0, -.02, .22), (0, -.17, .2)], .014, 7, BLACK)
    for i in range(6): cup(k, -w / 2 + .1 + i * .12, -.2, .44); cup(k, -w / 2 + .1 + i * .12, -.2, .49) if i % 2 else None
def till(k, x, y, z, rot=180):
    with k.at(x, y, z, rot): k.box('satin', -.13, .13, -.1, .1, 0, .03, BLACK); k.box('satin', -.015, .015, -.0, .03, 0, .2, BLACK); 
    with k.at(x, y, z + .16, rot, 1, -20): k.box('gloss', -.17, .17, -.01, .01, 0, .24, BLACK); k.quad('screen', (-.155, -.012, .015), (.155, -.012, .015), (.155, -.012, .225), (-.155, -.012, .225), (1, 1, 1), (0, 0, 1, 1))
def fridge(k, w=1.3, h=2.05, d=.65, doors=2, fill=None, c=WHITE, n=5):   # an upright glass cooler, lit
    k.box('satin', -w / 2, w / 2, -d, 0, 0, .12, BLACK); [k.box('gloss', x, x + .04, -d, 0, .1, h, c) for x in (-w / 2, w / 2 - .04)]; k.box('gloss', -w / 2, w / 2, -.04, 0, .1, h, WHITE); k.box('gloss', -w / 2, w / 2, -d, 0, h - .18, h, c); k.box('neon', -w / 2 + .05, w / 2 - .05, -d - .004, -d, h - .15, h - .03, k.pick([H('2a6ab0'), H('c0392b'), H('3a8a5a'), WHITE]) * .25)
    for i in range(n): z = .14 + (h - .36) * i / n; k.box('steel', -w / 2 + .04, w / 2 - .04, -d + .1, -.04, z, z + .012, STEEL); (fill or packs)(k, -w / 2 + .05, w / 2 - .05, d - .14, z + .012, (h - .36) / n - .03)
    for i in range(doors): a = -w / 2 + .04 + i * (w - .08) / doors; b = a + (w - .08) / doors; frame(k, a, b, .12, h - .18, H('9a9c9e'), 'steel', .035, .03, -d + .03); k.quad('glass', (a, -d + .01, .13), (b, -d + .01, .13), (b, -d + .01, h - .18), (a, -d + .01, h - .18)); k.box('steel', b - .06, b - .045, -d - .04, -d - .02, .8, 1.3, STEEL)
    k.light(0, -d + .12, h - .22, w * 16, .08, COOL); k.box('lamp', -w / 2 + .05, w / 2 - .05, -d + .05, -d + .07, h - .2, h - .185, COOL * .5)
def gondola(k, x, y, L, h=1.5, n=4, fill=None, rot=90, c=H('e6e4de')):   # a free-standing double shelf
    with k.at(x, y, 0, rot):
        k.box('peg', -L / 2, L / 2, -.02, .02, 0, h, c); k.box('satin', -L / 2, L / 2, -.4, .4, 0, .12, c * .8)
        for sd in (0, 180):
            with k.at(0, 0, 0, sd):
                for i in range(n): z = .12 + (h - .15) * i / n; d = .4 if i == 0 else .34; k.box('satin', -L / 2, L / 2, -d, -.02, z, z + .02, c); k.box('gloss', -L / 2, L / 2, -d - .004, -d, z - .02, z + .025, k.pick([H('e2b01c'), H('c0392b'), WHITE])); f = fill[i % len(fill)] if isinstance(fill, (list, tuple)) else (fill or packs); f(k, -L / 2 + .02, L / 2 - .02, d - .03, z + .02, (h - .15) / n - .04)
def desk(k, x, y, rot=0, w=1.4, c=WHITEW, pc=True):
    with k.at(x, y, 0, rot):
        k.box('wood', -w / 2, w / 2, -.35, .35, .7, .73, c); [k.box('satin', a * (w / 2 - .05) - .02, a * (w / 2 - .05) + .02, -.32, .32, 0, .7, IRON) for a in (-1, 1)]; k.box('satin', -w / 2 + .06, w / 2 - .06, -.33, -.31, .35, .7, c * .9)
        if pc: k.box('satin', -.1, .1, -.05, .05, .73, .74, BLACK); k.box('satin', -.02, .02, -.01, .01, .74, .95, BLACK); k.box('satin', -.28, .28, -.02, .0, .86, 1.2, BLACK); k.quad('screen', (.27, .003, .87), (-.27, .003, .87), (-.27, .003, 1.19), (.27, .003, 1.19), (1, 1, 1), (0, 0, 1, 1)); k.box('satin', -.2, .2, .12, .25, .73, .745, BLACK)
        for _ in range(3): a = k.rnd(-w / 2 + .15, w / 2 - .15); k.box('matte', a - .1, a + .1, -.22, .06, .73, .73 + k.rnd(.004, .05), WHITE)
def swivel(k, x, y, rot=0, c=H('2b2d30')):
    with k.at(x, y, 0, rot): [k.tube('satin', [(0, 0, .1), (.28 * math.cos(a), .28 * math.sin(a), .05)], .017, 6, BLACK) for a in np.arange(5) / 5 * TAU]; k.cyl('chrome', .022, .08, .42, 10, STEEL); k.rbox('fabric', -.23, .23, -.23, .22, .42, .5, .035, c); k.rbox('fabric', -.21, .21, .19, .25, .56, 1.0, .03, c); k.box('satin', -.03, .03, .22, .25, .45, .7, BLACK)
def rug(k, x, y, w, d, c=H('7a2f28')): k.box('fabric', x - w / 2, x + w / 2, y - d / 2, y + d / 2, .001, .012, c); k.box('fabric', x - w / 2 + .12, x + w / 2 - .12, y - d / 2 + .12, y + d / 2 - .12, .012, .014, c * .5 + H('c9b07a') * .5); k.box('fabric', x - w / 2 + .2, x + w / 2 - .2, y - d / 2 + .2, y + d / 2 - .2, .014, .016, c * .8)
def ladder(k, x, z=2.4): [k.tube('wood', [(x + q, -.75, 0), (x + q, -.32, z)], .017, 6, OAK) for q in (-.2, .2)]; [k.tube('wood', [(x - .2, -.75 + .43 * i / 8, z * i / 8), (x + .2, -.75 + .43 * i / 8, z * i / 8)], .013, 6, OAK) for i in range(1, 8)]
def basket(k, x, y, z, r=.16, h=.2, c=H('b98a4a')):
    with k.at(x, y, z): k.lathe('wood', [(0, 0), (r * .8, 0), (r * .95, h * .5), (r, h), (r * .94, h), (r * .8, h * .3), (0, h * .3)], 26, c, True, 26, .02)
def stage(k, h=.45, d=.95, c=WHITEW, m='wood', x0=None, x1=None): x0 = -k.W / 2 + .05 if x0 is None else x0; x1 = k.W / 2 - .05 if x1 is None else x1; k.box(m, x0, x1, .06, d, h - .04, h, c); k.box(m, x0 + .02, x1 - .02, .08, d - .03, 0, h - .04, c * .9)   # the window's floor
def figure(k, x, y, c=H('3a3a40')):   # a soft standing shape, far back
    with k.at(x, y): k.ball('fabric', 0, 0, 1.62, .09, .1, .12, H('8a6a55'), 12); k.lathe('fabric', [(.0, .8), (.17, .8), (.17, 1.0), (.2, 1.3), (.19, 1.4), (.07, 1.48), (.05, 1.54)], 16, c); [k.tube('fabric', [(q * .09, 0, .85), (q * .1, 0, .02)], .08, 8, c * .4) for q in (-1, 1)]
