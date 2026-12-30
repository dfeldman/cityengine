# rooms.py -- the shops: one function a trade, v = the layout. Layer 0: the shell and what stands against it; k.on(1): what stands free; k.on(2): the window's display.
# ROOMS lists every room of each city: (id, kind, function, layout, seed). `kind` is what runtime/geo/shop_rooms.hpp picks by.
import math, numpy as np
from props import *

def rows(fn, gap=.12, deep=.16):   # goods in ranks over a board: fn(k, x, y, z)
    def f(k, x0, x1, d, z, h):
        n, m = max(1, int((x1 - x0) / gap)), max(1, int(d / deep))
        for i in range(n):
            for j in range(m): fn(k, x0 + (i + .5) * (x1 - x0) / n, -d + (j + .5) * d / m, z)
    return f
def trays(kinds=None, w=.32):   # cakes by the tray, one kind a tray
    def f(k, x0, x1, d, z, h):
        n = max(1, int((x1 - x0) / w))
        for i in range(n):
            a = x0 + i * (x1 - x0) / n; b = a + (x1 - x0) / n; t = k.pick(kinds) if kinds else int(k.r.integers(7)); c = k.pick(CAKEC); k.box('gloss', a + .01, b - .01, -d + .01, -.02, z, z + .012, k.pick([WHITE, BRASS, BLACK])); nx, ny = max(2, int((b - a) / .088)), max(2, int(d / .13))
            for p in range(nx):
                for q in range(ny): pastry(k, a + (p + .5) * (b - a) / nx, -d + .02 + (q + .5) * (d - .04) / ny, z + .012, t, c)
            k.box('matte', a + .06, a + .13, -d - .001, -d + .004, z + .012, z + .05, WHITE)
    return f
def breads(kind, gap=.13, deep=.3, rot=0, up=1):
    def f(k, x0, x1, d, z, h):
        n = max(1, int((x1 - x0) / gap)); m = max(1, int(d / deep))
        for i in range(n):
            for j in range(m):
                for q in range(up): bread(k, kind, x0 + (i + .5) * (x1 - x0) / n + k.rnd(-.01, .01), -d + (j + .5) * d / m, z + q * .055, rot + k.rnd(-9, 9))
    return f
def baguettes(k, w=1.0, h=.75, n=16):   # standing in a rack on the wall
    k.box('wood', -w / 2, w / 2, -.3, 0, 0, .06, OAK); k.box('wood', -w / 2, w / 2, -.3, -.28, .06, .26, OAK); k.box('wood', -w / 2, w / 2, -.02, 0, 0, h, OAK * .8)
    for i in range(n):
        with k.at(-w / 2 + (i + .5) * w / n, -.13 + k.rnd(-.06, .06), .36, 0, 1, 80 + k.rnd(-4, 4)): bread(k, 'baguette', 0, 0, 0, 0, 1.0)
def hooks(k, w, h, items, dx=.2, dz=.3):   # a pegboard hung with things
    k.box('peg', -w / 2, w / 2, -.02, 0, 0, h, H('d8d0c0')); nx, nz = int(w / dx), int(h / dz)
    for i in range(nx):
        for j in range(nz): items(k, -w / 2 + (i + .5) * w / nx, -.05, h - .06 - j * h / nz)
def blister(k, x, y, z): w = k.rnd(.05, .08); h = k.rnd(.14, .22); k.box('pack', x - w, x + w, y - .02, y + .01, z - h, z, (1, 1, 1), cellof(int(k.r.integers(64)), 8))
def tool(k, x, y, z):
    c = k.pick(BRIGHT); t = int(k.r.integers(4))
    if t == 0: k.tube('wood', [(x, y, z), (x, y, z - .2)], .012, 6, PINE); k.box('steel', x - .05, x + .05, y - .015, y + .015, z - .02, z + .02, STEEL)
    elif t == 1: k.tube('gloss', [(x, y, z), (x, y, z - .1)], .014, 7, c); k.tube('steel', [(x, y, z - .1), (x, y, z - .22)], .004, 5, STEEL)
    elif t == 2: [k.tube('gloss', [(x + q * .01, y, z - .08), (x + q * .035, y, z - .14), (x + q * .03, y, z - .22)], .009, 6, c, 1) for q in (-1, 1)]; k.tube('steel', [(x, y, z), (x, y, z - .08)], .012, 6, STEEL)
    else: blister(k, x, y, z)
def goodsmix(k, x0, x1, d, z, h): k.pick([packs, cans, jars, lambda *a: bottles(*a, kind='spirit')])(k, x0, x1, d, z, h)
def cosmetics(k, x0, x1, d, z, h):
    x = x0 + .04
    while x < x1 - .04:
        c = k.pick([WHITE, H('e9c9c0'), H('2a2a2c'), H('c9b27a'), H('8fb0a0'), H('d98aa0')]); t = k.rnd() < .5; q = min(h * .85, k.rnd(.08, .19))
        for _ in range(int(k.r.integers(2, 6))):
            if x > x1 - .04: return
            for y in (-d + .05, -d * .45):
                with k.at(x, y, z): (k.lathe('gloss', [(0, 0), (.026, 0), (.026, q * .72), (.012, q * .78), (.012, q), (0, q)], 10, c) if t else k.box('gloss', -.025, .025, -.02, .02, 0, q, c))
            x += .063
def giftmix(k, x0, x1, d, z, h): k.pick([pots, packs, books, pots, lambda k, a, b, d, z, h: [plant(k, a + .2 + i * .4, -d * .5, z, .22) for i in range(int((b - a - .2) / .4))]])(k, x0, x1, d, z, h)
def hang(k, x0, x1, y, z, fn, n):
    for i in range(n): fn(k, x0 + (x1 - x0) * (i + .5) / n, y, z)

# ------------------------------------------------------------------ food
def boulangerie(k, v, paris):
    st = [dict(floor='cement', fc=WHITE, wall=('paint', H('efe2c8')), dado=('marble', H('e9dcc8')), panels=H('d9c49a')), dict(floor='checker', fc=WHITE, wall=('metro', WHITE), dado=None), dict(floor='planks', fc=OAK, wall=('paint', H('3c4a48')), dado=('wood', OAK)), dict(floor='hex', fc=WHITE, wall=('paint', H('d9e2de')), dado=('satin', H('7fa09a')), panels=WHITE)][v]
    shell(k, **st); wc = [CHERRY, WALNUT, PINE, H('7fa09a')][v]; m = 'wood' if v < 3 else 'satin'
    for i, x in enumerate((-1.55, 0, 1.55)):   # the bread wall
        with k.at(x, k.D): 
            if (i == 1) != (v == 1): shelves(k, 1.5, 2.45, .34, 4, wc, m, [breads('boule', .27), breads('loaf', .16), breads('boule', .26), breads('roll', .11, .12)], .85, crown=v in (0, 3))
            else: k.box(m, -.75, .75, -.36, 0, 0, .85, wc); [k.wall for _ in ()]; k.at(0, 0, .88).__enter__(); baguettes(k, 1.45, .95, 17); k.T.pop(); k.box(m, -.75, .75, -.2, 0, 2.1, 2.14, wc); breads('loaf', .17)(k, -.7, .7, .3, 2.14, .3)
    with k.wall('L', 3.2): boards(k, 2.6, [1.35, 1.8, 2.25], .24, wc, fill=[jars, packs, packs])
    with k.wall('R', -3.1): board(k, -.5, 1.35, .8, 1.1) if v % 2 else mirror(k, -.4, 1.2, 1.0, 1.3, True, True); picture(k, .9, 1.4, .5, .65)
    with k.on(1):
        L = [3.7, 2.4, 3.6, 4.2][v]; x = [.35, -1.1, -.4, 0][v]; y = [3.3, 3.2, 3.6, 3.4][v]
        with k.at(x, y): vitrine(k, L, 1.28, .8, [trays(), trays([0, 1, 3, 6])], .5, wc, m, 2, True, v in (0, 3)); [cake(k, q, -.3, 1.305) for q in np.linspace(-L / 2 + .3, L / 2 - 1.0, 3)]; till(k, L / 2 - .35, -.35, 1.305); basket(k, L / 2 - .8, -.35, 1.305, .15, .1); [bread(k, 'roll', L / 2 - .8 + k.rnd(-.07, .07), -.35 + k.rnd(-.07, .07), 1.37) for _ in range(6)]
        if v == 1:
            with k.at(1.75, 4.6, 0, -90): vitrine(k, 2.4, 1.28, .75, [breads('croissant', .14, .15), breads('choc', .1, .16)], .5, wc, m)
        if v == 2: table(k, 1.75, 2.2, .3); chair(k, 1.75, 2.75, 0); cup(k, 1.7, 2.15, .73)
        for q in ((-1.2, 0, 1.2) if v != 2 else (-1.5, -.5, .5, 1.5)): pendant(k, q + x * .4, y - .4, 2.35, ['globe', 'dome', 'rattan', 'globe'][v], [WHITE, H('2a4a44'), PINE, WHITE][v], 30)
    with k.on(2):
        stage(k, .55, .85, wc, m)
        for i, q in enumerate(np.linspace(-2.0, 2.0, 7)):
            if i % 3 == 0: basket(k, q, .45, .55, .24, .24); [bread(k, 'baguette', q + k.rnd(-.13, .13), .45, .85, k.rnd(-15, 15), 1) if False else _stand(k, q + k.rnd(-.12, .12), .45 + k.rnd(-.1, .1), .85) for _ in range(6)]
            elif i % 3 == 1: [breads('croissant', .16, .15)(k, -.3, .3, .5, 0, .2) for k_ in ()]; tr(k, q, .45, .55, 'croissant')
            else: cake(k, q - .13, .5, .55, .12, .1); cake(k, q + .16, .32, .55, .09, .06)
        if v in (1, 2): k.box('wood', -2.3, 2.3, .25, .5, 1.45, 1.48, wc); breads('boule', .3)(k, -2.2, 2.2, -.5, 1.48, .3) if False else [bread(k, 'boule', q, .38, 1.48) for q in np.linspace(-2.1, 2.1, 9)]
    k.light(0, 1.5, 3.2, 60, 1.2, NEUT)
def _stand(k, x, y, z):
    with k.at(x, y, z, k.rnd(0, 360), 1, 82): bread(k, 'baguette', 0, 0, 0)
def tr(k, x, y, z, kind, w=.5, d=.42):
    k.box('gloss', x - w / 2, x + w / 2, y - d / 2, y + d / 2, z, z + .012, BRASS)
    for i in range(3):
        for j in range(3): bread(k, kind, x - w / 2 + (i + .5) * w / 3, y - d / 2 + (j + .5) * d / 3, z + .012, k.rnd(-12, 12))
def patisserie(k, v, paris):
    st = [dict(floor='marble', fc=WHITE, wall=('paint', H('e9c9c4')), panels=WHITE, dado=('satin', H('f3e6e0')), rose=True), dict(floor='terrazzo', fc=WHITE, wall=('paint', H('20302c')), dado=('satin', H('1a2824')), panels=BRASS * .6), dict(floor='chevron', fc=OAK, wall=('paint', H('f1eee6')), panels=H('dfd8c8'))][v]; shell(k, **st); c = [H('f3e6e0'), H('1a2824'), WHITE][v]
    for x in (-1.6, 1.6):
        with k.at(x, k.D): shelves(k, 1.3, 2.6, .32, 5, c, 'satin', [packs, jars, lambda *a: packs(*a, cells=(3, 11, 19)), jars], .8, lit=True, crown=True)
    with k.at(0, k.D): mirror(k, 0, 1.0, 1.4, 1.7, True, v == 0); k.box('marble', -.75, .75, -.25, 0, .86, .9, WHITE); [cake(k, q, -.13, .9, .09, .08) for q in (-.5, 0, .5)]
    with k.wall('R', -3): boards(k, 2.4, [1.2, 1.6, 2.0], .22, BRASS if v == 1 else WHITE, 'satin', [jars, packs, jars])
    with k.wall('L', 3): [picture(k, q, 1.5, .5, .6) for q in (-.6, .3)] if v else mirror(k, 0, 1.1, 1.6, 1.5)
    with k.on(1):
        if v != 1:
            with k.at(0, 3.7): vitrine(k, 4.0 if v == 0 else 3.2, 1.2, .8, [trays(), trays([0, 2, 3, 4])], .52, c, 'satin', 2, True, True); [cake(k, q, -.35, 1.225, .1 + .02 * (i % 2), .07 + .05 * (i % 3)) for i, q in enumerate(np.linspace(-1.3, 1.1, 5))]; till(k, 1.45, -.35, 1.225)
        else:   # a jeweller's: a low marble island of cakes
            with k.at(0, 2.9): counter(k, 2.4, .95, .9, 'satin', c, 'marble'); trays()(k, -1.1, 1.1, .8, .955, .3)
            with k.at(-1.2, 4.7): counter(k, 1.8, 1.05, .55, 'satin', c, 'marble'); till(k, .3, -.25, 1.05)
            with k.at(-0, 2.9): k.quad('glass', (-1.2, -.88, .98), (1.2, -.88, .98), (1.2, -.88, 1.25), (-1.2, -.88, 1.25))
        for q in (-1.1, 0, 1.1): pendant(k, q, 3.1, 2.4, ['globe', 'cone', 'paper'][v], BRASS, 34)
    with k.on(2):
        stage(k, .6, .8, c, 'satin')
        for i, q in enumerate(np.linspace(-1.95, 1.95, 6)):
            if i % 2: 
                with k.at(q, .4, .6): [k.lathe('satin', [(0, 0), (.16 - .001 * j, j * .03), (.155 - j * .009, j * .03 + .028), (0, j * .03 + .028)], 20, k.pick([H('d9e6c8'), H('f0c9d0'), H('f4e2b0')])) for j in range(14)] if v == 0 else [cake(k, 0, 0, 0, .16, .1), cake(k, 0, 0, .24, .1, .09)]
            else: k.box('marble', q - .28, q + .28, .2, .65, .6, .72, WHITE); [pastry(k, q - .2 + .1 * a, .3 + .13 * b, .72, i, None, 1.15) for a in range(5) for b in range(3)]
    k.light(0, 1.6, 3.2, 55, 1.2, NEUT)
def cafe(k, v, paris):
    st = [dict(floor='cement', fc=H('e9d9b8'), wall=('paint', H('c9a36a')), dado=('wood', WALNUT), ceil=H('d8c49a')), dict(floor='checker', fc=WHITE, wall=('paint', H('eadfc6')), dado=('wood', CHERRY)), dict(floor='planks', fc=OAK, wall=('brick', WHITE), dado=None), dict(floor='hex', fc=WHITE, wall=('metro', WHITE), dado=None, ceil=H('2a3030')), dict(floor='concrete', fc=H('b8b4ac'), wall=('paint', H('e8e6e0')), cornice=False)][v]
    shell(k, **st); wc = [WALNUT, CHERRY, H('2a2f30'), H('274038'), OAK][v]
    with k.at(.6 if v != 1 else -.6, k.D):   # the back bar
        k.box('wood', -1.6, 1.6, -.4, 0, 0, .95, wc); k.box('marble', -1.6, 1.6, -.42, 0, .95, .99, WHITE)
        if v < 2: mirror(k, 0, 1.15, 3.0, 1.5, False); boards(k, 3.0, [1.25, 1.7], .2, wc, fill=lambda *a: bottles(*a, kind='spirit')); k.box('wood', -1.65, 1.65, -.28, 0, 2.7, 2.85, wc)
        else: boards(k, 3.0, [1.4, 1.85, 2.3], .24, OAK, fill=[pots, jars, lambda *a: bottles(*a, kind='spirit')]); board(k, -2.2, 1.4, .9, 1.2)
        with k.at(-.9, 0, .99): coffee_machine(k)
    if v < 2:
        with k.wall('L', 3): banquette(k, 4.2, [H('6a1f1c'), H('2f4a3a')][v]); mirror(k, 0, 1.3, 3.4, 1.05, False); [sconce(k, q, 2.55) for q in (-1.2, 1.2)]
    else:
        with k.wall('L', 3): [picture(k, q, 1.35, .55, .7) for q in (-1.2, -.4, .4, 1.2)]; k.box('wood', -2, 2, -.42, 0, .4, .45, OAK); [k.rbox('fabric', q - .22, q + .22, -.16, -.03, .46, .85, .06, k.pick(SOFT)) for q in np.linspace(-1.7, 1.7, 6)]
    with k.wall('R', -2.2): board(k, 0, 1.3, .8, 1.2) if v != 2 else shelves(k, 1.4, 2.2, .3, 5, wc, fill=[books, giftmix], z0=.1)
    with k.on(1):
        with k.at(.7 if v != 1 else -.7, 4.6): 
            if v in (0, 1): counter(k, 2.9, 1.12, .6, 'wood', wc, 'zinc', STEEL); [k.tube('brass', [(-1.4, -.62, .2), (1.4, -.62, .2)], .02, 8, BRASS)]; [glassw(k, q, -.35, 1.12, i % 2 == 0) for i, q in enumerate(np.linspace(-1.2, .2, 5))]; k.tube('brass', [(.6, -.3, 1.12), (.6, -.3, 1.5), (.95, -.3, 1.5), (.95, -.3, 1.12)], .03, 9, BRASS, 1); till(k, 1.2, -.3, 1.12)
            else: counter(k, 2.9, 1.08, .65, ['', '', 'metro', 'wood', 'wood'][v], [0, 0, WHITE, wc, OAK][v], ['', '', 'wood', 'marble', 'wood'][v], OAK if v != 3 else WHITE, v == 3); till(k, 1.1, -.35, 1.08); [k.at(-.7, -.1, 1.08).__enter__(), vitrine(k, 1.1, .42, .42, trays(w=.27), .02, OAK, 'wood', 1), k.T.pop()]
        if v in (0, 1, 2): [stool(k, q + (.7 if v != 1 else -.7), 3.75, .78, wc, 'wood' if v < 2 else 'metal', H('6a1f1c') if v == 0 else None) for q in (-1, -.3, .4, 1.1)]
        for i, y in enumerate((1.6, 2.7, 3.8)): 
            x = -1.55 if v != 1 else -1.5; table(k, x, y, .31, square=v == 4, top='marble' if v < 4 else 'wood', tc=WHITE if v < 4 else OAK); chair(k, x + .62, y, 90, ['bentwood', 'bentwood', 'metal', 'bentwood', 'shell'][v], [WALNUT, EBONY, H('2a2f30'), OAK, WHITE][v]); cup(k, x + .05, y - .1, .73); glassw(k, x - .1, y + .1, .73, False)
        for i, (x, y) in enumerate(((1.3, 1.7), (1.4, 2.8))[:2 if v != 2 else 1]): table(k, x, y, .33); chair(k, x + .6, y, 90 if v < 4 else 90, 'bentwood' if v < 4 else 'shell', EBONY if v < 4 else H('d8a03a')); chair(k, x - .6, y, -90, 'bentwood' if v < 4 else 'shell', EBONY if v < 4 else WHITE); cup(k, x, y, .73)
        for x, y in ((-1.4, 2.2), (-1.4, 3.6), (.4, 3.9), (1.5, 3.9), (1.2, 2.2)): pendant(k, x, y, 2.3, ['globe', 'globe', 'dome', 'cone', 'paper'][v], [0, 0, H('c8752a'), BRASS, 0][v], 24)
    with k.on(2):
        for x in (-1.5, 0, 1.5): table(k, x, .6, .3); chair(k, x - .55, .6, -90, 'rattan' if paris else 'bentwood', OAK, [H('8a2f2a'), H('3a6a5a'), H('c9a24a'), H('274038'), WHITE][v]); cup(k, x + .06, .55, .73) if x else plant(k, x, .6, .73, .2)
