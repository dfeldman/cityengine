# rooms_sf.py -- San Francisco's bars, restaurants, hotels, office lobbies, galleries and museums (24 Dec). One function a family, a table of styles in it. All pictures on the walls are made up here.
from rooms_home import *
from rooms_home import _bust
from rooms_more import _down
from props import _ring
SP = lambda *a: bottles(*a, kind='spirit')
def painting(k, x, z, w, h, cols, kind, fr=None):   # a made-up picture: 0 sweeping bands, 1 stones in a row, 2 a net of lines, 3 hills
    k.box('matte', x - w / 2, x + w / 2, -.05, 0, z, z + h, cols[0])
    if fr is not None: frame(k, x - w / 2 - .05, x + w / 2 + .05, z - .05, z + h + .05, fr, 'satin', .05, .08)
    n = len(cols) - 1; a, b = k.rnd(0, 6), k.rnd(.6, 1.2)
    if kind in (0, 3):
        for i in range(n):
            q0 = .12 + .8 * i / n if kind == 0 else .72 - .62 * i / n
            f = (lambda u, t, q0=q0, i=i: (x - w / 2 + w * u, -.052 - .002 * i + 0 * u, z + h * np.clip(q0 + .11 * np.sin(u * 4 * b + a + i * .9) + (t * .62 / n if kind == 0 else t * 0 - (1 - t) * (q0 + .11 * np.sin(u * 4 * b + a + i * .9))), 0, 1)))
            k.sheet('matte', f, 40, 2, cols[i + 1], False)
    elif kind == 1:
        for i in range(n * 2): u = x - w / 2 + w * (i + .7) / (n * 2 + .4); k.ball('matte', u, -.055, z + h * (.32 + .3 * k.rnd()), w / (n * 4.6), .012, h * k.rnd(.12, .27), cols[1 + i % n], 20)
    else:
        for i in range(16): k.tube('matte', [(x - w / 2 + w * (i + .5) / 16 + .05 * w * math.sin(a + i * b + q * 5), -.06, z + h * (.05 + .9 * q)) for q in np.linspace(0, 1, 12)], .008 * max(w, 1), 5, cols[1 + i % n])
def screen_(k, x, z, w, i=0):   # a match on the screen: a pitch, players as dots
    h = w * .56; k.box('gloss', x - w / 2 - .03, x + w / 2 + .03, -.08, -.02, z - .03, z + h + .03, BLACK); g = [H('2f7a34'), H('c08a50'), H('9fc4dc')][i % 3]
    k.box('shade', x - w / 2, x + w / 2, -.085, -.08, z, z + h, g * .8); [k.box('shade', x + q * w - .006, x + q * w + .006, -.087, -.085, z, z + h * .8, WHITE * .8) for q in (-.3, 0, .3)]; k.box('shade', x - w / 2, x + w / 2, -.087, -.085, z + h * .8, z + h, g * .3)
    [k.box('shade', x + q - .012, x + q + .012, -.09, -.087, z + r, z + r + .06, k.pick([RED, WHITE, H('2a4aa8')])) for q, r in [(k.rnd(-.45, .45) * w, k.rnd(.08, .6) * h) for _ in range(9)]]; k.light(x, -.3, z + h / 2, 6, w * .5, COOL)
def pool(k, x, y, rot=0, felt=H('1f6a44'), wd=WALNUT):
    with k.at(x, y, 0, rot): k.box('wood', -.75, .75, -1.2, 1.2, .58, .8, wd); k.box('fabric', -.63, .63, -1.08, 1.08, .8, .805, felt); [k.box('wood', a - .07, a + .07, b - .07, b + .07, 0, .58, wd) for a in (-.6, .6) for b in (-1.05, 1.05)]; [k.ball('gloss', k.rnd(-.5, .5), k.rnd(-.9, .9), .833, .028, col=c, seg=10) for c in (WHITE, RED, H('d8a030'), H('2a4aa8'), BLACK, H('2a7a5a'), H('7a2a6a'))]; k.box('satin', -.2, .2, -.8, .8, 1.75, 1.95, felt * 1.2); k.box('shade', -.17, .17, -.77, .77, 1.745, 1.75, WARM * 1.5); k.light(0, 0, 1.72, 36, .5, WARM)
def cloth(k, x, y, r, c=WHITE, square=False, n=2, wine=True):   # a laid table under a cloth to the knee
    if square: k.rbox('fabric', x - r, x + r, y - r, y + r, .3, .75, .02, c)
    else: k.at(x, y).__enter__(); k.lathe('fabric', [(r + .05, .22), (r + .015, .6), (r, .745), (0, .75)], 40, c, True, 10, .018); k.T.pop()
    for i in range(n):
        a = i * TAU / n; q = r - .17; px, py = x + q * math.sin(a), y - q * math.cos(a); setting(k, px, py, .752, math.degrees(a)); glassw(k, x + (q - .13) * math.sin(a + .5), y - (q - .13) * math.cos(a + .5), .752, wine)
def lantern(k, x, y, z, r, c): k.tube('iron', [(x, y, k.H), (x, y, z + r * .8)], .006, 4, BLACK); k.ball('shade', x, y, z, r, r, r * .82, c, 18); [k.at(x, y).__enter__() and (k.cyl('brass', r * .45, z + s * r * .78 - .02, z + s * r * .78 + .02, 14, GILT), k.T.pop()) for s in (-1, 1)]; k.light(x, y, z - r, 14, r, WARM)

