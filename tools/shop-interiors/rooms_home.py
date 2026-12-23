# rooms_home.py -- more flats and offices, halls and public rooms (rooms_more.py has the first eight and says which city gets what).
from rooms_more import *
from rooms_more import _down
def tint(k, h, w=40): k.light(0, k.D - 1.3, k.H - .25, w, 1.2, WARM)
def tv(k, x, z, w=1.2): k.box('gloss', x - w / 2, x + w / 2, -.07, -.03, z, z + w * .57, BLACK); quadw(k, 'art', x, z + .02, w - .04, w * .57 - .04, cellof(4, 4), -.072, (.25, .3, .4))
def winseat(k, a, b, c, kind=0, **kw):   # the window layer: kind 0 curtains, 1 a blind, 2 a roller, 3 one curtain drawn across
    if kind == 0: curtains(k, a, b, c, **kw)
    elif kind == 1: venetian(k, -1.5, 1.5, a, 3.1, c)
    elif kind == 2: roller(k, -1.5, 1.5, a, c)
    else: curtain(k, a, 1.45, c, rod=BRASS)
def jamb(k, y, r=.035, h=None, c=IRON): pass

def modern(k, v, paris):   # v 0 mid-century (SF), 1 brick loft (SF), 2 a 1970s flat with two tenants (Paris), 3 under the roofs (Paris)
    st = [dict(floor='planks', fc=WALNUT * 1.2, wall=('paint', H('e8e2d2')), back=('wood', H('a8683a')), cornice=False, ceil=H('f0ede4')), dict(floor='concrete', fc=H('a8a49c'), wall=('paint', H('e4e2dc')), back=('brick', (1, 1, 1)), left=('brick', (1, 1, 1)), cornice=False, beams=H('4a3a30')),
          dict(floor='herring', fc=OAK, wall=('paint', H('e4ddd0')), back=('paint', H('c86a3a')), cornice=False), dict(floor='planks', fc=PINE * .9, wall=('paint', H('efeae0')), cornice=False, beams=H('8a6a48'))][v]; shell(k, **st)
    with k.at(0, k.D):
        if v == 0:
            [k.box('matte', x - .004, x + .004, -.004, 0, 0, 3.4, H('4a2a18')) for x in np.arange(-2.2, 2.4, .42)]; sideboard(k, 2.6, .72, .45, WALNUT, .2, 4); tv(k, -.3, .95, 1.3); plant(k, 1.05, -.22, .72, .4, H('d8a23a')); tablelamp(k, -1.15, -.22, .72, H('2f6a6a'), 1.1); clock(k, 1.5, 2.3, .24); [k.tube('brass', [(1.5 + .25 * math.cos(a), -.03, 2.3 + .25 * math.sin(a)), (1.5 + .42 * math.cos(a), -.03, 2.3 + .42 * math.sin(a))], .008, 5, BRASS) for a in np.arange(12) / 12 * TAU]
        elif v == 1:
            [k.at(x, 0).__enter__() and (k.box('iron', -.75, .75, -.05, 0, .9, 2.9, IRON), k.box('shade', -.7, .7, -.06, -.05, .95, 2.85, COOL * .12), [k.box('iron', q - .015, q + .015, -.075, -.06, .95, 2.85, IRON) for q in (-.35, 0, .35)], [k.box('iron', -.7, .7, -.075, -.06, z - .015, z + .015, IRON) for z in (1.43, 1.9, 2.38)], k.T.pop()) for x in (-1.4, 1.4)]
            k.tube('zinc', [(-2.5, -.5, 2.95), (2.5, -.5, 2.95)], .16, 16, STEEL); sideboard(k, 1.1, .6, .4, OAK, .1, 2)
        elif v == 2:
            shelves(k, 2.2, 2.2, .32, 6, WHITEW, 'satin', [rows_records, books, books, pots, packs, books], .08); k.at(1.7, 0).__enter__(); picture(k, 0, 1.3, .8, 1.05, 6, WHITE); k.T.pop(); k.at(-1.75, 0).__enter__(); quadw(k, 'poster', 0, 1.2, .8, 1.15, cellof(9, 4), -.01); k.T.pop()
        else:
            k.at(0, 0).__enter__(); shelves(k, 1.2, 1.1, .3, 3, PINE, fill=books); quadw(k, 'poster', 0, 1.3, .7, 1.0, cellof(6, 4), -.01); k.T.pop(); k.box('wood', 1.0, 2.3, -.62, 0, .7, .74, PINE); chair(k, 1.6, -.95, 180, 'metal', H('c8402a')); tablelamp(k, 2.0, -.25, .74, H('d8a23a'), .8); bookpile(k, 1.4, -.25, .74, 5)
    if v == 3:   # the slope of the roof on the right, a skylight in it
        k.quad('paint', (2.5, 0, 1.5), (2.5, 6, 1.5), (1.1, 6, 3.4), (1.1, 0, 3.4), H('efeae0')); k.quad('shade', (2.0, 2.2, 2.18 - .03), (2.0, 3.4, 2.15), (1.5, 3.4, 2.83), (1.5, 2.2, 2.83), COOL * .8)
    with k.wall('L', 2.8):
        if v == 0: [picture(k, q, 1.35, .75, .95, i, OAK) for q, i in ((-.95, 9), (0, 1), (.95, 13))]
        elif v == 1: boards(k, 2.4, [1.3, 1.75, 2.2], .26, H('6a4a30'), 'wood', [books, pots, books]); k.at(-2.0, -.25).__enter__(); k.T.pop()
        elif v == 2: [quadw(k, 'poster', q, z, .55, .78, cellof(i, 4), -.01) for q, z, i in ((-1.1, 1.3, 3), (-.4, 1.45, 12), (.3, 1.25, 8), (1.0, 1.4, 5))]
        else: k.tube('satin', [(-1.5, -.05, 2.2), (1.5, -.05, 2.2)], .01, 5, WHITE); [garment(k, q, -.12, 2.18, k.pick(SOFT), int(k.r.integers(2)), 90 + k.rnd(-15, 15), s=.85) for q in np.arange(-1.3, 1.3, .17)]
    with k.wall('R', -3.0):
        if v == 0: doubledoor(k, H('a8683a'), .95, 2.2, False)
        elif v == 1: picture(k, 0, .9, 2.2, 1.6, 2, BLACK, False)
        elif v == 2: door(k, WHITEW); k.at(1.6, 0).__enter__(); picture(k, 0, 1.4, .6, .8); k.T.pop()
    with k.on(1):
        c = [H('d07a30'), H('6a4430'), H('5a6a4a'), H('c8b89a')][v]; m = ['fabric', 'leather', 'velvet', 'fabric'][v]
        if v != 3: sofa(k, -1.45, 3.2, 90, 2.1, c, m, (H('2f6a6a'), H('e0c060'), H('e8e0d0')) if v != 1 else (H('b8b0a0'), H('3a4a5a')))
        else: k.box('wood', -2.2, -.9, 2.4, 4.5, .1, .3, PINE); k.rbox('fabric', -2.22, -.88, 2.38, 4.52, .3, .52, .07, H('e8e4da')); k.rbox('fabric', -2.24, -.86, 2.36, 3.9, .45, .6, .06, H('4a6a8a')); [k.rbox('fabric', -2.1, -1.0, a, a + .35, .52, .78, .08, q) for a, q in ((4.1, WHITE),)]; throw(k, -1.5, 2.8, .6, 1.1, .5, H('d8a23a'))
        rug(k, 0, 3.2, 2.7, 2.2, [H('2f6a6a'), H('8a3a2a'), H('c8a878'), H('b8c0b8')][v])
        if v != 3: armchair(k, 1.35, 3.7, -115, [H('2f6a6a'), H('b8b0a0'), H('d8b030')][v], .76, 'fabric')
        lowtable(k, .1, 3.0, 1.05, .6, .38, [WALNUT, H('6a4a30'), WHITE, PINE][v], 90 if v == 1 else 0, 'wood' if v != 2 else 'gloss', v in (0, 3)); bookpile(k, 0, 3.0, .38, 3); cup(k, .3, 2.9, .38)
        if v == 2: [cup(k, k.rnd(-.3, .4), k.rnd(2.85, 3.2), .38, k.pick(BRIGHT)) for _ in range(4)]; [k.box('pack', x, x + .26, y, y + .3, 0, .22, (1, 1, 1), cellof(i, 8)) for i, (x, y) in enumerate(((1.5, 1.6), (1.8, 1.9)))]; bike(k, 1.5, 5.2, 12, H('c8302a'), 4)
        if v == 1: bike(k, 1.7, 1.6, 82, H('1a1c20'), 3); floorlamp(k, -2.05, 4.6, 1.5, 'arc'); tree(k, 1.9, 5.2, 1.7, .9, H('5a5a58'))
        else: floorlamp(k, -2.05, 4.7, 1.55, 'drum', [BRASS, BLACK, STEEL, BRASS][v]); plant(k, 1.95, 5.1, 0, [1.3, 1, 1.0, .7][v])
        pendant(k, 0, 3.1, 2.45, ['globe', 'bulb', 'paper', 'rattan'][v], BLACK, 55, WARM, 1.2)
    with k.on(2):
        [lambda: winseat(k, 2.35, 0, H('c8a070'), 1), lambda: winseat(k, 2.6, 0, H('3a3a3a'), 2), lambda: winseat(k, .28, 0, H('c87840'), 3), lambda: winseat(k, -.75, .75, H('d8dce0'), 0)][v](); sill(k); [plant(k, x, .17, SILL, s, None, i % 2) for i, (x, s) in enumerate(((-.5, .3), (-.12, .2)) if v != 1 else ((-.55, .22), (.2, .32), (.55, .2)))]; cat(k, .1, .19, SILL, H('e4ddd0'), 200) if v == 2 else bottle(k, .5, .17, SILL, H('2f6a4a')) if v == 3 else None
    tint(k, 0)