def _foot(k, x, y):   # a table's one leg
    with k.at(x, y): k.cyl('satin', .04, 0, .7, 10, IRON); k.cyl('satin', .2, 0, .02, 16, IRON)
def restaurant(k, v, paris):
    st = [dict(floor='herring', fc=OAK, wall=('paint', H('e4d6b8')), dado=('wood', CHERRY), rose=True), dict(floor='planks', fc=WALNUT, wall=('paint', H('274038')), panels=H('1e322c'), dado=('satin', H('1c2e28'))), dict(floor='planks', fc=OAK, wall=('stone', WHITE), dado=None, beams=WALNUT, cornice=False), dict(floor='concrete', fc=H('a8a49c'), wall=('paint', H('d8cfc0')), cornice=False), dict(floor='checker', fc=WHITE, wall=('paint', H('8c1f1c')), dado=('wood', EBONY)), dict(floor='terrazzo', fc=WHITE, wall=('paint', H('c98a6a')), dado=('square', H('c96a4a')), cornice=False)][v]
    shell(k, **st); wc = [CHERRY, EBONY, WALNUT, OAK, EBONY, OAK][v]; sc = [H('6a1f1c'), H('8a5a2a'), H('5a4030'), H('b8a890'), H('5a1512'), H('3a6a5a')][v]
    for w, u in (('L', 3), ('R', -3)):
        with k.wall(w, u):
            if w == 'L' or v in (0, 4): banquette(k, 4.8, sc, 1.0, wc)
            if v in (0, 1, 4): mirror(k, 0, 1.3, 3.2 if w == 'L' else 2.4, 1.2, v == 1); [sconce(k, q, 2.3) for q in (-1.9, 1.9)]
            elif v == 2: [picture(k, q, 1.5, .5, .6) for q in (-1.4, 0, 1.4)]; winerack(k, 1.5, 1.2) if w == 'R' else None
            else: [picture(k, q, 1.35, .8, 1.0, None, OAK) for q in (-1.3, 0, 1.3)] if w == 'L' else boards(k, 3, [1.5, 2.0, 2.5], .22, OAK, fill=[pots, lambda *a: bottles(*a), giftmix])
    with k.at(0, k.D):
        if v in (2, 3, 5): doorway(k, 1.0, 2.1, wc); [k.at(1.6, 0).__enter__(), winerack(k, .9, 2.4), k.T.pop()] if v != 3 else shelves_at(k, 1.6, 1.3, 2.4, wc, lambda *a: bottles(*a)); board(k, -1.5, 1.2, 1.1, 1.3)
        else: k.box('wood', -2.2, 2.2, -.4, 0, 0, 1.0, wc); mirror(k, 0, 1.2, 2.4, 1.6, True, True); [shelves_at(k, q, .8, 2.6, wc, lambda *a: bottles(*a, kind='spirit'), 1.0) for q in (-1.8, 1.8)]
    with k.on(1):
        if v in (0, 1, 4): 
            with k.at(.4, 5.1): counter(k, 2.4, 1.12, .55, 'wood', wc, 'zinc' if v == 0 else 'marble', STEEL if v == 0 else WHITE); [glassw(k, q, -.3, 1.12) for q in (-.9, -.7, -.5)]; plant(k, .9, -.25, 1.12, .35)
        cloth = v in (0, 1, 2)
        for i, y in enumerate((1.55, 2.65, 3.75)):
            for x in (-1.5, .1, 1.55) if v in (0, 4) else (-1.5, .2, 1.6) if i != 2 or v > 1 else (-1.5,):
                bigtable(k, x, y, .72, .72, .74, wc) if not cloth else None
                if cloth: k.rbox('fabric', x - .37, x + .37, y - .37, y + .37, .5 if v != 1 else .7, .755, .012, WHITE); _foot(k, x, y)
                for sg in (-1, 1): 
                    with k.at(x, y + sg * .22, .756, 180 if sg > 0 else 0): setting(k, 0, 0, 0)
                    glassw(k, x + .24, y + sg * .1, .756)
                with k.at(x - .02, y, .756): k.lathe('lamp' if v in (1, 2) else 'gloss', [(0, 0), (.02, 0), (.02, .06), (0, .06)], 10, WARM * .25 if v in (1, 2) else WHITE)
                for sg in (-1, 1): chair(k, x, y + sg * .58, 0 if sg > 0 else 180, ['bentwood', 'wood', 'wood', 'shell', 'bentwood', 'metal'][v], [EBONY, EBONY, WALNUT, WHITE, EBONY, H('d8c8a8')][v], [None, H('8a5a2a'), H('b8a07a'), None, None, None][v])
        if v in (0,): chandelier(k, 0, 2.9, 2.5)
        for x, y in ((-1.5, 1.9), (-1.5, 3.4), (1.55, 1.9), (1.55, 3.4), (0, 4.4)): pendant(k, x, y, 2.25, ['globe', 'drum', 'bulb', 'paper', 'globe', 'rattan'][v], BLACK, 20 if v != 1 else 13)
    with k.on(2):
        k.box('wood', -2.4, 2.4, .1, .4, 0, .5, wc) if v % 2 == 0 else None
        for i, x in enumerate((-2.0, -1.0, 1.0, 2.0)): plant(k, x, .28, .5 if v % 2 == 0 else 0, .4 if v % 2 == 0 else .8, None, i % 2)
        if v == 0: k.tube('brass', [(-2.45, .12, 1.02), (2.45, .12, 1.02)], .012, 8, BRASS); [k.sheet('satin', lambda u, w, q=q: (q + (u - .5) * .74, .12 + .02 * np.sin(u * 40), 1.01 - .42 * w), 60, 3, H('faf4e8')) for q in (-2.05, -1.25, 1.25, 2.05)]
def shelves_at(k, x, w, h, c, fill, z0=.1, d=.3, n=4, m='wood', **kw):
    with k.at(x, 0): shelves(k, w, h, d, n, c, m, fill, z0, **kw)
def asian(k, v, paris):
    st = [dict(floor='planks', fc=PINE, wall=('wood', PINE), cornice=False, dado=None), dict(floor='square', fc=H('c8beb0'), wall=('paint', H('a8241c')), dado=('wood', EBONY), cornice=False), dict(floor='terrazzo', fc=WHITE, wall=('square', H('a9cdbd')), cornice=False)][v]; shell(k, **st)
    with k.at(0, k.D): 
        doorway(k, 1.2, 1.95, PINE if v == 0 else EBONY); [k.sheet('fabric', lambda u, w, q=q: (q + u * .38, -.1 + .015 * np.sin(u * 9), 1.95 - .6 * w), 8, 4, [H('26324a'), H('8c1f1c'), H('e8e0d0')][v]) for q in (-.6, -.2, .2)]
        boards(k, 1.4, [1.5, 1.9, 2.3], .22, PINE if v == 0 else EBONY, fill=[pots, lambda *a: bottles(*a, kind='spirit'), pots]) if False else None
        for q in (-1.6, 1.6): shelves_at(k, q, 1.3, 2.3, PINE if v == 0 else EBONY, [pots, lambda *a: bottles(*a, kind='spirit'), jars], .8)
    with k.wall('L', 3): [picture(k, q, 1.3, .45, .9, 3) for q in (-1.4, -.5, .4, 1.3)] if v != 1 else [k.box('gloss', q - .35, q + .35, -.03, 0, 1.5, 2.0, BLACK) or k.quad('pack', (q - .33, -.035, 1.52), (q + .33, -.035, 1.52), (q + .33, -.035, 1.98), (q - .33, -.035, 1.98), (1, 1, 1), cellof(int(k.r.integers(64)), 8)) for q in (-1.5, -.7, .1, .9, 1.7)]
    with k.wall('R', -3): boards(k, 3.4, [1.7, 2.15], .22, PINE, fill=[pots, lambda *a: bottles(*a, kind='spirit')]); 
    with k.on(1):
        if v == 0:   # a sushi counter
            with k.at(.5, 4.3): counter(k, 3.6, 1.05, .6, 'wood', PINE, 'wood', PINE, False); vit = k.at(-.3, -.05, 1.05); vit.__enter__(); vitrine(k, 2.2, .3, .3, rows(lambda k, x, y, z: k.rbox('skin', x - .03, x + .03, y - .05, y + .05, z, z + .03, .01, k.pick([H('e8703a'), H('b8202a'), H('f0d8c8')])), .08, .13), .02, PINE, 'wood', 1); k.T.pop()
            [stool(k, x, 3.4, .72, PINE, 'wood', H('26324a')) for x in np.linspace(-.9, 1.9, 5)]
        else:
            with k.at(0, 4.9): counter(k, 3.2, 1.1, .6, 'wood' if v == 1 else 'square', EBONY if v == 1 else H('5f9a86'), 'wood', EBONY if v == 1 else PINE, v == 1); till(k, 1.2, -.3, 1.1); plant(k, -1.2, -.3, 1.1, .4, None, 1)
        for y in (1.6, 2.8) if v == 0 else (1.5, 2.55, 3.6):
            for x in ((-1.5,) if v == 0 else (-1.5, .1, 1.6)):
                bigtable(k, x, y, .8, .65, .73, PINE if v != 1 else EBONY); [chair(k, x, y + s * .56, 0 if s > 0 else 180, 'wood' if v != 2 else 'metal', PINE if v == 0 else EBONY if v == 1 else H('d8e0d8')) for s in (-1, 1)]
                for s in (-1, 1):
                    with k.at(x, y + s * .17, .73): k.lathe('gloss', [(0, 0), (.04, 0), (.085, .06), (.08, .06), (0, .02)], 18, k.pick([WHITE, H('26324a'), BLACK])); k.tube('wood', [(.12, -.1, .004), (.12, .1, .004)], .003, 4, EBONY)
                bottle(k, x + .3, y, .73, H('2a1208'), SPIRIT, .5)
        for x, y in ((-1.5, 2.1), (0, 3.4), (1.5, 2.1), (1.5, 3.6), (-1.5, 3.8)):
            if v == 1: k.tube('satin', [(x, y, 3.4), (x, y, 2.6)], .004, 4, BLACK); k.ball('shade', x, y, 2.4, .2, .2, .16, np.array([1, .16, .06]) * 1.0, 16); k.light(x, y, 2.2, 22, .25, WARM)
            else: pendant(k, x, y, 2.4, 'paper' if v == 0 else 'rattan', PINE, 22)
    with k.on(2): stage(k, .5, .5, PINE if v != 1 else EBONY); [plant(k, x, .3, .5, .5, None, 1) for x in (-2.0, 2.0)]; [k.at(x, .3, .5).__enter__() and (k.lathe('gloss', [(0, 0), (.06, 0), (.12, .07), (.115, .07), (0, .02)], 18, WHITE), k.ball('skin', 0, 0, .06, .09, .09, .03, k.pick([H('e8c88a'), H('b8602a'), H('f0e0c0')]), 12, .1), k.T.pop()) for x in np.linspace(-1.5, 1.5, 7)]
def bar(k, v, paris):
    st = [dict(floor='planks', fc=WALNUT * .8, wall=('brick', H('c8b8b0')), dado=('wood', EBONY), cornice=False), dict(floor='hex', fc=WHITE, wall=('paint', H('1f2f3f')), dado=('wood', WALNUT), ceil=H('3a3f44')), dict(floor='planks', fc=OAK, wall=('wood', WALNUT * .7), beams=EBONY, cornice=False)][v]; shell(k, **st); wc = [EBONY, WALNUT, WALNUT][v]
    with k.wall('R' if v != 1 else 'B', -3.4 if v != 1 else 0):
        k.box('wood', -2.1, 2.1, -.42, 0, 0, .95, wc); k.box('wood', -2.1, 2.1, -.44, 0, .95, .99, wc); mirror(k, 0, 1.1, 3.9, 1.7, False); [k.box('shade', -1.95, 1.95, -.03, -.025, z - .03, z - .01, WARM * .8) for z in (1.35, 1.8, 2.25)]; boards(k, 4.0, [1.05, 1.5, 1.95], .24, wc, fill=lambda *a: bottles(*a, kind='spirit')); k.light(0, -.3, 2.6, 40, .1, WARM, None, None)
    with k.at(-.9 if v != 1 else 0, k.D): (neon(k, 0, 2.5, 1.3, .45, [H('ff3a5a'), H('3ac8ff'), H('ffb03a')][v], v) if v != 1 else None); door(k, wc) if v == 0 else [picture(k, q, 1.4, .5, .6) for q in (-.6, .3)] if v == 2 else None
    with k.wall('L', 3): banquette(k, 4.4, [H('3a1512'), H('274a5a'), H('4a2a1a')][v], 1.0, wc); [picture(k, q, 1.45, .6, .75) for q in (-1.5, -.5, .5, 1.5)]
    with k.on(1):
        if v != 1:
            with k.at(1.25, 3.5, 0, -90): counter(k, 3.8, 1.12, .55, 'wood', wc, 'wood', wc * 1.2); [k.tube('brass', [(-.4 + i * .12, -.2, 1.12), (-.4 + i * .12, -.2, 1.45), (-.4 + i * .12, -.28, 1.5)], .018, 8, BRASS) for i in range(4)]; [glassw(k, q, -.35, 1.12, i % 2) for i, q in enumerate(np.linspace(-1.6, 1.6, 7))]
            [stool(k, .35, y, .78, wc, 'metal', H('5a1f18')) for y in np.linspace(1.9, 5.0, 5)]
        else:
            with k.at(0, 4.7): counter(k, 4.0, 1.12, .6, 'wood', wc, 'marble', H('d8d8d4')); [glassw(k, q, -.35, 1.12) for q in (-1.6, -1.4, .9, 1.1)]; [k.tube('brass', [(.1 + i * .12, -.2, 1.12), (.1 + i * .12, -.2, 1.45), (.1 + i * .12, -.28, 1.5)], .018, 8, BRASS) for i in range(4)]
            [stool(k, x, 3.75, .78, wc, 'metal', H('274a5a')) for x in np.linspace(-1.6, 1.6, 6)]
        for y in (1.6, 2.7, 3.8)[:3 if v != 1 else 2]: table(k, -1.55, y, .3, top='wood', tc=wc); stool(k, -.95, y, .46, wc); glassw(k, -1.5, y, .73, False); glassw(k, -1.65, y + .1, .73)
        for x, y in ((.9, 2.0), (.9, 3.3), (.9, 4.6), (-1.5, 2.2), (-1.5, 3.6)) if v != 1 else ((-1.4, 4.0), (-.5, 4.0), (.5, 4.0), (1.4, 4.0), (-1.5, 2)): pendant(k, x, y, 2.3, ['bulb', 'globe', 'dome'][v], H('2a4a3a'), 14)
        string_lights(k, 2.4) if v == 0 else None
    with k.on(2): [table(k, x, .55, .28, 1.05, 'wood', wc) for x in (-1.6, 0, 1.6)]; [stool(k, x + s * .48, .6, .75, wc, 'metal') for x in (-1.6, 0, 1.6) for s in (-1, 1)]
GREENS = [['orange', 'lemon', 'apple', 'green', 'peach', 'plum', 'straw', 'banana', 'lime', 'cherry', 'melon'], ['tomato', 'aubergine', 'pepper', 'lettuce', 'carrot', 'leek', 'onion', 'potato', 'cabbage', 'broccoli']]
def fruitwall(k, w, n=3, z0=.45, dz=.32, d=.42, kinds=None, green=False):   # stepped crates against a wall
    for j in range(n):
        y1 = -.05 - (n - 1 - j) * d * .72; m = max(1, int(w / .48)); k.box('wood', -w / 2, w / 2, y1 - d + .02, y1, 0, z0 + j * dz - .02, H('4a5a48') if green else PINE * .6)
        for i in range(m): crate(k, -w / 2 + i * w / m + .01, -w / 2 + (i + 1) * w / m - .01, y1 - d, y1, z0 + j * dz, k.pick(kinds or GREENS[j % 2]), .13, PINE, 14, green)
