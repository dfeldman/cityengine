# rooms_fast.py -- counters where one orders and carries a tray: burgers, fried chicken, sandwiches. Nobody's in particular: no chain's colours together, no signs that say anything.
import math, numpy as np
from props import *
from kit import cellof, TAU
BUN, PATTY, LETT, TOMA, CHED, FRY, TRAYC = H('c98a43'), H('4a2a18'), H('6a9a34'), H('c03a26'), H('e8a838'), H('e6bc62'), H('5a4638')
# floor, its tint, walls, dado, ceiling, the place's colour, a second one, wood
LOOK = [dict(floor='square', fc=H('b8b4aa'), wall=('paint', H('e8e4da')), dado=('metro', H('2f8f8a')), ceil=H('f0eee8'), a=H('2f8f8a'), b=H('e8823a'), w=OAK),        # 0 burgers: teal and orange
        dict(floor='planks', fc=OAK, wall=('brick', H('d8d0c8')), dado=None, ceil=H('26282a'), a=H('3a4a3c'), b=H('d8b070'), w=WALNUT),                              # 1 burgers: dark green and wood
        dict(floor='checker', fc=WHITE, wall=('metro', WHITE), dado=None, ceil=H('efeae0'), a=H('2a4f8a'), b=H('d8562f'), w=OAK),                                      # 2 fried chicken: blue and white
        dict(floor='terrazzo', fc=WHITE, wall=('paint', H('efe8d6')), dado=('square', H('8a9a5b')), ceil=H('f4f0e6'), a=H('7a3b4b'), b=H('8a9a5b'), w=PINE)]          # 3 sandwiches: plum and olive
def burger(k, x, y, z, s=1.0, cheese=True):
    with k.at(x, y, z, k.rnd(0, 360), s):
        k.lathe('crust', [(0, 0), (.05, 0), (.056, .012), (.052, .02)], 18, BUN); k.cyl('matte', .055, .02, .036, 18, PATTY)
        if cheese: k.box('satin', -.045, .045, -.045, .045, .036, .04, CHED)
        k.lathe('satin', [(0, .04), (.062, .042), (.058, .05), (0, .05)], 18, LETT, True, 7, .06); k.cyl('satin', .05, .05, .057, 18, TOMA); k.lathe('crust', [(.054, .057), (.058, .068), (.048, .09), (.026, .102), (0, .105)], 18, BUN)
def fries(k, x, y, z, c, s=1.0):
    with k.at(x, y, z, k.rnd(-40, 40), s):
        k.lathe('satin', [(0, 0), (.026, 0), (.038, .075), (.036, .075)], 12, c)
        for _ in range(16): a, b = k.rnd(-.026, .026), k.rnd(-.02, .02); k.tube('satin', [(a * .7, b * .7, .05), (a * 1.35, b * 1.35, k.rnd(.1, .135))], .0045, 4, FRY * k.rnd(.85, 1.1))
def soda(k, x, y, z, c, s=1.0):
    with k.at(x, y, z, 0, s): k.lathe('satin', [(0, 0), (.029, 0), (.042, .13), (0, .13)], 14, c); k.lathe('satin', [(.044, .128), (.044, .138), (0, .14)], 14, WHITE); k.tube('satin', [(.008, 0, .14), (.02, 0, .21)], .004, 5, WHITE)
def drum(k, x, y, z, r=90):   # a piece of chicken
    with k.at(x, y, z, k.rnd(0, 360)): k.ball('crust', 0, 0, .03, .048, .034, .03, H('b5702c'), 10); k.tube('satin', [(.04, 0, .03), (.085, 0, .03)], .008, 6, CREAM)
def bucket(k, x, y, z, a, b, s=1.0):
    with k.at(x, y, z, 0, s):
        k.lathe('satin', [(0, 0), (.075, 0), (.1, .16), (.094, .16)], 24, WHITE); [k.lathe('satin', [(.0765 + .025 * t, .16 * t), (.0765 + .025 * (t + .12), .16 * (t + .12))], 24, c) for t, c in ((.1, a), (.42, b), (.74, a))]
        for _ in range(7): drum(k, k.rnd(-.05, .05), k.rnd(-.05, .05), .13 + k.rnd(0, .035))