def homekitchen(k, v, paris):   # v 0-2 Paris: cream and tiles, blue with a round table, white and an island; 3-5 SF: green shaker, 1950s mint, walnut
    c, top, tc, fl, fc, wa = [(H('ece4cc'), 'marble', H('d8d4cc'), 'hex', WHITE, H('efe9da')), (H('3a5a80'), 'wood', OAK, 'cement', WHITE, H('ece8de')), (WHITE, 'gloss', H('3a3c40'), 'planks', OAK, H('dcd8d0')), (H('5a7058'), 'marble', WHITE, 'planks', OAK, H('eeeae0')), (H('9accb8'), 'gloss', H('e8e0d0'), 'checker', WHITE, H('f0e4c8')), (WALNUT, 'stone', H('d8d8d4'), 'concrete', H('a8a49c'), H('e8e6e0'))][v]; m = 'wood' if v == 5 else 'gloss' if v in (2, 4) else 'satin'
    shell(k, fl, fc, ('paint', wa), cornice=v in (0, 1, 3)); W2 = 2.2
    with k.at(0, k.D):
        n = 7; k.box('satin', -W2, W2, -.54, 0, 0, .1, BLACK); k.box(m, -W2, W2, -.6, 0, .1, .88, c); k.box(top, -W2 - .01, W2 + .01, -.64, 0, .88, .92, tc)
        for i in range(n): a = -W2 + 2 * W2 * i / n; frame(k, a + .02, a + 2 * W2 / n - .02, .13, .85, c * .9, m, .05 if v not in (2, 5) else .008, .015, -.6); k.box('brass' if v in (1, 3, 5) else 'steel', a + .24, a + .39, -.635, -.62, .76, .775, BRASS if v in (1, 3, 5) else STEEL)
        k.box(['metro', 'square', 'gloss', 'metro', 'square', 'marble'][v], -W2, W2, -.015, 0, .92, 1.5, [WHITE, H('e8ece8'), H('c8ccc8'), WHITE, H('f0d8d0'), WHITE][v])
        if v in (1, 5): boards(k, 2 * W2, [1.55, 1.98], .26, OAK if v == 1 else WALNUT, fill=[pots, jars])
        else:
            for a, b in ((-W2, -.5), (.5, W2)):
                k.box(m, a, b, -.34, 0, 1.5, 2.35, c); q = round((b - a) / .55); [frame(k, a + (b - a) * i / q + .015, a + (b - a) * (i + 1) / q - .015, 1.52, 2.33, c * .9, m, .05 if v != 2 else .008, .014, -.34) for i in range(q)]; k.box('shade', a + .1, b - .1, -.3, -.27, 1.488, 1.498, WARM * .9); k.light((a + b) / 2, -.3, 1.47, 10, .1, WARM, None, 1.0)
            k.box('steel', -.42, .42, -.48, 0, 1.62, 1.72, STEEL); k.box('steel', -.17, .17, -.3, 0, 1.72, 3.38, STEEL)
        k.box('gloss', -.32, .32, -.56, -.08, .92, .93, BLACK); k.box('gloss', -.3, .3, -.625, -.6, .2, .72, BLACK); [k.lathe('gloss', [(.085, .935), (.085, .938)], 14, H('5a2018')) if False else None for _ in ()]
        with k.at(-.14, -.32, .93): k.cyl('gloss', .1, 0, .13, 20, [H('c0562a'), WHITE, H('1f2a3a'), H('c8302a'), H('e0b04a'), H('3a5a4a')][v]); k.cyl('gloss', .1, .132, .145, 20, BLACK)
        k.box('steel', 1.0, 1.55, -.5, -.12, .915, .925, STEEL * .6); k.tube('chrome', [(1.27, -.1, .92), (1.27, -.1, 1.2), (1.27, -.18, 1.27), (1.27, -.27, 1.2)], .013, 8, STEEL, 2); jars(k, -2.0, -1.2, .3, .92, .3); plant(k, 1.85, -.25, .92, .22); k.box('wood', -.95, -.6, -.08, -.04, .92, 1.3, OAK)
    with k.wall('R', -4.7): k.box('gloss', -.36, .36, -.66, 0, .04, 1.95, [WHITE, WHITE, STEEL * .8, STEEL * .8, H('9accb8'), STEEL * .7][v]); k.box('matte', -.36, .36, -.665, -.66, 1.28, 1.29, BLACK); k.box('chrome', -.3, -.275, -.71, -.69, .75, 1.2, STEEL); k.box('chrome', -.3, -.275, -.71, -.69, 1.36, 1.6, STEEL); [k.box('matte', k.rnd(-.2, .2), k.rnd(.21, .3), -.668, -.665, z, z + .12, k.pick(BRIGHT)) for z in (1.4, 1.62)]; basket(k, 0, -.3, 1.95)
    with k.wall('R', -2.6): [picture(k, q, 1.4, .45, .6) for q in (-.4, .3)] if v % 2 else door(k, WHITEW, .85, 2.1, True)
    with k.wall('L', 3.2): (shelves(k, 1.5, 2.1, .36, 5, OAK if v != 5 else WALNUT, fill=[pots, books, jars, pots, packs]), clock(k, 1.5, 2.2, .17))
    with k.on(1):
        if v in (2, 3, 5):
            k.box(m, -.95, .95, 2.75, 3.55, .1, .9, c); [frame(k, -.93 + i * .62, -.93 + (i + 1) * .62, .14, .86, c * .9, m, .04, .014, 2.75) for i in range(3)]; k.box(top, -1.1, 1.1, 2.55, 3.65, .9, .94, tc); [stool(k, x, 2.3, .68, WALNUT if v != 2 else BLACK, 'wood' if v != 2 else 'metal') for x in (-.6, 0, .6)]; [pendant(k, x, 3.1, 2.05, ['dome', 'dome', 'globe', 'dome', 'cone', 'cone'][v], [0, 0, 0, BRASS, 0, BLACK][v] if v != 2 else BLACK, 34, WARM, .8) for x in (-.5, .5)]; bunch(k, -.6, 3.2, .94, H('f0d060'), .12, .3, 12); k.at(.35, 3.1, .94).__enter__(); k.lathe('gloss', [(0, .01), (.06, 0), (.17, .1), (.16, .1), (.05, .02)], 22, WHITE); [k.ball('satin', .08 * math.cos(a), .08 * math.sin(a), .1, .04, col=H('e08a2a'), seg=8) for a in np.arange(5) / 5 * TAU]; k.T.pop()
        else: table(k, 0, 2.9, .55, .74, 'wood' if v else 'marble', OAK if v == 1 else WHITE, c=IRON if v != 4 else STEEL); [chair(k, .85 * math.sin(a), 2.9 + .85 * math.cos(a), -math.degrees(a), ['bentwood', 'rattan', '', '', 'metal'][v], [WALNUT, PINE, 0, 0, H('c8402a')][v]) for a in (0, 1.6, 3.1, 4.7)]; pendant(k, 0, 2.9, 2.0, ['dome', 'rattan', '', '', 'globe'][v], [H('2f5a4a'), 0, 0, 0, 0][v] if v == 0 else BLACK, 60); vase(k, .1, 2.95, .74, H('3a6a8a'), .2, H('d8a23a')); setting(k, -.25, 2.75, .74); cup(k, .22, 2.65, .74)
    with k.on(2): (roller(k, -1.5, 1.5, 2.15, [H('d8c8a8'), H('e8e4dc'), WHITE, H('c8d0b8'), H('f0b8a0'), H('d8d0c0')][v]) if v % 2 == 0 else curtains(k, -.62, .66, H('ece4d4') if v != 3 else H('b8c4a8'))); sill(k); [plant(k, x, .17, SILL, k.rnd(.18, .28), H('b5694a'), i % 2) for i, x in enumerate((-.5, -.2, .1))]; jars(k, .3, .75, .3, SILL, .2)
    tint(k, 0, 50)

def homebed(k, v, paris):   # v 0-2 Paris: grey-blue panels, rose paper and brass bed, dark green; 3-5 SF: sage and quilt, white and rattan, ochre
    wa, q1, q2, cu, wd = [(H('b8c4cc'), H('2f4a68'), H('e8e0d0'), H('d8dce0'), OAK), (H('e0b8b0'), WHITE, H('b85a5a'), H('f0e4dc'), WALNUT), (H('3a5248'), H('c8a878'), H('e8e4da'), H('8a9a7a'), WALNUT), (H('a8b8a0'), H('c86a4a'), H('e0c878'), H('e8e0d0'), PINE), (H('ecebe6'), H('e4ddd0'), H('7a94a0'), H('e8e4dc'), PINE), (H('d8a850'), H('3a4a5a'), H('ece8e0'), H('b8a890'), WALNUT)][v]
    shell(k, ['herring', 'planks', 'chevron', 'planks', 'planks', 'planks'][v], OAK if v != 1 else WALNUT, ('paper' if v == 1 else 'paint', wa), cornice=v < 4, panels=wa * 1.12 if v == 0 else None, skirting=WHITEW, rose=v < 3)
    with k.at(0, k.D):
        if v == 1: [k.tube('brass', [(-.85, -.05, .3), (-.85, -.05, 1.1), (-.5, -.05, 1.35), (.5, -.05, 1.35), (.85, -.05, 1.1), (.85, -.05, .3)], .02, 8, BRASS, 2)] + [k.tube('brass', [(x, -.05, .5), (x, -.05, 1.27)], .01, 6, BRASS) for x in np.linspace(-.6, .6, 7)]
        elif v == 4: k.lathe('wood', [(0, 0), (0, 0)], 3) if False else k.sheet('wood', lambda u, w: ((u - .5) * 1.9, -.06, .3 + w * (.6 + .5 * np.sin(u * math.pi))), 20, 4, PINE)
        else: k.rbox('velvet' if v in (0, 2) else 'wood', -.95, .95, -.12, -.01, .2, 1.2, .04, q1 if v in (0, 2) else wd)
        for x in (-1.32, 1.32): k.box('wood', x - .24, x + .24, -.4, -.02, .12, .52, wd); k.box('brass', x - .04, x + .04, -.415, -.4, .32, .335, BRASS); tablelamp(k, x, -.21, .52, k.pick([WHITE, H('b5694a'), H('3a5a6a')]), .95, 20)
        bookpile(k, 1.48, -.3, .52, 3, .6); (picture(k, 0, 1.6, 1.3, .8, [0, 9, 8, 3, 13, 5][v], [GILT, GILT, GILT, OAK, OAK, BLACK][v]) if v not in (1,) else [picture(k, x, 1.65, .42, .55, None, GILT) for x in (-.55, 0, .55)])
    with k.wall('R', -4.3):   # a wardrobe, or a chest of drawers with a mirror
        if v % 2 == 0: k.box('satin' if v else 'wood', -.95, .95, -.58, 0, .06, 2.35, WHITEW if v else OAK); [frame(k, a + .02, a + .61, .1, 2.3, (WHITEW if v else OAK) * .88, 'satin' if v else 'wood', .06, .015, -.58) or k.ball('brass', a + .56, -.61, 1.15, .018, col=BRASS) for a in (-.95, -.315, .32)]
        else: sideboard(k, 1.3, .95, .48, wd, .1, 2); mirror(k, 0, 1.15, .8, 1.0, v == 1, v == 1); vase(k, .45, -.2, .95, WHITE, .2, q1 if v != 1 else H('e88a9a'))
    with k.wall('R', -1.9): door(k, WHITEW)
    with k.wall('L', 3.6): [picture(k, q, 1.35, .5, .65) for q in (-.9, -.2)]; k.at(1.2, 0).__enter__(); shelves(k, .9, 1.9, .3, 5, wd, fill=books); k.T.pop()
    with k.on(1):
        k.box('wood', -.9, .9, 3.75, 5.86, .1, .3, wd); k.rbox('fabric', -.92, .92, 3.74, 5.84, .3, .55, .08, WHITE); k.rbox('knit' if v == 3 else 'fabric', -.95, .95, 3.7, 5.1, .36, .62, .08, q1); k.rbox('fabric', -.95, .95, 4.95, 5.2, .4, .64, .06, q2); throw(k, 0, 4.0, .615, 1.92, .55, q2); [k.rbox('fabric', x - .33, x + .33, 5.3, 5.72, .54, .76, .09, WHITE) for x in (-.44, .44)]; [k.at(x, 5.3, .6, 0, 1, -20).__enter__() and (k.rbox('fabric', -.2, .2, -.06, .06, 0, .34, .05, c), k.T.pop()) for x, c in ((-.3, q1), (.3, q2))]
        rug(k, 0, 3.4, 2.7, 1.7, [H('c8c0b0'), H('a84a4a'), H('b8a070'), H('6a7a8a'), H('d8cdb8'), H('7a3a2a')][v]); armchair(k, -1.7, 2.3, 60, q2 if v != 1 else H('8a9a8a'), .7, 'fabric') if v in (0, 1, 2, 5) else plant(k, -1.9, 2.4, 0, 1.2); (garment(k, 1.75, 2.0, 1.4, q1, 1, 20) if v == 3 else basket(k, 1.85, 2.4, 0, .24, .4)); pendant(k, 0, 3.0, 2.55, ['drum', 'globe', 'drum', 'paper', 'rattan', 'paper'][v], BLACK, 50)
        if v in (3, 5): k.rbox('fabric', .3, .85, 2.4, 2.75, 0, .1, .04, k.pick(SOFT)); shoe(k, -.2, 2.5, .015, H('5a2f1a'), 30, 3); shoe(k, .02, 2.65, .015, H('5a2f1a'), 75, 3)
    with k.on(2): [lambda: winseat(k, -.4, .74, cu, 0), lambda: winseat(k, -.68, .68, cu, 0), lambda: winseat(k, -.15, 0, cu, 3), lambda: winseat(k, 1.9, 0, cu, 1), lambda: winseat(k, -.74, .3, cu, 0), lambda: winseat(k, 2.1, 0, cu, 2)][v](); sill(k); plant(k, -.45 if v != 0 else .4, .17, SILL, .25); vase(k, .05, .17, SILL, H('7a94a0'), .18) if v % 2 else cat(k, .25 if v != 4 else -.05, .19, SILL, [H('8a8a88'), WHITE, H('1f1c1a'), WHITE, H('c88a4a')][v], 170) if v != 2 else None
    tint(k, 0, 25)