BARS = [  # hotel bar x2, cocktail x2, dive x2, sports x2, wine x2
    dict(shell=dict(floor='herring', fc=WALNUT, wall=('wood', H('5a3018')), ceil=H('c8b890')), side='B', wood=H('4a2412'), top=H('1c1a1a'), seat=H('2a5a50'), lamp='globe', z=2.5, metal=GILT),
    dict(shell=dict(floor='marble', fc=H('d8d4cc'), wall=('paint', H('233a5c')), dado=('wood', H('1a2438')), ceil=H('e8e4da')), side='L', wood=H('1d2a40'), top=H('e8e4dc'), seat=H('b8783a'), lamp='globe', z=2.4, metal=GILT),
    dict(shell=dict(floor='planks', fc=EBONY, wall=('paint', H('0f3a34')), dado=('wood', EBONY), ceil=H('1c2624'), cornice=False), side='R', wood=EBONY, top=H('2a4a40'), seat=H('7a1f3a'), lamp='dome', z=2.1, metal=BRASS),
    dict(shell=dict(floor='hex', fc=H('8a8078'), wall=('paint', H('4a1a34')), ceil=H('2a1420'), cornice=False), side='B', wood=H('2a1a20'), top=H('c89a78'), seat=H('c8643a'), lamp='globe', z=2.2, metal=BRASS),
    dict(shell=dict(floor='planks', fc=WALNUT * .7, wall=('wood', H('6a4a2c')), ceil=H('3a2c20'), cornice=False), side='L', wood=H('3a2212'), top=H('5a3418'), seat=H('8c1c1c'), lamp='dome', z=2.0, metal=IRON),
    dict(shell=dict(floor='concrete', fc=H('6a6660'), wall=('brick', H('b89a88')), ceil=H('2a2a2c'), cornice=False), side='R', wood=H('2a2a2c'), top=H('6a4024'), seat=H('1c1c20'), lamp='bulb', z=2.3, metal=IRON),
    dict(shell=dict(floor='planks', fc=OAK, wall=('paint', H('24446a')), dado=('wood', WALNUT), ceil=H('30363c'), cornice=False), side='B', wood=WALNUT, top=OAK, seat=H('c89a2a'), lamp='dome', z=2.4, metal=STEEL),
    dict(shell=dict(floor='concrete', fc=H('8a8680'), wall=('brick', H('c8a898')), ceil=H('3a3a3c'), cornice=False), side='R', wood=H('3a3a3c'), top=WALNUT, seat=H('a8281c'), lamp='dome', z=2.3, metal=IRON),
    dict(shell=dict(floor='planks', fc=OAK, wall=('paint', H('e4d8c4')), dado=None, beams=WALNUT, cornice=False), side='R', wood=OAK, top=WHITE, seat=H('5a1a2a'), lamp='globe', z=2.3, metal=BRASS),
    dict(shell=dict(floor='cement', fc=H('c8beb0'), wall=('stone', H('c8b8a0')), cornice=False), side='L', wood=H('5a1a2a'), top=H('d8cdb8'), seat=OAK, lamp='bulb', z=2.3, metal=IRON)]