def sub(k, x, y, z, L=.24, rot=90):   # a filled roll
    with k.at(x, y, z, rot + k.rnd(-6, 6)): k.ball('crust', 0, 0, .022, L / 2, .036, .022, BUN, 14); k.box('satin', -L * .44, L * .44, -.042, .042, .026, .034, LETT); k.box('satin', -L * .42, L * .42, -.037, .037, .034, .042, TOMA); k.ball('crust', 0, 0, .05, L / 2, .037, .03, BUN, 14)
def meal(k, x, y, z, L, v, rot=0):   # a tray with what was ordered
    with k.at(x, y, z, rot):
        k.rbox('satin', -.2, .2, -.14, .14, 0, .014, .006, TRAYC if v != 2 else L['b']); k.quad('satin', (-.17, -.12, .016), (.17, -.12, .016), (.17, .12, .016), (-.17, .12, .016), CREAM)
        (sub(k, -.05, -.02, .017, .22, 20) if v == 3 else bucket(k, -.07, 0, .017, L['a'], L['b'], .8) if v == 2 else burger(k, -.09, -.02, .017)); (fries(k, .05, .05, .017, L['a']) if v != 3 else None); soda(k, .14, -.02, .017, L['a'] if v != 1 else CREAM)
def menu(k, x, w, L, v, i, z0=2.12, h=.72):   # a lit panel over the counter: the food large, prices as lines
    y = -.1; k.box('satin', x - w / 2 - .02, x + w / 2 + .02, y, 0, z0 - .02, z0 + h + .02, BLACK); k.box('shade', x - w / 2, x + w / 2, y - .008, y, z0, z0 + h, [H('fff4e0'), H('2a2c28'), H('eef2f6'), H('fbf4de')][v] * (.34 if v != 1 else .5))
    with k.at(x - w * .24, y - .02, z0 + .13, 0, 1 if v < 3 else 1.75, 0): (burger(k, 0, 0, 0, 3.0, i % 2 == 0) if v < 2 else bucket(k, 0, 0, 0, L['a'], L['b'], 1.9) if v == 2 else sub(k, 0, 0, .14, .27, 0))
    ink = CREAM if v == 1 else H('3a3a3a')
    for j in range(6): q = z0 + h - .13 - j * .092; a = x + w * .04; b = a + w * k.rnd(.18, .3); k.box('satin', a, b, y - .012, y - .008, q, q + (.034 if j == 0 else .02), L['b'] if j == 0 else ink); (k.box('satin', x + w * .4, x + w * .46, y - .012, y - .008, q, q + .02, L['b']) if j else None)
def kiosk(k, x, y, L, rot=0):   # where one orders: a tall screen on a foot
    with k.at(x, y, 0, rot):
        k.box('iron', -.2, .2, -.16, .16, 0, .02, IRON); k.box('satin', -.09, .09, -.04, .04, .02, .8, IRON); k.rbox('gloss', -.27, .27, -.05, .05, .78, 1.82, .03, BLACK); k.box('shade', -.245, .245, -.056, -.05, .82, 1.78, H('f4efe4') * .34); k.box('satin', -.245, .245, -.06, -.056, 1.62, 1.78, L['a'])
        for i in range(3):
            for j in range(3): a, b = -.15 + .15 * i, 1.42 - .22 * j; k.box('satin', a - .06, a + .06, -.06, -.056, b - .08, b + .1, WHITE); k.ball('satin', a, -.062, b + .02, .036, .004, .026, k.pick([BUN, FRY, TOMA, LETT, PATTY]), 10)
        k.box('satin', -.12, .12, -.062, -.056, .87, .95, L['b']); k.box('gloss', .16, .24, -.12, -.05, 1.0, 1.14, IRON)