def study(k, v, paris):   # v 0 a Paris writer's, 1 a San Francisco home office
    wd = [WALNUT, OAK][v]; shell(k, ['chevron', 'planks'][v], OAK, ('paint', [H('6a2f2a'), H('5a7a88')][v]), None, 1, WHITE, True, skirting=WHITEW)
    with k.at(0, k.D): [k.at(x, 0).__enter__() and (case(k, 1.55, 2.75, .33, 7, wd if v == 0 else WHITEW, 'wood' if v == 0 else 'satin', lambda *a: books(*a, face=.08), .45), k.T.pop()) for x in (-1.6, 0, 1.6)]
    with k.wall('L', 3.4): [picture(k, q, z, .5, .62, None, GILT if v == 0 else OAK) for q in (-.9, -.25, .4) for z in (1.15, 1.9)]; quadw(k, 'map', 1.55, 1.2, 1.2, 1.0, y=-.02)
    with k.wall('R', -3.6): sideboard(k, 1.8, .85, .42, wd, .1, 3); globe(k, -.5, -.2, .85, .17); bookpile(k, .1, -.2, .85, 6); tablelamp(k, .6, -.2, .85, H('2f5a4a'), 1.1); picture(k, 0, 1.6, 1.0, .75, 8, GILT if v == 0 else OAK)
    with k.on(1):
        k.box('fabric', -1.6, 1.6, 2.2, 4.6, .001, .011, H('5a1a18')); k.quad('carpet', (-1.6, 2.2, .012), (1.6, 2.2, .012), (1.6, 4.6, .012), (-1.6, 4.6, .012), (1, 1, 1), (0, 0, 1, 1)); k.box('wood', -.9, .9, 2.95, 3.75, .73, .78, wd); [k.box('wood', a, a + .5, 3.0, 3.7, .08, .73, wd * .92) or [frame(k, a + .03, a + .47, z, z + .19, wd * .8, 'wood', .015, .01, 3.0) for z in (.1, .31, .52)] for a in (-.86, .36)]; k.box('leather', -.6, .6, 3.02, 3.6, .781, .784, H('2f4a3a'))
        (banker(k, -.55, 3.3, .784) if v == 0 else (tablelamp(k, -.65, 3.4, .78, WHITE, .9), k.at(.15, 3.3, 0, 180).__enter__(), monitor(k, 0, 0, .784, 180), k.T.pop())); bookpile(k, .6, 3.45, .784, 5); k.box('matte', -.15, .1, 3.1, 3.42, .784, .8, WHITE); vase(k, .75, 3.2, .784, BLACK, .14); (armchair(k, 0, 4.25, 0, H('5a2a1c'), .74) if v == 0 else swivel(k, 0, 4.2, 0, H('5a3a24'))); armchair(k, -1.6, 1.9, 120, H('8a7a4a') if v == 0 else H('d8d0c0'), .76, 'velvet'); floorlamp(k, -2.1, 2.6, 1.6); plant(k, 2.0, 2.0, 0, 1.1); (chandelier(k, 0, 3.3, 2.6, 6, .36, 50) if v == 0 else pendant(k, 0, 3.3, 2.5, 'drum', 0, 50))
    with k.on(2): winseat(k, [-.7, 2.2][v], .5, [H('7a5a3a'), H('d8d4c8')][v], [0, 1][v]); sill(k, WHITEW if v else wd); bookpile(k, -.4, .17, SILL, 5); plant(k, .05, .17, SILL, .24); cat(k, .35, .19, SILL, H('b8b0a4'), 30) if v == 1 else None
    tint(k, 0, 30)

def dining(k, v, paris):   # v 0 Paris: long table under a chandelier; 1 SF: plate rail, tiffany lamp
    wd = [WALNUT, H('8a5230')][v]; wa = [H('8aa0a0'), H('6a3a30')][v]; shell(k, ['herring', 'planks'][v], OAK, ('paint', wa), ('satin', WHITE) if v == 0 else ('wood', wd), .95 if v == 0 else 1.5, WHITE, True, rose=v == 0)
    with k.at(0, k.D):
        if v == 0: fireplace(k, H('8a4a40'), 1.4, 1.05); mirror(k, 0, 1.2, 1.1, 1.5, True, True); [vase(k, x, -.15, 1.05, H('2f5a8a'), .28) for x in (-.5, .5)]; [k.at(x, 0).__enter__() and (case(k, 1.1, 2.6, .34, 5, WHITEW, 'satin', [pots, _plates, _plates, pots], .8), k.T.pop()) for x in (-1.75, 1.75)]
        else: k.box('wood', -2.45, 2.45, -.14, -.05, 1.55, 1.6, wd); _plates(k, -2.3, 2.3, .13, 1.6, .5); sideboard(k, 2.2, 1.0, .5, wd, .05, 4); mirror(k, 0, 2.0 - .85, .01, .01, False) if False else None; tablelamp(k, -.8, -.25, 1.0, H('b5694a')); bunch(k, .1, -.25, 1.0, H('d86a4a'), .14, .32, 16); [candlestick(k, x, -.25, 1.0) for x in (.6, .8)]
    with k.wall('L', 3): doubledoor(k, WHITEW if v == 0 else wd, 1.5, 2.5, True); k.at(1.7, 0).__enter__(); picture(k, 0, 1.7, .6, .75, None, GILT); k.T.pop()
    with k.wall('R', -3): picture(k, 0, 1.65, 1.5, 1.0, [8, 0][v], GILT, False); [sconce(k, x, 2.0) for x in (-1.2, 1.2)]
    with k.on(1):
        rug(k, 0, 3.1, 3.0, 3.0, [H('7a2f28'), H('3a4a6a')][v]); k.box('fabric' if v == 0 else 'wood', -.62, .62, 1.95, 4.25, .72, .76, WHITE if v == 0 else wd); [k.quad('fabric', *p, WHITE * .95) for p in (((-.62, 1.948, .45), (.62, 1.948, .45), (.62, 1.948, .74), (-.62, 1.948, .74)), ((-.622, 4.25, .45), (-.622, 1.95, .45), (-.622, 1.95, .74), (-.622, 4.25, .74)), ((.622, 1.95, .45), (.622, 4.25, .45), (.622, 4.25, .74), (.622, 1.95, .74)))] if v == 0 else None; [k.box('wood', a * .5 - .04, a * .5 + .04, 3.1 + b * 1.0 - .04, 3.1 + b * 1.0 + .04, .012, .72, wd) for a in (-1, 1) for b in (-1, 1)]
        for y in (2.35, 3.1, 3.85): [(chair(k, s * .92, y, -90 * -s * -1, 'slat', wd, H('a83a30') if v == 0 else H('3a5a4a')), setting(k, s * .4, y, .762, 90), glassw(k, s * .22, y + .16, .762)) for s in (-1, 1)]
        bunch(k, 0, 3.1, .762, H('e8a0b0') if v == 0 else H('f0c040'), .14, .26, 16); [candlestick(k, 0, y, .762) for y in (2.55, 3.65)]
        if v == 0: chandelier(k, 0, 3.1, 2.15, 10, .5, 85)
        else: k.tube('brass', [(0, 3.1, 3.4), (0, 3.1, 2.1)], .01, 6, BRASS); k.at(0, 3.1, 1.95).__enter__(); [k.lathe('shade', [(.34 - j * .07, -.12 + j * .06), (.34 - (j + 1) * .07, -.12 + (j + 1) * .06)], 16, c) for j, c in enumerate((H('b8402a'), H('d8a84a'), H('6a8a3a'), H('d8a84a')))]; k.light(0, 0, -.14, 60, .4, WARM); k.T.pop()
    with k.on(2): curtains(k, -.8 + .15 * v, .62, [H('a83a30'), H('e0d4b8')][v]); sill(k); vase(k, -.3, .17, SILL, H('2f5a8a'), .22, H('f4efe2')); candlestick(k, .3, .17, SILL)
    tint(k, 0, 30)
def _plates(k, x0, x1, d, z, h):   # china standing on edge
    x = x0 + .14; r = min(.11, h * .45)
    while x < x1 - .1:
        with k.at(x, -.05, z + r, 0, 1, 80): k.lathe('gloss', [(0, 0), (r * .65, 0), (r, .015)], 22, WHITE); k.lathe('gloss', [(r * .72, .006), (r * .85, .0105)], 22, k.pick([H('2a4a9a'), H('b8402a'), H('3a7a5a')])); k.lathe('gloss', [(0, .002), (r * .3, .002)], 14, H('2a4a9a'))
        x += r * 2.3