def bars(k, v, paris):
    b = BARS[v]; sort, i = v // 2, v % 2; shell(k, **b['shell']); wc, tp, sc, side, mt = b['wood'], b['top'], b['seat'], b['side'], b['metal']; L = 4.4 if side == 'B' else 4.2; sg = -1 if side == 'L' else 1; other = 'R' if side == 'L' else 'L'; ou = -3 if side == 'L' else 3
    with (k.wall('B') if side == 'B' else k.wall(side, 3.5 * -sg)):   # behind the bar
        k.box('wood', -L / 2, L / 2, -.4, 0, 0, .95, wc); k.box('marble' if sort < 2 else 'wood', -L / 2, L / 2, -.42, 0, .95, .99, tp)
        if sort == 4: [k.at(q, 0).__enter__() and (winerack(k, ww, 2.6 + .1 * i, .3, wc), k.T.pop()) for q, ww in ([(-(L - .6) / 2, L - .6)] if i == 0 else [(-2.05, 1.3), (.75, 1.3)])]
        elif sort == 3: screen_(k, 0, 1.75, 1.9 if side == 'B' else 1.7, v); [screen_(k, q, 1.95, 1.05, v + 1 + (q > 0)) for q in (-1.55, 1.55)]; boards(k, L - .4, [1.35], .22, wc, fill=SP)
        else:
            mirror(k, 0, 1.1, L - .5, 1.75, sort == 0); boards(k, L - .3, [1.08, 1.52, 1.96], .24, wc, fill=SP); [k.box('shade', -L / 2 + .2, L / 2 - .2, -.03, -.025, z - .03, z - .01, (WARM if sort != 1 else [H('ffb060'), H('ff7a50')][i]) * .9) for z in (1.35, 1.79, 2.24)]
            if sort == 0: [k.box('brass', q - .04, q + .04, -.28, 0, 1.0, 2.95, GILT) for q in (-L / 2 + .06, 0, L / 2 - .06)]; k.box('brass', -L / 2, L / 2, -.3, 0, 2.93, 3.0, GILT)
        k.light(0, -.35, 2.7, 34, .2, WARM)
    with k.on(1):
        with (k.at(0, 4.75) if side == 'B' else k.at(sg * 1.2, 3.5, 0, -90 * sg)):
            counter(k, L - .3, 1.1, .55, 'wood', wc, 'marble' if sort in (0, 1, 4) else 'wood', tp); [glassw(k, q, -.35, 1.1, j % 2 == 0) for j, q in enumerate(np.linspace(-1.6, 1.6, 8))]; k.tube('brass', [(-L / 2 + .2, -.68, .2), (L / 2 - .2, -.68, .2)], .02, 8, mt)
            if sort in (2, 3): [k.tube('brass', [(-.4 + q * .13, -.2, 1.1), (-.4 + q * .13, -.2, 1.45), (-.4 + q * .13, -.29, 1.5)], .018, 8, BRASS) or k.box('satin', -.42 + q * .13, -.38 + q * .13, -.32, -.27, 1.5, 1.68, k.pick([RED, GILT, H('2a5a8a'), WHITE])) for q in range(5)]
            if sort < 2: bunch(k, 1.3, -.3, 1.1, [WHITE, H('d8783a'), H('b8305a'), H('e0a040')][v], .14, .4, 16); tablelamp(k, -1.45, -.28, 1.1, mt, .8)
            [(stool(k, q, -.98, .76, wc, 'metal', sc)) for q in np.linspace(-1.6, 1.6, 5)]; [pendant(k, q, -.3, b['z'], b['lamp'], mt, 15, WARM, .8) for q in (-1.3, 0, 1.3)]
            figure(k, .5, .45, H('e4e0d8') if sort < 2 else H('2a2a30'))
        s = -sg if side != 'B' else 1   # the tables' side
        if sort in (0, 1):
            for y in ((2.0, 3.6) if side != 'B' else (2.2,)):
                for x in ((s * 1.5,) if side != 'B' else (-1.5, 1.5)): lowtable(k, x, y, .6, .6, .5, tp, 0, 'marble', True); [armchair(k, x + q * .02, y + q * .68, 0 if q > 0 else 180, sc, .7, 'velvet') for q in (-1, 1)]; tablelamp(k, x, y, .5, mt, .6, 9); glassw(k, x + .15, y - .1, .5)
        elif sort == 4:
            for x, y in ((s * 1.5, 1.8), (s * 1.5, 3.4), (s * 1.4, 4.9)): k.at(x, y).__enter__(); k.cyl('wood', .27, 0, .95, 20, OAK * .8); [k.cyl('iron', .275, q, q + .05, 20, IRON) for q in (.1, .8)]; k.cyl('wood', .33, .95, .98, 24, wc); k.T.pop(); [glassw(k, x + q, y, .98) for q in (-.12, .12)]; bottle(k, x, y + .14, .98, H('1f3a24')); [stool(k, x, y + q, .7, wc, 'wood') for q in (-.6, .6)]
        elif sort == 2 or i: pool(k, s * 1.35, 3.0, 0, [H('1f6a44'), H('7a2430')][i if sort == 2 else 0], wc)
        else: [(table(k, x, y, .38, 1.05, 'wood', wc), [stool(k, x + q * .5, y, .75, wc, 'metal', sc) for q in (-1, 1)], glassw(k, x + .1, y, 1.05, False), glassw(k, x - .1, y - .1, 1.05, False)) for x, y in ((-1.45, 2.0), (1.45, 2.0), (0, 2.9))]
        if sort == 1: k.at(s * 1.5, 5.3).__enter__(); plant(k, 0, 0, 0, 1.1); k.T.pop()
    with k.wall(other, ou):   # the far side's wall
        if sort < 2: banquette(k, 4.4, sc, 1.05, wc); [painting(k, q, 1.5, .9, .9, [[H('e8dcc0'), H('b8783a'), H('2a5a50'), H('5a2a1a')], [H('1c2a38'), H('d8a060'), H('8ab0b0')], [H('d8c8a8'), H('7a1f3a'), H('0f3a34')], [H('2a1420'), H('e08a50'), H('c84a5a')]][v], (v + j) % 4, mt) for j, q in enumerate((-1.3, 0, 1.3))]; [sconce(k, q, 2.2) for q in (-.65, .65)]
        elif sort == 2:
            [picture(k, q, 1.5 + .12 * (j % 2), .42, .52, None, k.pick([EBONY, IRON, WALNUT])) for j, q in enumerate(np.linspace(-1.9, 1.9, 7))]; neon(k, -.9, 2.3, 1.0, .35, H('ff3a4a'), 0); neon(k, 1.0, 2.3, .9, .35, [H('3ac8ff'), H('ffb03a')][i], 1); k.at(-2.3 * (1 if side == 'R' else -1), 0).__enter__()   # a jukebox by the back
            k.rbox('gloss', -.4, .4, -.5, 0, 0, 1.45, .12, H('6a1f1c')); k.box('shade', -.32, .32, -.52, -.5, .8, 1.3, H('ffb050') * .9); [k.box('shade', q - .03, q + .03, -.52, -.5, .15, 1.3, H('ff5a7a') * .9) for q in (-.35, .35)]; k.T.pop()
        elif sort == 3: [screen_(k, q, 1.7, 1.5, v + j) for j, q in enumerate((-1.1, 1.1))]; [k.box('fabric', q - .28, q + .28, -.02, 0, 2.62, 3.0, c) for q, c in zip((-2, -1, 0, 1, 2), (RED, GILT, WHITE, H('2a4aa8'), H('2a7a5a')))]; banquette(k, 4.2, sc, 1.0, wc)
        else: [painting(k, q, 1.3, 1.0, 1.2, [H('efe6d4'), H('5a1a2a'), H('c8943a'), H('7a8a5a')], (j + i) % 4, OAK) for j, q in enumerate((-1.4, 0, 1.4))]
    if side != 'B': k.at(-sg * .9, k.D).__enter__(); (doorway(k, 1.0, 2.1, wc) if sort != 1 else curtain(k, -.9, .9, sc, .05, 2.9, -.15)); k.T.pop()
    if sort == 2: string_lights(k, 2.0)
    with k.on(2): [table(k, x, .55, .27, 1.05, 'wood', wc) or stool(k, x + .46, .6, .75, wc, 'metal', sc) for x in ((-1.5, 1.4) if sort > 1 else (1.5 * sg,))]

EATS = [dict(floor='square', fc=H('c8a890'), wall=('paint', H('f0e4c8')), dado=('wood', H('7a1c14'))), dict(floor='marble', fc=H('d8d0c0'), wall=('paint', H('1f5a4c')), dado=('wood', EBONY)),
    dict(floor='planks', fc=PINE, wall=('paint', H('efe8da')), cornice=False), dict(floor='concrete', fc=H('5a5a5c'), wall=('wood', H('3a2c24')), ceil=H('2c2c2e'), cornice=False),
    dict(floor='herring', fc=OAK, wall=('paint', H('ece4d2')), dado=('satin', H('f4efe4')), rose=True), dict(floor='planks', fc=WALNUT, wall=('paint', H('3a4a44')), dado=('wood', WALNUT * .8))]