def epicerie(k, v, paris):
    st = [dict(floor='square', fc=H('d8cdb8'), wall=('paint', H('e6e0cc')), cornice=False), dict(floor='planks', fc=OAK, wall=('paint', H('2f4a3a')), dado=('wood', OAK)), dict(floor='terrazzo', fc=WHITE, wall=('metro', WHITE), cornice=False), dict(floor='concrete', fc=H('b0aca4'), wall=('brick', H('e8dcd0')), cornice=False)][v]; shell(k, **st); wc = [PINE, OAK, WHITEW, WALNUT][v]
    with k.at(0, k.D):
        if v in (0, 2): [shelves_at(k, x, 1.5, 2.4, wc, goodsmix, .1, .32, 6) for x in (-1.65, 0)]; k.at(1.6, 0).__enter__(); fridge(k, 1.5, fill=lambda *a: k.pick([packs, cans, lambda *b: bottles(*b, kind='spirit')])(*a)); k.T.pop()
        else: [shelves_at(k, x, 1.55, 2.7, wc, [jars, goodsmix, bottles, goodsmix], .85, .32, 4, crown=True) for x in (-1.6, 0, 1.6)]
    with k.wall('L', 3.1): fruitwall(k, 4.2, 3, green=v == 1) if v != 3 else shelves(k, 4.2, 2.4, .35, 6, wc, fill=goodsmix)
    with k.wall('L', 3.1): board(k, 0, 2.1, 1.6, .7) if v != 3 else None
    with k.wall('R', -3.1): shelves(k, 3.8, 2.4, .34, 6 if v != 1 else 5, wc, fill=goodsmix) if v != 2 else fruitwall(k, 4.0, 3)
    with k.on(1):
        if v in (0, 2): gondola(k, .3, 3.2, 2.2, 1.45, 4, goodsmix, 90); 
        else:
            with k.at(.3, 3.2): bigtable(k, 0, 0, 1.6, .9, .72, wc); [crate(k, -.78 + i * .52, -.28 + i * .52, -.4 + j * .42, 0 + j * .42, .72, k.pick(GREENS[(i + j) % 2]), .12, PINE, 0) for i in range(3) for j in range(2)]
        with k.at(-.1, 5.1): counter(k, 1.5, 1.0, .55, 'wood', wc, 'wood', wc); till(k, .3, -.3, 1.0); packs(k, -.7, -.1, .35, 1.0, .3); jars(k, -.7, 0, .15, 1.0, .3) 
        for x, y in ((-1, 2), (1, 2), (-1, 3.8), (1, 3.8)): pendant(k, x, y, 2.6, 'dome', [H('2f6a3a'), BLACK, 0, IRON][v], 34, NEUT) if v in (1, 3) else None
    tubes(k, w=75) if v in (0, 2) else None
    with k.on(2):
        for i, x in enumerate(np.linspace(-2.0, 2.0, 5)): k.box('wood', x - .38, x + .38, .1, .95, 0, .5, PINE * .7); [crate(k, x - .38 + q * .39, x - .01 + q * .39, .12 + j * .4, .5 + j * .4, .5 + j * .14, k.pick(GREENS[(i + j) % 2]), .13, PINE, 12, v == 1) for q in range(2) for j in range(2)]
def supermarket(k, v, paris):
    shell(k, 'square', [H('d8d6ce'), H('c8c8c4'), H('dcd8cc')][v], ('paint', [H('ecebe6'), H('e2e6e2'), H('efe6d6')][v]), ceil=WHITE, cornice=False); band = [H('2f7a3a'), H('b8241c'), H('24508a')][v]; panels(k, 3, 4, 34)
    for w, u in (('L', 3), ('R', -3)):
        with k.wall(w, u): k.box('satin', -3, 3, -.02, 0, 2.5, 2.95, band)
    with k.at(0, k.D): k.box('satin', -2.5, 2.5, -.02, 0, 2.5, 2.95, band); [k.at(x, 0).__enter__() and (fridge(k, 1.6, 2.2, .65, 2, lambda *a: k.pick([packs, cans, packs])(*a)), k.T.pop()) for x in (-1.65, 0, 1.65)]
    with k.wall('L', 3.3): shelves(k, 4.4, 2.2, .4, 6, WHITE, 'satin', goodsmix, .12) if v != 1 else fruitwall(k, 4.4, 3, .5, .3, .42, None, True)
    with k.wall('R', -3.6): fruitwall(k, 3.4, 3, .5, .3) if v == 0 else [k.at(x, 0).__enter__() and (fridge(k, 1.6, 2.1, .7, 2, packs), k.T.pop()) for x in (-1, .7)]
    with k.on(1):
        for x in ((-.75, .85) if v != 2 else (0,)): gondola(k, x, 3.6, 3.0, 1.55, 5, goodsmix, 90)
        if v == 2: gondola(k, 1.3, 3.9, 2.2, 1.4, 4, packs, 90)
        with k.at(-1.5 if v != 1 else 1.5, 1.9, 0, 0): counter(k, 1.0, .9, .6, 'satin', WHITE, 'satin', BLACK, False); k.box('satin', -.5, .5, -.6, -.58, .5, .8, band); till(k, .2, -.2, .9); packs(k, -.45, 0, .3, .9, .25)
    with k.on(2): [k.box('satin', x - .4, x + .4, .3, .8, 0, .1, band) or packs(k, x - .4, x + .4, -.8, .1, .3, (.18, .26), (.2, .3)) if False else _pile(k, x, .55, band) for x in (-1.7, -.5, .7, 1.8)]
def _pile(k, x, y, c, w=.7, n=4):
    q = cellof(int(k.r.integers(64)), 8); k.box('satin', x - w / 2, x + w / 2, y - .3, y + .3, 0, .1, c)
    for j in range(n): m = 3 if j < n - 1 else 2; [k.box('pack', x - w / 2 + (i + .5 * (3 - m)) * w / 3 + .004, x - w / 2 + (i + 1 + .5 * (3 - m)) * w / 3 - .004, y - .28, y + .1, .1 + j * .22, .1 + (j + 1) * .22 - .004, (1, 1, 1), q) for i in range(m)]
def fromager(k, v, paris):
    shell(k, 'square' if v else 'cement', H('d8cbb0'), ('metro', [WHITE, H('e8d8a8')][v]) if v == 0 else ('paint', H('d9b25a')), dado=None if v == 0 else ('square', WHITE), cornice=v == 1); wc = [OAK, WALNUT][v]
    ch = rows(lambda k, x, y, z: cheese(k, x, y, z), .3, .28); wh = rows(lambda k, x, y, z: [cheese(k, x, y, z + i * .092, 0) for i in range(2)], .33, .3)
    with k.at(0, k.D): [shelves_at(k, x, 1.55, 2.6, wc, [wh, wh, ch, jars], .8, .36, 4, crown=True) for x in (-1.6, 0, 1.6)]
    with k.wall('L', 3.2): boards(k, 3.0, [1.2, 1.65, 2.1], .26, wc, fill=[bottles, jars, bottles])
    with k.wall('R', -3.2): board(k, 0, 1.4, 1.4, 1.0); [salami(k, q, -.12, 2.75) for q in np.linspace(-1.2, 1.2, 9)]
    with k.on(1):
        with k.at(-.3 if v else .3, 3.6): vitrine(k, 3.8, 1.2, .85, [ch, rows(lambda k, x, y, z: cheese(k, x, y, z, k.pick((1, 3, 1, 5))), .17, .2)], .5, WHITE, 'gloss', 2, True, True); [cheese(k, q, -.35, 1.225, i % 3 * 2) for i, q in enumerate(np.linspace(-1.6, .8, 6))]; k.box('steel', 1.2, 1.5, -.5, -.2, 1.225, 1.3, STEEL); k.box('gloss', 1.2, 1.5, -.22, -.2, 1.3, 1.5, BLACK)
        [pendant(k, x, 3.1, 2.35, 'dome', [H('274038'), H('8c2f27')][v], 36, NEUT) for x in (-1.3, 0, 1.3)]
    with k.on(2): stage(k, .6, .8, wc); [cheese(k, x + dx, .4 + dy, .6 + (.09 if (i % 2 and dx == 0) else 0), k.pick((0, 2, 4, 1))) for i, x in enumerate(np.linspace(-2, 2, 7)) for dx, dy in ((0, 0), (.22, .2))]; [cheese(k, x, .4, .6, 0) for x in np.linspace(-2, 2, 7)[1::2]]; bottles(k, -2.3, 2.3, -.75, .6, .4) if False else [bottle(k, x, .7, .6, k.pick(GLASSC)) for x in np.linspace(-1.8, 1.8, 6)]
    k.light(0, 1.5, 3.2, 60, 1.2, NEUT)
def caviste(k, v, paris):
    st = [dict(floor='planks', fc=OAK, wall=('stone', WHITE), beams=WALNUT, cornice=False), dict(floor='concrete', fc=H('a8a49c'), wall=('paint', H('4a1a20')), dado=None), dict(floor='planks', fc=WALNUT, wall=('paint', H('e6ddc8')), dado=('wood', WALNUT))][v]; shell(k, **st); wc = [WALNUT, OAK, CHERRY][v]; B = lambda *a: bottles(*a)
    with k.at(0, k.D): [shelves_at(k, x, 1.5, 2.7, wc, B, .5, .32, 5, crown=v == 2, lit=v == 1) for x in (-1.6, 1.6)]; k.at(-.8, 0).__enter__(); winerack(k, 1.6, 2.6, .32, wc); k.T.pop()
    with k.wall('L', 3.2): shelves(k, 4.2, 2.6, .32, 5, wc, fill=B, z0=.4, crown=v == 2, lit=v == 1)
    with k.wall('R', -3.2): 
        if v: shelves(k, 4.2, 2.6, .32, 5, wc, fill=lambda *a: bottles(*a, kind='spirit' if k.rnd() < .5 else 'wine'), z0=.4, lit=v == 1)
        else: k.at(-1.6, 0).__enter__(); winerack(k, 3.2, 2.0, .32, wc); k.T.pop()
    with k.on(1):
        with k.at(.9, 4.9): counter(k, 1.7, 1.05, .55, 'wood', wc, 'wood', wc); till(k, .4, -.3, 1.05); [bottle(k, -.5 + .1 * i, -.3, 1.05, k.pick(GLASSC)) for i in range(5)]
        for x, y in ((-.7, 2.0), (.8, 2.5), (-.6, 3.6)):   # cases and a barrel
            if (x > 0) == (v != 2):
                with k.at(x, y): k.lathe('wood', [(0, 0), (.24, 0), (.31, .25), (.33, .45), (.31, .65), (.24, .9), (0, .9)], 24, OAK, True, 24, .008); [k.lathe('iron', [(r + .006, z), (r + .008, z + .05)], 24, IRON) for r, z in ((.27, .1), (.315, .28), (.315, .58), (.27, .76))]; [bottle(k, .13 * math.cos(a), .13 * math.sin(a), .9, k.pick(GLASSC)) for a in np.arange(5) / 5 * TAU]
            else: 
                for i in range(3): k.box('wood', x - .28, x + .28, y - .2, y + .2, i * .2, i * .2 + .19, PINE); 
                with k.at(x, y + .2): bottles(k, -.25, .25, .38, .6, .4)
        [pendant(k, x, y, 2.5, ['bulb', 'cone', 'dome'][v], BLACK, 26) for x in (-.9, .9) for y in (2.2, 3.9)]
    track(k, 1.2, 6, 14, WARM, aim=(0, -.6)) if v == 1 else None
    with k.on(2): 
        for i, x in enumerate(np.linspace(-1.9, 1.9, 5)):
            h = [.6, .3, .8, .3, .5][i]; k.box('wood', x - .32, x + .32, .15, .7, 0, h, PINE if i % 2 else wc); [bottle(k, x - .22 + .11 * a, .3 + .16 * b, h, k.pick(GLASSC)) for a in range(5) for b in range(2)]
def checked(k, x, y, w, z, c, n=8):   # a checked cloth on a table's top, hanging a hand's breadth
    k.rbox('fabric', x - w / 2, x + w / 2, y - w / 2, y + w / 2, z - .16, z, .012, WHITE); a = w / n
    for i in range(n):
        for j in range(n):
            if i % 2 or j % 2: k.quad('fabric', *[(x - w / 2 + (i + p) * a, y - w / 2 + (j + q) * a, z + .002) for p, q in ((0, 0), (1, 0), (1, 1), (0, 1))], c if i % 2 and j % 2 else np.sqrt(c * WHITE))
        if i % 2:
            for sg in (-1, 1): k.box('fabric', x - w / 2 + i * a, x - w / 2 + (i + 1) * a, y + sg * w / 2 - .003, y + sg * w / 2 + .003, z - .15, z - .01, c)
def italian(k, v, paris):   # v 0 a trattoria: ochre walls, terracotta floor, checked cloths; 1 white tiles, green benches, marble tables
    shell(k, 'square' if v == 0 else 'hex', H('b8653e') if v == 0 else WHITE, ('paint', H('d9a04e')) if v == 0 else ('metro', WHITE), ('wood', H('2f4a34')) if v == 0 else None, cornice=v == 0, beams=WALNUT if v == 0 else None); wc = WALNUT if v == 0 else OAK
    with k.at(-1.1, k.D): k.ball('stone', 0, 0, 1.25, .95, .7, .95, WHITE, 26); k.box('stone', -1.0, 1.0, -.6, .1, 0, 1.0, WHITE); k.box('matte', -.36, .36, -.76, -.68, 1.12, 1.45, BLACK); k.box('neon', -.2, .2, -.775, -.76, 1.13, 1.21, np.array([1, .35, .06])); k.light(0, -.95, 1.3, 16, .3, [1, .4, .1])
    with k.at(1.2, k.D): shelves_at(k, 0, 1.9, 2.5, wc, [bottles, cans, jars]); k.box('wood', -.95, .95, -.5, -.3, 0, 1.0, wc)
    with k.wall('L', 3): banquette(k, 4.8, H('8c1f1c') if v == 0 else H('2a5a40'), 1.0, wc); [picture(k, q, 1.45, .6, .75) for q in (-1.5, -.5, .5, 1.5)]
    with k.wall('R', -3): boards(k, 3.6, [1.5, 2.0], .24, wc, fill=[jars, cans, lambda *a: bottles(*a)]); board(k, 0, .9, 1.0, .5) if v else None
    with k.on(1):
        k.tube('steel', [(-2.2, 4.9, 2.5), (.2, 4.9, 2.5)], .015, 8, IRON); [salami(k, x, 4.9, 2.5, k.rnd(.25, .5)) for x in np.linspace(-2.1, .1, 11)]
        for y in (1.75, 2.95, 4.0):
            for x in (-1.5, .15, 1.6) if y < 3.5 else (-1.5, 1.6):
                if v == 0: checked(k, x, y, .74, .755, H('b8241c')); _foot(k, x, y)
                else: bigtable(k, x, y, .72, .7, .74, WHITE, 0, IRON)
                for sg in (-1, 1): 
                    chair(k, x, y + sg * .58, 0 if sg > 0 else 180, 'wood' if v == 0 else 'bentwood', wc if v == 0 else EBONY, H('b8a07a') if v == 0 else None)
                    with k.at(x, y + sg * .2, .757, 180 if sg > 0 else 0): setting(k, 0, 0, 0)
                bottle(k, x + .24, y + .02, .757, GLASSC[0]); glassw(k, x - .24, y + .06, .757)
        [pendant(k, x, y, 2.15, 'dome', H('2f4a34') if v == 0 else BLACK, 24) for x, y in ((-1.5, 2.3), (.15, 2.3), (1.6, 2.3), (-1.5, 3.9), (1.6, 3.9))]
    with k.on(2): stage(k, .45, .5, wc); [(bottle(k, x, .3, .45, GLASSC[0]), plant(k, x + .35, .3, .45, .35)) for x in (-2.0, -1.1, 1.0, 1.9)]