def booth(k, y, L, side, v):   # two moulded benches and their table against a side wall
    x = side * (k.W / 2 - .62)
    for s in (-1, 1): k.rbox('gloss' if v in (0, 2) else 'leather', x - .55, x + .55, y + s * .62 - .06, y + s * .62 + .06, .1, 1.12, .05, L['a']); k.rbox('gloss' if v in (0, 2) else 'leather', x - .55, x + .55, y + s * .4 - .2, y + s * .4 + .2, .34, .46, .04, L['b'] if v == 0 else L['a'])
    k.rbox('gloss', x - .55, x + .55, y - .25, y + .25, .73, .76, .012, WHITE if v != 1 else L['w']); k.box('iron', x - .04, x + .04, y - .04, y + .04, 0, .73, STEEL)
    if k.rnd() < .8: meal(k, x - side * .12, y, .762, L, v, 90)
def fastfood(k, v, paris):
    L = LOOK[v]; W, D = k.W, k.D; shell(k, L['floor'], L['fc'], L['wall'], dado=L['dado'], cornice=False, ceil=L['ceil'])
    with k.wall('B'):   # the kitchen, seen over the counter: steel, a hood, the pass with things under its lamps
        k.box('steel', -2.45, 2.45, -.5, 0, 0, .9, STEEL); k.box('metro', -2.45, 2.45, -.02, 0, .9, 2.05, WHITE); k.box('steel', -2.45, 2.45, -.55, -.1, 1.86, 2.05, STEEL)
        k.box('steel', -1.9, .2, -.42, -.1, 1.36, 1.4, STEEL); k.box('steel', -1.9, .2, -.42, -.1, 1.7, 1.73, STEEL); k.box('neon', -1.8, .1, -.3, -.24, 1.675, 1.69, WARM * .5); k.light(-.85, -.3, 1.66, 26, .4, WARM)
        for q in np.linspace(-1.75, .05, 9): (burger(k, q, -.27, 1.4, 1.15) if v < 2 else drum(k, q, -.27, 1.4) if v == 2 else sub(k, q, -.27, 1.4)) if k.rnd() < .85 else None
        for q in (.7, 1.25): k.box('steel', q - .24, q + .24, -.56, -.05, .9, 1.02, STEEL); [k.tube('iron', [(q + j, -.3, 1.0), (q + j, -.72, 1.12)], .009, 5, IRON) for j in (-.11, .11)]; k.box('satin', q - .19, q + .19, -.5, -.12, 1.021, 1.03, FRY)   # the fryers
        k.box('steel', 1.65, 2.35, -.5, -.08, .9, 1.55, STEEL); k.box('gloss', 1.7, 2.3, -.51, -.5, 1.3, 1.5, L['a']); [soda(k, q, -.42, .905, WHITE) for q in (1.8, 2.0, 2.2)]   # the drinks
        for i, q in enumerate(np.linspace(-1.83, 1.83, 4)): menu(k, q, 1.14, L, v, i)
    with k.wall('L', D * .42):
        if v == 1: k.box('wood', -1.7, 1.7, -.04, 0, 1.2, 1.24, L['w']); [picture(k, q, 1.5, .55, .7) for q in (-1.2, 0, 1.2)]
        else: [k.rbox('satin', -1.7 + .85 * i, -.9 + .85 * i, -.03, 0, 1.35 + .16 * (i % 2), 2.3 + .16 * (i % 2), .012, [L['a'], L['b'], CREAM, L['a']][i]) for i in range(4)]
    with k.wall('R', -D * .42): neon(k, 0, 2.15, 1.3, .42, L['b'] * 1.3, 1) if v in (1, 2) else [k.ball('satin', q, -.01, 1.8 + .22 * math.sin(q * 3), .2, .02, .2, c, 24) for q, c in ((-1.2, L['b']), (-.4, L['a']), (.4, CREAM), (1.2, L['b']))]
    with k.on(1):
        with k.at(.1, 4.75):   # the counter, tills, trays going out
            if v == 3:   # a sandwich line: glass, bread, tubs of what goes in
                vitrine(k, 3.6, 1.28, .7, None, .82, L['a'], 'gloss'); [k.box('steel', q - .13, q + .13, -.5, -.2, .84, .9, STEEL) or [k.ball('satin', q + k.rnd(-.09, .09), k.rnd(-.46, -.24), .905, .035, .035, .022, c * k.rnd(.8, 1.15), 7) for _ in range(14)] for q, c in zip(np.linspace(-1.55, 1.55, 10), (LETT, TOMA, CHED, H('8a4a5a'), H('4a6a2a'), CREAM, H('c87a6a'), FRY, LETT, H('3a2a30')))]; till(k, 1.5, -.35, 1.28)
            else:
                counter(k, 3.7, 1.05, .6, ['gloss', 'wood', 'metro'][v], [L['a'], L['w'], WHITE][v], 'steel', STEEL, v == 1); k.box('gloss', -1.85, 1.85, -.625, -.61, .82, .92, L['b']); [till(k, q, -.25, 1.05) for q in (-1.2, .1)]; meal(k, 1.0, -.32, 1.052, L, v); meal(k, 1.5, -.3, 1.052, L, v); [soda(k, q, -.2, 1.052, L['a']) for q in (-.5, -.4)]
        kiosk(k, 1.75, 3.1, L, -28)
        if v != 3: kiosk(k, 1.0, 3.35, L, -12)
        for y in (1.45, 3.0): booth(k, y, L, -1, v)
        for x, y in (((.55, 1.75), (1.75, 1.6)) if v != 1 else ((.9, 1.7),)):
            table(k, x, y, .36, .74, 'gloss', WHITE if v != 1 else L['w'], 'iron', IRON, v != 2); [chair(k, x + s * .56, y, s * 90, 'metal', [L['b'], IRON, L['a'], L['b']][v]) for s in (-1, 1)]; (meal(k, x, y, .745, L, v, k.rnd(-20, 20)) if k.rnd() < .7 else soda(k, x, y, .745, L['a']))
        k.rbox('satin', 2.05, 2.45, 2.0, 2.45, 0, 1.15, .02, L['w'] if v in (1, 3) else L['a']); k.box('matte', 2.045, 2.06, 2.08, 2.37, .8, .98, BLACK); [k.rbox('satin', 2.08, 2.42, 2.05, 2.4, 1.15 + .02 * i, 1.165 + .02 * i, .006, TRAYC) for i in range(5)]   # the bin, trays on it
        figure(k, -.95, 5.15, L['a']); figure(k, .55, 5.2, L['a'])
        if v == 1: [pendant(k, x, y, 2.45, 'dome', BLACK, 30) for x, y in ((-1.85, 1.45), (-1.85, 3.0), (.9, 1.7), (-.6, 4.3), (1.0, 4.3))]
    panels(k, 3, 4, 20, NEUT) if v != 1 else spots(k, 3, 3, 9, WARM)
    with k.on(2):   # stools at a bar along the glass, seen from behind
        k.box('wood' if v in (1, 3) else 'gloss', -2.3, .6, .22, .5, .98, 1.02, L['w'] if v in (1, 3) else WHITE); [k.box('iron', q - .02, q + .02, .34, .38, 0, .98, IRON) for q in (-2.2, -.85, .5)]; [stool(k, q, .72, .72, IRON, 'metal', L['b']) for q in (-1.85, -1.2, -.5, .2)]; soda(k, -1.5, .36, 1.02, L['a']); fries(k, -1.38, .34, 1.02, L['b'])

def extend4(P, S, add):   # at the end, with seeds of their own: the rooms before keep their places
    for l, o in ((P, 0), (S, 10)): add(l, 'fastfood', fastfood, (0, 1, 2), 470 + o); add(l, 'sandwich', fastfood, (3,), 474 + o)