def childroom(k, v, paris):   # v 0 Paris: yellow, bunk bed; 1 SF: blue, a tent
    wa = [H('f0d890'), H('9ac4d8')][v]; shell(k, 'planks', PINE, ('paint', wa), None, 1, WHITE, v == 0, skirting=WHITEW)
    for w, u, L in (('B', 0, 5), ('L', 3, 6), ('R', -3, 6)):
        with k.wall(w, u): [k.lathe('matte', [(0, .003), (.07, .003)], 5 if v == 0 else 14, [WHITE, H('f4f8fa')][v], False) if k.T.append(k.T[-1] @ _face(x, z)) is None and False else (k.lathe('matte', [(0, 0), (.055, 0)], 5 if v == 0 else 16, WHITE, False), k.T.pop()) for x in np.arange(-L / 2 + .3, L / 2 - .2, .42) for z in (1.3, 1.75, 2.2, 2.65)]
    with k.at(0, k.D):
        k.at(1.35, 0).__enter__(); shelves(k, 1.8, 1.0, .36, 2, WHITEW, 'satin', [toybins, toybins], .06); [teddy(k, x, -.18, 1.0, c, s) for x, c, s in ((-.55, H('a8703a'), 1.0), (-.1, H('e8d8c0'), .8), (.5, H('8a8f9a'), 1.1))]; quadw(k, 'kid', -.4, 1.75, .5, .38, cellof(3, 4), -.02); quadw(k, 'kid', .3, 1.7, .5, .38, cellof(10, 4), -.02); k.T.pop()
    with k.wall('R', -3.2): sideboard(k, 1.3, .8, .45, WHITEW, .1, 2); globe(k, -.3, -.2, .8, .15); tablelamp(k, .35, -.2, .8, H('e86a4a'), .9); quadw(k, 'map', 0, 1.4, 1.5, 1.05, y=-.02)
    with k.on(1):
        y0 = 3.9
        for z in ((.35, 1.65) if v == 0 else (.35,)): k.box('wood', -2.42, -.4, y0, y0 + 1.0, z - .08, z, PINE); k.rbox('fabric', -2.4, -.42, y0 + .02, y0 + .98, z, z + .16, .05, WHITE); k.rbox('fabric', -1.9, -.4, y0 - .01, y0 + 1.0, z + .06, z + .22, .05, [H('d8503a'), H('3a6aa8')][v] if z < 1 else H('3a7ab0')); k.rbox('fabric', -2.38, -1.95, y0 + .2, y0 + .8, z + .14, z + .28, .06, WHITE)
        if v == 0: [k.box('wood', x - .035, x + .035, y - .035, y + .035, 0, 2.1, PINE) for x in (-2.44, -.4) for y in (y0, y0 + 1.0)]; [k.box('wood', -1.9, -.4, y0 - .02, y0 + .0, z, z + .06, PINE) for z in (1.85, 2.0)]; [k.tube('wood', [(-.75, y0 - .05, z), (-.42, y0 - .05, z)], .015, 6, PINE) for z in np.arange(.3, 1.7, .28)]; k.box('wood', -.8, -.76, y0 - .07, y0 - .03, 0, 1.7, PINE)
        else: [k.quad('drape', a, b, (.95, 3.7, 1.75), (.95, 3.7, 1.75), c) for a, b, c in (((.3, 3.1, .01), (.75, 3.1, .01), H('f0e8d8')), ((1.15, 3.1, .01), (1.6, 3.1, .01), H('f0e8d8')), ((1.6, 3.1, .01), (1.6, 4.3, .01), H('e8b84a')), ((.3, 4.3, .01), (.3, 3.1, .01), H('e8b84a')))]; [k.tube('wood', [(x, y, 0), (1.9 - x, 7.4 - y, 0)] if False else [(x, y, 0), (.95 + (.95 - x) * .1, 3.7 + (3.7 - y) * .1, 1.95)], .014, 6, PINE) for x in (.3, 1.6) for y in (3.1, 4.3)]
        k.cyl('fabric', 1.05, .001, .012, 36, [H('6ab0a0'), H('e8b84a')][v]) if False else (k.at(0, 2.6).__enter__(), k.cyl('fabric', 1.05, .001, .012, 36, [H('6ab0a0'), H('e87a5a')][v]), k.cyl('fabric', .75, .012, .016, 36, [H('f0e8d0'), H('f0e8d0')][v]), k.T.pop())
        for i in range(16): c = BRIGHT[i % 12]; x, y = k.rnd(-.7, .8), k.rnd(2.1, 3.0); k.at(x, y, .016, k.rnd(0, 90)).__enter__(); k.box('satin', -.045, .045, -.045, .045, 0, .09, c); k.box('satin', -.04, .04, -.04, .04, .09, .17, k.pick(BRIGHT)) if i % 3 == 0 else None; k.T.pop()
        teddy(k, .45, 2.9, .016, H('c88a4a'), 1.5, -20); k.box('wood', 1.0, 1.7, 1.7, 2.2, .46, .5, [WHITEW, PINE][v]); [k.box('wood', x, x + .04, y, y + .04, 0, .46, PINE) for x in (1.02, 1.64) for y in (1.72, 2.14)]; k.at(1.35, 2.55, 0, 0, .68).__enter__(); chair(k, 0, 0, 0, 'metal', H('d8503a')); k.T.pop(); k.at(1.35, 1.95, .5).__enter__(); quadw(k, 'kid', 0, 0, .1, .1) if False else k.quad('kid', (-.2, -.14, .003), (.2, -.14, .003), (.2, .14, .003), (-.2, .14, .003), (1, 1, 1), cellof(6, 4)); k.T.pop()
        pendant(k, 0, 3.0, 2.5, 'paper', 0, 60)
    with k.on(2): curtains(k, -.6, .74, [H('e88a5a'), H('f0e8d8')][v]); sill(k); teddy(k, -.3, .18, SILL, H('d8b890'), .9, 15); [k.box('satin', .1 + i * .1, .19 + i * .1, .12, .21, SILL, SILL + .09, BRIGHT[i * 3 % 12]) for i in range(4)]
    tint(k, 0, 40)
def _face(x, z): m = np.eye(4); m[:3, 3] = x, -.004, z; r = np.eye(4); r[1, 1] = r[2, 2] = 0; r[1, 2] = -1; r[2, 1] = 1; return m @ r
def teddy(k, x, y, z, c, s=1.0, rot=0):
    with k.at(x, y, z, rot, s): k.ball('velvet', 0, 0, .11, .09, .075, .11, c, 12); k.ball('velvet', 0, -.02, .27, .075, .07, .07, c, 12); k.ball('velvet', 0, -.085, .255, .032, .025, .026, H('f0e0c8'), 8); [k.ball('velvet', q * .055, 0, .335, .026, .016, .026, c, 8) or k.ball('gloss', q * .027, -.085, .29, .008, col=BLACK, seg=6) or k.ball('velvet', q * .1, -.04, .14, .03, .05, .035, c, 8) or k.ball('velvet', q * .06, -.1, .035, .036, .06, .036, c, 8) for q in (-1, 1)]

def stairwell(k, v, paris):   # a house's stairs: v 0 stone and wrought iron, a red runner; 1 painted wood
    shell(k, ['checker', 'planks'][v], [WHITE, H('8a5a34')][v], ('paint', [H('ddd0b4'), H('c8d0c8')][v]), ('satin', [H('b8a888'), WHITEW][v]), 1.1, WHITE, True); c = [H('e0d8c8'), H('7a4a2a')][v]; mt = ['stone', 'wood'][v]; n = 15; r = .2; g = .27
    for s, x0, x1, z0, y0, d in ((0, .35, 1.75, 0, 1.4, 1), ):   # one flight away to a landing, one back over it
        for i in range(n): y = y0 + i * g; z = i * r; k.box(mt, x0, x1, y, y + g + .03, max(0, z - .15), z + r, c); k.box('fabric', x0 + .25, x1 - .25, y - .008, y + g, z + .01, z + r + .008, [H('8c1c1c'), H('4a5a4a')][v]); k.tube('iron' if v == 0 else 'wood', [(x0 + .05, y + g / 2, z + r), (x0 + .05, y + g / 2, z + r + .9)], .011 if v == 0 else .018, 6, IRON if v == 0 else WHITEW)
        k.tube('wood', [(x0 + .05, y0, r + .9), (x0 + .05, y0 + n * g, n * r + .95)], .032, 8, WALNUT)
        if v == 0: [k.tube('iron', [(x0 + .05, y0 + (i + .5) * g + .12 * math.cos(a), (i + 1) * r + .45 + .12 * math.sin(a)) for a in np.linspace(0, TAU * .8, 12)], .008, 5, IRON) for i in range(0, n, 2)]
    with k.at(.4, 1.25): k.lathe('wood', [(.07, 0), (.07, .2), (.045, .3), (.06, .7), (.04, .95), (.08, 1.05), (0, 1.12)], 14, WALNUT)
    for y in (3.0, 5.0):
        with k.wall('L', y): door(k, [H('5a3420'), H('3a5a6a')][v], .9, 2.15); k.box('brass', -.05, .05, -.075, -.06, 1.55, 1.63, BRASS); k.box('fabric', -.4, .4, -.55, -.08, .001, .02, H('6a5a40'))
    with k.wall('L', 1.4): k.box('brass' if v == 0 else 'steel', -.6, .6, -.12, 0, 1.1, 1.7, BRASS if v == 0 else STEEL); [k.box('satin', -.57 + i * .29, -.31 + i * .29, -.128, -.12, 1.13 + j * .19, 1.29 + j * .19, [H('b88a3a'), WHITE][v] * .8) for i in range(4) for j in range(3)]
    with k.at(-1.1, k.D): [k.box('shade', -.55 + i * .28, -.29 + i * .28, -.02, -.01, 1.2 + j * .3, 1.48 + j * .3, k.pick([H('d8a848'), H('e8dcb8'), H('7a9a6a'), H('e8dcb8'), H('b8603a')]) * .35) for i in range(4) for j in range(5)]; frame(k, -.65, .65, 1.1, 2.78, WHITEW, w=.08, d=.05)
    with k.on(1): bike(k, -1.75, 2.2, 88, H('2a5a3a'), 5); plant(k, -.5, 5.3, 0, 1.1); pendant(k, -.6, 2.4, 2.55, 'globe', 0, 70, WARM, 1.2); pendant(k, -.6, 4.6, 2.55, 'globe', 0, 60, WARM, 1.2)
    with k.on(2): sill(k, c); plant(k, .4, .17, SILL, .3)