def boucher(k, v, paris):
    shell(k, 'checker' if v == 2 else 'square', [H('d8d2c8'), H('b8c4c8'), WHITE][v], [('metro', WHITE), ('square', H('c8dce4')), ('square', H('3f6a54'))][v], cornice=False); fishy = v == 1; red = [H('8c1f1c'), H('24506a'), H('1c3428')][v]; wc = WALNUT if v == 2 else WHITE; wm = 'wood' if v == 2 else 'gloss'   # v 0 white tiles and red, 1 the fishmonger, 2 green tiles, wood and brass
    with k.at(0, k.D):
        k.box('gloss', -2.5, 2.5, -.04, 0, 2.55, 2.9, red); k.tube('steel', [(-2.3, -.3, 2.4), (2.3, -.3, 2.4)], .02, 8, STEEL)
        if not fishy: [salami(k, x, -.3, 2.4, k.rnd(.25, .5)) for x in np.linspace(-2.2, .3, 16)]; [k.ball('skin', x, -.3, 1.95, .13, .1, .3, H('b5564a'), 14, .06) for x in (.8, 1.3, 1.8)]
        else: [picture(k, x, 1.4, .8, .6) for x in (-1.5, 0, 1.5)]
        k.box('steel', -2.3, 2.3, -.5, 0, .86, .92, STEEL); k.box(wm, -2.3, 2.3, -.48, 0, 0, .86, wc)
    with k.wall('L', 3): boards(k, 2.6, [1.4, 1.9], .24, wc, 'wood' if v == 2 else 'satin', [jars, bottles]); 
    with k.wall('R', -3): board(k, 0, 1.3, 1.2, 1.1)
    with k.on(1):
        with k.at(0, 3.5):
            if not fishy: vitrine(k, 4.4, 1.2, .9, [rows(lambda k, x, y, z: meat(k, x, y, z), .28, .24), rows(lambda k, x, y, z: meat(k, x, y, z), .28, .22)], .5, wc, wm, 2, True, True); till(k, 1.7, -.3, 1.225); k.lathe
            else:   # a sloping bed of ice
                k.box('gloss', -2.2, 2.2, -1.1, 0, 0, .7, WHITE); k.quad('ice', (-2.2, -1.1, .72), (2.2, -1.1, .72), (2.2, 0, 1.0), (-2.2, 0, 1.0), H('e8f2f6'))
                for i in range(12):
                    for j in range(3): x, y = -2.0 + i * .36, -.92 + j * .34; q = .73 + (y + 1.1) / 1.1 * .28; fish(k, x, y, q, k.rnd(.26, .4), None, 90 + k.rnd(-20, 20)) if (i // 2 + j) % 3 else [k.ball('gloss', x + k.rnd(-.1, .1), y + k.rnd(-.1, .1), q + .02, .035, .025, .02, k.pick([H('2a2c38'), H('d86a4a'), H('b8b0a0')]), 8) for _ in range(9)]
        [pendant(k, x, 3.0, 2.4, 'dome', red, 40, NEUT) for x in (-1.5, -.5, .5, 1.5)]
    tubes(k, w=45); 
    with k.on(2): stage(k, .6, .85, WHITE, 'gloss'); [(meat(k, x, .3 + .28 * j, .6 + .06 * j) if not fishy else [fish(k, x, .3 + .25 * j, .61, .34, None, 80), k.ball('ice', x + .15, .35, .6, .16, .2, .03, H('e8f2f6'), 10, .1)]) for x in np.linspace(-2.1, 2.1, 12) for j in range(2)]
def fleuriste(k, v, paris):
    st = [dict(floor='cement', fc=H('c8d0c8'), wall=('paint', H('3a4a40')), cornice=False), dict(floor='concrete', fc=H('a8a49c'), wall=('brick', H('e8e0d8')), cornice=False), dict(floor='planks', fc=OAK, wall=('paint', H('e8e2d6')), panels=WHITE)][v]; shell(k, **st); wc = [EBONY, PINE, WHITEW][v]
    def tiers(L, n):
        for j in range(n): y = -.25 - (n - 1 - j) * .36; z = .1 + j * .3; k.box('wood', -L / 2, L / 2, y - .18, y + .18, 0, z, wc); [bunch(k, x, y, z, k.pick(FLOW), .16, k.rnd(.36, .5), 16, int(k.r.integers(3))) for x in np.linspace(-L / 2 + .2, L / 2 - .2, int(L / .36))]
    with k.wall('L', 3.3): tiers(4.0, 3)
    with k.at(0, k.D): 
        boards(k, 4.4, [1.7, 2.2], .28, wc, fill=[lambda k, a, b, d, z, h: [plant(k, x, -d / 2, z, .3, None, i % 2) for i, x in enumerate(np.arange(a + .2, b, .36))], pots]); tiers(2.0, 2)
    with k.wall('R', -3.2): shelves(k, 3.4, 2.3, .34, 4, wc, fill=[lambda k, a, b, d, z, h: [plant(k, x, -d / 2, z, .32, None, i % 2) for i, x in enumerate(np.arange(a + .2, b, .38))], pots])
    with k.on(1):
        with k.at(.7, 4.6): counter(k, 1.9, 1.0, .65, 'wood', wc, 'wood', OAK, v == 2); till(k, .6, -.3, 1.0); bunch(k, -.5, -.3, 1.0, k.pick(FLOW)); [k.cyl('matte', .04, 1.0, 1.05, 8, WHITE)]
        for x, y in ((.3, 1.9), (.9, 2.5), (-.1, 2.7)): bunch(k, x, y, 0, k.pick(FLOW), .2, .6, 26, int(k.r.integers(3)))
        plant(k, 1.6, 3.5, 0, 1.2, None, 1); plant(k, -.6, 3.9, 0, 1.4)
        [pendant(k, x, y, 2.5, ['dome', 'bulb', 'rattan'][v], BLACK, 34, NEUT) for x, y in ((-1, 2.2), (.9, 2.2), (0, 3.9))]
        [leafy(k, x, y, 3.0, .6, 22, H('3d6a2c'), 1) for x, y in ((-1.6, 2.4), (1.7, 3), (.4, 3.2))]
    with k.on(2): [bunch(k, x, .3 + .32 * j, .05 + j * .22, k.pick(FLOW), .19, .5, 20, int(k.r.integers(3))) or k.box('wood', x - .2, x + .2, .15 + .32 * j, .47 + .32 * j, 0, .05 + j * .22, wc) for x in np.linspace(-2.15, 2.15, 10) for j in range(2)]
    k.light(0, 2, 3.25, 70, 1.5, NEUT)

# ------------------------------------------------------------------ goods
def librairie(k, v, paris):
    st = [dict(floor='herring', fc=OAK, wall=('paint', H('e6dcc4'))), dict(floor='planks', fc=OAK, wall=('paint', H('24403a'))), dict(floor='planks', fc=PINE, wall=('paint', H('efece4')), cornice=False), dict(floor='planks', fc=WALNUT, wall=('paint', H('c8b48a')), beams=EBONY, cornice=False)][v]; shell(k, **st); wc = [WALNUT, H('24403a'), PINE, EBONY][v]; m = 'wood' if v != 1 else 'satin'
    with k.at(0, k.D): [shelves_at(k, x, 1.6, 3.0 if v != 2 else 2.2, wc, books, .12, .28, 8 if v != 2 else 6, m, crown=v in (0, 1)) for x in (-1.65, 1.65) + ((0,) if v != 3 else ())]; doorway(k, 1.2, 2.2, wc) if v == 3 else None
    with k.wall('L', 3.1): [shelves_at(k, x, 1.7, 3.0 if v != 2 else 2.2, wc, books, .12, .28, 8 if v != 2 else 6, m, crown=v in (0, 1)) for x in (-1.75, 0, 1.75)]; ladder(k, .8) if v in (0, 3) else None
    with k.wall('R', -3.1): [shelves_at(k, x, 1.7, 3.0 if v != 2 else 1.4, wc, books, .12, .28, 8 if v != 2 else 4, m, crown=v in (0, 1)) for x in (-1.75, 0, 1.75)]; [picture(k, x, 1.75, .6, .8) for x in (-1.6, -.6, .4, 1.4)] if v == 2 else None
    def piles(L, D, z): [[k.box('pack', x - .07, x + .07, y - .1, y + .1, z + i * .028, z + i * .028 + .026, (1, 1, 1), c) for i in range(int(k.r.integers(2, 9)))] for x in np.arange(-L / 2 + .1, L / 2 - .05, .17) for y in np.arange(-D / 2 + .13, D / 2 - .05, .24) for c in [cellof(int(k.r.integers(64)), 8)]]
    with k.on(1):
        for x, y, L, D in [((-.1, 2.6, 1.7, .95), (-.1, 4.2, 1.7, .8)), ((0, 2.4, 2.2, .9),), ((-.6, 2.6, 1.2, 1.2), (.9, 3.8, 1.2, .8)), ((.1, 2.6, 1.5, 1.0),)][v]: 
            with k.at(x, y): bigtable(k, 0, 0, L, D, .78, wc if m == 'wood' else OAK); piles(L, D, .78)
        with k.at(.9, 5.0) if v != 2 else k.at(-.9, 5.0): counter(k, 1.5, 1.0, .55, m, wc, 'wood', OAK); till(k, .3, -.3, 1.0); piles_(k)
        armchair(k, -.9, 4.4, 30, H('6a3a24')) if v in (1, 3) else None; rug(k, 0, 3.6, 2.2, 1.8) if v in (1, 3) else None
        [pendant(k, x, y, 2.45, ['globe', 'dome', 'cone', 'dome'][v], [0, BRASS, H('d8a03a'), H('274038')][v], 30) for x, y in ((-.7, 2.4), (.8, 2.4), (0, 4.0))]
    with k.on(2):
        stage(k, .5, .8, wc, m)
        for i, x in enumerate(np.linspace(-2.1, 2.1, 13)):
            for j in range(2):
                with k.at(x, .28 + .3 * j, .5 + .24 * j, k.rnd(-10, 10), 1, -14): k.box('pack', -.085, .085, -.012, .012, 0, k.rnd(.2, .26), (1, 1, 1), cellof(int(k.r.integers(64)), 8))
            k.box(m, x - .17, x + .17, .45, .78, .5, .73, wc)
    track(k, 1.3, 5, 12, WARM)
def piles_(k): [k.box('pack', -.6 + q * .2, -.44 + q * .2, -.4, -.18, 1.0 + i * .025, 1.0 + i * .025 + .023, (1, 1, 1), cellof(q * 9 + 3, 8)) for q in range(3) for i in range(4 + q)]
def clothes(k, v, paris):
    st = [dict(floor='chevron', fc=OAK, wall=('paint', H('ece8e0')), panels=WHITE, rose=True), dict(floor='concrete', fc=H('b8b6b0'), wall=('concrete', H('d0ccc4')), cornice=False, ceil=H('3a3c3e')), dict(floor='herring', fc=WALNUT, wall=('paint', H('c98f7c'))), dict(floor='planks', fc=PINE, wall=('brick', H('ece6de')), cornice=False), dict(floor='terrazzo', fc=WHITE, wall=('paint', H('8fa39a')), cornice=True)][v]; shell(k, **st)
    pal = [[H(x) for x in ('1c1c20', 'e9e4da', 'b8a58a', '2c3444', '8a2f2a')], [H(x) for x in ('16161a', '3a3c40', '8a8c8e', 'e6e6e2', '5a6470')], [H(x) for x in ('e8c8b8', 'c0563a', 'f0e6d8', '7a4a5a', 'd8a85a')], SOFT, BRIGHT][v]; mt = ('brass', BRASS) if v in (0, 2) else ('gloss', IRON); wc = [WHITEW, OAK, WALNUT, PINE, OAK][v]
    for w, u in (('L', 3.3), ('R', -3.3)):
        with k.wall(w, u):
            for q in (-1.1, 1.1):
                k.box('wood', q - .98, q + .98, -.36, 0, 2.15, 2.19, wc); folded(k, q - .95, q + .95, .34, 2.19, .32, pal) if (q > 0) == (w == 'L') else bags(k, q - .9, q + .9, .32, 2.19, .4)
                k.at(q - .95, -.32).__enter__(); rail(k, 1.9, 1.72 if v % 2 else 1.85, pal, (0, 1, 3) if q > 0 else (0, 2), False, .06, *mt); [k.tube(mt[0], [(x, .3, 1.72 if v % 2 else 1.85), (x, 0, 1.72 if v % 2 else 1.85)], .01, 6, mt[1]) for x in (.03, 1.87)]; k.T.pop()
                shoes(k, q - .9, q + .9, .3, .0, .3) if v != 1 else None
    with k.at(0, k.D):
        if v in (0, 2, 4): mirror(k, .9, .15, 1.0, 2.2, v != 4, v == 0); k.sheet('velvet', lambda u, w: (-1.9 + 1.5 * u, -.15 + .04 * np.sin(u * 45), 2.5 - 2.48 * w), 60, 3, pal[2]); k.tube('brass', [(-2.0, -.15, 2.52), (-.3, -.15, 2.52)], .014, 8, BRASS)
        else: shelves_at(k, -1.2, 1.9, 2.3, wc, lambda *a: folded(*a, cols=pal), .15, .34, 5); mirror(k, .9, .1, 1.1, 2.3, False)
    with k.on(1):
        with k.at(.9 if v % 2 else -.9, 5.0): counter(k, 1.7, 1.0, .55, 'wood' if v != 1 else 'concrete', wc if v != 1 else H('b8b6b0'), 'marble' if v in (0, 4) else 'wood', WHITE if v in (0, 4) else wc, v == 0); till(k, .4, -.3, 1.0)
        if v != 1: bigtable(k, 0, 2.9, 1.5, .8, .76, wc); k.at(0, 3.28).__enter__(); folded(k, -.72, .72, .36, .76, .3, pal); k.T.pop(); k.at(0, 2.9).__enter__(); folded(k, -.72, .72, .36, .76, .22, pal); k.T.pop()
        else: k.at(-.9, 2.8).__enter__(); rail(k, 1.8, 1.4, pal, (0, 1), True, .075, *mt); k.T.pop()
        mannequin(k, 1.35 if v % 2 else -1.3, 2.0, k.pick(pal), k.pick(pal), 20, kind=3 if v in (0, 2) else 0); armchair(k, 1.1, 4.1, -40, pal[1] * .8, .7, 'velvet') if v in (0, 2) else None
        rug(k, 0, 3.0, 2.4, 2.0, pal[2]) if v in (2, 4) else None; chandelier(k, 0, 2.9, 2.6, 8, .4, 80) if v == 0 else None
    track(k, 2.2, 6, 26, NEUT, aim=(0, .8)); track(k, 3.8, 6, 24, NEUT, aim=(0, .8)); k.light(0, 1.0, 3.2, 40, 1, NEUT)
    with k.on(2):
        stage(k, .18, 1.0, wc if v != 1 else H('b8b6b0'), 'wood' if v != 1 else 'concrete')
        for i, x in enumerate((-1.7, -.75, 1.1, 1.95) if v % 2 else (-1.8, .2, 1.2)):
            with k.at(0, 0, .18): mannequin(k, x, .55, pal[i % len(pal)], pal[(i + 2) % len(pal)], k.rnd(-25, 25), kind=3 if (i + v) % 2 else 0)
        for x in ((.2,) if v % 2 else (-.8,)): k.box('wood', x - .22, x + .22, .3, .7, .18, .6, wc); handbag(k, x, .5, .6, pal[0]); shoe(k, x - .1, .35, .18, pal[1], 0, 2)
def shoeshop(k, v, paris):
    st = [dict(floor='chevron', fc=OAK, wall=('paint', H('e2d8c6')), panels=H('d2c6b0')), dict(floor='concrete', fc=H('b0aeaa'), wall=('paint', H('f0efec')), cornice=False), dict(floor='planks', fc=WALNUT, wall=('paint', H('2a3a34')), dado=('wood', WALNUT))][v]; shell(k, **st); wc = [WALNUT, WHITEW, OAK][v]; S = (lambda *a: shoes(*a, kinds=[(0, 2, 1), (3,), (0, 1)][v]))
    for w, u in (('L', 3.3), ('R', -3.3)):
        with k.wall(w, u): boards(k, 4.6, [.5, .85, 1.2, 1.55, 1.9, 2.25], .24, wc, 'wood', S, BRASS if v != 1 else IRON)
    with k.at(0, k.D): [shelves_at(k, x, 1.5, 2.6, wc, [lambda *a: packs(*a, s=(.17, .2), hs=(.1, .12), cells=(5, 5, 21), deep=1)], .1, .34, 5) for x in (-1.6, 1.6)]; mirror(k, 0, .3, 1.1, 2.1, v == 0)
    with k.on(1):
        for y in (2.3, 3.5): k.rbox('leather' if v != 1 else 'fabric', -.75, .75, y - .28, y + .28, .28, .46, .05, [H('6a3a24'), H('8a8c90'), H('3a5a4a')][v]); [k.box('wood', a * .65 - .03, a * .65 + .03, y + b * .2 - .03, y + b * .2 + .03, 0, .29, wc) for a in (-1, 1) for b in (-1, 1)]; [shoe(k, x, y - .48, 0, k.pick(SHOEC), k.rnd(-20, 20), [0, 3, 1][v]) for x in (-.3, -.18)]
        with k.at(-1.0, 5.0): counter(k, 1.5, 1.0, .5, 'wood', wc, 'wood', wc); till(k, .3, -.3, 1.0)
        k.box('mirror', 1.3, 1.7, 4.2, 4.22, .02, .5, WHITE)
    [track(k, y, 6, 26, NEUT, aim=(0, .7)) for y in (1.6, 3.4)] if v else [pendant(k, x, y, 2.6, 'globe', 0, 32, NEUT) for x in (-1, 1) for y in (2.2, 3.8)]
    with k.on(2):
        for i, x in enumerate(np.linspace(-2.05, 2.05, 8)): h = [.45, .75, .3, .6][i % 4]; k.box('wood', x - .22, x + .22, .2, .75, 0, h, wc); [shoe(k, x + q, .42, h, SHOEC[(i * 3) % 10], 20, [0, 3, 1][v] if i % 2 else [2, 3, 0][v], 1.1) for q in (-.07, .07)]
def bijou(k, v, paris):
    shell(k, 'marble' if v == 0 else 'herring', WHITE if v == 0 else WALNUT, ('paint', [H('2a2f3c'), H('e8dfd0')][v]), panels=[H('343a4a'), WHITE][v], dado=('satin', [H('20242e'), H('d8ccb8')][v]), rose=True, ceil=H('ece6da')); c = [H('20242e'), WHITE][v]
    J = rows(lambda k, x, y, z: bust(k, x, y, z, .8, [H('ece4d8'), H('26222a')][v], k.pick([H('1a4ab0'), H('b01030'), H('107048'), WHITE])), .22, .4)
    def R(k, x0, x1, d, z, h):   # ring trays
        for a in np.arange(x0, x1 - .3, .34): k.box('velvet', a + .02, a + .32, -d + .04, -.06, z, z + .03, [H('ece4d8'), H('26222a')][v]); [k.tube('brass', [(a + .06 + i * .055 + .009 * math.cos(t), -d + .1 + j * .09, z + .038 + .009 * math.sin(t)) for t in np.linspace(0, TAU, 9)], .002, 4, BRASS) or k.ball('gloss', a + .06 + i * .055, -d + .1 + j * .09, z + .051, .005, col=k.pick([WHITE, H('b01030'), H('1a4ab0')]), seg=5) for i in range(5) for j in range(max(1, int((d - .12) / .09)))]
    with k.at(0, k.D): [shelves_at(k, x, 1.2, 2.5, c, J, .9, .3, 4, 'satin', lit=True, crown=True) for x in (-1.7, 1.7)]; mirror(k, 0, .9, 1.3, 1.7, True, True)
    for w, u in (('L', 3.2), ('R', -3.2)):
        with k.wall(w, u): [shelves_at(k, q, 1.3, 2.4, c, J, .9, .28, 4, 'satin', lit=True) for q in (-1.2, 1.2)]
    with k.on(1):
        with k.at(0, 4.4): vitrine(k, 2.6, 1.02, .6, [R, J], .45, c, 'satin', 2)
        with k.at(-1.0, 2.9, 0, 90): vitrine(k, 1.6, 1.02, .5, [R], .5, c, 'satin', 1)
        armchair(k, .8, 3.2, 200, H('b8a8a0'), .65, 'velvet'); chandelier(k, 0, 3, 2.6, 10, .45, 90)
    spots(k, 4, 4, 13)
    with k.on(2): stage(k, .75, .7, c, 'satin'); [bust(k, x, .35 + .15 * (i % 2), .75 + .12 * (i % 3), 1.15, [H('ece4d8'), H('26222a')][v], k.pick([H('1a4ab0'), H('b01030'), H('107048')])) or k.box('satin', x - .13, x + .13, .2 + .15 * (i % 2), .55 + .15 * (i % 2), .75, .75 + .12 * (i % 3), c) for i, x in enumerate(np.linspace(-2, 2, 11))]
def opticien(k, v, paris):
    st = [dict(floor='planks', fc=OAK, wall=('paint', H('f0f0ec')), cornice=False), dict(floor='herring', fc=WALNUT, wall=('paint', H('2f4450')), panels=H('28394a')), dict(floor='terrazzo', fc=WHITE, wall=('paint', H('d8b8a8')), cornice=False)][v]; shell(k, **st); c = [WHITE, WALNUT, OAK][v]
    G = lambda k, a, b, d, z, h: [frames_(k, x, -d * .7, z + .03, k.pick([BLACK, H('6a3a1c'), BRASS, H('8a2f2a'), H('2a4a6a'), H('c8a070')]), 1.15) for x in np.arange(a + .1, b - .05, .19)]
    for w, u in (('L', 3.2), ('R', -3.2)):
        with k.wall(w, u): 
            for q in (-1.45, 0, 1.45): k.box('satin', q - .68, q + .68, -.03, 0, .75, 2.35, WHITE); boards(k, 1.3, list(np.linspace(.85, 2.1, 7)), .14, c, 'satin' if v == 0 else 'wood', G, WHITE); k.at(q, 0).__enter__(); boards(k, 1.3, list(np.linspace(.85, 2.1, 7)), .14, c, 'satin' if v == 0 else 'wood', G, WHITE); k.T.pop(); k.box('shade', q - .66, q + .66, -.12, -.1, 2.36, 2.38, NEUT); k.light(q, -.3, 2.5, 16, .4, NEUT)
            k.box('wood', -2.2, 2.2, -.35, 0, 0, .7, c)
    with k.at(0, k.D): doorway(k, 1.0, 2.1, c); mirror(k, 1.5, .8, .8, 1.5, False); picture(k, -1.5, 1.2, .8, 1.1, 6)
    with k.on(1):
        for x, y in ((-.7, 2.6), (.7, 3.8)): desk(k, x, y, 0, 1.1, c, x > 0); chair(k, x, y - .7, 180, 'shell', WHITE); swivel(k, x, y + .65, 0); k.box('mirror', x - .4, x - .15, y, y + .02, .76, 1.1, WHITE)
    spots(k, 3, 4, 26, COOL * .5 + NEUT * .5)
    with k.on(2):
        stage(k, .7, .7, c, 'satin' if v == 0 else 'wood')
        for i, x in enumerate(np.linspace(-2, 2, 8)): h = .7 + .12 * (i % 3); k.box('gloss', x - .15, x + .15, .25, .55, .7, h + .02, [WHITE, BRASS, H('e8d8c8')][v]); frames_(k, x, .38, h + .055, k.pick([BLACK, H('6a3a1c'), H('8a2f2a')]), 1.7)
def pharmacie(k, v, paris):
    st = [dict(floor='terrazzo', fc=WHITE, wall=('paint', H('eef2ee')), cornice=False), dict(floor='checker', fc=WHITE, wall=('paint', H('e2d8c0')), dado=('wood', WALNUT)), dict(floor='square', fc=H('dcdcd8'), wall=('paint', WHITE), cornice=False)][v]; shell(k, **st); c = [WHITE, WALNUT, H('dfeae4')][v]; m = 'satin' if v != 1 else 'wood'; gr = H('2f9a5a')
    F = [cosmetics, packs, cosmetics, packs]
    with k.at(0, k.D):
        if v == 1: [shelves_at(k, x, 1.55, 2.8, c, [packs, lambda *a: jars(*a, fill=[WHITE, CREAM, H('2a4a6a')]), packs, lambda *a: jars(*a, fill=[WHITE])], .9, .3, 4, crown=True) for x in (-1.6, 0, 1.6)]
        else: [shelves_at(k, x, 1.55, 2.4, c, lambda *a: packs(*a, s=(.06, .11), hs=(.05, .1)), .7, .3, 7, m, lit=True) for x in (-1.6, 0, 1.6)]; k.box('neon', -.3, .3, -.36, -.34, 2.75, 2.93, gr * .5); k.box('neon', -.09, .09, -.36, -.34, 2.54, 3.14, gr * .5)
    for w, u in (('L', 3.2), ('R', -3.2)):
        with k.wall(w, u): [shelves_at(k, q, 1.4, 2.2, c, F, .25, .32, 6, m, lit=v != 1) for q in (-1.5, 0, 1.5)]; k.box('satin', -2.2, 2.2, -.05, 0, 2.3, 2.6, gr if v != 1 else c)
    with k.on(1):
        for x in ((-1.1, .9) if v != 1 else (0,)):
            with k.at(x, 4.6): counter(k, 1.6 if v != 1 else 3.2, 1.05, .55, m, c, 'gloss' if v != 1 else 'marble', WHITE, v == 1); till(k, .3, -.3, 1.05); packs(k, -.7, -.1, .3, 1.05, .2, (.05, .08), (.08, .12))
        gondola(k, .1, 2.7, 1.5, 1.3, 4, cosmetics, 90 if v != 2 else 0, WHITE)
        figure(k, .9, 5.2, WHITE) if v == 0 else None
    panels(k, 3, 3, 40) if v != 1 else [pendant(k, x, 3.6, 2.5, 'globe', 0, 46, NEUT) for x in (-1.2, 0, 1.2)]; k.light(0, 1.5, 3.2, 50, 1, COOL)
    with k.on(2):
        for i, x in enumerate((-1.8, -.6, .6, 1.8)): k.box('satin', x - .45, x + .45, .2, .7, 0, .5, WHITE if v != 1 else c); k.quad('art', (x - .4, .68, .55), (x + .4, .68, .55), (x + .4, .68, 1.6), (x - .4, .68, 1.6), (1, 1, 1), cellof([1, 5, 9, 7][i], 4)); k.at(x, .55).__enter__(); cosmetics(k, -.4, .4, .3, .5, .3); k.T.pop()
def coiffeur(k, v, paris):
    st = [dict(floor='planks', fc=OAK, wall=('paint', H('e9e4dc')), panels=WHITE), dict(floor='checker', fc=WHITE, wall=('metro', WHITE), cornice=False, ceil=H('303436')), dict(floor='concrete', fc=H('b4b0a8'), wall=('paint', H('c8a39a')), cornice=False)][v]; shell(k, **st); cc = [H('26282a'), H('7a1f1a'), H('5a4a40')][v]; fr = v != 1
    def station(k):
        mirror(k, 0, .95, .8, 1.3, v == 0, v == 0) if v != 2 else (k.at(0, -.03, 1.6, 0, 1, 90).__enter__(), k.cyl('mirror', .45, 0, .02, 32, WHITE), k.lathe('brass', [(.45, 0), (.475, .03)], 32, BRASS), k.T.pop()); k.box('marble' if v < 2 else 'wood', -.5, .5, -.3, 0, .8, .84, WHITE if v < 2 else OAK); cosmetics(k, -.45, .3, .2, .84, .25); [k.ball('shade', q, -.07, 1.0 + .3 * i, .045, col=WARM * 1.2, seg=10) for q in (-.5, .5) for i in range(4)] if v == 1 else None; k.light(0, -.35, 2.1, 14, .4, NEUT)
    for u in (1.9, 3.3, 4.7):
        with k.wall('L', u): station(k)
        if v != 2:
            with k.wall('R', -u): station(k)
    with k.at(0, k.D): [k.at(x, 0).__enter__() and (k.rbox('gloss', -.3, .3, -.5, -.05, .8, 1.0, .06, BLACK if v != 2 else WHITE), k.rbox('leather', -.26, .26, -1.2, -.55, .35, .55, .06, cc), k.rbox('leather', -.26, .26, -.75, -.6, .5, .95, .05, cc), k.T.pop()) for x in (-1.2, 0)]; shelves_at(k, 1.6, 1.3, 2.3, WHITE if v != 2 else OAK, [cosmetics], .3, .28, 5, 'satin' if v != 2 else 'wood', lit=True); boards(k, 2.6, [1.7, 2.1], .2, WHITE, 'satin', cosmetics) if False else picture(k, -.6, 1.6, 1.4, .9)
    with k.on(1):
        for u in (1.9, 3.3, 4.7):
            for x, r in ((-1.45, 90), (1.45, -90))[:2 if v != 2 else 1]:
                with k.at(x, u, 0, r): k.cyl('chrome', .28, 0, .03, 24, STEEL); k.cyl('chrome', .045, .03, .42, 12, STEEL); k.rbox('leather', -.26, .26, -.25, .25, .42, .55, .05, cc); k.rbox('leather', -.25, .25, .2, .32, .55, 1.05, .05, cc); [k.rbox('leather', q * .29 - .035, q * .29 + .035, -.2, .2, .66, .72, .025, cc) or k.tube('chrome', [(q * .29, 0, .68), (q * .29, 0, .48)], .015, 6, STEEL) for q in (-1, 1)]; k.box('chrome', -.18, .18, -.45, -.3, .2, .22, STEEL)
        if v == 2: 
            with k.at(1.4, 2.6, 0, -90): counter(k, 1.6, 1.05, .5, 'wood', OAK, 'marble', WHITE, False); till(k, .3, -.2, 1.05); plant(k, -.5, -.2, 1.05, .35)
        [pendant(k, x, y, 2.5, ['globe', 'dome', 'rattan'][v], BLACK, 34, NEUT) for x, y in ((0, 2), (0, 3.4), (0, 4.8))]
    with k.on(2): [chair(k, x, .7, 180, 'shell' if v != 1 else 'metal', [WHITE, IRON, H('d8a08a')][v]) for x in (-1.6, -1.0)]; plant(k, 1.9, .6, 0, 1.1, None, 1); table(k, .5, .6, .3, .5); [k.box('pack', .4, .6, .5, .75, .5 + i * .008, .506 + i * .008, (1, 1, 1), cellof(i * 11, 8)) for i in range(4)]
    spots(k, 2, 3, 14)
def office(k, v, paris):
    st = [dict(floor='planks', fc=H('a8967e'), wall=('paint', H('eceae4')), cornice=False), dict(floor='fabric', fc=H('5a6470'), wall=('paint', H('e6e8ea')), cornice=False), dict(floor='chevron', fc=OAK, wall=('paint', H('ebe6da')), panels=WHITE, rose=True), dict(floor='fabric', fc=H('6a6a68'), wall=('paint', H('e8e4dc')), cornice=False)][v]; shell(k, **st); ac = [H('c0392b'), H('24508a'), H('274038'), H('d8882a')][v]
    if v in (0, 1): 
        for w, u in (('L', 3.2), ('R', -3.2)):   # property cards, lit, or the bank's posters
            with k.wall(w, u): [k.box('shade', x - .16, x + .16, -.02, 0, z, z + .24, COOL * .4) or k.quad('art', (x - .14, -.022, z + .06), (x + .14, -.022, z + .06), (x + .14, -.022, z + .22), (x - .14, -.022, z + .22), (1, 1, 1), cellof(int(k.r.integers(16)), 4)) for x in np.linspace(-1.8, 1.8, 9) for z in (1.15, 1.45, 1.75)] if v == 0 else [picture(k, x, 1.0, .9, 1.3) for x in (-1.3, .1, 1.5)]
        with k.at(0, k.D): k.box('satin', -2.5, 2.5, -.05, 0, 0, 3.4, ac); k.box('neon', -.7, .7, -.08, -.05, 2.3, 2.6, WHITE * .3)
    else:
        with k.wall('L', 3): shelves(k, 4.0, 2.3, .34, 6, WHITEW if v == 3 else OAK, fill=[books, packs, books])
        with k.wall('R', -3): [picture(k, q, 1.3, .9, .7) for q in (-1.2, .1, 1.4)]
        with k.at(0, k.D): k.box('gloss', -1.9, 1.9, -.03, 0, .1, 2.4, H('8a9a9e')); [k.box('satin', x - .02, x + .02, -.05, 0, 0, 2.45, IRON) for x in (-1.9, -.6, .6, 1.9)]
    with k.on(1):
        for i, (x, y) in enumerate(((-1.3, 2.2), (1.1, 2.9), (-1.2, 4.3)) if v != 3 else ((-1.4, 1.8), (.2, 1.8), (1.6, 1.8), (-1.4, 3.6), (.2, 3.6), (1.6, 3.6))): desk(k, x, y, 0, 1.4, WHITEW if v != 2 else OAK); swivel(k, x, y + .7, 0, BLACK if v != 2 else H('6a4a34')); [chair(k, x + q, y - .75, 180, 'shell', [WHITE, ac, H('b8a890'), WHITE][v]) for q in ((-.3, .3) if v != 3 else ())]
        plant(k, 2.0, 4.8, 0, 1.2, WHITE); plant(k, -2.1, 5.4, 0, .9, WHITE, 1)
    (panels(k, 3, 4, 30) if v in (1, 3) else spots(k, 3, 4, 32))
    [pendant(k, x, y, 2.4, 'cone', ac, 20, NEUT) for x, y in ((-1.3, 2.2), (1.1, 2.9))] if v in (0, 2) else None
    with k.on(2):
        if v == 0: [k.tube('steel', [(x, .25, 0), (x, .25, 3.4)], .003, 4, STEEL) or [k.box('shade', x + .03, x + .4, .24, .25, z, z + .27, COOL * .35) or k.quad('art', (x + .05, .235, z + .08), (x + .38, .235, z + .08), (x + .38, .235, z + .25), (x + .05, .235, z + .25), (1, 1, 1), cellof(int(k.r.integers(16)), 4)) for z in (1.0, 1.35, 1.7)] for x in np.linspace(-2.2, 1.7, 6)]
        else: [plant(k, x, .4, 0, .9, WHITE, i % 2) for i, x in enumerate((-2.1, 2.1))]; ([k.at(q, .42).__enter__() and (k.box('satin', -.3, .3, -.2, .2, 0, .03, IRON), k.box('satin', -.01, .01, -.01, .01, 0, .8, IRON), picture(k, 0, .75, .62, .95, 5 + i * 4), k.T.pop()) for i, q in enumerate((-.75, .75))]) if v == 1 else armchair(k, -.8, .7, 180, H('8a8c86'), .7, 'fabric') if v == 2 else None
def tabac(k, v, paris):
    shell(k, 'square', H('c8bca8'), ('paint', H('e2cfae')), dado=('wood', CHERRY), cornice=False)
    with k.at(.6, k.D): shelves(k, 3.6, 2.5, .22, 8, CHERRY, fill=lambda *a: packs(*a, s=(.055, .06), hs=(.09, .092), deep=1), z0=1.0); k.box('neon', -1.7, 1.7, -.25, -.23, 2.55, 2.75, H('c0281c') * .5)
    with k.wall('L', 3.2): [[k.box('wood', -2.0, 2.0, -.08 - .02 * j, 0, z, z + .02, CHERRY), [k.box('pack', x - .1, x + .1, -.07, -.06, z + .02, z + .3, (1, 1, 1), cellof(int(k.r.integers(64)), 8)) for x in np.linspace(-1.85, 1.85, 17)]] for j, z in enumerate((.4, .75, 1.1, 1.45, 1.8, 2.15))]
    with k.wall('R', -3.0): banquette(k, 2.6, H('6a1f1c')); mirror(k, 0, 1.3, 2.2, 1.0, False)
    with k.on(1):
        with k.at(.5, 4.6): counter(k, 3.4, 1.1, .6, 'wood', CHERRY, 'zinc', STEEL); till(k, -.3, -.3, 1.1); packs(k, .1, 1.5, .3, 1.1, .25, (.05, .09), (.08, .14)); jars(k, -1.6, -.6, .3, 1.1, .3)
        [table(k, 1.4, y, .3) or chair(k, .85, y, -90) for y in (1.8, 2.9)]; gondola(k, -.6, 2.7, 1.5, 1.2, 4, lambda *a: packs(*a, s=(.16, .2), hs=(.2, .24)), 90)
        [pendant(k, x, 3.9, 2.4, 'globe', 0, 40) for x in (-.8, .5, 1.8)]
    tubes(k, w=40, col=NEUT)
    with k.on(2): [[k.box('pack', x - .11, x + .11, .3 + .05 * j, .31 + .05 * j, .4 + .33 * j, .7 + .33 * j, (1, 1, 1), cellof(int(k.r.integers(64)), 8)) for j in range(3)] for x in np.linspace(-2.2, 2.2, 15)]; k.box('wood', -2.35, 2.35, .3, .6, 0, .4, CHERRY)
def hardware(k, v, paris):
    shell(k, 'planks' if v == 0 else 'concrete', OAK if v == 0 else H('aaa8a2'), ('paint', [H('d8cdb0'), H('e4e2dc')][v]), cornice=False); wc = [PINE, H('c0392b')][v]; m = 'wood' if v == 0 else 'satin'
    with k.wall('L', 3.2): k.at(0, 0, .8).__enter__(); hooks(k, 4.4, 1.9, tool, .2, .3); k.T.pop(); k.box(m, -2.2, 2.2, -.35, 0, 0, .75, wc); goodsmix(k, -2.1, 2.1, .3, .75, .2)
    with k.wall('R', -3.2): shelves(k, 4.4, 2.6, .35, 7, wc, m, [packs, cans, packs, jars], .1)
    with k.at(0, k.D): [[k.box('wood', x - .11, x + .11, -.3, 0, z, z + .15, PINE * .9), k.ball('brass', x, -.31, z + .075, .014, col=BRASS, seg=6)] for x in np.linspace(-2.2, 2.2, 19) for z in np.arange(.1, 1.7, .165)] if v == 0 else shelves(k, 4.6, 2.6, .35, 7, WHITE, 'satin', cans, .1); boards(k, 4.4, [1.95, 2.35], .3, wc, m, [cans, lambda *a: pots(*a, cols=[STEEL, H('c0392b'), H('2a5a9a')])]) if v == 0 else None
    with k.on(1): gondola(k, .4, 3.1, 2.4, 1.5, 5, [cans, packs, packs, jars], 90); counter_till(k, -.6, 5.0, wc, m); [k.tube('wood', [(x, 2.0, 0), (x + .05, 2.2, 1.4)], .014, 6, PINE) for x in np.linspace(-1.2, -.8, 6)]; k.cyl('zinc', .2, 0, .4, 20, STEEL) if False else basket(k, -1.0, 2.1, 0, .3, .4, STEEL)
    tubes(k, w=85, col=NEUT if v == 0 else COOL)
    with k.on(2): stage(k, .4, .8, wc, m); [cans(k, x - .3, x + .3, -.7, .4, .5, .08, .18) if False else k.at(x, .45, .4).__enter__() and ((k.lathe('gloss', [(0, 0), (.11, 0), (.13, .22), (.12, .22), (0, .05)], 20, k.pick(BRIGHT)) if i % 2 else [k.lathe('pack', [(.08, j * .2), (.08, j * .2 + .19), (0, j * .2 + .19)], 16, (1, 1, 1), True, cell=cellof(i * 5 + j, 8)) for j in range(3)]), k.T.pop()) for i, x in enumerate(np.linspace(-2.1, 2.1, 12))]; [k.at(x, .7, 0).__enter__() and (tool(k, 0, 0, 1.7), k.T.pop()) for x in np.linspace(-2, 2, 14)]; k.tube('steel', [(-2.4, .7, 1.72), (2.4, .7, 1.72)], .008, 5, STEEL)
def counter_till(k, x, y, c, m='wood', w=1.5, top='wood'):
    with k.at(x, y): counter(k, w, 1.0, .55, m, c, top, c, m == 'wood'); till(k, .3, -.3, 1.0)
def phoneshop(k, v, paris):
    shell(k, 'planks', H('c0b8a8'), ('paint', [H('f0f1f2'), H('24262a')][v]), cornice=False, ceil=[WHITE, H('303236')][v]); ac = [H('e2601c'), H('2a7ad0')][v]
    for w, u in (('L', 3.2), ('R', -3.2)):
        with k.wall(w, u): k.at(0, 0, .9).__enter__(); hooks(k, 4.2, 1.5, blister, .19, .3); k.T.pop(); k.box('satin', -2.1, 2.1, -.4, 0, .75, .85, WHITE); [phone(k, x, -.25, .85) for x in np.linspace(-1.9, 1.9, 14)]; k.box('shade', -2.1, 2.1, -.03, 0, 2.5, 2.8, np.asarray(ac) * .8)
    with k.at(0, k.D): k.box('satin', -2.5, 2.5, -.04, 0, 0, 3.4, ac); k.box('gloss', -1.1, 1.1, -.1, -.04, 1.4, 2.6, BLACK); k.quad('screen', (-1.06, -.105, 1.44), (1.06, -.105, 1.44), (1.06, -.105, 2.56), (-1.06, -.105, 2.56), (1, 1, 1), (0, 0, 1, 1))
    with k.on(1):
        for y in (2.2, 3.5): bigtable(k, 0, y, 2.0, .75, .92, OAK if v == 0 else WHITEW); [phone(k, x, y - .2, .92) for x in np.linspace(-.85, .85, 6)]; [phone(k, x, y + .15, .92, True) for x in (-.6, 0, .6)]
        counter_till(k, 1.1, 5.1, WHITE, 'satin')
    panels(k, 3, 4, 30) if v == 0 else track(k, 2.4, 6, 40, COOL) or track(k, 4, 6, 40, COOL)
    with k.on(2): stage(k, .7, .6, WHITE, 'satin'); [phone(k, x, .3, .7, i % 3 == 0) for i, x in enumerate(np.linspace(-2.1, 2.1, 13))]
def galerie(k, v, paris):
    st = [dict(floor='concrete', fc=H('c0beb8'), wall=('paint', H('f4f3f0')), cornice=False), dict(floor='chevron', fc=OAK, wall=('paint', H('f2efe8')), panels=None), dict(floor='planks', fc=WALNUT, wall=('paint', H('7a2f2c')), dado=('wood', WALNUT))][v]; shell(k, **st)
    for w, u, n in (('L', 3.2, 3), ('R', -3.2, 3), ('B', 0, 2)):
        with k.wall(w, u):
            for i in range(n if v != 2 else n + 1): q = ((i + .5) / (n if v != 2 else n + 1) - .5) * (4.8 if w != 'B' else 4.4); s = k.rnd(.7, 1.25) * (1 if v != 2 else .75); picture(k, q, 1.65 - s * .5, s, s * k.rnd(.8, 1.25), None, [WHITE, PINE, BRASS][v], v != 0)
            [picture(k, q, 2.35, .4, .45, None, BRASS) for q in np.linspace(-1.6, 1.6, 4)] if v == 2 else None
    with k.on(1):
        if v == 2:   # antiques
            armchair(k, -1.2, 2.4, 200, H('3a5a4a'), .75, 'velvet'); armchair(k, 1.2, 3.8, 150, H('a8803a'), .75, 'velvet'); bigtable(k, .5, 2.4, 1.2, .6, .75, CHERRY); [k.at(.5 + q, 2.4, .75).__enter__() and (k.lathe('brass', [(0, 0), (.06, 0), (.02, .05), (.03, .2), (.015, .3), (0, .3)], 14, BRASS), k.T.pop()) for q in (-.4, .4)]; pots(k, .2, .9, -.0, .75, .4) if False else plant(k, .5, 2.4, .75, .3); rug(k, 0, 3, 3.2, 2.6); chandelier(k, 0, 3, 2.5, 10, .5, 80); counter_till(k, -1.1, 5.0, WALNUT)
        else:
            for i, (x, y) in enumerate(((-.9, 2.6), (.9, 3.8), (.3, 1.9))[:3 - v]):
                k.box('satin', x - .2, x + .2, y - .2, y + .2, 0, 1.0, WHITE); t = np.linspace(0, TAU, 40); (k.tube('brass' if i else 'iron', [(x + .15 * math.cos(a) * (1 + .4 * math.sin(2 * a)), y + .13 * math.sin(3 * a), 1.28 + .24 * math.sin(a)) for a in t], .032, 10, BRASS if i else IRON) if i != 2 else k.ball('gloss', x, y, 1.2, .19, .13, .22, H('2a3a8a'), 20, .16))
            desk(k, 1.4, 5.1, 0, 1.3, WHITEW); swivel(k, 1.4, 5.6); k.rbox('leather', -1.1, .3, 4.0, 4.5, .28, .44, .04, BLACK) if v == 1 else None
    [track(k, y, 6, 34, NEUT, aim=(0, .9)) for y in (1.4, 2.9, 4.4)]
    with k.on(2): (k.box('satin', -1.9, -1.4, .35, .8, 0, .9, WHITE), k.ball('gloss', -1.65, .57, 1.12, .2, .15, .24, H('d8882a'), 20, .14)) if v < 2 else (pots(k, -2, 2, -.6, .5, .5), k.box('wood', -2.2, 2.2, .15, .6, .45, .5, WALNUT), [k.box('wood', x - .03, x + .03, .3, .36, 0, .45, WALNUT) for x in (-2, 2)]); [k.box('wood', 1.0, 1.95, .58, .62, .5, 1.75, WALNUT), k.quad('art', (1.05, .575, .55), (1.9, .575, .55), (1.9, .575, 1.7), (1.05, .575, 1.7), (1, 1, 1), cellof(4 + v * 3, 4)), [k.tube('wood', [(q, .65, 0), (1.47, .7, 1.9)], .016, 6, PINE) for q in (1.1, 1.85)]]
def laundry(k, v, paris):
    shell(k, 'square', [H('c8ccc8'), H('d8d0c0')][v], ('square', [H('a8c8d8'), WHITE][v]) if v == 0 else ('paint', H('e8c85a')), dado=None if v == 0 else ('square', WHITE), cornice=False)
    def washer(k, z=0, big=False): 
        k.box('gloss', -.33, .33, -.68, 0, z, z + .95, WHITE if v == 0 else STEEL); k.box('gloss', -.31, .31, -.69, -.67, z + .8, z + .93, [H('2a5a9a'), BLACK][v]); k.at(0, -.68, z + .42, 0, 1, 90).__enter__(); k.lathe('chrome', [(.25, 0), (.25, .03), (.19, .045), (.18, .02)], 28, STEEL); k.lathe('gloss', [(.18, .025), (.12, .04), (0, .045)], 24, H('1a2024')); k.T.pop(); k.box('neon', .16, .26, -.695, -.69, z + .85, z + .88, H('3ad06a') * .3)
    for w, u in (('L', 3.2), ('R', -3.2)):
        with k.wall(w, u): [k.at(x, 0).__enter__() and (washer(k), washer(k, .97) if w == 'R' or v else None, k.T.pop()) for x in np.linspace(-1.75, 1.75, 6)]; [k.box('gloss', x - .3, x + .3, -.02, 0, 2.1, 2.6, H('f0f0f0')) or None for x in (-1, 1)] if w == 'L' and v == 0 else None
    with k.at(0, k.D): door(k, WHITE); picture(k, -1.5, 1.2, .8, .9); k.box('gloss', 1.0, 1.7, -.6, 0, 0, 1.9, H('c0392b')); k.box('neon', 1.05, 1.5, -.605, -.6, .7, 1.75, COOL * .25)
    with k.on(1):
        bigtable(k, 0, 3.4, 1.0, 1.9, .85, WHITEW, 0, STEEL); [folded(k, -.45, .45, -.0, .85, .3) for _ in ()]; k.at(0, 3.6).__enter__(); folded(k, -.45, .45, .4, .85, .3); k.T.pop(); basket(k, .2, 2.75, .85, .2, .24, H('5aa0b4')); [chair(k, x, 1.7, 180 if x < 0 else 0, 'shell', BRIGHT[1 if v == 0 else 6]) for x in (-.5, .1, .7)]; basket(k, -.6, 2.2, 0, .24, .3, H('d8d8d4'))
    tubes(k, w=110)
    with k.on(2): [chair(k, x, .6, 0, 'shell', BRIGHT[1 if v == 0 else 6]) for x in (-2, -1.45, -.9)]; plant(k, 1.9, .5, 0, .8)
def concept(k, v, paris):
    st = [dict(floor='herring', fc=OAK, wall=('paint', H('efe9de')), rose=True), dict(floor='planks', fc=PINE, wall=('paint', H('5f7f78')), cornice=False), dict(floor='cement', fc=H('d8dcd8'), wall=('paint', H('e6b8a8')), cornice=False), dict(floor='planks', fc=WALNUT, wall=('paper', H('3a5a54')), dado=('wood', WALNUT))][v]; shell(k, **st); wc = [OAK, WHITEW, BRASS, WALNUT][v]; F = [giftmix, giftmix, [cosmetics, pots, cosmetics], [pots, books, jars]][v]
    with k.wall('L', 3.2): [shelves_at(k, x, 1.9, 2.5, wc, F, .3, .34, 5, 'wood' if v != 2 else 'satin') for x in (-1.1, 1.0)]
    with k.wall('R', -3.2): boards(k, 4.0, [.9, 1.35, 1.8, 2.25], .28, wc, 'wood' if v != 2 else 'satin', F, BRASS)
    with k.at(0, k.D): [picture(k, x, 1.5 + .1 * (i % 2), .5, .65) for i, x in enumerate(np.linspace(-1.9, .1, 4))]; doorway(k, 1.0, 2.1, WHITEW) if v == 1 else shelves_at(k, 1.4, 1.6, 2.3, wc, F, .3, .32, 5); k.box('wood', -2.2, .4, -.4, 0, .75, .8, wc); pots(k, -2.1, .3, .3, .8, .5)
    with k.on(1):
        bigtable(k, -.2, 2.6, 1.7, .9, .78, wc); k.at(-.2, 3.0).__enter__(); (pots if v != 3 else jars)(k, -.8, .8, .4, .78, .4); k.T.pop(); k.at(-.2, 2.55).__enter__(); F0 = F if callable(F) else F[0]; F0(k, -.8, .8, .35, .78, .4); k.T.pop()
        counter_till(k, .9, 4.9, wc); plant(k, -1.2, 4.2, 0, 1.2, None, 1); [k.rbox('fabric', 1.0, 1.5, 3.2 + .0, 3.7, 0, .4, .1, H('c8a03a'))]
        [pendant(k, x, y, 2.4, ['paper', 'rattan', 'globe', 'dome'][v], H('274038'), 32) for x, y in ((-.8, 2.5), (.8, 2.9), (0, 4.4))]
    track(k, 1.5, 5, 18, NEUT); 
    with k.on(2):
        for i, x in enumerate(np.linspace(-1.95, 1.95, 6)): h = [.7, .4, .9][i % 3]; k.box('wood' if v != 2 else 'satin', x - .27, x + .27, .2, .7, 0, h, [wc, WHITE, BRASS * .8][i % 3 if v == 0 else 0]); (plant(k, x, .45, h, .4, None, i % 2) if i % 3 == 0 else (k.at(x, .65).__enter__(), pots(k, -.25, .25, .4, h, .4), k.T.pop()))
def toys(k, v, paris):   # toys and presents
    shell(k, 'planks', PINE, ('paint', H('f0c85a')), cornice=False)
    T = rows(lambda k, x, y, z: [k.ball('knit', x, y, z + .07, .06, .055, .07, c := k.pick([H('b5804a'), H('e8dcc8'), H('8a8c90'), H('e8a0b0')]), 10), k.ball('knit', x, y - .01, z + .17, .05, .045, .045, c, 10), [k.ball('knit', x + q * .035, y, z + .21, .018, col=c, seg=7) for q in (-1, 1)], [k.ball('knit', x + q * .06, y - .03, z + .08, .022, .03, .02, c, 7) for q in (-1, 1)]], .17, .3)
    for w, u in (('L', 3.2), ('R', -3.2)):
        with k.wall(w, u): shelves(k, 4.4, 2.5, .34, 5, WHITEW, fill=[packs, T, lambda *a: packs(*a, s=(.18, .3), hs=(.15, .3)), T])
    with k.at(0, k.D): shelves(k, 4.6, 2.7, .34, 6, WHITEW, fill=[T, packs])
    with k.on(1): bigtable(k, 0, 2.7, 1.8, 1.0, .7, H('5aa0b4')); T(k, -.8, .8, -3.1, .7, .3); counter_till(k, 1.0, 5.0, H('c8362b'), 'satin'); [k.ball('gloss', x, 1.7, .16, .16, col=c, seg=16) for x, c in ((-1.2, H('c8362b')), (-.85, H('2a5a9a')))]; [pendant(k, x, y, 2.5, 'paper', 0, 40, NEUT) for x in (-1, 1) for y in (2.2, 4)]
    with k.on(2): stage(k, .5, .8, H('c8362b'), 'satin'); [T(k, -2.2, 2.2, -.65, .5, .4)]; [_pile(k, x, .6, H('2a5a9a'), .5, 5) for x in (-1.5, 1.4)]
def records(k, v, paris):
    shell(k, 'planks', WALNUT, ('paint', H('2a2c34')), cornice=False, ceil=H('3a3c40'))
    sl = lambda k, x, z, y=-.02: k.quad('art', (x - .155, y, z), (x + .155, y, z), (x + .155, y, z + .31), (x - .155, y, z + .31), (1, 1, 1), cellof(int(k.r.integers(16)), 4))
    for w, u in (('L', 3.2), ('R', -3.2), ('B', 0)):
        with k.wall(w, u): [sl(k, x, z) for x in np.linspace(-1.9, 1.9, 11) for z in (1.35, 1.75, 2.15, 2.55)]; k.box('wood', -2.1, 2.1, -.45, 0, 0, .75, PINE); [k.box('pack', x, x + .28, y - .004, y, .72, .98, np.ones(3) * k.rnd(.5, 1.1), cellof(int(k.r.integers(64)), 8)) for x in np.linspace(-2.05, 1.75, 13) for y in np.linspace(-.42, -.05, 12)]
    def bin_(x, y):
        k.box('wood', x - .75, x + .75, y - .5, y + .5, .4, .8, PINE); [k.box('wood', x + a * .68 - .04, x + a * .68 + .04, y + b * .42 - .04, y + b * .42 + .04, 0, .4, PINE) for a in (-1, 1) for b in (-1, 1)]
        for i in range(4):
            for j in range(26): q = cellof(int(k.r.integers(64)), 8); k.box('pack' if j % 2 else 'art', x - .7 + i * .355, x - .4 + i * .355, y - .46 + j * .036, y - .456 + j * .036, .72, 1.0 + k.rnd(-.02, .02), np.ones(3) * k.rnd(.5, 1.1), q if j % 2 else cellof(int(k.r.integers(16)), 4))
    with k.on(1): [bin_(x, y) for x, y in ((-.3, 2.3), (-.3, 3.8))]; counter_till(k, 1.3, 5.0, WALNUT); [pendant(k, x, y, 2.4, 'dome', H('c8752a'), 34) for x, y in ((-.3, 2.2), (-.3, 3.8), (1.3, 4.6))]
    track(k, 1.5, 6, 24, WARM); track(k, 4.6, 6, 24, WARM)
    with k.on(2): stage(k, .5, .7, WALNUT); [k.at(x, .5, .5, 0, 1, -12).__enter__() and (sl(k, 0, 0, 0), k.T.pop()) for x in np.linspace(-2.1, 2.1, 12)]; [k.at(x, .4, .5).__enter__() and (k.box('wood', -.2, .2, -.15, .15, 0, .1, WALNUT), k.cyl('gloss', .14, .1, .11, 28, BLACK), k.cyl('gloss', .045, .11, .112, 16, H('c0392b')), k.T.pop()) for x in (-.6, .9)]
def taqueria(k, v, paris):
    shell(k, 'square', [H('b8603a'), H('d8c8a8')][v], ('paint', [H('e8a02a'), H('2a8a8a')][v]), dado=('square', [H('2a6a8a'), H('d85a3a')][v]), cornice=False)
    with k.at(0, k.D): [k.box('gloss', x - .55, x + .55, -.06, 0, 2.2, 2.85, BLACK) or k.quad('board', (x - .52, -.065, 2.23), (x + .52, -.065, 2.23), (x + .52, -.065, 2.82), (x - .52, -.065, 2.82), (1.5, 1.5, 1.5), (0, 0, 1, 1)) for x in (-1.75, -.58, .58, 1.75)]; k.box('steel', -2.4, 2.4, -.5, 0, 0, .9, STEEL); k.box('steel', -2.4, .6, -.6, 0, 1.75, 2.1, STEEL); [k.at(x, -.25, .9).__enter__() and (k.cyl('steel', .15, 0, .22, 20, STEEL), k.T.pop()) for x in (-1.8, -1.35, -.9)]; pots(k, .3, 2.2, .3, .9, .3)
    with k.wall('L', 3): [picture(k, q, 1.4, .7, .8, None, BRIGHT[i % 7], False) for i, q in enumerate((-1.6, -.5, .6, 1.7))]
    with k.wall('R', -2.6): k.at(-1.2, 0).__enter__(); fridge(k, 1.1, 2.0, .6, 1, lambda *a: bottles(*a, kind='spirit')); k.T.pop(); picture(k, .8, 1.3, 1.2, .9)
    with k.on(1):
        with k.at(-.2, 4.7): counter(k, 3.6, 1.05, .65, 'square', [H('2a6a8a'), H('d85a3a')][v], 'steel', STEEL, False); k.quad('glass', (-1.7, -.6, 1.05), (.6, -.6, 1.05), (.6, -.45, 1.4), (-1.7, -.45, 1.4)); [k.box('skin', x - .1, x + .1, -.45, -.15, 1.05, 1.07, k.pick([H('c0392b'), H('6aa03a'), H('e8d8b0'), H('6a2f1c'), H('e8b83a')])) for x in np.linspace(-1.55, .45, 9)]; till(k, 1.3, -.3, 1.05); 
        for x, y in ((-1.4, 1.7), (.1, 1.7), (1.6, 1.7), (-1.4, 3.0), (.2, 3.0)): bigtable(k, x, y, .75, .7, .74, [H('c0392b'), OAK][v], 0, IRON); [chair(k, x, y + s * .55, 0 if s > 0 else 180, 'metal', k.pick([H('c0392b'), H('2a7a6a'), H('e0a02a')])) for s in (-1, 1)]; bottle(k, x + .1, y, .74, H('b8241c'), SPIRIT, .55)
        for y in (1.8, 3.1): 
            for i, x in enumerate(np.linspace(-2.3, 2.3, 13)): z = 3.05 - .14 * math.sin((i + .5) / 13 * math.pi * 2) ** 2; k.quad('matte', (x - .16, y, z - .24), (x + .16, y, z - .24), (x + .16, y, z), (x - .16, y, z), BRIGHT[i % 8])
        [pendant(k, x, y, 2.4, 'dome' if v else 'rattan', H('c0392b'), 30) for x, y in ((-1.3, 2.3), (.9, 2.3), (-1, 4.0), (1, 4.0))]
    tubes(k, w=28, col=NEUT)
    with k.on(2): stage(k, .75, .35, H('c0392b')); [plant(k, x, .3, .75, .34, H('b5603a'), 1) for x in np.linspace(-2.1, 2.1, 6)]; neon(k, 1.2, 2.3, .9, .4, H('ff5a2a'), 0) if False else None
def diner(k, v, paris):
    st = [dict(floor='checker', fc=WHITE, wall=('paint', H('d8e8e4')), dado=('metro', H('c0392b')), cornice=False), dict(floor='planks', fc=OAK, wall=('brick', H('f0e8e0')), cornice=False, ceil=H('303234')), dict(floor='terrazzo', fc=WHITE, wall=('paint', H('e8dcc0')), dado=('square', H('3a7a6a')), cornice=False)][v]; shell(k, **st); cc = [H('b8241c'), H('4a3020'), H('3a7a6a')][v]
    with k.at(.4, k.D): k.box('steel', -2, 2, -.5, 0, 0, .92, STEEL); [k.box('gloss', x - .6, x + .6, -.06, 0, 2.2, 2.8, BLACK) or k.quad('board', (x - .57, -.065, 2.23), (x + .57, -.065, 2.23), (x + .57, -.065, 2.77), (x - .57, -.065, 2.77), (1.4, 1.4, 1.4), (0, 0, 1, 1)) for x in (-1.3, 0, 1.3)]; boards(k, 3.6, [1.35, 1.75], .25, STEEL, 'steel', [pots, jars]); k.at(-1.3, 0, .92).__enter__(); coffee_machine(k, .7); k.T.pop()
    for y in (1.9, 3.2, 4.5):   # booths down one side
        with k.at(-1.75, y): [k.rbox('leather', -.7, .5, s * .62 - .12, s * .62 + .12, .4, 1.1, .05, cc) or k.rbox('leather', -.7, .5, s * .42 - .22, s * .42 + .22, .28, .46, .05, cc) for s in (-1, 1)] if v != 1 else None
    with k.wall('L', 3.2): [picture(k, q, 1.5, .7, .6) for q in (-1.3, 0, 1.3)]
    with k.wall('R', -3): (neon(k, 0, 2.3, 1.4, .5, H('ff4a3a'), 1) if v == 0 else None); [picture(k, q, 1.3, .5, .6) for q in (-1.2, 0, 1.2)]
    with k.on(1):
        with k.at(.6, 4.4): counter(k, 3.0, 1.0, .6, ['gloss', 'wood', 'square'][v], [cc, WALNUT, H('3a7a6a')][v], 'steel' if v == 0 else 'wood', STEEL if v == 0 else OAK, v == 1); till(k, 1.1, -.3, 1.0); [k.cyl for _ in ()]; cake(k, -.9, -.3, 1.0); cake(k, -.4, -.3, 1.0)
        [stool(k, x, 3.5, .7, STEEL, 'metal', cc) for x in np.linspace(-.6, 1.8, 5)]
        for y in (1.9, 3.2, 4.5)[:3 if v != 1 else 2]: bigtable(k, -1.75, y, 1.1, .6, .74, WHITEW if v == 0 else OAK, 0, STEEL); setting(k, -1.6, y - .1, .74); cup(k, -1.9, y + .1, .74); bottle(k, -2.1, y, .74, H('b8241c'), SPIRIT, .5); ([chair(k, -1.75, y + s * .6, 0 if s > 0 else 180, 'metal', IRON) for s in (-1, 1)] if v == 1 else None)
        for x, y in ((.7, 2.0), (1.7, 2.3)): table(k, x, y, .34, tc=WHITE); [chair(k, x + s * .6, y, s * 90, 'metal' if v < 2 else 'bentwood', [cc, IRON, OAK][v]) for s in (-1, 1)]
        [pendant(k, x, y, 2.3, ['globe', 'dome', 'cone'][v], IRON if v == 1 else BRASS, 26) for x, y in ((-1.7, 1.9), (-1.7, 3.2), (-1.7, 4.5), (0, 3.9), (1.3, 3.9))]
    with k.on(2): k.rbox('leather', -2.3, 2.3, .55, .95, .3, .48, .04, cc) if v == 0 else [plant(k, x, .4, 0, .8) for x in (-2, 2)]; [table(k, x, .45, .26, tc=WHITE) for x in (-1.2, 1.2)] if v else None
def pizza(k, v, paris):
    shell(k, 'checker' if v == 0 else 'hex', WHITE, ('brick', WHITE) if v == 0 else ('metro', WHITE), cornice=False)
    with k.at(.6, k.D): k.at(-.1, -.15).__enter__(); k.ball('metro' if v else 'brick', 0, 0, 1.25, 1.1, .7, 1.0, H('d8d0c0') if v else WHITE, 26); k.box('stone', -1.1, 1.1, -.6, .1, 0, 1.0, WHITE); k.T.pop(); k.box('matte', -.45, .3, -.86, -.8, 1.12, 1.45, BLACK); k.box('neon', -.3, .1, -.875, -.86, 1.13, 1.22, np.array([1, .35, .06])); k.light(-.1, -1.0, 1.3, 18, .3, [1, .4, .1])
    with k.wall('L', 3): [picture(k, q, 1.4, .6, .7) for q in (-1.4, -.4, .6, 1.6)]; 
    with k.wall('R', -3): boards(k, 3.4, [1.5, 1.95], .25, WALNUT, fill=[cans, bottles])
    with k.on(1):
        with k.at(.4, 4.5): vitrine(k, 2.6, 1.2, .7, [rows(lambda k, x, y, z: [k.at(x, y, z).__enter__(), k.cyl('crust', .17, 0, .015, 24), k.cyl('skin', .15, .015, .02, 24, H('d8602a')), [k.cyl('satin', .001, 0, .001, 3)] and [k.ball('satin', k.rnd(-.1, .1), k.rnd(-.1, .1), .02, .02, .02, .006, k.pick([H('b8241c'), WHITE, H('3a7a2a')]), 7) for _ in range(9)], k.T.pop()], .38, .4)], .6, WALNUT if v == 0 else WHITE, 'wood' if v == 0 else 'metro', 1); till(k, 1.0, -.3, 1.225)
        for x, y in ((-1.5, 1.7), (.2, 1.8), (1.6, 1.8), (-1.5, 3.1)): bigtable(k, x, y, .8, .75, .74, OAK, 0, IRON) if v else (k.rbox('fabric', x - .4, x + .4, y - .38, y + .38, .6, .755, .012, H('b8241c')), _foot(k, x, y)); [chair(k, x, y + s * .58, 0 if s > 0 else 180, 'bentwood' if v == 0 else 'metal', WALNUT if v == 0 else H('c0392b')) for s in (-1, 1)]; bottle(k, x + .1, y, .755, GLASSC[0])
        [pendant(k, x, y, 2.35, 'dome', [H('b8241c'), BLACK][v], 30) for x, y in ((-1.5, 2.3), (.2, 2.2), (1.6, 2.2), (0, 4))]
    with k.on(2): [plant(k, x, .4, 0, .9, None, 1) for x in (-2.1, 2.1)]; [table(k, x, .55, .28) for x in (-.9, .9)]; [chair(k, x, .95, 0, 'bentwood', WALNUT) for x in (-.9, .9)]
def boba(k, v, paris):
    shell(k, 'terrazzo', WHITE, ('paint', H('f4e4e0')), dado=('square', H('f0b8b0')), cornice=False); 
    with k.at(0, k.D): [k.box('shade', x - .55, x + .55, -.05, 0, 2.15, 2.8, NEUT * .45) or [k.quad('pack', (x - .5 + .26 * i, -.055, 2.35), (x - .28 + .26 * i, -.055, 2.35), (x - .28 + .26 * i, -.055, 2.72), (x - .5 + .26 * i, -.055, 2.72), (1, 1, 1), cellof(int(k.r.integers(64)), 8)) for i in range(4)] for x in (-1.7, -.57, .57, 1.7)]; k.box('gloss', -2.4, 2.4, -.5, 0, 0, .92, WHITE); jars(k, -2.2, -.4, .3, .92, .4, [H('2a1208'), H('8a5a2a'), H('e8a0b0'), H('6aa04a'), H('e8c84a')], .075, .26); k.at(.6, 0, .92).__enter__(); coffee_machine(k, .8); k.T.pop()
    with k.wall('L', 3): [k.at(0, -.06, 1.9, 0, 1, 90).__enter__() and (k.lathe('neon', [(.5, 0), (.52, .01)], 40, H('ff8aa0') * .6), k.T.pop())]; banquette(k, 3.6, H('f0b8b0'), .85, WHITEW)
    with k.wall('R', -3): [leafy(k, x, -.1, z, .3, 14) for x in np.linspace(-1.6, 1.6, 8) for z in (1.2, 1.6, 2.0, 2.4)]
    with k.on(1):
        with k.at(.4, 4.5): counter(k, 3.4, 1.05, .6, 'square', H('f0b8b0'), 'marble', WHITE, False); till(k, 1.1, -.3, 1.05); [k.at(x, -.35, 1.05).__enter__() and (k.lathe('gloss', [(0, 0), (.032, 0), (.044, .15), (0, .15)], 14, k.pick([H('c8925a'), H('e8a0b0'), H('8ab06a'), H('e8c08a')])), k.lathe('gloss', [(.045, .15), (.03, .175), (0, .18)], 14, WHITE), k.tube('satin', [(0, 0, .15), (.02, 0, .25)], .006, 5, BRIGHT[3]), k.T.pop()) for x in np.linspace(-1.4, .4, 7)]
        [table(k, x, y, .3, tc=WHITE, c=WHITE) or [chair(k, x + s * .55, y, s * 90, 'shell', k.pick([WHITE, H('f0b8b0'), H('a8d0c0')])) for s in ((1,) if x < -1 else (-1, 1))] for x, y in ((-1.5, 1.8), (-1.5, 3.1), (.8, 2.0), (.8, 3.1))]; [pendant(k, x, y, 2.4, 'paper', 0, 34, NEUT) for x, y in ((-1.2, 2.3), (.9, 2.4), (-.5, 4), (1.3, 4))]
    spots(k, 3, 3, 14); 
    with k.on(2): k.box('wood', -2.3, 2.3, .1, .4, 1.0, 1.04, PINE); [stool(k, x, .75, .72, PINE, 'wood') for x in np.linspace(-1.8, 1.8, 5)]
def roaster(k, v, paris):
    shell(k, 'concrete', H('a8a6a0'), [('brick', H('e8e0d8')), ('wood', PINE)][v], cornice=False, ceil=H('303234'), left=('paint', H('e8e6e0')))
    with k.at(.6, k.D): boards(k, 3.4, [1.3, 1.75, 2.2], .26, OAK, fill=[lambda *a: packs(*a, s=(.1, .11), hs=(.2, .22), cells=(7, 23, 41)), pots, lambda *a: packs(*a, s=(.1, .11), hs=(.2, .22), cells=(12, 30))]); k.box('wood', -1.7, 1.7, -.5, 0, 0, .92, OAK); k.at(-.8, 0, .92).__enter__(); coffee_machine(k, .95, H('26282a'), 'gloss'); k.T.pop()
    with k.wall('L', 3): board(k, -.6, 1.3, 1.2, 1.2); [picture(k, q, 1.4, .5, .7) for q in (.8, 1.6)]
    with k.wall('R', -2.6): shelves(k, 1.8, 2.0, .35, 4, OAK, fill=lambda *a: packs(*a, s=(.1, .11), hs=(.2, .22)), z0=.3)
    with k.on(1):
        with k.at(.5, 4.5): counter(k, 3.2, 1.0, .7, 'wood', OAK, 'concrete', H('c0beb8'), False); till(k, 1.1, -.35, 1.0); k.at(-.8, -.1, 1.0).__enter__(); vitrine(k, 1.0, .4, .45, breads('croissant', .17, .16), .02, OAK, 'wood', 1); k.T.pop()
        with k.at(-1.5, 4.6): k.cyl('gloss', .42, .5, 1.3, 28, H('274038')); k.lathe('gloss', [(.42, 1.3), (.3, 1.5), (.12, 1.6), (.12, 2.0)], 24, H('274038')); k.at(.1, -.75).__enter__(); k.cyl('steel', .4, .55, .68, 28, STEEL); k.cyl('matte', .38, .66, .69, 28, H('3a1d0e')); k.T.pop(); [k.box('iron', a * .3 - .03, a * .3 + .03, b * .3 - .03, b * .3 + .03, 0, .5, IRON) for a in (-1, 1) for b in (-1, 1)]; k.tube('steel', [(0, 0, 1.9), (0, .3, 2.6), (0, .3, 3.4)], .07, 12, STEEL, 1)
        for i, (x, y) in enumerate(((-.9, 3.2), (-1.4, 3.3))): k.rbox('fabric', x - .26, x + .26, y - .2, y + .2, 0, .5, .12, H('b8986a')) 
        bigtable(k, 0, 2.2, 2.4, .75, .76 if v == 0 else 1.0, OAK, 0, IRON); [stool(k, x, 2.2 + s * .6, .46 if v == 0 else .72, OAK, 'metal') for x in (-.8, 0, .8) for s in (-1, 1)]; [cup(k, x, 2.1, .76 if v == 0 else 1.0) for x in (-.7, .3, .9)]
        [pendant(k, x, y, 2.4, ['dome', 'cone'][v], [IRON, WHITE][v], 30) for x, y in ((-.7, 2.2), (.7, 2.2), (-.3, 4), (1.3, 4))]
    with k.on(2): k.box('wood', -2.3, 2.3, .1, .42, 1.0, 1.05, OAK); [stool(k, x, .75, .72, IRON, 'metal') for x in np.linspace(-1.8, 1.8, 5)]; [plant(k, x, .25, 1.05, .25) for x in (-2, 2)]
def corner(k, v, paris):   # a corner store: packed
    shell(k, 'square', [H('c8c0b0'), H('b8b8b4')][v], ('paint', H('e8e4d8')), cornice=False); tubes(k, w=95)
    with k.at(0, k.D): [k.at(x, 0).__enter__() and (fridge(k, 1.6, 2.15, .65, 2, lambda *a: k.pick([cans, lambda *b: bottles(*b, kind='spirit'), cans])(*a)), k.T.pop()) for x in (-1.65, 0, 1.65)]
    with k.wall('L', 3.3): shelves(k, 4.6, 2.4, .36, 7, H('d8d4c8'), 'satin', goodsmix, .1)
    with k.wall('R', -3.3): shelves(k, 4.4, 2.6, .26, 7, WALNUT, fill=lambda *a: bottles(*a, kind='spirit'), z0=.9) if v == 0 else shelves(k, 4.4, 2.4, .36, 7, H('d8d4c8'), 'satin', goodsmix, .1)
    with k.on(1):
        gondola(k, -.5, 3.4, 2.6, 1.5, 5, goodsmix, 90)
        with k.at(1.35, 2.6, 0, -90): counter(k, 2.2, 1.05, .55, 'satin', H('8a7a60'), 'satin', H('c8c0b0'), False); till(k, .5, -.2, 1.05, 180); packs(k, -1.0, .2, .3, 1.05, .25, (.05, .09), (.06, .12)); [k.at(-.9 + i * .3, -.57, .15).__enter__() and (packs(k, 0, .28, .06, z, .2, (.05, .08), (.08, .14), None, 1), k.T.pop()) for i in range(6) for z in (0, .25, .5)]
    with k.on(2): [neon(k, x, 2.3, .8, .35, c, i % 3) if False else _neonat(k, x, 2.35, c, i) for i, (x, c) in enumerate(((-1.7, H('ff3a2a')), (0, H('3a8aff')), (1.7, H('3aff6a'))))]; [_pile(k, x, .5, H('c8c0b0'), .6, 4) for x in (-1.8, -.9, .4, 1.6)]
def _neonat(k, x, z, c, i):
    with k.at(0, .3): neon(k, x, z, .85, .36, c, i % 3)
def thrift(k, v, paris):
    shell(k, 'planks', OAK, ('paper', H('d8b86a')), cornice=False)
    for w, u in (('L', 3.3), ('R', -3.3)):
        with k.wall(w, u): [k.at(-2.1, -.35).__enter__(), rail(k, 4.2, 1.6, BRIGHT + SOFT, (0, 1, 2, 3), True, .05), k.T.pop()]; k.box('wood', -2.2, 2.2, -.35, 0, 2.05, 2.09, PINE); (bags if w == 'L' else pots)(k, -2.1, 2.1, .32, 2.09, .45)
    with k.at(0, k.D): shelves_at(k, -1.5, 1.8, 2.4, PINE, [shoes, books, giftmix, pots], .15, .34, 5); shelves_at(k, 1.6, 1.5, 2.4, WALNUT, [books, giftmix], .15, .34, 5); mirror(k, .2, .3, .8, 1.9, True, True)
    with k.on(1): [k.at(x, y).__enter__() and (rail(k, 1.5, 1.35, BRIGHT + SOFT, (0, 1), True, .05), k.T.pop()) for x, y in ((-1.1, 2.3), (-.4, 3.6))]; armchair(k, 1.2, 3.0, -30, H('b8803a'), .8, 'velvet'); counter_till(k, .9, 5.0, CHERRY); rug(k, .2, 3, 2.4, 2); [k.at(1.3, 4.0).__enter__(), k.lathe('brass', [(0, 0), (.15, 0), (.015, .03), (.015, 1.4)], 16, BRASS), k.lathe('shade', [(.22, 1.35), (.12, 1.65)], 20, WARM * .9), k.light(0, 0, 1.45, 18, .2, WARM), k.T.pop()]
    track(k, 2, 6, 26, WARM); track(k, 4, 6, 26, WARM)
    with k.on(2): stage(k, .2, .95, OAK); [k.at(0, 0, .2).__enter__() and (mannequin(k, x, .55, k.pick(BRIGHT), k.pick(BRIGHT), k.rnd(-20, 20), H('c8a88a'), i % 2 * 3), k.T.pop()) for i, x in enumerate((-1.7, -.6, 1.6))]; plant(k, .5, .5, .2, .6)

# ------------------------------------------------------------------ halls (12 x 8.5 x 15) and flats
def lobby(k, v, paris):
    shell(k, 'marble', H('e0d8cc'), ('stone', WHITE) if v == 0 else ('wood', WALNUT), cornice=False, ceil=H('f0eee8'), skirting=IRON)
    with k.at(0, k.D): [k.box('steel', x - .6, x + .6, -.05, 0, 0, 2.5, STEEL) or k.box('satin', x - .01, x + .01, -.055, -.05, 0, 2.5, IRON) or k.box('neon', x + .75, x + .85, -.03, 0, 1.2, 1.35, WARM * .3) for x in (-4, -2, 2, 4)]; k.box('wood', -5.8, 5.8, -.06, 0, 3.0, 7.8, WALNUT); k.at(0, 0, 3.6, 0, 4).__enter__(); picture(k, 0, 0, 1.4, .8, 2, WALNUT, False); k.T.pop()
    with k.on(1):
        with k.at(0, 10): counter(k, 4.5, 1.15, .9, 'marble', H('6a6a68'), 'marble', WHITE, False); till(k, -.8, -.3, 1.15); till(k, .8, -.3, 1.15); bunch(k, 1.7, -.4, 1.15, WHITE, .3, .7, 30)
        for x in (-3.6, 3.6): [armchair(k, x + a * .95, 5 + b * .95, r, H('8a7a68'), .9) for a, b, r in ((-1, 0, -90), (1, 0, 90))]; k.box('marble', x - .4, x + .4, 4.6, 5.4, .35, .4, WHITE); k.box('iron', x - .3, x + .3, 4.7, 5.3, 0, .35, IRON); rug(k, x, 5, 3.4, 2.6, H('5a6470')); plant(k, x, 7.6, 0, 2.6, WHITE)
        [k.box('stone', x - .35, x + .35, y - .35, y + .35, 0, 8.5, WHITE) for x in (-4.9, 4.9) for y in (3, 8)]
        [pendant(k, x, y, 5.6, 'globe', 0, 260, WARM, 2.6) for x in (-2.5, 0, 2.5) for y in (4.5, 8.5)]
    spots(k, 5, 6, 90)
    with k.on(2): [plant(k, x, .9, 0, 2.0, IRON, 1) for x in (-5, 5)]
def mall(k, v, paris):
    shell(k, 'terrazzo', H('ece8e0'), ('paint', H('f0eee8')), cornice=False, ceil=WHITE)
    for w, L in (('L', 1), ('R', -1), ('B', 0)):
        with k.wall(w, 7.5 * L):
            for z in (0, 4.3):
                for i in range(4 if L else 3):
                    q = ((i + .5) / (4 if L else 3) - .5) * (14 if L else 11.4); c = k.pick(BRIGHT); k.box('matte', q - 1.5, q + 1.5, -.02, 0, z + .1, z + 3.0, H('4a4640')); k.box('shade', q - 1.45, q + 1.45, -.05, -.02, z + 2.7, z + 2.95, NEUT * .8); k.box('satin', q - 1.6, q + 1.6, -.12, 0, z + 3.0, z + 3.6, c); [garment(k, q + e, -.15, z + 2.0, k.pick(SOFT), 1, 0, s=1.2) for e in (-1, -.3, .4, 1.1)]; k.light(q, -.6, z + 2.8, 90, .6, NEUT); frame(k, q - 1.5, q + 1.5, z + .05, z + 3.0, IRON, d=.06, w=.06)
            k.box('gloss', -7.5, 7.5, -1.6, 0, 3.75, 4.2, WHITE); k.quad('glass', (-7.5, -1.6, 4.2), (7.5, -1.6, 4.2), (7.5, -1.6, 5.2), (-7.5, -1.6, 5.2)); k.tube('steel', [(-7.5, -1.6, 5.22), (7.5, -1.6, 5.22)], .04, 8, STEEL)
    with k.on(1):   # an escalator, kiosks, benches
        for x in (-1.2, .3): 
            for i in range(22): k.box('steel', x, x + .9, 6 + i * .32, 6.4 + i * .32, i * .195, i * .195 + .2, STEEL * .7)
            [k.sheet('glass', lambda u, w, q=q: (q, 5.8 + 7.3 * u, 4.3 * u + .2 + .9 * w), 2, 2) or k.tube('satin', [(q, 5.8, 1.15), (q, 13, 5.35)], .05, 8, BLACK) for q in (x, x + .9)]
        k.at(-3.2, 5).__enter__(); vitrine(k, 2.2, 1.3, 1.2, cosmetics, .5, WHITE, 'satin'); k.T.pop(); [k.box('wood', 2.8, 4.4, y, y + .5, .4, .46, OAK) or k.box('iron', 3, 4.2, y + .1, y + .4, 0, .4, IRON) or plant(k, 3.6, y + 1.0, 0, 1.8, WHITE) for y in (4, 7)]
    spots(k, 5, 6, 120, NEUT)
    with k.on(2): [plant(k, x, 1.2, 0, 1.8, WHITE) for x in (-4.6, 4.6)]
def kitchen(k, v, paris):
    st = [dict(floor='hex', fc=WHITE, wall=('paint', H('e8e4d8'))), dict(floor='planks', fc=OAK, wall=('paint', H('d8dcd4')), cornice=False)][v]; shell(k, **st); c = [H('4a6a62'), WHITEW][v]
    with k.at(0, k.D): counter(k, 4.6, .92, .62, 'satin', c, 'marble' if v == 0 else 'wood', WHITE if v == 0 else OAK); k.box('metro', -2.3, 2.3, -.02, 0, .92, 1.5, WHITE); [k.box('satin', x - .55, x + .55, -.34, 0, 1.5, 2.3, c) or frame(k, x - .5, x + .5, 1.55, 2.25, c * .85, y=-.34) for x in (-1.7, 1.7)]; boards(k, 1.8, [1.6, 2.0], .22, OAK, fill=pots); pots(k, -2, -.9, .3, .92, .3); k.box('steel', .3, .9, -.6, -.05, .92, .94, BLACK); k.at(.6, -.3, .94).__enter__(); k.cyl('gloss', .11, 0, .13, 20, H('c0562a')); k.T.pop()
    with k.wall('R', -4.6): k.box('gloss', -.35, .35, -.65, 0, 0, 1.9, WHITE if v == 0 else STEEL); k.box('steel', -.3, -.28, -.68, -.66, .9, 1.5, STEEL)
    with k.wall('L', 3): shelves(k, 1.4, 2.2, .35, 5, OAK, fill=[pots, books, jars]); picture(k, 1.6, 1.3, .6, .8)
    with k.on(1): table(k, 0, 2.8, .5, top='wood', tc=OAK); [chair(k, .75 * math.sin(math.radians(a)), 2.8 + .75 * math.cos(math.radians(a)), a, 'bentwood' if v == 0 else 'shell', WALNUT if v == 0 else WHITE) if False else chair(k, x, y, r, 'bentwood' if v == 0 else 'shell', WALNUT if v == 0 else WHITE) for x, y, r in ((0, 3.5, 0), (-.75, 2.8, -90), (.75, 2.8, 90))]; pendant(k, 0, 2.8, 2.0, ['dome', 'rattan'][v], H('c8752a'), 60); pots(k, -.2, .3, -2.8, .73, .25) if False else plant(k, 0, 2.8, .73, .22)
    with k.on(2): [plant(k, x, .3, .85, .35, None, i % 2) for i, x in enumerate((-1.2, .9))]; k.box('wood', -2.4, 2.4, .1, .45, .8, .85, WHITEW)
    k.light(0, 4.8, 3, 60, .5, WARM)
def salon(k, v, paris):
    st = [dict(floor='chevron', fc=OAK, wall=('paint', H('ece6d8')), panels=WHITE, rose=True), dict(floor='planks', fc=OAK, wall=('paint', H('6a7f86'))), dict(floor='herring', fc=WALNUT, wall=('paint', H('d8b8a0')), cornice=True)][v]; shell(k, **st)
    with k.at(0, k.D):
        if paris or v == 1: k.box('marble', -.75, .75, -.3, 0, 0, 1.05, WHITE); k.box('matte', -.42, .42, -.305, -.3, 0, .75, BLACK); k.box('marble', -.85, .85, -.36, 0, 1.05, 1.1, WHITE); mirror(k, 0, 1.2, 1.2, 1.6, True, True); [k.at(x, -.18, 1.1).__enter__() and (k.lathe('brass', [(0, 0), (.05, 0), (.015, .05), (.015, .25)], 12, BRASS), k.T.pop()) for x in (-.6, .6)]
        else: k.box('wood', -1.1, 1.1, -.4, 0, .15, .55, WALNUT); k.box('gloss', -.7, .7, -.12, -.06, .7, 1.5, BLACK)
        [shelves_at(k, x, 1.1, 2.6, [WHITEW, WHITEW, OAK][v], books, .15, .28, 7, crown=v == 0) for x in (-1.7, 1.7)]
    with k.wall('L', 3): [picture(k, q, 1.4, .6, .75) for q in (-1, 0, 1)]
    with k.wall('R', -3): picture(k, 0, 1.2, 1.5, 1.1)
    with k.on(1):
        with k.at(-1.5, 3.2, 0, 90): k.rbox('fabric', -1.0, 1.0, -.45, .3, .15, .42, .07, H('7a8a80') if v != 1 else H('b8603a')); k.rbox('fabric', -1.0, 1.0, .2, .4, .3, .85, .08, H('7a8a80') if v != 1 else H('b8603a')); [k.rbox('fabric', q * .95 - .1, q * .95 + .1, -.45, .4, .15, .62, .08, H('7a8a80') if v != 1 else H('b8603a')) for q in (-1, 1)]; [k.rbox('fabric', q - .2, q + .2, .02, .17, .45, .82, .07, k.pick(BRIGHT)) for q in (-.6, .6)]
        armchair(k, 1.2, 3.8, 50, H('8a5a34')); rug(k, 0, 3.1, 2.6, 2.0); k.box('wood', -.45, .45, 2.7, 3.3, .33, .37, WALNUT); [k.box('wood', a * .4 - .02, a * .4 + .02, 3 + b * .25 - .02, 3 + b * .25 + .02, 0, .33, WALNUT) for a in (-1, 1) for b in (-1, 1)]; plant(k, 1.9, 5.2, 0, 1.3)
        (chandelier(k, 0, 3.2, 2.5, 8, .42, 60) if v == 0 else pendant(k, 0, 3.2, 2.5, 'paper', 0, 60)); k.at(-1.7, 4.8).__enter__(); k.lathe('brass', [(0, 0), (.15, 0), (.015, .03), (.015, 1.4)], 16, BRASS); k.lathe('shade', [(.22, 1.35), (.14, 1.65)], 20, WARM * .9); k.light(0, 0, 1.4, 22, .2, WARM); k.T.pop()
    with k.on(2): [k.sheet('fabric', lambda u, w, q=q: (q + (u - .5) * .55, .15 + .03 * np.sin(u * 30), 3.1 - 3.05 * w), 40, 3, [H('e0d4c0'), H('c8b89a'), H('8a5a50')][v]) for q in (-2.15, 2.15)]
def bedroom(k, v, paris):
    st = [dict(floor='herring', fc=OAK, wall=('paper', H('b8c8c8'))), dict(floor='planks', fc=OAK, wall=('paint', H('c8d0d4')), cornice=False)][v]; shell(k, **st)
    with k.wall('R', -4.6): k.box('satin', -.9, .9, -.55, 0, 0, 2.3, WHITEW); [frame(k, a, a + .8, .12, 2.2, WHITEW * .85, y=-.55) for a in (-.85, .05)]
    with k.wall('L', 2.4): shelves(k, 1.0, 1.8, .3, 5, OAK, fill=books); picture(k, 1.4, 1.3, .6, .8)
    with k.at(0, k.D): [picture(k, x, 1.6, .5, .65) for x in (-.4, .4)]; k.box('fabric', -.9, .9, -.1, 0, .2, 1.25, H('8a7a80')); [k.box('wood', x - .22, x + .22, -.4, 0, .1, .5, OAK) or [k.at(x, -.2, .5).__enter__(), k.lathe('gloss', [(0, 0), (.06, 0), (.08, .12), (.02, .2)], 14, WHITE), k.lathe('shade', [(.14, .2), (.1, .4)], 18, WARM * 1.1), k.light(0, 0, .5, 26, .15, WARM), k.T.pop()] for x in (-1.25, 1.25)]
    with k.on(1): k.box('wood', -.85, .85, 3.8, 5.9, .12, .3, OAK); k.rbox('fabric', -.88, .88, 3.78, 5.85, .3, .56, .09, H('eceae4')); k.rbox('fabric', -.9, .9, 3.76, 5.1, .4, .62, .09, [H('6a8a9a'), H('c8a03a')][v]); [k.rbox('fabric', x - .32, x + .32, 5.35, 5.8, .54, .72, .08, WHITE) for x in (-.42, .42)]; rug(k, 0, 3.2, 2.4, 1.6, H('b8a890')); pendant(k, 0, 3.0, 2.5, ['drum', 'paper'][v], 0, 45)
    with k.on(2): [k.sheet('fabric', lambda u, w, q=q: (q + (u - .5) * .6, .15 + .03 * np.sin(u * 30), 3.1 - 3.05 * w), 40, 3, [H('d8d0c8'), H('8a9aa8')][v]) for q in (-2.1, 2.1)]

P, S = [], []
def add(l, kind, fn, layouts, seed):
    for v in layouts: l.append((f'{kind}{sum(1 for r in l if r[1] == kind)}', kind, fn, v, seed * 97 + v * 13 + 5))
for i, (kind, fn, vs) in enumerate((('boulangerie', boulangerie, (0, 1, 2, 3)), ('patisserie', patisserie, (0, 1, 2)), ('cafe', cafe, (0, 1, 2, 3)), ('coffee', cafe, (4,)), ('bar', bar, (0, 1)), ('restaurant', restaurant, (0, 1, 2, 3, 4, 5)), ('asian', asian, (0, 1, 2)), ('grocer', epicerie, (0, 1, 2)), ('supermarket', supermarket, (0, 1)),
    ('cheese', fromager, (0, 1)), ('wine', caviste, (0, 1, 2)), ('butcher', boucher, (0, 2)), ('fish', boucher, (1,)), ('florist', fleuriste, (0, 1, 2)), ('books', librairie, (0, 1, 2)), ('clothes', clothes, (0, 1, 2, 3)), ('shoes', shoeshop, (0, 2)), ('jewels', bijou, (0, 1)), ('optician', opticien, (0, 1)), ('pharmacy', pharmacie, (0, 1, 2)), ('hair', coiffeur, (0, 1, 2)),
    ('agency', office, (0, 1, 2)), ('tabac', tabac, (0,)), ('hardware', hardware, (0,)), ('phone', phoneshop, (0,)), ('gallery', galerie, (0, 1, 2)), ('laundry', laundry, (0,)), ('gifts', concept, (0, 2, 3)), ('toys', toys, (0,)), ('desks', office, (3,)), ('lobby', lobby, (0,)), ('mall', mall, (0,)), ('kitchen', kitchen, (0,)), ('living', salon, (0, 2)), ('bedroom', bedroom, (0,)), ('italian', italian, (0, 1)))): add(P, kind, fn, vs, i + 1)
for i, (kind, fn, vs) in enumerate((('coffee', roaster, (0, 1)), ('coffee', cafe, (2, 4)), ('boba', boba, (0,)), ('bakery', boulangerie, (1, 2)), ('sweets', patisserie, (2,)), ('diner', diner, (0, 1, 2)), ('restaurant', restaurant, (3, 5)), ('taqueria', taqueria, (0, 1)), ('asian', asian, (0, 1, 2)), ('pizza', pizza, (0, 1)), ('bar', bar, (0, 1, 2)), ('corner', corner, (0, 1)), ('grocer', epicerie, (3, 2)), ('supermarket', supermarket, (2,)),
    ('wine', caviste, (1,)), ('florist', fleuriste, (1,)), ('books', librairie, (1, 3)), ('records', records, (0,)), ('clothes', clothes, (1, 3, 4)), ('thrift', thrift, (0,)), ('shoes', shoeshop, (1,)), ('jewels', bijou, (1,)), ('optician', opticien, (2,)), ('pharmacy', pharmacie, (2,)), ('hair', coiffeur, (1, 2)), ('agency', office, (0, 1)), ('hardware', hardware, (1,)), ('phone', phoneshop, (1,)), ('gallery', galerie, (0, 1)),
    ('laundry', laundry, (0, 1)), ('gifts', concept, (1, 2)), ('desks', office, (3,)), ('lobby', lobby, (1,)), ('mall', mall, (0,)), ('kitchen', kitchen, (1,)), ('living', salon, (1, 2)), ('bedroom', bedroom, (1,)), ('italian', italian, (0, 1)), ('butcher', boucher, (0, 2)))): add(S, kind, fn, vs, i + 41)
ROOMS = {'french': P, 'american': S}
import rooms_more, rooms_home, rooms_sf, rooms_fast; rooms_more.extend(P, S, add); rooms_home.extend2(P, S, add); rooms_sf.extend3(P, S, add); rooms_fast.extend4(P, S, add)   # flats, offices, halls, schools