def eats(k, v, paris):   # 0-1 a dim sum hall, 2-3 a sushi counter, 4-5 white cloths
    shell(k, **EATS[v]); i = v % 2; W, D = k.W, k.D
    if v < 2:
        red = [H('b8201c'), H('c83a24')][i]
        with k.wall('B'):
            k.box('brass', -1.5, 1.5, -.05, 0, .9, 2.9, GILT); k.box('damask', -1.4, 1.4, -.07, 0, 1.0, 2.8, red); k.tube('brass', [(.75 * math.cos(a), -.1, 1.9 + .75 * math.sin(a)) for a in np.linspace(0, TAU, 49)], .035, 8, GILT); [k.tube('brass', [(r * math.cos(a + r * 2), -.1, 1.9 + r * math.sin(a + r * 2)) for r in np.linspace(.08, .7, 12)], .018, 6, GILT) for a in np.arange(8) / 8 * TAU]
            k.at(1.95, 0).__enter__(); doorway(k, .9, 2.1, red); k.T.pop()
        with k.wall(['L', 'R'][i], [4.6, -4.6][i]): [k.box('steel', q - .6, q + .6, -.5, 0, 0, .75, STEEL) or k.box('shade', q - .58, q + .58, -.46, -.42, .78, 1.5, H('5ab0c8') * .55) or [fish(k, q + k.rnd(-.4, .4), -.48, k.rnd(.9, 1.4), .24, k.pick([H('c8643a'), H('8a9aa0')])) for _ in range(5)] or frame(k, q - .62, q + .62, .75, 1.55, STEEL, 'steel', .04, .52) for q in ((-.65, .65) if i else (0,))]
        with k.wall(['R', 'L'][i], [-3, 3][i]): [painting(k, q, 1.35, 1.0, 1.2, [H('e8dcc0'), H('5a7a7a'), H('2a4a50'), H('1c2a2c')], 3, GILT) for q in (-1.5, 0, 1.5)]
        with k.on(1):
            for j, (x, y) in enumerate(((-1.35, 2.1), (1.35, 2.6), (-1.3, 4.2), (1.35, 4.7))):
                cloth(k, x, y, .62, [WHITE, H('f0c8c0')][(i + j) % 2], False, 5, False)
                for q, h in ((-.14, 3), (.17, 2)):   # steamers
                    k.at(x + q, y + q * .3, .752).__enter__(); [k.cyl('wood', .12, a * .065, a * .065 + .06, 20, H('d8b078')) for a in range(h)]; [k.ball('satin', .05 * math.cos(a), .05 * math.sin(a), h * .065 + .012, .028, .028, .02, WHITE, 8) for a in np.arange(4) / 4 * TAU] if h == 2 else k.cyl('wood', .125, h * .065, h * .065 + .03, 20, H('c89858')); k.T.pop()
                [chair(k, x + .92 * math.sin(a), y - .92 * math.cos(a), 180 - math.degrees(a) + 0, 'bentwood', [H('6a1f14'), EBONY][i], red) for a in np.arange(5) / 5 * TAU + .3]
            for x, y in ((-1.35, 2.1), (1.35, 2.6), (-1.3, 4.2), (1.35, 4.7)): lantern(k, x, y, 2.55, .24, [H('e0301c'), H('f0a848')][i] * 1.1)
            with k.at(0, 3.3, 0, 90): k.box('steel', -.4, .4, -.25, .25, .15, .85, STEEL); [k.at(q, 0, .86).__enter__() and ([k.cyl('wood', .11, a * .065, a * .065 + .06, 18, H('d8b078')) for a in range(4)], k.T.pop()) for q in (-.22, .06, .3)]
            figure(k, .1, 5.0, H('7a1c1c'))
    elif v < 4:
        wd, dk = [(PINE, OAK), (H('5a3a28'), EBONY)][i]
        with k.wall('B'):
            k.box('wood', -2.4, 2.4, -.35, 0, 0, .9, wd); boards(k, 4.2, [1.35, 1.8], .24, dk, fill=[pots, SP]); [k.quad('fabric', (q - .3, -.42, 2.2), (q + .3, -.42, 2.2), (q + .3, -.42, 2.85), (q - .3, -.42, 2.85), [H('24406a'), H('8c2a20')][i]) for q in np.arange(-1.9, 2, .63)]; k.tube('wood', [(-2.3, -.42, 2.87), (2.3, -.42, 2.87)], .015, 6, dk)
        for w, u in (('L', 3), ('R', -3)):
            with k.wall(w, u): [k.box('wood', q - .02, q + .02, -.05, 0, 0, k.H, wd) for q in np.arange(-2.9, 3, .14 if i else .29)]; (painting(k, 0, 1.2, 1.5, 1.2, [[H('e8e2d4'), H('24406a'), H('8a9aa0')], [H('d8cdb8'), H('8c2a20'), BLACK]][i], [3, 1][(w == 'L') ^ i], dk) if (w == 'L') ^ i else None)
        with k.on(1):
            with k.at(0, 4.5):   # the counter, the cold case on it
                counter(k, 4.4, 1.0, .75, 'wood', wd, 'wood', [PINE * 1.1, WALNUT][i]); k.box('steel', -1.9, 1.9, -.3, -.02, 1.02, 1.06, STEEL); [k.box('satin', q - .1, q + .1, -.27, -.06, 1.06, 1.12, c) for q, c in zip(np.arange(-1.7, 1.8, .26), [H('e8643a'), H('b8283a'), H('f0d8c8'), H('e88a5a'), H('c83a3a'), H('f4ece0'), H('d8a030')] * 2)]; k.quad('glass', (-1.95, -.34, 1.02), (1.95, -.34, 1.02), (1.95, -.2, 1.32), (-1.95, -.2, 1.32))
                [(k.box('gloss', q - .17, q + .17, -.68, -.44, 1.01, 1.03, dk), [k.rbox('satin', q - .11 + j * .075, q - .06 + j * .075, -.6, -.52, 1.03, 1.075, .012, [H('e8643a'), WHITE, H('b8283a')][j % 3]) for j in range(3)], stool(k, q, -1.2, .68, dk, 'wood', [H('24406a'), H('b8483a')][i])) for q in np.linspace(-1.75, 1.75, 6)]
            figure(k, -.7, 5.0, WHITE); figure(k, .9, 5.05, WHITE) if i else None
            [pendant(k, q, 4.2, 2.15, ['globe', 'dome'][i], dk, 18, WARM, .8) for q in (-1.5, -.5, .5, 1.5)]
            for x in ((-1.6, 1.6) if i == 0 else (-1.6,)): bigtable(k, x, 2.0, .7, 1.1, .74, wd); [stool(k, x, 2.0 + q, .45, dk) for q in (-.85, .85)]; [setting(k, x, 2.0 + q, .75, 0 if q < 0 else 180) for q in (-.3, .3)]
            if i: lantern(k, 1.5, 2.0, 2.0, .3, H('ffd8a0'))
        spots(k, 3, 3, 14, WARM)
        with k.on(2): plant(k, [1.9, -1.9][i], .7, 0, .9)
    else:
        sc, wd = [(H('8a2430'), H('e4dcc8')), (H('b88a4a'), WALNUT)][i]
        for w, u in (('L', 3), ('R', -3)):
            with k.wall(w, u):
                if (w == 'L') != bool(i): banquette(k, 5.0, sc, 1.1, WALNUT); mirror(k, 0, 1.35, 3.6, 1.35, True); [sconce(k, q, 2.1) for q in (-2.1, 2.1)]
                else: [painting(k, q, 1.35, 1.1, 1.3, [[H('d8c8a8'), H('8a9a7a'), H('4a5a3a'), H('c8783a')], [H('24302c'), H('c8a060'), H('8a4a34'), H('e0d0b0')]][i], j * 3, GILT) for j, q in enumerate((-1.6, 1.6))]; sconce(k, 0, 2.0)
        with k.at(0, D): (panelwall(k, -2.4, -.9, [(1.15, 2.9)], 2, H('f4efe4')), doubledoor(k, wd, 1.5, 2.4, True)) if i == 0 else (k.at(-1.6, 0).__enter__() and (winerack(k, 3.2, 2.7, .32, WALNUT), k.T.pop()), k.light(0, -.5, 2.9, 26, .4, WARM))
        with k.on(1):
            for j, (x, y) in enumerate(((-1.45, 1.8), (1.4, 2.2), (-1.45, 3.4), (1.4, 3.9), (-1.45, 4.9)) if i == 0 else ((1.45, 1.8), (-1.3, 2.4), (1.45, 3.3), (-1.3, 4.3), (1.45, 4.8))):
                cloth(k, x, y, .42, WHITE, bool(i), 2); vase(k, x, y, .752, WHITE, .14, [H('b8303a'), H('f0d0c0')][i], 5); [chair(k, x, y + q * .78, 0 if q > 0 else 180, 'bentwood', [H('e0d4bc'), WALNUT][i], sc) for q in (-1, 1)]; candlestick(k, x + .15, y, .752, .14)
            (chandelier(k, 0, 3.3, 2.55, 10, .5, 110) if i == 0 else [pendant(k, x, y, 2.2, 'dome', BRASS, 20, WARM, .8) for x in (-1.3, 1.45) for y in (2.2, 4.2)]); figure(k, .1, 5.0, BLACK)
        with k.on(2): plant(k, [2.0, -2.0][i], .75, 0, 1.0)

