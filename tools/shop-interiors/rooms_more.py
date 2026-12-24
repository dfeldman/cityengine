# rooms_more.py -- the rooms that are not shops: flats, offices, a mall, a theatre, a school, a library. As in rooms.py: fn(k, v, paris), v = the layout; layer 0 the shell, k.on(1) what stands
# free, k.on(2) the window. Rooms for windows upstairs are 5 x 3.4 x 6 m (the pane looks into the middle of the glass, |x| < ~.75, from z = SILL up); HALLS are 12 x 8.5 x 15 m, behind tall ground floors.
from props_more import *
HALLS = {k: (12, 8.5, 15) for k in ('theatre', 'store', 'hotel', 'church', 'mhotel', 'tower', 'musehall')}   # kinds in the big box besides lobby and mall (render.py DIM)

def haussmann(k, v, paris):   # a Paris living room: v 0 cream and green, 1 dark blue, 2 pale and bare
    wall, sc, ac, cu, wood = [(H('e9e1cf'), FOREST, H('a8482c'), H('d9c9a8'), OAK), (H('3c5468'), H('c9a24a'), H('d8cfc0'), H('b8c0c4'), WALNUT), (H('ece9e2'), H('cfc4b2'), H('6a7f86'), H('e9e6de'), OAK)][v]
    trim = WHITE if v != 1 else wall * 1.15; shell(k, 'chevron' if v != 1 else 'herring', wood, ('paint', wall), ('satin', trim * .97), .95, WHITE, True, rose=True)
    with k.at(0, k.D):
        panelwall(k, -2.5, -.95, [(1.12, 2.95)], 1, trim); panelwall(k, .95, 2.5, [(1.12, 2.95)], 1, trim)
        fireplace(k, [H('d8d2c8'), WHITE, H('8a4a40')][v], 1.55, 1.08); mirror(k, 0, 1.22, 1.25, 1.55, True, True)
        with k.at(0, -.2, 1.08): candlestick(k, -.66, 0, 0); candlestick(k, .66, 0, 0, .22); k.box('marble', -.12, .12, -.06, .05, 0, .06, BLACK); k.lathe('brass', [(.09, .06), (.1, .16), (.06, .24), (0, .27)], 16, GILT); vase(k, .4, 0, 0, H('6a86a0'), .2); bookpile(k, -.38, 0, 0, 3, .8)
        for x in (-1.72, 1.72):
            with k.at(x, 0): case(k, 1.25, 2.72, .32, 7, trim, 'satin', [books, books, books, lambda *a: (pots if k.rnd() < .5 else books)(*a)], .5, trim * .8)
    with k.wall('L', 1.9): doubledoor(k, trim, 1.4, 2.45, True)
    with k.wall('L', 4.3): picture(k, 0, 1.25, .95, 1.2, [10, 2, 6][v], GILT, False); [picture(k, q, 1.35, .32, .42, None, GILT) for q in (-.85, .85)]
    with k.wall('R', -3.9): sideboard(k, 1.7, .82, .42, WALNUT); tablelamp(k, -.55, -.2, .82, H('2f5a6a'), 1.15, 18); vase(k, .5, -.2, .82, WHITE, .26, ac); bookpile(k, .05, -.2, .82, 4); picture(k, 0, 1.55, 1.15, .85, [8, 5, 11][v], GILT, False)
    with k.wall('R', -1.6): picture(k, 0, 1.3, .7, .95, [0, 14, 3][v], EBONY)
    with k.on(1):
        k.quad('carpet', (-1.75, 1.75, .012), (1.75, 1.75, .012), (1.75, 4.45, .012), (-1.75, 4.45, .012), (1, 1, 1), (0, 0, 1, 1)); k.box('fabric', -1.75, 1.75, 1.75, 4.45, .001, .011, H('5a1a18'))
        sofa(k, -1.5, 3.2, 90, 2.05, sc, 'velvet', (ac, H('d8c49a'), ac * .7)); armchair(k, 1.35, 2.55, -72, ac, .78, 'velvet'); armchair(k, 1.4, 3.95, -112, ac, .78, 'velvet')
        lowtable(k, .0, 3.15, 1.0, .62, .4, WHITE, 90, 'marble'); bookpile(k, -.12, 2.95, .4, 4, 1.1); vase(k, .08, 3.4, .4, H('3a5a4a'), .22, H('f0d8d8') if v != 1 else H('e0a02a'), 18); cup(k, .16, 2.92, .4); floorlamp(k, -1.95, 4.75, 1.62); plant(k, 2.0, 5.15, 0, 1.25, H('b5694a')); chandelier(k, 0, 3.1, 2.5, 8, .46, 75)
    with k.on(2):
        curtains(k, -.72, .55 if v != 2 else .8, cu, tie=0); sill(k); plant(k, .3, .17, SILL, .27, H('b5694a')); (cat(k, -.33, .19, SILL, H('2a2624'), 160) if v == 0 else vase(k, -.4, .17, SILL, WHITE, .2, H('d4263c')))
    k.light(0, 4.6, 3.1, 40, 1.2, WARM)