def meeting(k, v, paris):   # v 0 light, 1 dark blue
    shell(k, 'fabric', [H('8a8f94'), H('3a4048')][v], ('paint', [H('eceae6'), H('34465a')][v]), cornice=False, ceil=H('f0f0ec'), skirting=H('4a4e52'), back=('wood', [OAK, WALNUT][v]))
    with k.at(0, k.D): [k.box('matte', x - .005, x + .005, -.004, 0, 0, 3.4, BLACK) for x in np.arange(-2.1, 2.4, .6)]; k.box('gloss', -.95, .95, -.07, -.02, 1.15, 2.2, BLACK); quadw(k, 'work', 0, 1.18, 1.84, .99, y=-.072, col=(.8, .85, .9)); sideboard(k, 2.4, .7, .42, WHITEW, .08, 4); plant(k, -.9, -.2, .7, .35, WHITE)
    with k.wall('L', 3): k.box('gloss', -1.6, 1.6, -.03, 0, .9, 2.2, WHITE); [k.tube('satin', [(-1.4 + i * .45, -.035, 2.0 - .08 * (i % 3)), (-1.2 + i * .45, -.035, 1.7), (-1.1 + i * .45, -.035, 1.3 + .1 * (i % 2))], .008, 4, k.pick([H('b03020'), H('2a4a9a'), BLACK]), 1) for i in range(6)]; [k.box('matte', .5 + .16 * (i % 5), .62 + .16 * (i % 5), -.036, -.03, 1.9 - .16 * (i // 5), 2.02 - .16 * (i // 5), k.pick([H('f0d040'), H('f08a9a'), H('8ad0e0')])) for i in range(13)]
    with k.wall('R', -3): [picture(k, q, 1.2, .9, 1.15, i, BLACK) for q, i in ((-1.1, 2), (.2, 5), (1.5, 10))]
    with k.on(1):
        k.rbox('wood', -.72, .72, 1.6, 4.7, .7, .74, .02, [WHITEW, WALNUT][v]); [k.box('iron', -.35, .35, y - .05, y + .05, 0, .7, IRON) for y in (2.2, 4.1)]; [swivel(k, s * 1.1, y, 90 * s + k.rnd(-14, 14), [H('3a6a7a'), H('b8763a')][v]) for s in (-1, 1) for y in (2.0, 2.75, 3.5, 4.25)]; swivel(k, 0, 1.25, 180, BLACK); [k.box('satin', s * .45 - .16, s * .45 + .16, y - .11, y + .11, .74, .752, H('b8bcc0')) for s, y in ((-1, 2.0), (1, 2.75), (-1, 4.2))]; [cup(k, s * .35, y, .74) for s, y in ((1, 2.1), (-1, 2.9), (1, 4.0))]; k.at(0, 3.1, .74).__enter__(); k.cyl('satin', .08, 0, .03, 16, BLACK); k.T.pop()
        [k.box('shade', -.06, .06, 1.8, 4.5, 2.3, 2.33, NEUT * 1.8), k.box('satin', -.08, .08, 1.75, 4.55, 2.33, 2.4, BLACK), k.light(0, 3.15, 2.28, 130, .12, NEUT, None, 2.7)]; [k.tube('satin', [(0, y, 2.4), (0, y, 3.4)], .004, 4, BLACK) for y in (2, 4.3)]; plant(k, 2.05, 5.3, 0, 1.4, WHITE)
    spots(k, 2, 3, 16)
    with k.on(2): venetian(k, -1.5, 1.5, [2.3, 1.75][v], 3.1, [H('d8dada'), H('8a8f94')][v]); sill(k, H('d8dad8'), .3); plant(k, .45, .17, SILL, .3, WHITE, 1)

def oldoffice(k, v, paris):   # panelled: v 0 a Paris notary, 1 a San Francisco law firm
    wd = [H('8a5a34'), H('5a2f1c')][v]; shell(k, ['chevron', 'fabric'][v], [OAK, H('3a4a3e')][v], ('paint', [H('dcd0b0'), H('4a5a4a')][v]), ('wood', wd), 2.1, WHITE, True, rose=v == 0)
    with k.at(0, k.D): (fireplace(k, H('3a3a3a'), 1.4, 1.08, dark=True), mirror(k, 0, 1.2, 1.0, 1.35), clock(k, 0, 2.95, .001) if False else None); [k.at(x, 0).__enter__() and (case(k, 1.35, 2.75, .36, 7, wd, 'wood', _files if v == 0 else lambda *a: books(*a, face=0), .7), k.T.pop()) for x in (-1.65, 1.65)]; k.at(0, -.2, 1.08).__enter__(); k.box('marble', -.14, .14, -.07, .06, 0, .3, BLACK); k.T.pop()
    with k.wall('L', 3): [picture(k, q, 2.25, .5, .62, i, GILT) for q, i in ((-1.6, 7), (-.5, 15), (.6, 7), (1.7, 15))]
    with k.wall('R', -3): doubledoor(k, wd * .9, 1.4, 2.5, False)
    with k.on(1):
        k.box('fabric', -1.7, 1.7, 1.9, 4.6, .012, .02, H('5a1a18')); k.quad('carpet', (-1.7, 1.9, .021), (1.7, 1.9, .021), (1.7, 4.6, .021), (-1.7, 4.6, .021), (1, 1, 1), (0, 0, 1, 1)); k.box('wood', -1.0, 1.0, 3.0, 3.9, .74, .79, wd * .8); [k.box('wood', a, a + .55, 3.05, 3.85, .021, .74, wd * .8) or [frame(k, a + .03, a + .52, z, z + .2, wd * .6, 'wood', .015, .01, 3.05) for z in (.08, .3, .52)] for a in (-.96, .41)]; k.box('leather', -.7, .7, 3.08, 3.75, .791, .794, H('5a1a18')); banker(k, -.6, 3.45, .794); bookpile(k, .7, 3.5, .794, 6); [k.box('matte', x, x + .22, 3.15, 3.45, .794, .794 + h, WHITE) for x, h in ((-.25, .02), (.1, .05))]; armchair(k, 0, 4.4, 0, H('5a2a1c'), .78); [armchair(k, x, 2.2, 180 + a, H('2f4a3a') if v == 0 else H('6a2a1c'), .72) for x, a in ((-.75, -12), (.75, 12))]; globe(k, -1.9, 4.9, .45, .22); k.at(-1.9, 4.9).__enter__(); k.lathe('wood', [(.2, 0), (.05, .06), (.04, .4), (.15, .45)], 14, wd); k.T.pop(); plant(k, 2.0, 4.9, 0, 1.2, BRASS); chandelier(k, 0, 3.2, 2.5, 8, .45, 75)
    with k.on(2): curtains(k, -.7, .7, [H('3a5a4a'), H('7a2a24')][v]); sill(k, wd); bookpile(k, -.35, .17, SILL, 4); plant(k, .35, .17, SILL, .26, BRASS)
    tint(k, 0, 25)
def _files(k, x0, x1, d, z, h):
    for q in np.arange(x0 + .02, x1 - .1, .1): k.box('matte', q, q + .092, -d + .03, -.02, z, z + min(.3, h * .95), k.pick([H('2f5a3a'), H('8a2a24'), H('2f4a6a'), H('d8c090')])) if k.rnd() < .92 else None

def startup(k, v, paris):   # a loft office: v 0 brick and yellow, 1 white and plywood
    ac = [H('e0a820'), H('3a7ab0')][v]; shell(k, 'concrete', H('b0aca4'), ('brick', (1, 1, 1)) if v == 0 else ('paint', WHITE), cornice=False, ceil=H('d8d6d0'), beams=[H('4a3a30'), PINE][v]); k.tube('zinc', [(-1.6, .6, 3.45), (-1.6, .6, 2.95), (-1.6, .72, 2.85), (-1.6, 1.0, 2.85), (-1.6, 6, 2.85)], .17, 16, STEEL)
    with k.at(0, k.D): k.box('wood', -2.4, 2.4, -.03, 0, 0, 2.7, PINE) if v else None; quadw(k, 'poster', -1.6, 1.1, .85, 1.25, cellof(2, 4), -.035); quadw(k, 'poster', -.6, 1.1, .85, 1.25, cellof(15, 4), -.035); neon(k, 1.2, 2.0, 1.2, .4, ac * 1.6, 1); k.at(1.2, 0).__enter__(); counter(k, 1.9, .95, .55, 'satin', ac, 'wood', OAK, False); coffee_machine(k, .6); fr = 0; k.T.pop()
    with k.wall('L', 3.2): boards(k, 3.2, [1.25, 1.7, 2.15], .28, PINE, fill=[books, packs, lambda k, a, b, d, z, h: [plant(k, a + .3 + i * .6, -d * .5, z, .35, None, i % 2) for i in range(int((b - a) / .6))]])
    with k.wall('R', -2.8): k.box('gloss', -1.5, 1.5, -.03, 0, .9, 2.2, WHITE); [k.box('matte', -1.35 + .17 * (i % 16), -1.22 + .17 * (i % 16), -.036, -.03, 2.0 - .19 * (i // 16), 2.13 - .19 * (i // 16), k.pick([H('f0d040'), H('f08a9a'), H('8ad0e0'), H('a8e08a')])) for i in range(80) if k.rnd() < .55]
    with k.on(1):
        for x, y in ((-.95, 2.0), (.95, 3.5)):
            bigtable(k, x, y, 2.4 if x < 0 else 2.2, .95, .74, PINE, 0, IRON); [k.at(x + q, y, 0, 180 if s < 0 else 0).__enter__() and (monitor(k, 0, -.02, .74, 0 if s else 0, .5), swivel(k, k.rnd(-.08, .08), .8, k.rnd(-20, 20), k.pick([BLACK, ac, H('d8d8d4')])), k.box('satin', -.17, .17, .16, .28, .74, .755, H('c8ccd0')), k.T.pop()) for q in (-.6, .55) for s in (-1, 1)]; plant(k, x, y, .74, .22)
        sofa(k, -1.3, 4.9, 0, 1.7, ac, 'fabric', (H('3a4a5a'), H('e8e0d0'))); k.at(1.95, 1.4).__enter__(); k.ball('fabric', 0, 0, .3, .42, .42, .3, H('d8603a'), 18); k.T.pop(); [pendant(k, x, y, 2.3, 'dome', ac, 40, NEUT) for x, y in ((-.95, 2.0), (.95, 3.5))]; bike(k, 2.0, 5.0, 84, BLACK, 4); string_lights(k, 4.6, 13, 2.9)
    tint(k, 0, 40)
    with k.on(2): sill(k, PINE); [plant(k, x, .17, SILL, s, None, i % 2) for i, (x, s) in enumerate(((-.6, .3), (-.25, .2), (.5, .35)))]; bookpile(k, .1, .17, SILL, 3)

def gym(k, v, paris):
    ac = [H('d8302a'), H('2ab0a0')][v]; shell(k, 'matte', H('2a2c2e'), ('paint', [H('4a4e54'), H('e4e6e6')][v]), cornice=False, ceil=H('3a3c40') if v == 0 else WHITE, back=('mirror', H('dfe6e6')))
    with k.at(0, k.D): [k.box('steel', x - .01, x + .01, -.02, 0, 0, 3.0, STEEL) for x in (-1.25, 0, 1.25)]; k.box('satin', -2.5, 2.5, -.03, 0, 2.9, 3.4, ac); [k.box('steel', -2.2, 2.2, -.5 - .0 * z, -.15, z, z + .04, IRON) or [k.at(x, -.32, z + .11, 0, 1, 90).__enter__() and (k.cyl('iron', .025, -.13, .13, 8, STEEL), k.cyl('satin', .075, -.15, -.06, 8, BLACK), k.cyl('satin', .075, .06, .15, 8, BLACK), k.T.pop()) for x in np.arange(-2.05, 2.1, .23)] for z in (.35, .7, 1.05)]
    with k.wall('L', 3): [quadw(k, 'poster', q, 1.2, .9, 1.3, cellof(i, 4), -.02) for q, i in ((-1.4, 11), (1.4, 4))]; [k.tube('wood', [(-.5, -.12, z), (.5, -.12, z)], .02, 7, PINE) for z in np.arange(.3, 2.6, .2)]; [k.box('wood', q - .03, q + .03, -.16, 0, 0, 2.7, PINE) for q in (-.53, .53)]
    with k.wall('R', -3): k.box('satin', -2.8, 2.8, -.02, 0, 1.3, 1.7, ac); tv(k, 0, 1.9, 1.3); clock(k, 1.6, 2.4, .2)
    with k.on(1):
        for x in (-1.6, -.55, .5): k.at(x, 1.7).__enter__(); k.box('satin', -.38, .38, -.75, .75, .08, .2, BLACK); k.box('fabric', -.25, .25, -.74, .74, .2, .205, H('16171a')); [k.tube('steel', [(s * .36, .6, .2), (s * .36, .72, 1.25), (s * .36, .15, 1.0)], .025, 8, STEEL, 1) for s in (-1, 1)]; k.at(0, .74, 1.2, 180, 1, 20).__enter__(); k.rbox('satin', -.36, .36, -.03, .03, 0, .34, .02, BLACK); k.box('neon', -.2, .2, -.036, -.03, .08, .28, H('3a90c0') * .3); k.T.pop(); k.T.pop()
        for x in (-1.5, 0): k.at(x, 3.8).__enter__(); k.rbox('leather', -.16, .16, -.6, .6, .4, .5, .03, ac); [k.box('iron', -.03, .03, y - .03, y + .03, 0, .4, IRON) for y in (-.45, .45)]; [k.box('iron', s * .5 - .03, s * .5 + .03, .5, .56, 0, 1.2, IRON) for s in (-1, 1)]; k.tube('steel', [(-1.0 + .15, .5, 1.22), (.85, .5, 1.22)], .014, 8, STEEL); [k.at(s * .72, .5, 1.22, 90, 1, 90).__enter__() and (k.cyl('satin', .2, -.03, .03, 22, BLACK), k.T.pop()) for s in (-1, 1)]; k.T.pop()
        for i in range(3): k.at(1.7, 2.6 + i * .8, .3).__enter__(); k.ball('satin', 0, 0, 0, .3, col=[ac, H('5a6a7a'), H('d8d8d4')][i], seg=18); k.T.pop()
        k.tube('iron', [(1.6, 5.2, 3.4), (1.6, 5.2, 2.0)], .012, 5, IRON); k.at(1.6, 5.2).__enter__(); k.lathe('leather', [(0, .8), (.17, .82), (.18, 1.9), (0, 2.0)], 18, H('6a1a18')); k.T.pop()
    [k.box('shade', x - .05, x + .05, .4, 5.6, 3.3, 3.34, COOL * 1.5) or k.light(x, 3, 3.28, 130, .1, COOL, None, 5) for x in (-1.3, 1.3)]
    with k.on(2): sill(k, H('4a4e52')); [k.at(x, .17, SILL).__enter__() and (k.cyl('satin', .035, 0, .2, 12, k.pick(BRIGHT)), k.cyl('satin', .02, .2, .24, 10, BLACK), k.T.pop()) for x in (-.4, .1, .22)]; k.rbox('fabric', .4, .7, .08, .28, SILL, SILL + .08, .03, WHITE)

def museum(k, v, paris):   # v 0 old pictures on red, marbles; 1 white and modern
    shell(k, ['chevron', 'concrete'][v], [OAK, H('c8c6c0')][v], ('fabric' if v == 0 else 'paint', [H('7a1f22'), H('f0f0ee')][v]), ('wood', H('4a2a1c')) if v == 0 else None, .8, WHITE, v == 0, skirting=None if v == 0 else H('d8d8d4'))
    def hang(us, zs=1.3):
        for u, w, h, i in us: picture(k, u, zs + (1.1 - h) / 2, w, h, i, GILT if v == 0 else BLACK, False); (frame(k, u - w / 2 - .08, u + w / 2 + .08, zs + (1.1 - h) / 2 - .08, zs + (1.1 - h) / 2 + h + .08, GILT, 'brass', .1, .07) if v == 0 else k.box('matte', u + w / 2 + .1, u + w / 2 + .2, -.01, 0, 1.3, 1.4, WHITE)); k.light(u, -.9, 3.0, 22, .15, NEUT, (u, 0, 1.8) if False else None)
    with k.at(0, k.D): hang([(-1.65, .75, .95, 8), (0, 1.5, 1.15, 0), (1.65, .75, .95, 15)] if v == 0 else [(0, 2.6, 1.5, 2)], 1.2)
    with k.wall('L', 3): hang([(-1.9, .9, 1.1, 7), (-.4, 1.1, .85, 8), (1.2, .8, 1.0, 14)] if v == 0 else [(-1.2, 1.3, 1.3, 9), (1.2, 1.3, 1.3, 1)])
    with k.wall('R', -3): hang([(-1.4, .8, 1.0, 6), (.1, 1.2, .9, 0), (1.7, .85, 1.1, 7)] if v == 0 else [(-1.2, 1.0, 1.4, 5), (1.0, 1.6, 1.1, 10)])
    with k.on(1):
        with k.at(0, 4.4): k.box('marble', -.3, .3, -.3, .3, 0, 1.0, H('d8d0c4') if v == 0 else WHITE); (_bust(k, 1.0) if v == 0 else (k.tube('chrome', [(.22 * math.cos(a), .16 * math.sin(2 * a), 1.45 + .32 * math.sin(a)) for a in np.linspace(0, TAU, 60)], .05, 12, STEEL)))
        for x in (-1.5, 1.5): k.at(x, 2.9).__enter__(); k.box('wood' if v == 0 else 'gloss', -.35, .35, -.35, .35, 0, .85, H('4a2a1c') if v == 0 else WHITE); [k.quad('glass', *p) for p in (((-.34, -.34, .85), (.34, -.34, .85), (.34, -.34, 1.4), (-.34, -.34, 1.4)), ((.34, -.34, .85), (.34, .34, .85), (.34, .34, 1.4), (.34, -.34, 1.4)), ((-.34, .34, .85), (-.34, -.34, .85), (-.34, -.34, 1.4), (-.34, .34, 1.4)))]; vase(k, 0, 0, .85, H('b85a30') if x < 0 else H('2a6a7a'), .4); k.T.pop()
        k.at(0, 2.2).__enter__(); k.rbox('leather', -.8, .8, -.28, .28, .36, .46, .04, H('2a2220')); [k.box('iron', a, a + .06, -.22, .22, 0, .36, IRON) for a in (-.7, .64)]; k.T.pop(); stanchion(k, [(-1.0, 5.2), (0, 5.1), (1.0, 5.2)], H('6a1a1c') if v == 0 else BLACK)
    track(k, 2.4, 5, 24, NEUT, BLACK); track(k, 4.6, 5, 24, NEUT, BLACK, None, None, (0, 1.0))
    with k.on(2): sill(k, WHITEW if v else H('4a2a1c')); winseat(k, [2.0, 1.6][v], 0, H('e8e4da'), 2)
def _bust(k, z):
    with k.at(0, 0, z): c = H('ece8de'); k.lathe('marble', [(.1, 0), (.12, .02), (.05, .08), (.06, .12)], 18, c); k.ball('marble', 0, 0, .27, .22, .13, .16, c, 16); k.tube('marble', [(0, 0, .35), (0, -.01, .52)], .062, 12, c); k.ball('marble', 0, -.02, .62, .085, .1, .125, c, 16); k.ball('marble', 0, .02, .67, .1, .1, .1, c, 14, .12); k.ball('marble', 0, -.125, .61, .014, .02, .03, c, 8)

def restkitchen(k, v, paris):
    shell(k, 'square', H('8a4a38') if v == 0 else H('9a9c9a'), ('metro' if v == 0 else 'square', WHITE), cornice=False, ceil=H('e8e8e4')); S = STEEL
    with k.at(0, k.D):
        for i, x in enumerate((-1.7, -.57, .57, 1.7)):
            k.box('steel', x - .54, x + .54, -.8, 0, .1, .9, S * .8); k.box('steel', x - .45, x + .45, -.815, -.8, .22, .68, S * .55); k.tube('steel', [(x - .4, -.86, .74), (x + .4, -.86, .74)], .014, 7, S); [k.cyl('satin', .02, 0, 0, 6) if False else k.ball('satin', x + q, -.82, .83, .02, col=BLACK, seg=8) for q in (-.35, -.15, .15, .35)]; k.box('iron', x - .5, x + .5, -.76, -.08, .9, .93, IRON)
            for q in (-.24, .24): k.at(x + q, -.45, .93).__enter__(); r = k.rnd(.12, .19); h = k.rnd(.05, .3); k.cyl('steel' if k.rnd() < .6 else 'brass', r, 0, h, 22, S if k.rnd() < .6 else H('c8764a')); k.tube('iron', [(0, -r, h * .8), (0, -r - .2, h * .85)], .012, 6, IRON); k.T.pop()
        k.box('steel', -2.4, 2.4, -1.1, 0, 2.0, 2.45, S * .9); k.box('shade', -2.2, 2.2, -.9, -.8, 1.985, 1.998, NEUT); k.light(0, -.8, 1.96, 110, .15, NEUT, None, None); k.tube('steel', [(-2.3, -.2, 1.65), (2.3, -.2, 1.65)], .012, 6, S); [k.tube('steel', [(x, -.2, 1.65), (x, -.2, 1.35)], .006, 5, S) or k.ball('steel', x, -.21, 1.32, .045, .02, .05, S, 10) for x in np.arange(-2.1, 2.2, .24)]
    with k.wall('L', 3): [k.box('steel', -2.0, 2.0, -.4, 0, z, z + .03, S) or [k.at(q, -.2, z + .03).__enter__() and (k.cyl('steel' if k.rnd() < .5 else 'gloss', k.rnd(.09, .16), 0, k.rnd(.08, .24), 18, S if k.rnd() < .5 else WHITE), k.T.pop()) for q in np.arange(-1.8, 1.9, .36)] for z in (1.5, 1.95)]; k.box('steel', -2.0, 2.0, -.6, 0, .86, .9, S); k.box('steel', -1.96, 1.96, -.56, 0, .1, .86, S * .75)
    with k.wall('R', -4.4): fridge(k, 1.3, 2.1, .7, 2, packs, S)
    with k.wall('R', -2.2): [k.box('pack', q - .2, q + .2, -.4, 0, z, z + .28, (1, 1, 1), cellof(int(k.r.integers(64)), 8)) for q in (-.6, -.1, .4) for z in (.02, .32, .62)]; _files if False else None
    with k.on(1):
        k.box('steel', -1.1, 1.1, 2.4, 3.3, .86, .9, S); k.box('steel', -1.05, 1.05, 2.45, 3.25, .3, .33, S * .8); [k.box('steel', x, x + .05, y, y + .05, 0, .86, S * .7) for x in (-1.08, 1.03) for y in (2.42, 3.23)]; k.box('steel', -1.1, 1.1, 2.7, 3.0, 1.45, 1.48, S); [k.box('steel', x, x + .03, 2.83, 2.86, .9, 1.45, S * .7) for x in (-1.08, 1.05)]; k.box('lamp', -1.0, 1.0, 2.8, 2.86, 1.425, 1.445, WARM * .4); k.light(0, 2.83, 1.41, 40, .1, WARM, None, None)
        [setting(k, x, 2.62, .9) for x in (-.8, -.35, .1, .55)]; [k.at(x, 2.85, 1.48).__enter__() and ([k.lathe('gloss', [(0, z), (.09, z), (.13, z + .012)], 20, WHITE) for z in np.arange(0, .2, .018)], k.T.pop()) for x in (-.8, -.45, -.1, .3, .7)]; k.box('wood', -.6, -.1, 3.05, 3.25, .9, .93, PINE); crate(k, .2, .7, 3.0, 3.25, .9, 'tomato'); [k.at(x, 3.0, .33).__enter__() and (k.cyl('steel', .15, 0, .28, 18, S), k.T.pop()) for x in (-.7, -.2, .4)]
    tubes(k, (-1.2, 1.2), 55, NEUT)
    with k.on(2): sill(k, WHITE); [plant(k, x, .17, SILL, .22, H('b5694a')) for x in (-.5, -.15, .2)]; bottle(k, .5, .17, SILL, H('6f7f3c'))

# ------------------------------------------------------------------ in the big box, 12 x 8.5 x 15 m
def _bay(k, w, h, what, c, lv):   # one bay of a store's wall: bags on deep shelves, clothes on two rails, pictures over a table of scent, or shoes and folded knits
    if what == 1:
        k.box('wood', -w / 2, w / 2, -.03, 0, .06, h, c); k.box('shade', -w / 2 + .1, w / 2 - .1, -.5, -.44, h - .02, h, np.array(NEUT)); k.light(0, -.6, h - .06, w * 10, .06, NEUT, None)
        for z in (1.12, 2.3) if h > 2.2 else (1.3,):
            with k.at(0, -.32, z - 1.55): rail(k, w - .2, 1.55, k.pick([BRIGHT, SOFT, SOFT + BRIGHT]), base=False, gap=.075, mc=GILT)
    elif what == 3:
        k.box('satin', -w / 2, w / 2, -.03, 0, .06, h, H('d8c4b0') if lv % 2 == 0 else H('c89a94')); n = 3
        for i in range(n): x = (i + .5 - n / 2) * w / n; picture(k, x, h - 1.25, w / n * .62, 1.05, int(k.r.integers(8))); k.light(x, -.5, h - .1, 14, .05, NEUT, None)
        with k.at(0, -.05): k.box('wood', -w * .4, w * .4, -.5, 0, 0, .9, c); cosm(k, -w * .38, w * .38, .45, .9, .3)
    else: shelves(k, w, h, .42, 4 if h > 2 else 3, c, 'wood', bags if what == 0 else [shoes, folded, bags], lit=True, z0=.12)
def deptstore(k, v, paris):   # v 0 three gilt galleries round a glass dome (Paris), 1 white columns and lamps (SF)
    W, HH, D = k.W, k.H, k.D; shell(k, 'marble', H('e8e0d0'), ('paint', [H('efe4c8'), H('ecebe6')][v]), cornice=False, ceil=H('f4ecd8')); g = GILT if v == 0 else WHITE; F = (3.5, 6.2) if v == 0 else (4.2,); P = 2.3
    if v == 0:   # the dome: leaded glass over the well
        for i in range(12):
            for j in range(8): x, y = -3.6 + i * .6, 2.4 + j * 1.4; k.box('shade', x + .03, x + .57, y + .03, y + 1.37, HH - .03, HH - .02, [H('e8c870'), H('b8d8d8'), H('e8e0c0'), H('d8a050')][(i * 3 + j * 5 + (i * j) % 3) % 4] * .75)
        k.light(0, 8, HH - .3, 700, 5, NEUT, None, 9); [k.box('brass', x - .05, x + .05, 2.3, 13.7, HH - .12, HH - .03, GILT) for x in (-3.6, -1.8, 0, 1.8, 3.6)]
    else: [pendant(k, x, y, 6.3, 'globe', 0, 200, NEUT, 2.4) for x in (-2.2, 2.2) for y in (3.5, 7.5, 11.5)]; spots(k, 4, 5, 60)
    for w, L in (('L', D), ('R', D), ('B', W)):
        with k.wall(w, 0 if w == 'B' else D / 2 if w == 'L' else -D / 2):
            n = 3 if w == 'B' else 4
            for lv, z in enumerate((0,) + F):
                h = 2.6 if z < 6 else 1.7
                for i in range(n):
                    u = (i + .5 - n / 2) * L / n; k.at(u, 0, z).__enter__(); _bay(k, L / n - .5, h, (i + lv * 2 + 'LRB'.index(w)) % 4, [WALNUT, WHITEW][v], lv); k.T.pop()
                if z: k.box('satin', -L / 2, L / 2, -P, 0, z - .35, z, H('f0e6cc') if v == 0 else WHITE); k.box('brass' if v == 0 else 'satin', -L / 2, L / 2, -P - .04, -P, z - .3, z - .05, g); balustrade(k, -L / 2, L / 2, -P + .06, z, 1.0, 'stone' if v == 0 else 'glass', GILT); [_down(k, q, -1.1, z - .35, 45, NEUT) for q in np.linspace(-L / 2 + 1.2, L / 2 - 1.2, n + 1)]
    for s in (-1, 1):
        for y in (.9, 4.6, 8.4, 12.2):
            with k.at(s * (6 - P), y): k.lathe('marble', [(.24, 0), (.24, .2), (.17, .35), (.15, F[0] - .9)], 20, H('d8c8b0') if v == 0 else WHITE); k.lathe('brass' if v == 0 else 'satin', [(.16, F[0] - .9), (.2, F[0] - .8), (.36, F[0] - .37)], 20, g, True, 8, .05)
    with k.on(1):   # the counters of the ground floor
        for x, y, f in ((-2.0, 3.0, cosm), (2.0, 3.0, bags), (-2.0, 7.0, cosm), (2.0, 7.0, giftpots), (0, 10.6, cosm)):
            with k.at(x, y): [k.at(0, 0, 0, r).__enter__() and (k.at(0, -.75).__enter__(), vitrine(k, 1.9, 1.1, .5, f, .4, [WALNUT, WHITE][v], ['wood', 'satin'][v]), k.T.pop(), k.T.pop()) for r in (0, 90, 180, 270)]; k.box('marble', -.3, .3, -.3, .3, 0, 1.5, WHITE); bunch(k, 0, 0, 1.5, [H('f1b6c4'), WHITE][v], .3, .7, 40)
        [mannequin(k, x, y, k.pick(SOFT + BRIGHT), None, r) for x, y, r in ((-.5, 4.9, -15), (.45, 5.1, 20), (0, 1.9, 0))]; k.at(0, 5.0).__enter__(); k.cyl('marble', 1.0, 0, .02, 32, H('5a4a40')); k.T.pop(); crystal(k, 0, 6.5, 5.3, 1.0, 400) if v == 0 else None
    with k.on(2): [plant(k, x, .9, 0, 1.6, GILT if v == 0 else WHITE, 1) for x in (-4.6, 4.6)]

def hotel(k, v, paris):   # v 0 a Paris palace, 1 a San Francisco grand hotel
    W, HH, D = k.W, k.H, k.D; st = [H('ece2cc'), H('d8c8a8')][v]; wd = [H('d8cdb8'), H('5a2f1c')][v]; shell(k, 'checker' if v == 0 else 'marble', WHITE if v == 0 else H('c8b090'), ('paint', st), cornice=False, ceil=H('f2ead8'))
    for w, L in (('B', W), ('L', D), ('R', D)):
        with k.wall(w, 0 if w == 'B' else D / 2 if w == 'L' else -D / 2):
            n = 4 if w == 'B' else 5; [k.box('satin', -L / 2, L / 2, -d, 0, a, b, H('f4ecda')) for d, a, b in ((.4, 8.2, 8.48), (.25, 7.95, 8.2), (.12, 7.6, 7.95))]; k.box('marble' if v == 0 else 'wood', -L / 2, L / 2, -.06, 0, 0, 1.0 if v == 0 else 3.2, wd)
            for i in range(n + 1): u = (i - n / 2) * L / n; k.box('marble' if v else 'satin', u - .22, u + .22, -.16, 0, 1.0 if v == 0 else 0, 7.6, H('b88a60') if v else H('f4ecda')); k.box('brass', u - .28, u + .28, -.22, 0, 7.2, 7.6, GILT)
            for i in range(n): u = (i + .5 - n / 2) * L / n; frame(k, u - L / n * .34, u + L / n * .34, 3.6, 7.0, GILT, 'brass', .05, .04); (mirror(k, u, 1.4, 1.1, 1.7) if w != 'B' and i % 2 else None); (picture(k, u, 4.2, 1.3, 2.0, [8, 0, 15, 7, 14][i], GILT, False) if i % 2 == 0 else None); [k.ball('shade', u + q, -.2, 3.2 if v == 0 else 3.5, .08, col=WARM * 1.3, seg=12) for q in (-.9, .9)] if w != 'B' else None; k.light(u, -.5, 3.4, 40, .5, WARM)
    with k.at(0, D):   # the desk, the keys
        k.box('wood', -2.6, 2.6, -.3, -.06, 0, 3.1, H('6a3a20')); [k.box('matte', -2.3 + i * .29, -2.05 + i * .29, -.31, -.3, 1.4 + j * .24, 1.6 + j * .24, H('2a1810')) or (k.box('brass', -2.2 + i * .29, -2.16 + i * .29, -.33, -.31, 1.45 + j * .24, 1.54 + j * .24, BRASS) if k.rnd() < .7 else None) for i in range(16) for j in range(5)]; clock(k, 0, 3.6, .3)
        k.at(0, -1.6).__enter__(); counter(k, 5.0, 1.12, .7, 'wood', H('6a3a20'), 'marble', H('2a2624')); [tablelamp(k, x, -.35, 1.12, BRASS, 1.2) for x in (-2.1, 2.1)]; bunch(k, 0, -.35, 1.12, WHITE, .3, .7, 34); till(k, 1.0, -.3, 1.12); k.T.pop(); [k.at(x, 0).__enter__() and (liftdoor(k, 1.2, 2.4, BRASS, BRASS), k.T.pop()) for x in (-4.4, 4.4)]
    with k.on(1):
        k.box('fabric', -1.9, 1.9, 1.0, 12.4, .001, .02, [H('8c1c1c'), H('2a3a5a')][v]); k.quad('damask', (-1.75, 1.1, .021), (1.75, 1.1, .021), (1.75, 12.3, .021), (-1.75, 12.3, .021), [H('a82a28'), H('3a5080')][v])
        with k.at(0, 6.2): k.cyl('marble', .75, .72, .77, 32, WHITE); k.lathe('wood', [(.4, .021), (.12, .1), (.1, .65), (.3, .72)], 20, EBONY); vase(k, 0, 0, .77, [H('2f5a8a'), WHITE][v], .7, None); leafy(k, 0, 0, 1.4, .9, 40); [k.ball('satin', .45 * math.cos(a) * r, .45 * math.sin(a) * r, 1.75 + .35 * k.rnd(), .07, col=k.pick([H('f1b6c4'), WHITE, H('d4263c')]), seg=8) for a in np.arange(26) * 2.4 for r in (k.rnd(.2, 1),)]
        for s in (-1, 1):
            for y in (4.0, 9.0): rug(k, s * 3.9, y, 3.0, 2.8, [H('c8b89a'), H('7a3a30')][v]); sofa(k, s * 5.1, y, -90 * s, 2.0, [H('3a5a6a'), H('7a2a24')][v], 'velvet', (GILT, H('e8dcc0')), tuft=True); [armchair(k, s * 2.9, y + q, 90 * s, [H('d8b878'), H('4a5a48')][v], .8, 'velvet') for q in (-.7, .7)]; lowtable(k, s * 4.0, y, .9, .9, .42, WHITE, 0, 'marble', True); tablelamp(k, s * 4.0, y, .42, GILT, 1.0); plant(k, s * 5.3, y + 2.4, 0, 1.8, BRASS)
        crystal(k, 0, 6.2, 5.2, 1.5, 1000, 4)
    with k.on(2): [tree(k, x, .9, 1.8, .9, GILT, H('3a6a34')) for x in (-3.4, 3.4)]
    spots(k, 4, 4, 40, WARM)

def church(k, v, paris):   # v 0 gothic stone, 1 a white and gold mission church
    W, HH, D = k.W, k.H, k.D; st = [H('d8ccb0'), H('f0e8d8')][v]; shell(k, 'checker' if v == 0 else 'square', [H('d8d0c0'), H('b8704a')][v], ('stone', st), cornice=False, ceil=st if v == 0 else H('7a4a2a')); nb = 4
    for i in range(nb + 1):   # piers and arches along the nave, ribs or beams above
        y = .8 + i * 3.4
        for s in (-1, 1):
            with k.at(s * 3.7, y): k.lathe('stone', [(.42, 0), (.42, .3), (.32, .45), (.28, 4.2), (.42, 4.6), (.42, 4.75)], 16, st, True, 8, .08)
            if i < nb: pts = [(s * 3.7, y + 1.7 - 1.7 * math.cos(a), 4.7 + (2.0 if v == 0 else 1.5) * math.sin(a) ** (.85 if v == 0 else 1)) for a in np.linspace(0, math.pi, 21)]; k.tube('stone', pts, .16, 8, st * .95)
        if v == 0: k.tube('stone', [(3.7 * math.cos(a), y, 5.4 + 3.0 * math.sin(a) ** .8) for a in np.linspace(0, math.pi, 25)], .13, 8, st); [k.tube('stone', [(3.7 * math.cos(a) , y + 3.4 * (a / math.pi if q else 1 - a / math.pi), 5.4 + 2.95 * math.sin(a) ** .8) for a in np.linspace(0, math.pi, 25)], .08, 7, st) for q in (0, 1)] if i < nb else None
        else: k.box('wood', -6, 6, y - .15, y + .15, 7.9, 8.3, H('5a3420')); [k.box('wood', s * 5.2 - .8, s * 5.2 + .8, y - .12, y + .12, 7.5, 7.9, H('5a3420')) for s in (-1, 1)]
    for w, sg in (('L', 1), ('R', -1)):   # coloured windows
        with k.wall(w, sg * 7.5):
            for i in range(nb):
                u = sg * (.8 + 1.7 + i * 3.4 - 7.5)
                for a in range(5):
                    for b in range(13):
                        if abs(a - 2) * .5 + max(0, b - 9) * .55 > 2.2: continue
                        k.box('shade', u - .6 + a * .24 + .012, u - .6 + (a + 1) * .24 - .012, -.03, -.02, 2.6 + b * .3 + .012, 2.6 + (b + 1) * .3 - .012, k.pick([H('2a4aa8'), H('b8302a'), H('d8a030'), H('2a7a5a'), H('3a6ac8'), H('e0d0a0')]) * .7)
                frame(k, u - .72, u + .72, 2.45, 6.65, st * .9, 'stone', .12, .1); k.light(u, -.8, 4.4, 30, 1.2, NEUT)
    with k.at(0, D):   # the choir
        for i in range(13):   # the rose, or a gilt altarpiece
            a = i / 12 * TAU
            if v == 0: [k.at(r * math.cos(a), -.05, 6.0 + r * math.sin(a)).__enter__() and (k.ball('shade', 0, 0, 0, .1 + r * .13, .02, .1 + r * .13, k.pick([H('2a4aa8'), H('b8302a'), H('d8a030'), H('3a6ac8')]) * .9, 12), k.T.pop()) for r in (.5, .95, 1.4)] if i < 12 else k.tube('stone', [(1.72 * math.cos(q), -.08, 6.0 + 1.72 * math.sin(q)) for q in np.linspace(0, TAU, 33)], .12, 8, st)
        (([k.box('shade', x - .36, x + .36, -.03, -.02, 2.3, 4.0, c * .6) or frame(k, x - .44, x + .44, 2.2, 4.1, st, 'stone', .08, .08) for x, c in ((-2.2, H('3a5ac8')), (-1.1, H('b8302a')), (0, H('d8a030')), (1.1, H('2a7a5a')), (2.2, H('3a5ac8')))]) if v == 0 else [k.box('wood', -2.6, 2.6, -.3, 0, .8, 6.4, H('8a2a24')), frame(k, -2.7, 2.7, .8, 6.5, GILT, 'brass', .25, .4)] + [frame(k, x - .7, x + .7, z, z + 2.3, GILT, 'brass', .12, .36) or picture(k, x, z + .15, 1.1, 2.0, i, GILT, False) for i, (x, z) in enumerate(((-1.7, 1.2), (0, 1.2), (1.7, 1.2), (-1.7, 3.9), (0, 3.9), (1.7, 3.9)))])
        [k.box('marble', -3.4 + i * .3, 3.4 - i * .3, -3.6 + i * .4, -.35, i * .17, (i + 1) * .17, H('d8d0c0')) for i in range(3)]; k.box('fabric', -1.3, 1.3, -1.9, -1.0, .51, 1.5, WHITE); k.box('brass', -1.35, 1.35, -1.95, -.95, 1.5, 1.54, GILT); [candlestick(k, x, -1.4, 1.54, .5) or k.ball('lamp', x, -1.4, 2.24, .02, .02, .045, WARM, 8) for x in (-1.1, -.8, -.5, .5, .8, 1.1)]; k.box('brass', -.03, .03, -1.45, -1.39, 1.54, 2.5, GILT); k.box('brass', -.22, .22, -1.45, -1.39, 2.15, 2.21, GILT); k.light(0, -2.2, 5, 260, 1, WARM)
    with k.on(1):
        for i in range(8):
            for s in (-1, 1): y = 1.6 + i * 1.1; k.box('wood', s * 1.95 - 1.2, s * 1.95 + 1.2, y, y + .4, .42, .46, H('6a4024')); k.box('wood', s * 1.95 - 1.2, s * 1.95 + 1.2, y - .06, y - .02, .1, .95, H('6a4024')); [k.box('wood', s * 1.95 + q - .03, s * 1.95 + q + .03, y - .1, y + .42, 0, 1.0, H('5a341c')) for q in (-1.23, 1.23)]
        k.quad('fabric', (-.55, .2, .01), (.55, .2, .01), (.55, 11.2, .01), (-.55, 11.2, .01), H('8c1c1c'))
        for s in (-1, 1):   # tiers of small candles
            with k.at(s * 4.9, 3.6): [k.box('iron', -.7, .7, -.1 + j * .2, .06 + j * .2, .8 + j * .16, .83 + j * .16, IRON) or [k.at(x, -.02 + j * .2, .83 + j * .16).__enter__() and (k.cyl('satin', .022, 0, .08, 8, k.pick([WHITE, H('b8302a')])), k.ball('lamp', 0, 0, .11, .014, .014, .03, WARM, 6), k.T.pop()) for x in np.arange(-.62, .66, .11)] for j in range(4)]; [k.box('iron', q, q + .04, 0, .04, 0, .8, IRON) for q in (-.66, .62)]; k.light(0, -.2, 1.7, 90, .6, WARM)
        [(k.tube('iron', [(0, y, HH), (0, y, 4.9)], .012, 5, IRON), k.tube('brass', [(.8 * math.cos(a), y + .8 * math.sin(a), 4.7) for a in np.linspace(0, TAU, 33)], .03, 8, BRASS), [k.ball('lamp', .8 * math.cos(a), y + .8 * math.sin(a), 4.85, .03, .03, .06, WARM * .8, 8) for a in np.arange(12) / 12 * TAU], k.light(0, y, 4.6, 260, 1.2, WARM)) for y in (4.2, 8.6)]
    with k.on(2): [k.at(x, 1.5).__enter__() and (k.lathe('marble', [(.3, 0), (.28, .1), (.1, .2), (.1, .8), (.36, .95), (.36, 1.02), (.2, .95), (0, .93)], 24, H('d8d0c0')), k.T.pop()) for x in (-5.0,)]

def extend2(P, S, add):   # (seeds are given: a room stays as it is when others come before it)
    for i, (kind, fn, a, b) in enumerate((('living', haussmann, (1, 2), ()), ('living', victorian, (), (1, 2)), ('living', modern, (2, 3), (0, 1)), ('kitchen', homekitchen, (0, 1, 2), (3, 4, 5)), ('bedroom', homebed, (0, 1, 2), (3, 4, 5)), ('study', study, (0,), (1,)), ('dining', dining, (0,), (1,)), ('child', childroom, (0,), (1,)), ('stairs', stairwell, (0,), (1,)),
        ('desks', openplan, (1,), ()), ('desks', meeting, (0,), (1,)), ('desks', oldoffice, (0,), (1,)), ('desks', startup, (0,), (1,)), ('classroom', classroom, (), (1,)), ('library', library, (), (1,)), ('gym', gym, (0,), (1,)), ('museum', museum, (0,), (1,)), ('backkitchen', restkitchen, (0,), (1,)),
        ('lobby', lifts, (0, 1), (1,)), ('mall', gallery, (1,), ()), ('store', deptstore, (0,), (1,)), ('theatre', theatre, (), (1,)), ('hotel', hotel, (0,), (1,)), ('church', church, (0,), (1,)))): add(P, kind, fn, a, 230 + i); add(S, kind, fn, b, 330 + i)