def inn(k, v, paris):   # a smaller hotel's front room: a desk, keys, two chairs, somebody's cases
    st = [dict(floor='herring', fc=OAK, wall=('paint', H('d8dcd0')), dado=('wood', OAK)), dict(floor='checker', fc=WHITE, wall=('paper', H('c89a5a')), dado=('wood', H('4a2418'))), dict(floor='terrazzo', fc=H('d8d0c8'), wall=('paint', H('e08a6a')), cornice=False)][v]; shell(k, **st)
    wd, sc, mt = [(OAK, H('3a5a6a'), BRASS), (H('5a2c18'), H('6a1f24'), GILT), (WHITEW, H('2a7a78'), STEEL)][v]; m = [1, -1, 1][v]
    with k.at(-.4 * m, k.D): k.box('wood', -1.3, 1.3, -.06, 0, 0, 2.8, wd); [k.box('matte', -.95 + a * .24, -.76 + a * .24, -.065, -.06, 1.35 + b * .22, 1.52 + b * .22, wd * .3) or (k.box('brass', -.87 + a * .24, -.84 + a * .24, -.08, -.065, 1.39 + b * .22, 1.47 + b * .22, BRASS) if k.rnd() < .7 else None) for a in range(8) for b in range(4)] if v < 2 else painting(k, 0, 1.3, 1.7, 1.2, [H('f4e8d4'), H('2a7a78'), H('f0b040'), H('c8483a')], 0); k.light(0, -.5, 2.8, 20, .3, WARM); k.at(1.95 * m, 0).__enter__(); liftdoor(k, .95, 2.15, mt, mt) if v != 1 else doorway(k, 1.0, 2.1, wd); k.T.pop()
    with k.on(1):
        with k.at(-.4 * m, 4.6): counter(k, 2.6, 1.1, .6, 'wood', wd, 'marble', H('e8e4dc') if v else H('3a4a44')); tablelamp(k, -.95, -.3, 1.1, mt, .9); till(k, .6, -.25, 1.1); bunch(k, 0, -.3, 1.1, [WHITE, H('c83a4a'), H('f0b040')][v], .13, .36, 16); figure(k, .1, .45, H('24304a'))
        rug(k, 1.0 * m, 2.5, 2.2, 2.2, sc * .8); sofa(k, 1.95 * m, 2.6, -90 * m, 1.7, sc, 'velvet' if v == 1 else 'fabric', (WHITE,)); armchair(k, .7 * m, 1.9, 100 * m, [H('c8a070'), H('b88a4a'), H('f0e4d4')][v], .75, 'fabric'); lowtable(k, 1.1 * m, 2.7, .6, .6, .4, wd, 0, 'wood', True); bookpile(k, 1.1 * m, 2.7, .4, 3)
        for x, h, c in ((-1.3, .62, H('2a3a5a')), (-1.75, .5, H('b8642a'))): k.rbox('leather', x * m - .2, x * m + .2, 3.0, 3.25, .05, h, .04, c); [k.tube('steel', [(x * m + q, 3.2, h), (x * m + q, 3.2, h + .35)], .008, 5, STEEL) for q in (-.1, .1)]
        (chandelier(k, 0, 3, 2.6, 8, .4, 80) if v == 1 else [pendant(k, x * m, y, 2.4, 'globe', mt, 22) for x, y in ((1.1, 2.6), (-.9, 4.3), (0, 4.3))])
    with k.wall('L' if m < 0 else 'R', -3 * m): painting(k, 0 if m > 0 else 0, 1.5, 1.6, 1.1, [[H('dfe4e0'), H('7a9a9a'), H('3a5a5a'), H('24403c')], [H('e0cfa8'), H('8a5a3a'), H('5a7a5a'), H('2a3a2a')], [H('f0e4d4'), H('e0a040'), H('2a7a78')]][v], [3, 3, 1][v], mt)
    spots(k, 2, 3, 10, WARM)
    with k.on(2): plant(k, -1.9 * m, .8, 0, 1.1)