def victorian(k, v, paris):   # a San Francisco front room: v 0 sage and mustard, 1 terracotta, 2 white and plants
    wall, sc, ac, cu = [(H('8a9c84'), H('c8922e'), H('7a3b28'), H('e4dcc8')), (H('b8674a'), H('2f5a62'), H('d8b05a'), H('d8c8a8')), (H('e6e4dc'), H('5a6a78'), H('c86a4a'), H('c8d0c8'))][v]; dk = H('5a3420'); shell(k, 'planks', H('b07a48'), ('paint', wall), None, 1, WHITE, True, skirting=WHITEW, rose=True)
    for w, L in (('B', 5.0), ('L', 6.0), ('R', 6.0)):   # the picture rail, paler above
        with k.wall(w, 0 if w == 'B' else 3.0 if w == 'L' else -3.0): k.quad('paint', (-L / 2, -.004, 2.62), (L / 2, -.004, 2.62), (L / 2, -.004, 3.3), (-L / 2, -.004, 3.3), wall * .3 + WHITE * .65); k.box('satin', -L / 2, L / 2, -.045, 0, 2.58, 2.64, WHITEW); k.box('satin', -L / 2, L / 2, -.03, 0, .14, .22, WHITEW)
    with k.at(0, k.D):   # a tiled hearth under a carved overmantel, coloured lights beside it
        fireplace(k, dk, 1.6, 1.2, H('3a2a24'), True, mat='wood'); [k.box('gloss', s * .4 - .055 + 0, s * .4 + .055, -.235, -.22, .02 + i * .115, .125 + i * .115, H('2f6a5a') * k.rnd(.7, 1.3)) for s in (-1, 1) for i in range(7)]
        k.box('wood', -.85, .85, -.1, 0, 1.2, 2.45, dk); k.box('mirror', -.5, .5, -.115, -.1, 1.3, 2.05, H('e6ecea')); frame(k, -.54, .54, 1.26, 2.1, dk * .8, 'wood', .05, .03, -.1); k.box('wood', -.92, .92, -.26, 0, 2.18, 2.23, dk); k.box('wood', -.95, .95, -.2, 0, 2.45, 2.53, dk)
        for s in (-1, 1):
            with k.at(s * .72, -.17, 1.2): k.lathe('wood', [(.03, 0), (.045, .06), (.022, .14), (.035, .5), (.022, .86), (.045, .94), (.03, .98)], 14, dk)
            for q in range(3): vase(k, s * (.2 + .22 * q), -.14, 2.23, k.pick([H('2a5a9a'), H('b5694a'), WHITE]), k.rnd(.12, .2))
            with k.at(s * 1.72, 0, 1.5):   # stained glass
                frame(k, -.46, .46, 0, .92, WHITEW, w=.07, d=.05); [k.box('shade', -.38 + i * .19 + .006, -.38 + (i + 1) * .19 - .006, -.02, -.01, .08 + j * .19 + .006, .08 + (j + 1) * .19 - .006, k.pick([H('b8603a'), H('d8a848'), H('6a8a4a'), H('d8a848'), H('e8dcb8'), H('e8dcb8'), H('e8dcb8')]) * .28) for i in range(4) for j in range(4)]
            with k.at(s * 1.72, 0): shelves(k, 1.1, 1.3, .3, 3, WHITEW, 'satin', [books, books, books if s < 0 else rows_records], .12); (plant(k, .2, -.15, 1.3, .4) if s < 0 else tablelamp(k, .2, -.15, 1.3, H('b5694a'), .85)); bookpile(k, -.25, -.15, 1.3, 3)
        candlestick(k, -.6, -.25, 1.2, .2); candlestick(k, .6, -.25, 1.2, .2); clock(k, 0, 1.36 + 1.36, .15)
    with k.wall('L', 3.2): [picture(k, q, z, w, h, None, c) for q, z, w, h, c in ((-1.25, 1.45, .55, .7, EBONY), (-.55, 1.3, .7, .5, WALNUT), (-.55, 1.88, .5, .55, EBONY), (.2, 1.35, .62, .85, OAK), (.95, 1.5, .5, .65, EBONY))]
    with k.wall('R', -2.4): doubledoor(k, WHITEW, 1.5, 2.3, False)
    with k.wall('R', -4.6): sideboard(k, 1.5, .72, .42, WALNUT, .2, 2); k.box('wood', -.6, -.12, -.38, -.04, .72, .84, WALNUT); k.at(-.38, -.21, .84).__enter__(); k.cyl('gloss', .15, 0, .012, 26, BLACK); k.cyl('satin', .05, .012, .014, 18, ac); k.T.pop(); plant(k, .5, -.2, .72, .42, WHITE); picture(k, 0, 1.4, 1.1, .8, [2, 9, 13][v], OAK)
    with k.on(1):
        k.box('fabric', -1.7, 1.7, 1.7, 4.5, .001, .011, H('5a1a18')); k.quad('carpet', (-1.7, 1.7, .012), (1.7, 1.7, .012), (1.7, 4.5, .012), (-1.7, 4.5, .012), [(1, 1, 1), (.8, 1, 1.4), (1.1, 1.2, 1)][v], (0, 0, 1, 1))
        sofa(k, -1.45, 3.1, 90, 2.1, sc, 'velvet', (H('2f5a62'), ac, H('e0d6c0')), tuft=True); throw(k, -1.5, 3.9, .455, .7, .4, ac); armchair(k, 1.35, 3.6, -118, H('6a3a20'), .8); lowtable(k, .05, 3.0, .95, .95, .4, WALNUT, 0, 'wood', True); bookpile(k, -.12, 2.95, .4, 3); cup(k, .22, 2.85, .4, H('3a6a7a')); plant(k, .12, 3.2, .4, .2, WHITE)
        floorlamp(k, 1.95, 4.35, 1.6, 'glass'); plant(k, -2.0, 5.0, 0, 1.4, H('3b5a6a')); plant(k, 2.05, 1.5, 0, .9, H('b5694a'), 1); bike(k, 1.75, 1.15, 78, H('2a7a78'), 0) if v == 1 else None; pendant(k, 0, 3.0, 2.55, 'globe', 0, 60, WARM, 1.25)
    with k.on(2):
        curtains(k, -.6, .82, cu); sill(k); plant(k, -.38, .17, SILL, .26, H('3b5a6a'), 1); plant(k, .02, .17, SILL, .2, H('c9b79a')); (cat(k, .42, .19, SILL, H('c07a38'), 25, 1.0, H('ece0d0')) if v == 0 else plant(k, .45, .17, SILL, .3))
    k.light(0, 4.7, 3.1, 40, 1.2, WARM)
def rows_records(k, x0, x1, d, z, h):
    x = x0 + .02
    while x < x1 - .02: w = k.rnd(.004, .009); k.box('matte', x, x + w, -d + .01, -.02, z, z + min(h * .95, .3), k.pick(BOOKC)); x += w + .001

def monitor(k, x, y, z, rot=0, w=.56):   # its face to +y at rot 0
    with k.at(x, y, z, rot): k.box('satin', -.1, .1, -.08, .06, 0, .012, BLACK); k.box('satin', -.02, .02, -.035, -.02, 0, .3, BLACK); k.rbox('satin', -w / 2, w / 2, -.018, .0, .13, .46, .008, BLACK); k.quad('work', (w / 2 - .01, .002, .14), (-w / 2 + .01, .002, .14), (-w / 2 + .01, .002, .45), (w / 2 - .01, .002, .45), k.pick([(1, 1, 1), (.8, .85, .9), (.3, .36, .45)]), (0, 0, 1, 1))