def whitecube(k, v, paris):   # a gallery: white, almost empty: 0 three big canvases and a stone, 1 a grey wall of small ones and a hanging form
    shell(k, ['concrete', 'planks'][v], [H('c4c2bc'), H('d8c8b0')][v], ('paint', H('f4f4f2')), cornice=False, ceil=WHITE, back=('paint', H('6a7078')) if v else None); P_ = [[H('f0ece0'), H('e0602a'), H('1f3a6a'), H('f0b8a0')], [H('16343a'), H('5ab0a0'), H('e8d8a0')], [H('e8c040'), H('c8382a'), H('2a2a30')], [H('dfe4ea'), H('2a4a8a'), H('8ab0d8'), H('1c2438')]]
    with k.wall('B'): painting(k, 0, .95, 2.9, 1.7, P_[0], 0) if v == 0 else [painting(k, (a - 1.5) * 1.1, 1.0 + b * .85, .7, .6, P_[(a + b) % 4], (a * 3 + b) % 4, WHITE) for a in range(4) for b in range(2)]
    with k.wall('L', 3): painting(k, -.3, .9, 2.0, 1.8, P_[1 + v], 1 + v)
    with k.wall('R', -3): painting(k, .4, 1.0, 1.4, 1.7, P_[3 - v], 3 - v * 3)
    with k.on(1):
        if v == 0: k.box('matte', .55, 1.25, 3.0, 3.7, 0, .75, WHITE); k.ball('marble', .9, 3.35, 1.05, .26, .2, .32, H('8a8f94'), 24, .06); k.ball('marble', .97, 3.3, 1.45, .14, .12, .13, H('d8cdb8'), 20, .05)
        else: k.sheet('satin', lambda a, b: (.45 * np.cos(a * TAU) * (1 + .4 * np.sin(b * 6)), 3.2 + .3 * np.sin(a * TAU + b * 4), 1.3 + 1.3 * b), 40, 20, H('c8482a')); k.tube('iron', [(0, 3.2, 2.6), (0, 3.2, k.H)], .005, 4, BLACK)
        benches(k, -.8 if v == 0 else 1.1, 3.6, 1.5, 0, OAK); figure(k, [-1.0, -1.3][v], 4.6, [H('5a2a24'), H('24304a')][v])
    [track(k, y, 5, 26, NEUT, WHITE, None, None, (0, 1.0)) for y in (2.2, 4.2)]
    with k.on(2): k.box('matte', 1.2, 2.2, .7, 1.1, 0, .95, WHITE); [k.box('pack', 1.35 + q * .2, 1.5 + q * .2, .8, 1.0, .95, .97, WHITE) for q in range(3)]

def slabs(k, st, zs=(2.1, 4.2, 6.3), dx=1.5, m='marble', walls='LRB'):   # a hall's walls in big slabs
    for w in walls:
        L = k.W if w == 'B' else k.D
        with k.wall(w, 0 if w == 'B' else k.D / 2 if w == 'L' else -k.D / 2): [k.box('matte', u - .008, u + .008, -.004, 0, 0, k.H, st * .4) for u in np.arange(-L / 2 + dx, L / 2, dx)]; [k.box('matte', -L / 2, L / 2, -.004, 0, z - .008, z + .008, st * .4) for z in zs]
def gates(k, x0, n, y, m=STEEL):
    for i in range(n + 1): x = x0 + i * .95; k.rbox('steel', x - .09, x + .09, y - .7, y + .7, 0, 1.0, .03, m); k.box('neon', x - .03, x + .03, y - .6, y - .4, 1.0, 1.006, H('3ac060') * .6); (k.quad('glass', (x + .1, y, .25), (x + .46, y, .25), (x + .46, y, 1.3), (x + .1, y, 1.3)), k.quad('glass', (x + .5, y, .25), (x + .85, y, .25), (x + .85, y, 1.3), (x + .5, y, 1.3))) if i < n else None