def openplan(k, v, paris):   # v 0 grey and green, 1 white and orange
    ac = [H('3a7a5a'), H('d8702a')][v]; shell(k, 'fabric', [H('5c6266'), H('8a8478')][v], ('paint', H('e6e7e4')), cornice=False, ceil=H('f0f0ec'), skirting=H('4a4e52'), back=('matte', H('d8dcdc')))
    with k.at(0, k.D):   # the meeting room behind glass
        k.box('paint', -2.5, 2.5, -.02, 0, 0, 3.4, ac * .9); k.box('gloss', -.95, .95, -.05, -.02, 1.0, 2.1, WHITE); [k.tube('satin', [(-.8 + q * .3, -.055, 1.9 - .1 * (q % 3)), (-.65 + q * .3, -.055, 1.6), (-.6 + q * .3, -.055, 1.35 + .1 * (q % 2))], .007, 4, k.pick([BLACK, H('b03020'), H('2a4a9a')]), 1) for q in range(5)]; [k.box('matte', .3 + .13 * (i % 4), .4 + .13 * (i % 4), -.056, -.05, 1.75 - .13 * (i // 4), 1.85 - .13 * (i // 4), k.pick([H('f0d040'), H('f08a9a'), H('8ad0e0')])) for i in range(9)]
    with k.wall('L', 3.0): k.box('peg', -1.7, 1.7, -.03, 0, 1.1, 2.1, H('b89a72')); [k.box('matte', q - .1, q + .1, -.034, -.03, z, z + k.rnd(.18, .28), k.pick([WHITE, WHITE, CREAM, H('f0d040'), H('9ac8d8')])) for q in np.linspace(-1.5, 1.5, 11) for z in (1.15, 1.5, 1.8) if k.rnd() < .7]; k.box('satin', -2.0, 2.0, -.42, 0, 0, .8, WHITE); [k.box('satin', q - .47, q + .47, -.43, -.42, .04, .77, WHITE * .93) for q in (-1.5, -.5, .5, 1.5)]; [plant(k, q, -.2, .8, k.rnd(.3, .5), WHITE, i % 2) for i, q in enumerate((-1.7, -.1, 1.6))]; [k.box('satin', q, q + .07, -.32, -.05, .8, 1.1, k.pick([ac, BLACK, WHITE, H('5a6a7a')])) for q in (*np.arange(-1.3, -.5, .08), *np.arange(.4, 1.1, .08))]
    with k.wall('R', -4.4): shelves(k, 2.2, 1.9, .36, 5, WHITEW, 'satin', [lambda k, x0, x1, d, z, h: [k.box('satin', q, q + .068, -d + .04, -.03, z, z + .3, k.pick([ac, H('3a4450'), WHITE, H('b8bcc0')])) for q in np.arange(x0 + .02, x1 - .08, .075) if k.rnd() < .85], packs, books])
    with k.wall('R', -2.0): clock(k, 0, 2.3, .2); picture(k, 0, 1.1, 1.0, .75, 5, WHITE)
    with k.on(1):
        for s in (-1.25, 1.25):   # two islands, faces across a felt screen
            for j, y in enumerate((1.55, 3.05)):
                k.box('wood', s - .78, s + .78, y - .72, y + .72, .7, .73, [WHITEW, OAK][v]); [k.box('satin', s + a * .72 - .025, s + a * .72 + .025, y + b * .62 - .025, y + b * .62 + .025, 0, .7, [IRON, WHITE][v]) for a in (-1, 1) for b in (-1, 1)]; k.rbox('fabric', s - .02, s + .02, y - .7, y + .7, .74, 1.12, .012, ac)
                for f in (-1, 1): monitor(k, s + f * .22, y + k.rnd(-.12, .12), .73, -90 * f); k.box('satin', s + f * .55 - .07, s + f * .55 + .07, y - .21, y + .21, .73, .745, H('d8dadc')); k.box('matte', s + f * .5 - .1, s + f * .5 + .1, y + .38, y + .62, .73, .73 + k.rnd(.005, .04), WHITE); (cup if k.rnd() < .6 else lambda *a: plant(*a, .13))(k, s + f * .3, y - .52, .73); swivel(k, s + f * 1.02, y + k.rnd(-.12, .12), 90 * f + k.rnd(-25, 25), k.pick([BLACK, H('3a4450'), ac]))
        k.quad('glass', (-2.5, 4.35, 0), (-.5, 4.35, 0), (-.5, 4.35, 2.6), (-2.5, 4.35, 2.6)); k.quad('glass', (.5, 4.35, 0), (2.5, 4.35, 0), (2.5, 4.35, 2.6), (.5, 4.35, 2.6)); [k.box('satin', x - .025, x + .025, 4.32, 4.38, 0, 2.6, BLACK) for x in (-2.47, -1.5, -.5, .5, 1.5, 2.47)]; k.box('satin', -2.5, 2.5, 4.32, 4.38, 2.6, 2.68, BLACK); bigtable(k, 0, 5.1, 1.9, .8, .74, OAK, 0, IRON); [chair(k, x, y, r, 'shell', WHITE) for x, y, r in ((-.55, 4.6, 180), (.55, 4.6, 180), (-.55, 5.55, 0), (.55, 5.55, 0))]; [pendant(k, x, 5.1, 2.2, 'dome', ac, 24, NEUT, .8) for x in (-.5, .5)]; tree(k, 2.0, 5.4, 1.5, .8, WHITE)
        [k.rbox('fabric', x - .5, x + .5, y - .02, y + .02, 2.75, 3.15, .015, ac * .8) for x, y in ((-1.25, 2.3), (1.25, 2.3))]
    panels(k, 3, 4, 30, NEUT)
    with k.on(2): sill(k, H('d8dad8'), .3); (venetian(k, -2.4, 2.4, 2.05, 3.1, H('d0d4d4')) if v == 0 else roller(k, -2.4, 2.4, 2.3, H('d8d4c8'))); plant(k, -.5, .17, SILL, .3, WHITE, 1); [k.box('satin', .35 + i * .075, .418 + i * .075, .06, .3, SILL, SILL + .3, k.pick([ac, BLACK, WHITE, H('5a6a7a')])) for i in range(5)]

def shopbay(k, w, h, kind, c):   # a lit shop, open to the gallery: its front at y = 0, 1.3 m deep behind it
    d = 1.3; b = k.pick([H('e8e2d6'), H('d0c4b0'), H('3a3e44'), H('c8d0cc'), H('d8b8a8')]); k.quad('planks', (-w / 2, 0, .02), (w / 2, 0, .02), (w / 2, d, .02), (-w / 2, d, .02), OAK); k.quad('paint', (-w / 2, d, 0), (w / 2, d, 0), (w / 2, d, h), (-w / 2, d, h), b); k.quad('paint', (-w / 2, 0, 0), (-w / 2, d, 0), (-w / 2, d, h), (-w / 2, 0, h), b); k.quad('paint', (w / 2, d, 0), (w / 2, 0, 0), (w / 2, 0, h), (w / 2, d, h), b); k.quad('paint', (-w / 2, d, h), (w / 2, d, h), (w / 2, 0, h), (-w / 2, 0, h), WHITE)
    with k.at(0, d):
        if kind == 0:
            for z in (1.05, 2.1): k.tube('steel', [(-w / 2 + .1, -.3, z), (w / 2 - .1, -.3, z)], .012, 6, STEEL); [garment(k, x, -.3, z, k.pick(SOFT), int(k.r.integers(2)), 90 + k.rnd(-8, 8)) for x in np.arange(-w / 2 + .2, w / 2 - .15, .085) if k.rnd() < .85]
        else:
            with k.at(0, 0): shelves(k, w - .1, h - .35, .34, 6, [OAK, WHITEW, WALNUT][kind % 3], fill=[[shoes], [bags, folded], [books, giftpots], [cosm]][kind - 1], lit=True)
    if kind == 0: [mannequin(k, x, .45, k.pick(SOFT), None, k.rnd(-20, 20)) for x in (-w * .28, w * .28)]
    else: k.at(0, .55).__enter__(); vitrine(k, w * .5, .95, .5, [bags, giftpots, cosm][kind % 3], .4, WHITE, 'satin'); k.T.pop()
    [_bayspot(k, x, .5, h) for x in np.linspace(-w * .35, w * .35, 3)]; k.light(0, .55, h - .06, 90, w * .7, NEUT, None, .5)
    k.quad('glass', (-w / 2, 0, 0), (-w * .16, 0, 0), (-w * .16, 0, h), (-w / 2, 0, h)); k.quad('glass', (w * .16, 0, 0), (w / 2, 0, 0), (w / 2, 0, h), (w * .16, 0, h)); [k.box('satin', x - .025, x + .025, -.03, .03, 0, h, IRON) for x in (-w / 2, -w * .16, w * .16, w / 2)]
    k.box('gloss', -w / 2 - .02, w / 2 + .02, -.08, .02, h, h + .55, c)
    with k.at(0, -.04, 0): neon(k, 0, h + .28, .9, .2, WHITE * .8, int(k.r.integers(3)))
def _bayspot(k, x, y, h): k.box('lamp', x - .05, x + .05, y - .05, y + .05, h - .012, h - .004, NEUT)
def giftpots(k, x0, x1, d, z, h): (pots if k.rnd() < .6 else packs)(k, x0, x1, d, z, h)
def cosm(k, x0, x1, d, z, h): bottles(k, x0, x1, d, z, h, 'spirit', .1)
def escalator(k, x, y0, y1, z1, w=1.1, side=STEEL):
    L = math.hypot(y1 - y0, z1); n = int((y1 - y0) / .38); s = z1 / (y1 - y0)
    for i in range(n): y = y0 + (y1 - y0) * i / n; k.box('zinc', x - w / 2 + .1, x + w / 2 - .1, y, y + .4, max(0, z1 * i / n - .1), z1 * (i + 1) / n, H('5a5e62')); k.box('satin', x - w / 2 + .1, x + w / 2 - .1, y, y + .025, z1 * (i + 1) / n - .01, z1 * (i + 1) / n + .003, H('d8b020'))
    for q in (x - w / 2, x + w / 2):
        k.sheet('steel', lambda u, v: (q, y0 - .5 + (y1 - y0 + .5) * u, np.maximum(0, (u * (y1 - y0 + .5) - .5) * s) + .32 - .62 * v * np.clip(u * 9, .5, 1)), 24, 2, side, False); k.sheet('steel', lambda u, v: (q + .1 * (1 if q < x else -1), y0 - .5 + (y1 - y0 + .5) * u, np.maximum(0, (u * (y1 - y0 + .5) - .5) * s) + .32 - .3 * v), 24, 2, side, False)
        k.sheet('steel', lambda u, v: (q + .1 * v * (1 if q < x else -1), y0 - .5 + (y1 - y0 + .5) * u, np.maximum(0, (u * (y1 - y0 + .5) - .5) * s) + .325), 24, 2, side, False); m = q + .05 * (1 if q < x else -1)
        k.sheet('glass', lambda u, v: (m, y0 - .5 + (y1 - y0 + .5) * u, np.maximum(0, (u * (y1 - y0 + .5) - .5) * s) + .33 + .65 * v), 24, 2); k.tube('satin', [(m, y0 - .5, .35), (m, y0 - .62, .7), (m, y0 - .5, 1.0), (m, y0 + .1, 1.02), (m, y1, z1 + 1.0), (m, y1 + .5, z1 + 1.0)], .045, 8, BLACK, 2)
def gallery(k, v, paris):   # a mall on two floors under a glass roof
    W, HH, D = k.W, k.H, k.D; F = 4.15; T = .4; G = 1.75   # the upper floor, its thickness, the gangway's depth
    k.quad('terrazzo', (-7.5, -1.2, 0), (7.5, -1.2, 0), (7.5, D + 1.5, 0), (-7.5, D + 1.5, 0), H('ddd6ca')); [k.quad('terrazzo', (x - .16, 0, .004), (x + .16, 0, .004), (x + .16, D, .004), (x - .16, D, .004), H('5a5048')) for x in (-3.9, 3.9)]; [k.quad('terrazzo', (-3.7, y, .004), (3.7, y, .004), (3.7, y + .22, .004), (-3.7, y + .22, .004), H('9a6a48')) for y in (2, 5, 8, 11)]
    k.quad('paint', (-7.5, D, HH), (-3.6, D, HH), (-3.6, 0, HH), (-7.5, 0, HH), WHITE); k.quad('paint', (3.6, D, HH), (7.5, D, HH), (7.5, 0, HH), (3.6, 0, HH), WHITE); k.quad('shade', (-3.6, D, HH - .02), (3.6, D, HH - .02), (3.6, 0, HH - .02), (-3.6, 0, HH - .02), COOL * .42)
    [k.box('satin', x - .05, x + .05, 0, D, HH - .28, HH - .02, WHITE) for x in np.linspace(-3.6, 3.6, 7)]; [k.box('satin', -3.7, 3.7, y - .04, y + .04, HH - .2, HH - .02, WHITE) for y in np.linspace(.5, D - .5, 11)]; k.light(0, D * .5, HH - .4, 1500, 6.5, NEUT, None, 13)
    kinds = [0, 2, 3, 1, 4, 0, 2, 1]; i = v * 3
    for w, L, n in (('L', D, 4), ('R', D, 4), ('B', W, 3)):
        with k.wall(w, 0 if w == 'B' else D / 2 if w == 'L' else -D / 2):
            q = L / n
            for z in (0, F + T):
                for j in range(n):
                    with k.at((j + .5 - n / 2) * q, 0, z): shopbay(k, q - .75, 3.0, kinds[i % 8], k.pick([H('2a2d30'), WHITE, H('8a2a24'), H('24485a'), H('c8a45a'), H('3a5a44'), H('d8d2c6')])); i += 1
                for j in range(n + 1): u = (j - n / 2) * q; k.box('marble', u - .37, u + .37, -.12, .05, z, z + 3.55, H('d8d0c2')); k.box('shade', u - .04, u + .04, -.16, -.12, z + 1.7, z + 2.5, WARM * .7)
                k.box('paint', -L / 2, L / 2, -.02, 1.3, z + 3.5, z + F, WHITE)
            k.box('gloss', -L / 2, L / 2, -G, 0, F, F + T, WHITE); k.box('shade', -L / 2, L / 2, -G - .015, -G, F + .08, F + .13, WARM * .8); a = L / 2 - (G if w != 'B' else 0); balustrade(k, -L / 2 if w != 'R' else -a, a if w == 'L' else L / 2, -G + .05, F + T, 1.05); [_down(k, u, -G / 2, F) for u in np.linspace(-L / 2 + 1, L / 2 - 1, n * 2)]
    with k.on(1):
        escalator(k, -.65, 6.2, 13.15, F + T); escalator(k, .65, 6.2, 13.15, F + T)
        for x, y in ((-2.7, 3.6), (2.7, 3.6), (2.8, 8.4)): k.box('marble', x - .62, x + .62, y - .62, y + .62, 0, .45, H('e4ded2')); k.box('wood', x - .72, x + .72, y - .72, y + .72, .43, .5, OAK); tree(k, x, y, 2.7, 1.5, WHITE)
        k.at(-2.75, 8.6).__enter__(); [k.at(0, 0, 0, r).__enter__() and (vitrine(k, 1.7, 1.15, .75, cosm if r else bags, .45, WALNUT), k.T.pop()) for r in (0, 180)]; [k.box('wood', a * .85 - .04, a * .85 + .04, b * .7 - .04, b * .7 + .04, 0, 2.5, WALNUT) for a in (-1, 1) for b in (-1, 1)]; k.box('gloss', -.95, .95, -.8, .8, 2.5, 2.75, H('24485a')); k.T.pop(); benches(k, 0, 3.4, 2.0); benches(k, 0, 4.6, 2.0)
        [k.quad('fabric', (x - .45, y, 5.6), (x + .45, y, 5.6), (x + .45, y, 7.9), (x - .45, y, 7.9), c) or k.quad('poster', (x - .4, y - .01, 6.0), (x + .4, y - .01, 6.0), (x + .4, y - .01, 7.3), (x - .4, y - .01, 7.3), (1, 1, 1), (.0 + .25 * i, .78, .25 + .25 * i, .99)) for i, (x, y, c) in enumerate(((-2.4, 6.2, H('b8352a')), (2.4, 6.2, H('d8a030')), (0, 10, H('2a6a7a'))))]
    with k.on(2): [plant(k, x, .8, 0, 1.7, WHITE, 1) for x in (-4.9, 4.9)]
def _down(k, x, y, z, w=30, col=WARM): k.box('lamp', x - .07, x + .07, y - .07, y + .07, z - .012, z - .002, np.array(col) * .8); k.light(x, y, z - .05, w, .15, col)

def theatre(k, v, paris):   # a playhouse's foyer: stairs, gilt, red carpet
    W, HH, D = k.W, k.H, k.D; wall, car = [(H('e6d8bc'), H('a01c1e')), (H('5a1a1c'), H('2a3a5a'))][v]; F, G = 4.2, 1.9; shell(k, 'damask', car, ('paint', wall), None, 1, H('efe4cc'), False)
    [k.quad('marble', (a, -1.2, .003), (b, -1.2, .003), (b, D, .003), (a, D, .003), H('d8cdb8')) for a, b in ((-6, -4.2), (4.2, 6))]
    for x in np.linspace(-6, 6, 6): k.box('satin', x - .12, x + .12, 0, D, HH - .28, HH, PLASTER); k.box('brass', x - .125, x + .125, 0, D, HH - .285, HH - .26, GILT)
    for y in np.linspace(0, D, 7): k.box('satin', -6, 6, y - .12, y + .12, HH - .28, HH, PLASTER); k.box('brass', -6, 6, y - .125, y + .125, HH - .285, HH - .26, GILT)
    for w, L in (('B', W), ('L', D), ('R', D)):
        with k.wall(w, 0 if w == 'B' else D / 2 if w == 'L' else -D / 2):
            for d, a, b in ((.34, HH - .4, HH - .28), (.22, HH - .62, HH - .4), (.12, HH - .95, HH - .62)): k.box('satin', -L / 2, L / 2, -d, 0, a, b, PLASTER)
            k.box('brass', -L / 2, L / 2, -.24, 0, HH - .64, HH - .6, GILT); k.box('marble', -L / 2, L / 2, -.05, 0, 0, .9, H('6a2a22')); k.box('marble', -L / 2, L / 2, -.08, 0, .9, .98, H('d8cdb8')); n = 5 if L > 12 else 3
            for i in range(n):
                u = (i + .5 - n / 2) * L / n
                for z0, z1 in ((1.15, F - .25), (F + .75, HH - 1.1)): frame(k, u - L / n * .38, u + L / n * .38, z0, z1, GILT, 'brass', .05, .035); frame(k, u - L / n * .38 + .1, u + L / n * .38 - .1, z0 + .1, z1 - .1, GILT, 'brass', .018, .02)
            for i in range(n + 1): u = (i - n / 2) * L / n; k.box('marble', u - .2, u + .2, -.14, 0, .98, HH - .95, H('c89a78')); k.box('brass', u - .26, u + .26, -.2, 0, HH - 1.3, HH - .95, GILT); k.box('brass', u - .24, u + .24, -.17, 0, .98, 1.12, GILT)
    with k.at(0, D):   # the great stair, up to three doors
        n = 19; y0, hs = -6.6, F / 19
        for i in range(n): y = y0 + i * .28; k.box('marble', -1.95, 1.95, y, -.0, i * hs, (i + 1) * hs, H('e8e0d0')); k.box('damask', -1.4, 1.4, y - .012, y + .29, i * hs + .01, (i + 1) * hs + .012, car); k.tube('brass', [(-1.4, y + .27, (i + 1) * hs + .02), (1.4, y + .27, (i + 1) * hs + .02)], .012, 6, BRASS)
        for s in (-1, 1):
            for i in range(n):
                with k.at(s * 1.8, y0 + (i + .5) * .28, (i + 1) * hs): k.lathe('satin', [(.05, 0), (.05, .06), (.022, .1), (.058, .3), (.03, .48), (.022, .66), (.05, .74), (.05, .82)], 10, PLASTER)
            k.sheet('marble', lambda u, w: (s * 1.8 + (w * 4 % 2 - 1) * 0 + .1 * np.where((w < .3) | (w > .9), -1, 1), y0 - .05 + (n * .28 + .1) * u, hs + .82 + (F - hs) * u + .1 * ((w > .2) & (w < .7))), 2, 5, WHITE, False)
            with k.at(s * 1.8, y0 - .2): k.box('marble', -.24, .24, -.24, .24, 0, 1.2, H('d8cdb8')); k.lathe('brass', [(.1, 1.2), (.05, 1.3), (.07, 1.6), (.035, 1.9), (.06, 2.2), (.02, 2.3)], 14, GILT); [k.ball('shade', .17 * math.cos(a), .17 * math.sin(a), 2.42, .1, col=WARM * 1.3, seg=12) for a in np.arange(5) / 5 * TAU]; k.ball('shade', 0, 0, 2.6, .12, col=WARM * 1.3, seg=12); k.light(0, 0, 2.2, 70, .4, WARM); k.light(0, 0, 2.8, 40, .4, WARM, (0, 0, 99))
        k.box('marble', -6, 6, -1.35, 0, F - .3, F, H('e8e0d0')); [k.at(x, 0, F).__enter__() and (doubledoor(k, H('6a2a1c'), 1.7, 2.6, False), k.box('brass', -1.0, 1.0, -.12, 0, 2.75, 2.85, GILT), k.T.pop()) for x in (-3.1, 0, 3.1)]
    for s, w in ((-1, 'L'), (1, 'R')):   # the balconies on their columns
        a, b = sorted((s * 6, s * (6 - G))); k.box('satin', a, b, 0, D, F - .35, F, PLASTER); q = s * (6 - G); k.box('satin', q - .06, q + .06, .03, D, F - .42, F + .05, PLASTER); k.box('brass', q - .075, q + .075, .06, D, F - .1, F - .05, GILT)
        with k.at(q, D / 2 - .7, 0, 90): balustrade(k, -D / 2 + .7, D / 2 - .7, 0, F, .95, 'stone', GILT)
        for y in (1.6, 5.2, 8.8, 12.4):
            with k.at(q, y): k.box('marble', -.3, .3, -.3, .3, 0, .25, H('d8cdb8')); k.lathe('marble', [(.26, .25), (.27, .33), (.21, .42), (.19, F - 1.0)], 24, H('b8705a')); k.lathe('brass', [(.2, F - 1.0), (.23, F - .95), (.21, F - .85), (.25, F - .7), (.34, F - .5), (.34, F - .42)], 24, GILT, True, 8, .06)
            _down(k, s * 5.05, y + 1.8, F - .35, 60)
    with k.wall('L', 6.8):   # the ticket windows
        k.box('wood', -2.0, 2.0, -1.0, 0, 0, 1.08, H('5a2c18')); k.box('marble', -2.06, 2.06, -1.1, 0, 1.08, 1.13, H('3a2a24')); k.box('wood', -2.0, 2.0, -1.0, 0, 2.55, 3.05, H('5a2c18')); k.box('brass', -2.05, 2.05, -1.08, 0, 2.52, 2.57, GILT); k.box('brass', -2.05, 2.05, -1.08, 0, 3.03, 3.1, GILT); [k.box('wood', x - .08, x + .08, -1.0, -.9, 1.1, 2.6, H('5a2c18')) for x in (-1.92, -.65, .65, 1.92)]
        for x in (-1.28, 0, 1.28): k.box('shade', x - .54, x + .54, -.1, -.06, 1.14, 2.52, WARM * .3); k.quad('glass', (x - .55, -.95, 1.35), (x + .55, -.95, 1.35), (x + .55, -.95, 2.5), (x - .55, -.95, 2.5)); [k.tube('brass', [(x + e, -.97, 1.35), (x + e, -.97, 2.5)], .009, 6, BRASS) for e in np.linspace(-.45, .45, 7)]; k.box('neon', x - .28, x + .28, -1.02, -1.0, 2.68, 2.92, WARM * .5); k.light(x, -.5, 2.45, 26, .2, WARM); [k.box('wood', x - .5 + i * (1.0 / 3) + .03, x - .5 + (i + 1) / 3 - .03, -1.012, -1.0, .2, .95, H('74391f')) for i in range(3)]
    with k.wall('R', -6.8):   # bills in lit cases
        for i, x in enumerate((-3.4, -1.7, 0, 1.7, 3.4)): k.box('brass', x - .56, x + .56, -.1, 0, 1.12, 2.78, GILT); quadw(k, 'poster', x, 1.2, .98, 1.5, cellof((i * 3 + v) % 16, 4), -.105); k.box('shade', x - .5, x + .5, -.16, -.11, 2.74, 2.78, WARM); k.light(x, -.3, 2.8, 16, .4, WARM)
    with k.on(1):
        crystal(k, 0, 5.6, 5.5, 1.25, 900); stanchion(k, [(-2.6, 3.4), (-2.6, 5.2), (-2.6, 7.0)], car); stanchion(k, [(2.6, 3.4), (2.6, 5.2), (2.6, 7.0)], car)
        with k.at(0, 3.6): k.lathe('velvet', [(0, .0), (.95, .0), (1.0, .38), (.9, .46), (.4, .47), (.36, .95), (.26, 1.0), (0, 1.0)], 32, car * 1.1, True, 12, .015); k.lathe('gloss', [(0, 1.0), (.12, 1.0), (.2, 1.3), (.14, 1.42)], 20, GILT); leafy(k, 0, 0, 1.4, .8, 40)
    with k.on(2): [tree(k, x, .9, 1.7, .8, GILT, H('3a6a34')) for x in (-3.0, 3.0)]
    k.light(0, 11, HH - .5, 260, 2, WARM)

def lifts(k, v, paris):   # an office block's lobby: v 0 pale stone and planting, 1 dark wood
    W, HH, D = k.W, k.H, k.D; st, dk = [(H('ddd8ce'), H('24352e')), (H('8a8078'), H('2a2622'))][v]; shell(k, 'marble', [H('d4cfc4'), H('6a645c')][v], ('stone', st), cornice=False, ceil=H('ecebe6'), skirting=None)
    for w, L in (('L', D), ('R', D)):   # stone slabs, joints, a line of light at the ceiling
        with k.wall(w, D / 2 if w == 'L' else -D / 2): [k.box('matte', u - .006, u + .006, -.004, 0, 0, HH, st * .35) for u in np.arange(-6, 7.5, 1.5)]; [k.box('matte', -L / 2, L / 2, -.004, 0, z - .006, z + .006, st * .35) for z in (2.1, 4.2, 6.3)]; k.box('shade', -L / 2, L / 2, -.06, -.03, HH - .2, HH - .14, WARM * .8)
    with k.wall('L', 6.2):   # a wall of plants
        k.box('matte', -3.2, 3.2, -.12, 0, .5, 6.6, H('1c2a1a')); frame(k, -3.3, 3.3, .4, 6.7, BLACK, 'satin', .1, .2)
        for i in range(330): x, z = k.rnd(-3.05, 3.05), k.rnd(.6, 6.5); leafy(k, x, -.12, z, k.rnd(.22, .42), 5, [H('3f7a30'), H('5f9a3a'), H('2c5a34'), H('8aa84a')][int((fz(x, z)) * 4) % 4], i % 2)
        [k.light(q, -1.2, 7.4, 90, .5, NEUT, None) for q in (-2, 0, 2)]
    with k.wall('R', -6.5): (k.at(0, 0, 1.7).__enter__(), k.box('satin', -2.1, 2.1, -.06, 0, 0, 2.9, BLACK), quadw(k, 'art', 0, .05, 4.1, 2.8, cellof(10, 4), -.065), k.T.pop()); [k.light(q, -1.3, 6.2, 60, .4, NEUT) for q in (-1.4, 1.4)]
    with k.at(0, D):   # three lifts in dark stone, timber slats over them
        k.box('marble', -6, 6, -.06, 0, 0, 3.5, dk); k.box('steel', -6, 6, -.09, 0, 3.48, 3.54, BRASS)
        for i in range(60): x = -5.95 + i * .2; k.box('wood', x, x + .11, -.14, -.02, 3.56, HH, [OAK, WALNUT][v])
        for x in (-3.4, 0, 3.4): k.at(x, -.06).__enter__(); liftdoor(k, 1.5, 2.55, STEEL, BRASS if v else STEEL, WARM); _down(k, 0, -.7, 8.4, 60, NEUT); k.T.pop()
        [k.box('shade', x - .035, x + .035, -.12, -.06, .3, 3.2, WARM * 1.0) for x in (-5.4, -1.7, 1.7, 5.4)]
    with k.on(1):
        with k.at(0, 9.4):   # reception
            k.box('marble', -2.4, 2.4, -1.05, -.85, 0, 1.14, dk); k.box('marble', -2.5, 2.5, -1.12, -.55, 1.14, 1.2, WHITE); k.box('shade', -2.38, 2.38, -1.07, -1.05, .04, .08, WARM); k.box('wood', -2.4, 2.4, -.6, 0, .72, .76, WALNUT); [k.box('brass', x - .01, x + .01, -1.056, -1.05, .12, 1.1, BRASS) for x in np.linspace(-2.2, 2.2, 23)]; [k.box('satin', -2.4 + a, -2.25 + a, -1.05, 0, 0, 1.14, dk) for a in (0, 4.65)]; [till(k, x, -.35, .76) for x in (-1.1, .7)]; [swivel(k, x, .4, 0, BLACK) for x in (-1.1, .7)]; vase(k, 1.8, -.8, 1.2, WHITE, .4, H('f4efe2'), 26)
        for s in (-1, 1):   # gates by the desk
            for q in (3.1, 4.0, 4.9): k.rbox('gloss', s * q - .1, s * q + .1, 8.6, 9.8, 0, 1.0, .05, H('3a3e42')); k.box('steel', s * q - .11, s * q + .11, 8.58, 9.82, 1.0, 1.03, STEEL); k.box('neon', s * q - .03, s * q + .03, 8.65, 8.85, 1.03, 1.035, H('3ac060') * .6); k.quad('glass', (s * q + .1, 9.2, .3), (s * q + .45, 9.2, .3), (s * q + .45, 9.2, 1.1), (s * q + .1, 9.2, 1.1)) if q < 4.5 else None
        for s, c in ((-1, H('b8693a')), (1, H('5a6a72'))):
            k.box('fabric', s * 3.4 - 1.7, s * 3.4 + 1.7, 3.3, 6.5, .001, .015, H('8a8a80')); sofa(k, s * 4.7, 4.9, -90 * s, 2.3, c, 'fabric'); [armchair(k, s * 2.4, y, 90 * s, H('d8cfc0'), .8, 'fabric') for y in (4.2, 5.6)]; lowtable(k, s * 3.5, 4.9, 1.1, 1.1, .36, WHITE, 0, 'marble', True); bookpile(k, s * 3.5, 4.8, .36, 3); tree(k, s * 4.8, 7.4, 2.6, 1.3, dk)
        ringlamp(k, -.6, 5.2, 6.1, 1.7, 420); ringlamp(k, .8, 6.6, 5.2, 1.15, 300); ringlamp(k, -.3, 7.6, 6.7, .8, 220)
    spots(k, 4, 5, 70)
    with k.on(2): [tree(k, x, 1.1, 1.9, 1.0, WHITE) for x in (-5.0, 5.0)]
def fz(x, z): return .5 + .25 * math.sin(x * 1.7 + math.sin(z * 1.1) * 1.5) + .24 * math.sin(z * 1.9 + x)

def classroom(k, v, paris):   # v 0 a Paris primary school, 1 a San Francisco one
    low, up, wd = [(H('7fa08e'), H('efe8d2'), H('d0a468')), (H('d8a03a'), H('eef0ea'), H('d8b88a'))][v]; shell(k, ['herring', 'gloss'][v], [H('b98a58'), H('b8bcb4')][v], ('paint', up), None, 1, WHITE, v == 0, skirting=H('5a4632') if v == 0 else H('5a6a72'))
    for w, L in (('B', 5.0), ('L', 6.0), ('R', 6.0)):
        with k.wall(w, 0 if w == 'B' else 3 if w == 'L' else -3): k.box('gloss', -L / 2, L / 2, -.008, 0, .14, 1.15, low); k.box('satin', -L / 2, L / 2, -.014, 0, 1.15, 1.19, low * .6)
    with k.at(0, k.D):
        k.box('wood', -1.42, 1.02, -.04, 0, .92, 2.2, wd * .8); quadw(k, 'chalk', -.2, .98, 2.3, 1.16, y=-.045); k.box('wood', -1.42, 1.02, -.12, 0, .88, .92, wd * .8); [k.box('matte', x, x + .07, -.09, -.075, .92, .935, c) for x, c in ((-.9, WHITE), (-.7, H('f0d060')), (-.4, H('f09a9a')), (.3, WHITE))]; k.box('fabric', .55, .75, -.1, -.05, .92, .97, H('5a4a3a'))
        k.box('wood', 1.2, 2.35, -.03, 0, 2.28, 2.32, BLACK); quadw(k, 'map', 1.78, 1.38, 1.12, .9, y=-.03); [k.box('matte', -2.3 + i * .178, -2.14 + i * .178, -.012, 0, 2.4, 2.62, BRIGHT[i % 12] * .5 + WHITE * .5) or _glyph(k, -2.22 + i * .178, 2.51, i) for i in range(26)]; clock(k, -1.95, 1.95, .19); k.box('satin', -2.3, -1.6, -.03, 0, 1.25, 1.65, H('b89a72')); [k.box('matte', -2.25 + .16 * i, -2.13 + .16 * i, -.035, -.03, 1.32, 1.56, k.pick([WHITE, H('f0d060'), H('9ac8d8')])) for i in range(4)]
    with k.wall('L', 3.1):   # drawings on a line, books under them
        for r_, z in ((0, 2.02), (1, 1.5)): k.tube('satin', [(q, -.03, z + .33 - .03 * math.sin((q + 2.3) / 4.6 * math.pi)) for q in np.linspace(-2.3, 2.3, 12)], .003, 4, CREAM); [(k.at(q, -.03, z - .02, 0, 1, 0, k.rnd(-3, 3)).__enter__(), quadw(k, 'kid', 0, 0, .4, .31, cellof(int(k.r.integers(16)), 4), -.006), k.box('wood', -.01, .01, -.02, 0, .28, .34, PINE), k.T.pop()) for q in np.linspace(-2.05, 2.05, 9)]
        shelves(k, 3.8, .95, .36, 2, wd, fill=[lambda *a: books(*a, face=.3), toybins], z0=.08); [plant(k, q, -.18, .95, .3, WHITE) for q in (-1.6, 1.5)]; globe(k, .2, -.18, .95, .13); jars(k, -1.1, -.4, .3, .95, .2, [H('c8362b'), H('2a5a9a'), H('e0a02a')])
    with k.wall('R', -2.5): k.box('wood', -1.6, 1.6, -.03, 0, 1.3, 1.42, wd); [k.tube('steel', [(q, -.03, 1.37), (q, -.1, 1.35), (q, -.1, 1.39)], .006, 5, STEEL) or (k.rnd() < .75 and garment(k, q, -.12, 1.36, k.pick(BRIGHT), 0, 90 + k.rnd(-20, 20), s=.72)) for q in np.linspace(-1.45, 1.45, 12)]; [(k.at(q, -.012, 1.62).__enter__(), quadw(k, 'kid', 0, 0, .62, .48, cellof(5 + 3 * i, 4), -.01), k.T.pop()) for i, q in enumerate((-1.1, -.35, .4, 1.15))]
    with k.wall('R', -5.0): door(k, H('8a5a34') if v == 0 else H('3a6a8a'), .85, 2.15, True)
    with k.on(1):
        for i, y in enumerate((1.3, 2.4, 3.5)):
            for s in (-1.3, .0, 1.3): schooldesk(k, s, y, 1.12, wd, [H('3a5a6a'), H('c8482a')][v]); [schoolchair(k, s + e * .28 + k.rnd(-.04, .04), y - .42 - k.rnd(0, .08), 180 + k.rnd(-12, 12), wd, [H('3a5a6a'), H('c8482a')][v]) for e in (-1, 1)]
        with k.at(1.35, 4.85): k.box('wood', -.65, .65, -.32, .32, .72, .76, H('8a5a34')); k.box('wood', -.62, -.1, -.3, .3, .1, .72, H('8a5a34') * .9); k.box('wood', .58, .62, -.3, .3, 0, .72, H('8a5a34')); k.box('wood', -.62, .62, -.3, -.28, .3, .72, H('8a5a34')); bookpile(k, -.4, 0, .76, 4); k.ball('gloss', .1, -.1, .8, .042, col=H('c8301f')); k.box('matte', .2, .45, -.15, .15, .76, .79, WHITE)
        chair(k, 1.35, 5.35, 0, 'slat', H('8a5a34'))
        for i, (x, y) in enumerate(((-.75, 2.0), (0, 2.6), (.75, 2.2), (-.5, 3.8), (.6, 4.2))): k.tube('matte', [(x, y, 3.4), (x, y, 2.86)], .002, 3, BLACK); k.box('matte', x - .1, x + .1, y - .002, y + .002, 2.68, 2.86, BRIGHT[i * 2 % 12])
    for x in (-1.3, 1.3): [pendant(k, x, y, 2.75, 'globe', 0, 45, NEUT, 1.1) for y in (1.5, 3.7)] if v == 0 else None
    tubes(k, (-1.2, 1.2), 60, NEUT) if v else None
    with k.on(2):
        sill(k, WHITE); roller(k, -2.4, 2.4, 2.45, H('e8d8a8') if v == 0 else H('9ab8c8'))
        for i in range(11):   # paper shapes stuck on the pane
            x, z = -1.3 + i * .26, 1.72 + .28 * math.sin(i * 2.3); n = [5, 8, 6][i % 3]; k.at(x, .03, z, 0, 1, 90).__enter__(); k.lathe('matte', [(0, 0), (.085, 0)], 24, BRIGHT[i * 5 % 12], False, n, .3); k.lathe('matte', [(0, .004), (.03, .004)], 14, H('f0d040'), False); k.T.pop()
        [plant(k, x, .17, SILL, .24, H('b5694a'), i % 2) for i, x in enumerate((-.62, -.3, .55))]; k.at(.15, .17, SILL).__enter__(); k.lathe('glass', [(.05, 0), (.055, .16)], 16); [k.tube('gloss', [(0, 0, .02), (k.rnd(-.05, .05), k.rnd(-.04, .04), .24)], .005, 5, k.pick(BRIGHT)) for _ in range(9)]; k.T.pop()
def _glyph(k, x, z, i):   # a mark on a card
    r = np.random.default_rng(i); p = [(x + r.uniform(-.045, .045), -.016, z + q) for q in (-.06, -.02, .02, .06)]; k.tube('matte', p, .008, 4, H('22262a'), 1)
def toybins(k, x0, x1, d, z, h):
    n = max(1, round((x1 - x0) / .42)); w = (x1 - x0) / n
    for i in range(n): c = BRIGHT[i * 3 % 12]; k.rbox('satin', x0 + i * w + .02, x0 + (i + 1) * w - .02, -d + .01, -.03, z, z + h * .62, .03, c); [k.ball('satin', x0 + i * w + w * k.rnd(.2, .8), -d * k.rnd(.3, .75), z + h * .64, .05, col=k.pick(BRIGHT), seg=8) for _ in range(5)]

def library(k, v, paris):   # a reading room: v 0 oak and green lamps, 1 a light branch library
    wd = [H('7a4a28'), H('c8a070')][v]; shell(k, 'herring', [WALNUT * 1.3, OAK][v], ('paint', [H('5a6a58'), H('e8e6dc')][v]), None, 1, H('efe8d8'), True, beams=wd if v == 0 else None)
    for w, us in (('B', (-1.7, 0, 1.7)), ('L', (1.0, 2.75, 4.5)), ('R', (-1.0, -2.75, -4.5))):
        for u in us:
            with k.wall(w, u): case(k, 1.68, 2.72, .32, 7, wd, 'wood', lambda *a: books(*a, face=.04), .42, wd * .5); [k.box('brass', q - .07, q + .07, -.335, -.325, .48, .54, BRASS) for q in (-.5, .5)]
        with k.wall(w, 0 if w == 'B' else 3 if w == 'L' else -3): L = 5 if w == 'B' else 6; k.tube('brass', [(-L / 2, -.42, 2.3), (L / 2, -.42, 2.3)], .015, 8, BRASS); [k.box('shade', u - (0 if w == 'B' else 3 if w == 'L' else -3) - .06, u - (0 if w == 'B' else 3 if w == 'L' else -3) + .06, -.44, -.4, 2.86, 2.9, WARM * 1.2) for u in us]
        for u in us:
            with k.wall(w, u): k.light(0, -.6, 2.95, 15, .5, WARM, None)
    with k.wall('L', 3.7): ladder(k, 0, 2.35)
    with k.at(0, k.D): clock(k, 0, 2.98, .16)
    with k.on(1):
        for y in (2.0, 4.0):   # long tables
            bigtable(k, 0, y, 2.5, .95, .76, wd, 0); [banker(k, x, y, .76) for x in (-.75, .75)]; [chair(k, x, y + s * .68, 0 if s > 0 else 180, 'slat', wd, H('2f4a3a')) for x in (-.8, 0, .8) for s in (-1, 1)]
            for i in range(4): x = k.rnd(-1.05, 1.05); bookpile(k, x, y + k.rnd(-.3, .3), .76, int(k.r.integers(1, 5)))
            k.at(.1, y - .2, .775, k.rnd(-20, 20)).__enter__(); [k.sheet('matte', lambda u, w, s=s: (s * u * .17, -.12 + .24 * w, .012 + .022 * np.sin(u * math.pi)), 8, 2, H('efe8d4')) for s in (-1, 1)]; k.T.pop()
        globe(k, -1.75, 5.05, .5, .24); k.at(-1.75, 5.05).__enter__(); k.lathe('wood', [(.2, 0), (.05, .06), (.04, .44), (.16, .5)], 18, wd); k.T.pop(); armchair(k, 1.55, 5.1, -25, H('5a2a1c'), .78); chandelier(k, 0, 3.0, 2.62, 10, .5, 70)
    with k.on(2): curtains(k, -.95, .62, [FOREST, H('c8b890')][v]); sill(k, wd); q = bookpile(k, -.45, .17, SILL, 5); plant(k, .28, .17, SILL, .28, H('3b5a4a')); bookpile(k, -.08, .17, SILL, 2)

def extend(P, S, add):   # after the rooms of the shops, each with its own seed; (pack.py wants a kind's rooms side by side: it sorts them)
    add(P, 'living', haussmann, (0,), 201); add(P, 'theatre', theatre, (0,), 202); add(P, 'classroom', classroom, (0,), 203); add(P, 'library', library, (0,), 204)
    add(S, 'living', victorian, (0,), 211); add(S, 'desks', openplan, (0,), 212); add(S, 'mall', gallery, (0,), 213); add(S, 'lobby', lifts, (0,), 214)