def austere(k, v, paris):   # an office tower's lobby: stone, a desk, gates, one great picture, nothing else. 0 travertine, 1 black granite, 2 white marble and bronze
    W, HH, D = k.W, k.H, k.D; st, fl, dk, mt = [(H('d0b890'), H('b8a888'), H('6a5238'), BRASS), (H('34363a'), H('56585c'), H('d8d4cc'), STEEL), (H('e6e4e0'), H('b4b2ae'), H('6a4428'), H('8a6238'))][v]; m = [1, -1, 1][v]
    shell(k, 'marble', fl, ('stone' if v == 0 else 'marble', st), cornice=False, ceil=[H('ece6da'), H('8a8c90'), H('f0f0ee')][v], skirting=None); slabs(k, st, [(2.8, 5.6), (1.7, 3.4, 5.1, 6.8), (4.2,)][v], [1.5, 3.0, 2.0][v])
    art = [[H('e8e0cc'), H('c8502a'), H('e0963a'), H('2a4a5a'), H('7a2a24')], [H('dcd8cc'), H('1c4a8a'), H('5a9ac0'), H('e0b040')], [H('1f3a4a'), H('d8b060'), H('c86a3a'), H('e8dcc0')]][v]
    if v == 1:   # the picture fills a side wall, the lifts are at the back
        with k.wall('L', 6.8): painting(k, 0, 1.4, 6.4, 4.6, art, 0); [k.light(q, -1.6, 7.6, 170, .5, NEUT) for q in (-2, 0, 2)]
    else:
        with k.wall('B'): painting(k, [-1.6, 0][v // 2], 2.6, [6.0, 7.2][v // 2], 4.4, art, [1, 3][v // 2]); [k.light(q, -1.8, 7.8, 170, .5, NEUT) for q in (-3, 0, 2.4)]
    with (k.at(0, D) if v == 1 else k.wall(['R', None, 'L'][v], [-9.5, 0, 9.5][v])):   # lifts in a dark band
        k.box('marble', -4.4, 4.4, -.05, 0, 0, 3.3, dk * (.35 if v == 1 else 1)); [k.at(x, -.05).__enter__() and (liftdoor(k, 1.4, 2.6, mt, mt, WARM), k.T.pop()) for x in (-3, -1, 1, 3)]; k.box('shade', -4.4, 4.4, -.1, -.05, 3.3, 3.36, WARM)
    with k.on(1):
        with k.at([-2.4, 2.6, 0][v], [9.6, 8.4, 10.4][v]): w = [2.0, 1.7, 2.4][v]; k.box('marble', -w, w, -1.0, -.1, 0, 1.12, dk); k.box('marble', -w - .08, w + .08, -1.06, -.04, 1.12, 1.2, [WHITE, dk, H('2a2622')][v]); k.box('shade', -w + .05, w - .05, -1.02, -1.0, .03, .07, WARM); [k.box('gloss', q - .25, q + .25, -.4, -.36, 1.2, 1.5, BLACK) for q in (-.8, .8)]; figure(k, 0, .4, H('1c2030')); vase(k, w - .35, -.6, 1.2, BLACK, .5, WHITE, 12)
        gates(k, [1.4, -5.0, -5.4][v], [4, 4, 2][v], [9.4, 9.0, 9.8][v], mt); gates(k, 3.4, 2, 9.8, mt) if v == 2 else None
        with k.at([3.6, -.5, -3.2][v], [4.6, 4.8, 5.0][v], 0, [90, 0, 90][v]): k.box('marble' if v != 2 else 'leather', -1.5, 1.5, -.32, .32, .16, .46, dk if v != 2 else H('3a2a20')); k.box('matte', -1.3, 1.3, -.22, .22, 0, .16, BLACK)
        for x, y, c in [((-.6, 6.6, H('2a3040')),), ((1.0, 5.6, H('5a4a3a')), (.4, 5.7, H('24262c'))), ((2.4, 6.0, H('3a3a44')),)][v]: figure(k, x, y, c)
    if v == 0: [k.box('shade', x - .06, x + .06, 1, D - 1, HH - .02, HH - .005, WARM * 1.6) for x in (-4, 0, 4)]
    elif v == 1: [k.box('shade', -5.5, 5.5, y - .05, y + .05, HH - .02, HH - .005, NEUT * 1.8) for y in np.arange(1.5, D, 2.2)]
    else: [_down(k, x, y, HH, 90, WARM) for x in (-4, 0, 4) for y in (2.5, 6, 9.5, 13)]
    spots(k, 3, 5, 80, NEUT)
def mhotel(k, v, paris):   # a new hotel's lobby: 0 pale oak and blue, 1 dark green and brass
    W, HH, D = k.W, k.H, k.D; wall, wd, mt = [(H('e8e2d6'), OAK, BLACK), (H('1f4038'), WALNUT, BRASS)][v]; shell(k, ['terrazzo', 'marble'][v], [H('dcd6cc'), H('8a8478')][v], ('paint', wall), cornice=False, ceil=[H('f4f0e8'), H('2a3a34')][v], skirting=None); m = [1, -1][v]
    for w in 'LRB':
        L = W if w == 'B' else D
        with k.wall(w, 0 if w == 'B' else D / 2 if w == 'L' else -D / 2): [k.box('wood', u, u + .1, -.12, 0, [0, 3.4][w != 'B'], [HH, HH, 5.2][2 if w == 'B' else v], wd) for u in np.arange(-L / 2 + .05, L / 2, .24)] if w == 'B' or (w == 'L') == (m > 0) else (painting(k, 0, 2.6, 4.4, 3.4, [[H('dfe8ec'), H('2a5a8a'), H('7ab0c8'), H('f0a070')], [H('d8c090'), H('1f4038'), H('b8502a'), H('5a7a5a')]][v], [0, 1][v]), [k.light(q, -1.4, 7.2, 110, .4, NEUT) for q in (-1.5, 1.5)])
    with k.wall('B'): k.box('shade', -W / 2, W / 2, -.2, -.13, 5.2, 5.28, WARM); [k.at(x, -.12).__enter__() and (liftdoor(k, 1.3, 2.5, mt, mt), k.T.pop()) for x in (3.2 * m, 5.0 * m)]
    with k.on(1):
        for x in (-3.0 * m, -.4 * m):   # two islands of a desk
            with k.at(x, 11.4): k.rbox('wood' if v == 0 else 'marble', -1.0, 1.0, -.8, 0, 0, 1.1, .12, [H('b8c8cc'), H('2a2a28')][v]); k.box('marble', -1.06, 1.06, -.84, .04, 1.1, 1.15, WHITE); tablelamp(k, -.7, -.4, 1.15, mt, 1.1); figure(k, .3, .5, H('24304a'))
        c1, c2 = [(H('2a5078'), H('d89a5a')), (H('b8683a'), H('d8c8a0'))][v]; rug(k, 0, 5.4, 6.2, 4.6, [H('b8c4c4'), H('5a4a34')][v])
        sofa(k, -2.4 * m, 5.4, 90 * m, 2.8, c1, 'velvet', (c2, WHITE)); sofa(k, .2, 7.2, 0, 2.6, c1, 'velvet', (c2,)); [armchair(k, 2.2 * m, y, -90 * m, c2, .9, 'fabric') for y in (4.4, 5.8)]; lowtable(k, 0, 5.3, 1.4, 1.0, .36, WHITE, 0, 'marble', True); bookpile(k, .2, 5.2, .36, 4)
        for i in range(17): a = i * 2.4; r = .28 * math.sqrt(i); z = 4.4 + 1.6 * k.rnd(); x, y = r * math.cos(a) * 1.6, 5.6 + r * math.sin(a) * 1.6; k.tube('iron', [(x, y, HH), (x, y, z)], .006, 4, BLACK); k.ball('shade', x, y, z, .13 + .07 * k.rnd(), col=WARM * 1.1, seg=16)
        k.light(0, 5.6, 4.2, 420, 1.4, WARM); [tree(k, x, y, 3.4, 1.5, [WHITE, BLACK][v]) for x, y in ((-5.0, 8.6), (5.0, 7.8))]; figure(k, 1.6 * m, 9.2, H('6a3a2a'))
    spots(k, 4, 5, 70, WARM)
    with k.on(2): tree(k, 5.0 * m, 1.0, 1.8, 1.0, [WHITE, BLACK][v])
def musehall(k, v, paris):   # 0 a stone hall with columns, statues and a stair; 1 a whale over glass cases
    W, HH, D = k.W, k.H, k.D; st = [H('e0d6c0'), H('dfe6e8')][v]; shell(k, ['checker', 'concrete'][v], [WHITE, H('b8b8b4')][v], ('stone' if v == 0 else 'paint', st), cornice=False, ceil=H('f0ece2'), skirting=None)
    if v == 0:
        slabs(k, st, (1.4, 2.8, 4.2, 5.6, 7.0), 1.5)
        for s in (-1, 1):
            for y in (2.2, 5.4, 8.6, 11.8): k.at(s * 4.0, y).__enter__(); k.box('marble', -.5, .5, -.5, .5, 0, .3, st); k.lathe('stone', [(.42, .3), (.44, .42), (.36, .55), (.31, 6.6), (.4, 6.8), (.5, 7.0)], 28, st, True, 14, .02); k.box('stone', -.55, .55, -.55, .55, 7.0, 7.3, st); k.T.pop()
            k.box('stone', s * 4.0 - .5, s * 4.0 + .5, 0, D, 7.3, HH, st)
        with k.at(0, D): [k.box('marble', -2.6, 2.6, -4.2 + i * .32, 0, i * .17, (i + 1) * .17, H('efe8d8')) for i in range(11)]; k.box('damask', -1.1, 1.1, -.05, 0, 1.9, 7.2, H('8c2420')); painting(k, 0, 2.9, 2.0, 3.0, [H('d8c090'), H('7a8a6a'), H('3a4a3a'), H('24302c')], 3, GILT); [k.light(q, -1.5, 7.4, 120, .4, NEUT) for q in (-1, 1)]
        with k.on(1):
            for s, y in ((-1, 4.0), (1, 4.8), (-1, 8.4), (1, 9.0)): k.at(s * 2.3, y).__enter__(); k.box('marble', -.38, .38, -.38, .38, 0, 1.15, H('6a5a4a')); _bust(k, 1.15); k.light(0, -.8, 5.5, 50, .3, NEUT); k.T.pop()
            [k.box('fabric', s * 5.2 - .5, s * 5.2 + .5, 7.0, 7.03, 3.0, 6.6, c) for s, c in ((-1, H('24406a')), (1, H('c8783a')))]; benches(k, 0, 5.2, 2.2, 0, WALNUT); figure(k, .7, 7.4, H('5a2a24')); figure(k, -.4, 8.6, H('2a3a4a'))
    else:
        c = H('4a6a7a'); body = lambda a, b: (.95 * np.sin(np.pi * np.clip(b, .02, .98)) ** .6 * (1 - .35 * b) * np.cos(a * TAU) * 1.0, 2.6 + 9 * b, 5.9 + .5 * np.sin(b * 3) + .85 * np.sin(np.pi * np.clip(b, .02, .98)) ** .6 * (1 - .45 * b) * np.sin(a * TAU))
        with k.on(1):
            k.sheet('satin', body, 40, 48, c); [k.sheet('satin', lambda a, b, s=s: (s * (.7 + 1.7 * a), 5.0 + 1.2 * a + .7 * (b - .5) * (1 - .6 * a), 5.6 - .5 * a + 0 * b), 10, 6, c * .9) or k.sheet('satin', lambda a, b, s=s: (s * 1.5 * a, 11.4 + .9 * a + .7 * (b - .5) * (1 - .5 * a), 6.3 + .2 * a + 0 * b), 10, 6, c * .9) for s in (-1, 1)]; [k.tube('iron', [(0, y, HH), (0, y, 6.7)], .012, 4, BLACK) for y in (4.6, 9.0)]
            for j, (x, y) in enumerate(((-3.2, 4.2), (3.2, 4.8), (-3.2, 8.4), (3.2, 9.0))):
                k.box('satin', x - .9, x + .9, y - .5, y + .5, 0, .8, H('24404a')); [k.quad('glass', *p) for p in (((x - .9, y - .5, .8), (x + .9, y - .5, .8), (x + .9, y - .5, 1.9), (x - .9, y - .5, 1.9)),)]; k.box('satin', x - .92, x + .92, y - .52, y + .52, 1.9, 1.96, H('24404a')); [k.ball('marble', x + q, y, .8 + r, r, r, r, k.pick([H('d8a878'), H('8ab0b0'), H('c86a4a'), H('e8dcc0')]), 14, .15) for q, r in ((-.55, .16), (0, .24), (.5, .19))]; k.light(x, y, 1.86, 24, .5, NEUT)
            figure(k, -1.0, 6.2, H('b8402a')); figure(k, -.4, 6.3, H('2a4a6a')); figure(k, 1.1, 8.0, H('3a3a3a'))
        with k.wall('L', 7): painting(k, 0, 1.2, 9, 5, [H('a8ccd4'), H('5a9aa8'), H('2f6f84'), H('1f4a60')], 3)
        with k.wall('R', -7): painting(k, 0, 1.2, 9, 5, [H('f0d8b0'), H('d89a5a'), H('8a5a3a'), H('4a3a34')], 3)
        with k.wall('B'): k.box('matte', -2, 2, -.05, 0, 0, 3.2, H('2a3a40')); balustrade(k, -6, 6, -.6, 3.6); k.box('satin', -6, 6, -.65, 0, 3.4, 3.6, WHITE)
    [_down(k, x, y, HH, 110, NEUT) for x in (-3, 0, 3) for y in (2.5, 6, 9.5, 13)]

def extend3(P, S, add):   # San Francisco's alone; at the end, with seeds of their own
    for i, (kind, fn, vs) in enumerate((('hotelbar', bars, (0, 1)), ('cocktail', bars, (2, 3)), ('dive', bars, (4, 5)), ('sportsbar', bars, (6, 7)), ('winebar', bars, (8, 9)), ('dimsum', eats, (0, 1)), ('sushi', eats, (2, 3)), ('whitecloth', eats, (4, 5)), ('inn', inn, (0, 1, 2)), ('gallery', whitecube, (0, 1)),
        ('hotel', hotel, (0,)), ('mhotel', mhotel, (0, 1)), ('tower', austere, (0, 1, 2)), ('musehall', musehall, (0, 1)))): add(S, kind, fn, vs, 430 + i)
