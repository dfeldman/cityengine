# near.py -- the few separate things that stand right behind a shop's glass (runtime/geo/shop_theme.hpp says which, runtime/shaders/signs-port.gdshaderinc draws them as cards with depth).
#   nice -n 19 blender -b --factory-startup -P tools/shop-interiors/near.py -- --out=DIR [--spp=96] [--px=480] [--only=0,5]      then: python3 -I tools/shop-interiors/near.py --pack DIR
# A cell a thing: seen from the front and a little from above, S metres wide and high. The list below and shop_theme.hpp THINGS must agree (the pack writes assets/signs/near.json, which the test compares).
import sys, os, math
PX, COLS = 512, 8
NAMES = [('cloth_table', 1.8), ('bistro_table', 1.8), ('check_table', 1.8), ('tea_table', 1.8), ('cakes', 1.1), ('loaves', 1.2), ('pastries', 1.1), ('remedies', 1.2), ('form_red', 1.75), ('form_pair', 1.75), ('bag_shoes', 1.2), ('book_table', 1.2),
         ('book_stand', 1.3), ('buckets', 1.4), ('tall_flowers', 1.5), ('hair_chair', 1.5), ('hair_products', 1.2), ('fruit', 1.4), ('vegetables', 1.4), ('barrel', 1.4), ('wine_cases', 1.3), ('lamp_black', 0.8), ('lamp_globe', 0.8), ('lamp_basket', 0.8),
         ('palm', 1.4), ('pot_small', 0.6), ('ducks', 1.2), ('sausages', 1.2), ('garland', 1.5), ('spectacles', 0.9), ('jewels', 0.8), ('toys', 1.0)]
if '--pack' in sys.argv:
    import json; from PIL import Image, ImageFilter
    D = sys.argv[-1]; out = Image.new('RGBA', (COLS * PX, (len(NAMES) + COLS - 1) // COLS * PX)); R = os.path.normpath(os.path.dirname(os.path.abspath(__file__)) + '/../../runtime/assets/signs')
    for i, (n, _) in enumerate(NAMES):
        p = f'{D}/{n}.png'
        if not os.path.exists(p): print('missing', n); continue
        im = Image.open(p).convert('RGBA'); c = Image.new('RGBA', (PX, PX)); m = (PX - im.width) // 2; c.paste(im, (m, m)); base = Image.new('RGBA', c.size)
        for r in (48, 24, 12, 6, 3, 1):   # the colour runs on past the edge, so that the small pictures of the page have no dark rims
            pm = Image.new('RGBA', c.size); pm.paste(c, (0, 0), c.getchannel('A')); b = pm.filter(ImageFilter.GaussianBlur(r)); a = b.getchannel('A'); q = b.convert('RGBa') if False else b
            px = [Image.eval(ch, lambda v: v) for ch in q.split()]; import PIL.ImageMath as IM
            e = [IM.lambda_eval(lambda k: k['convert'](k['min'](k['x'] * 255 / k['max'](k['a'], 1), 255), 'L'), x=ch, a=a) for ch in px[:3]]
            lay = Image.merge('RGB', e); base.paste(lay, (0, 0), a.point(lambda v: 255 if v > 3 else 0))
        base.paste(c.convert('RGB'), (0, 0), c.getchannel('A')); base.putalpha(c.getchannel('A')); out.paste(base, (i % COLS * PX, i // COLS * PX))
    out.save(f'{R}/near.webp', quality=90, alpha_quality=95, method=6, exact=True); json.dump({'cols': COLS, 'things': NAMES}, open(f'{R}/near.json', 'w')); print('near.webp', out.size, os.path.getsize(f'{R}/near.webp') // 1024, 'KB'); sys.exit()
import bpy, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
from props import *
import props_more as M
opt = {'out': '/tmp/near', 'spp': '96', 'px': '480', 'only': '', 'threads': '16'}
for a in sys.argv[sys.argv.index('--') + 1:]: q, _, v = a.lstrip('-').partition('='); opt[q] = v or '1'
CLOTH, RED, GREEN, LEAF = H('e9e4d8'), H('9c2320'), H('2f5a3c'), H('4a7a35')
def draped(k, r, h, c, mat='fabric', drop=.42):
    a = np.linspace(0, TAU, 73); k.cyl(mat, r, h, h + .006, 48, c); n = 12
    k.sheet(mat, lambda u, v: ((r + .05 * v + .028 * v * np.cos(u * TAU * n)) * np.cos(u * TAU), (r + .05 * v + .028 * v * np.cos(u * TAU * n)) * np.sin(u * TAU), h + .006 - drop * v), 145, 8, c); k.cyl('iron', .03, 0, h, 10, IRON); k.cyl('iron', .22, 0, .02, 20, IRON)
def candle(k, x, y, z): M.candlestick(k, x, y, z, .2); k.ball('lamp', x, y, z + .285, .012, .012, .022, np.array([1, .6, .22]) * .5, 8)
def chairs(k, kind='bentwood', c=WALNUT, seat=None): chair(k, -.56, .05, -75, kind, c, seat); chair(k, .56, .05, 75, kind, c, seat)
def plinth(k, x, w, h, c=WHITEW, d=.4): k.box('satin', x - w / 2, x + w / 2, -d / 2, d / 2, 0, h, c)
def T_cloth_table(k): draped(k, .4, .74, CLOTH); setting(k, -.2, -.08, .746, 90); setting(k, .2, -.08, .746, -90); glassw(k, -.07, .1, .746); glassw(k, .17, .16, .746); candle(k, .02, .02, .746); chairs(k)
def T_bistro_table(k): table(k, 0, 0, .33); cup(k, -.12, -.1, .735); cup(k, .13, -.02, .735); M.vase(k, 0, .1, .735, WHITE, .14, FLOW[0], 6); chairs(k, 'bentwood', H('5a3018'), H('a8322a'))
def T_check_table(k):
    draped(k, .4, .74, WHITE, 'checkr'); bottle(k, .02, .06, .746, GLASSC[0]); glassw(k, -.12, .02, .746); glassw(k, .16, .02, .746); k.cyl('gloss', .15, .747, .757, 24, WHITE)
    k.cyl('crust', .14, .757, .767, 24, (1.1, 1, .9)); k.cyl('satin', .12, .767, .770, 24, H('c0401c')); [k.cyl('satin', .02, .770, .774, 10, H('f0e6c8')) if False else k.ball('satin', .08 * math.cos(q), .08 * math.sin(q), .771, .02, .02, .006, H('f2ead0'), 8) for q in range(7)]; chairs(k, 'bentwood', H('6a4a2a'))
def T_tea_table(k):
    k.box('wood', -.42, .42, -.3, .3, .70, .74, H('5a2418')); [k.box('wood', x - .025, x + .025, y - .025, y + .025, 0, .7, H('5a2418')) for x in (-.36, .36) for y in (-.25, .25)]
    for x in (-.2, .2): k.lathe('gloss', [(.0, .74), (.045, .742), (.1, .79), (.115, .82), (.108, .82), (.09, .8), (0, .8)], 22, H('27405f') if x < 0 else H('b8322a')); k.cyl('satin', .088, .80, .808, 18, H('d9a860')); [k.tube('wood', [(x + .02 + .02 * i, -.12, .825), (x + .1 + .02 * i, .2, .86)], .004, 5, H('8c1f1c')) for i in (0, 1)]
    k.lathe('gloss', [(0, .74), (.05, .74), (.085, .79), (.07, .85), (.03, .87), (0, .885)], 22, H('2f4f3c')); k.tube('gloss', [(.07, 0, .79), (.12, 0, .82), (.14, 0, .86)], .012, 8, H('2f4f3c'), 1); k.tube('brass', [(-.06, 0, .85), (-.05, 0, .93), (.05, 0, .93), (.06, 0, .85)], .005, 6, BRASS, 2); [stool(k, x, .02, .45, H('5a2418'), 'wood', H('b8322a')) for x in (-.6, .6)]
def T_cakes(k):
    plinth(k, 0, .8, .55, H('e6d3cc')); [cake(k, x, y, .55 + z, r, h, CAKEC[i % len(CAKEC)]) for i, (x, y, z, r, h) in enumerate([(-.26, 0, 0, .11, .09), (.26, .02, 0, .12, .07)])]
    k.lathe('gloss', [(0, .55), (.09, .55), (.02, .58), (.02, .72), (.15, .74), (.15, .75), (0, .75)], 24, WHITE)
    for r, z in ((.13, .75), (.095, .84), (.06, .92)): k.cyl('satin', r, z, z + .085, 28, H('f4e8e4')); [k.ball('gloss', r * math.cos(a), r * math.sin(a), z + .01, .012, col=H('d98a98'), seg=7) for a in np.arange(int(r * 170)) / int(r * 170) * TAU]
    k.ball('satin', 0, 0, 1.02, .028, col=H('c42a3a'))
def T_loaves(k):
    k.box('wood', -.5, .5, -.22, .22, .42, .46, OAK); [k.box('wood', x - .03, x + .03, -.2, .2, 0, .42, OAK) for x in (-.44, .44)]
    for x in (-.32, 0): basket(k, x, 0, .46, .15, .2)
    [bread(k, 'baguette', -.32 + .16 * (k.rnd() - .5), .04, .80 + .02 * i, k.rnd(-30, 30)) if False else k.tube('crust', [(-.32 + .07 * math.cos(i * 1.3), .05 * math.sin(i * 1.3), .5), (-.32 + .14 * math.cos(i * 1.3), .10 * math.sin(i * 1.3), 1.02 + .04 * k.rnd())], .033, 9, np.ones(3) * k.rnd(.85, 1.15), 1, [.8, 1, .3]) for i in range(8)]
    [k.ball('crust', .09 * math.cos(i * 1.25), .08 * math.sin(i * 1.25), .67 + .05 * (i % 2), .07, .06, .05, np.ones(3) * k.rnd(.9, 1.2), 12) for i in range(6)]
    [k.ball('crust', .34 + .13 * (i % 2 - .5), .1 * (i // 2 - .5), .53, .11, .1, .085, np.ones(3) * k.rnd(.7, 1.1), 14, .04) for i in range(4)]; k.ball('crust', .34, 0, .66, .12, .1, .085, np.ones(3), 14, .04)
def T_pastries(k):
    plinth(k, 0, .9, .5, H('d9c7a8')); 
    for j, z in enumerate((.5, .66, .82)):
        w = .42 - .1 * j; k.box('gloss', -w, w, -.16, .1, z + .1 * (j > 0), z + .012 + .1 * (j > 0), WHITE) if False else k.box('gloss', -w, w, -.2 + .1 * j, .14, z, z + .012, WHITE); [k.box('gloss', x - .01, x + .01, .1, .12, z - .15, z, WHITE) for x in (-w + .04, w - .04) if j]
        n = int(w * 2 / .11); [pastry(k, -w + .06 + i * (2 * w - .12) / max(n - 1, 1), -.12 + .1 * j, z + .012, (i + j) % 7, s=1.25) for i in range(n)]
def T_remedies(k):
    for j in range(4): w = .46 - .1 * j; k.box('gloss', -w, w, -.16 + .06 * j, .16, .2 * j, .2 * j + .2, H('eef2f0')); packs(k, -w, w, .1, .2 * j + .2, .2, (.07, .13), (.1, .17)) if False else None
    for j in range(4):
        w = .44 - .1 * j; x = -w
        while x < w - .06: q = k.rnd(.06, .12); h = k.rnd(.09, .17); c = k.pick([H('f4f6f4'), H('8fd0b0'), H('5aa0b4'), H('e8a0b0'), H('f0d070'), H('d8e8f0')]); k.box('gloss', x, x + q * .92, -.15 + .06 * j, -.10 + .06 * j, .2 * j + .2, .2 * j + .2 + h, c); k.box('gloss', x + .008, x + q * .7, -.152 + .06 * j, -.15 + .06 * j, .2 * j + .2 + h * .55, .2 * j + .2 + h * .8, H('2f7a4a') if k.rnd() < .5 else H('2a5a9a')); x += q
def T_form_red(k): mannequin(k, 0, 0, H('a8242c'), kind=3); k.sheet('fabric', lambda u, v: ((.13 + .24 * v ** .8 + .02 * v * np.cos(u * TAU * 9)) * np.cos(u * TAU), (.09 + .2 * v ** .8 + .02 * v * np.cos(u * TAU * 9)) * np.sin(u * TAU), 1.06 - .62 * v), 90, 10, H('a8242c')); k.tube('leather', [(.135 * math.cos(a), .1 * math.sin(a), 1.07) for a in np.linspace(0, TAU, 20)], .014, 6, BLACK)
def T_form_pair(k):
    mannequin(k, -.3, .05, H('27405f'), kind=3); mannequin(k, .3, 0, H('d9cbb3'), kind=3); k.sheet('knit', lambda u, v: (.3 + (.17 + .05 * v) * np.cos(u * TAU), (.12 + .03 * v) * np.sin(u * TAU), 1.38 - .72 * v), 40, 10, H('b8794a'))
    k.sheet('fabric', lambda u, v: (-.3 + (.12 + .12 * v + .01 * np.cos(u * TAU * 10)) * np.cos(u * TAU), .05 + (.09 + .1 * v) * np.sin(u * TAU), 1.05 - .5 * v), 60, 8, H('e9e4da')); k.tube('satin', [(-.3 + .1 * math.cos(a), .05 + .07 * math.sin(a) - .03, 1.40 - .10 * (math.sin(a) < 0)) for a in np.linspace(0, TAU, 24)], .02, 7, H('c79a2a'), 1)
def T_bag_shoes(k): plinth(k, -.26, .4, .62); plinth(k, .24, .42, .36, H('d9c7b0')); handbag(k, -.26, 0, .62, H('8c2f27'), 1.15); [shoe(k, .24 + x, -.02, .36, H('1f2024'), 25, 1, 1.15) for x in (-.09, .09)]; handbag(k, .24, .05, .36, H('c79a5a'), .001)
def T_book_table(k):
    k.box('wood', -.5, .5, -.25, .25, .5, .54, WALNUT); [k.box('wood', x - .025, x + .025, y - .025, y + .025, 0, .5, WALNUT) for x in (-.45, .45) for y in (-.2, .2)]
    for x, n, s in ((-.36, 6, 1), (-.08, 3, 1), (.36, 5, 1)): M.bookpile(k, x, -.02, .54, n, s)
    for x, z, c in ((-.08, .64, 0), (.15, .54, 1), (.36, .75, 3)): w, h = .1, .28; k.box('satin', x - w, x + w, .03, .055, z, z + h, BOOKC[c]); k.box('satin', x - w * .8, x + w * .8, .026, .03, z + h * .62, z + h * .86, CREAM); k.ball('satin', x, .028, z + h * .33, .05, .003, .05, BOOKC[(c * 5 + 2) % 14], 14)
def T_book_stand(k):
    for j in range(4):
        z = .12 + .28 * j; k.box('wood', -.5, .5, -.12 + .05 * j, .1 + .05 * j, z - .02, z, OAK)
        for i in range(5): x = -.4 + .2 * i; c = BOOKC[(i * 3 + j * 5) % 14]; h = k.rnd(.2, .245); y = -.06 + .05 * j; k.box('satin', x - .078, x + .078, y, y + .02, z, z + h, c); k.box('satin', x - .06, x + .06, y - .002, y, z + h * .6, z + h * .85, CREAM if sum(c) < 1 else BLACK); k.box('satin', x - .05, x + .05, y - .002, y, z + h * .12, z + h * .45, BOOKC[(i * 7 + j) % 14])
    [k.box('wood', x - .015, x + .015, 0, .3, 0, 1.16, OAK) for x in (-.51, .51)]
def T_buckets(k): [bunch(k, x, y, z, FLOW[c], .15, h, 26) for x, y, z, c, h in ((-.45, .1, .3, 2, .5), (-.12, .15, .3, 0, .55), (.2, .1, .3, 8, .5), (.47, .15, .3, 3, .5), (-.32, -.15, 0, 5, .42), (.03, -.15, 0, 1, .44), (.36, -.15, 0, 4, .42))]; k.box('wood', -.62, .62, .0, .3, .26, .3, PINE); k.box('wood', -.62, .62, .0, .02, 0, .26, PINE)
def T_tall_flowers(k):
    plinth(k, .2, .36, .6, H('3a4a40')); M.vase(k, .2, 0, .6, H('d8d3c5'), .3, FLOW[1], 24); plinth(k, -.3, .36, .22, H('d8d3c5')); bunch(k, -.3, .05, .22, FLOW[2], .22, .62, 34, 1)
def T_hair_chair(k):
    k.cyl('chrome', .3, 0, .03, 28, STEEL); k.cyl('chrome', .04, .03, .4, 14, STEEL); c = H('1d1d20')
    with k.at(0, 0, 0, 25): k.rbox('leather', -.27, .27, -.26, .24, .42, .55, .05, c); k.rbox('leather', -.26, .26, .18, .3, .52, 1.02, .05, c); k.rbox('leather', -.12, .12, .22, .3, 1.05, 1.2, .04, c); [k.rbox('leather', x - .035, x + .035, -.22, .22, .7, .75, .02, c) for x in (-.31, .31)]; [k.box('chrome', x - .012, x + .012, y - .012, y + .012, .5, .7, STEEL) for x in (-.31, .31) for y in (-.15, .15)]; k.box('chrome', -.2, .2, -.45, -.36, .16, .18, STEEL)
def T_hair_products(k):
    for j in range(3):
        z = .3 + .28 * j; k.box('satin', -.45, .45, -.1, .12, z - .02, z, H('e8ddd0')); x = -.41
        while x < .4: c = k.pick([H('1d1d20'), H('e6c9c0'), H('c79a5a'), H('f1efe9'), H('7a3b6b')]); [k.lathe('gloss', [(0, z), (.03, z), (.03, z + .14), (.012, z + .16), (.012, z + .19), (0, z + .19)], 14, c) if False else k.cyl('gloss', .001, z, z + .001) for _ in (0,)]; k.box('gloss', x - .028, x + .028, -.05, .0, z, z + .15, c); k.box('gloss', x - .012, x + .012, -.035, -.015, z + .15, z + .185, BLACK); k.box('gloss', x - .02, x + .02, -.052, -.05, z + .04, z + .1, CREAM if sum(c) < 1.2 else BLACK); x += .078
    [k.box('brass', x - .01, x + .01, -.1, -.08, 0, 1.0, BRASS) for x in (-.45, .45)]; [k.box('brass', x - .01, x + .01, .1, .12, 0, 1.0, BRASS) for x in (-.45, .45)]
def heaps(k, kinds):
    for j in (0, 1):
        for i in range(3): crate(k, -.62 + .42 * i, -.22 + .42 * i, -.3 + .34 * j, .02 + .34 * j, .28 + .24 * j, kinds[(i + 3 * j) % len(kinds)], .12, PINE, 18); k.box('satin', -.45 + .42 * i, -.36 + .42 * i, -.3 + .34 * j, -.297 + .34 * j, .34 + .24 * j, .40 + .24 * j, H('f4e06a'))
    k.box('wood', -.64, .64, -.28, .4, .0, .27, GREEN); k.box('wood', -.64, .64, .04, .4, .27, .5, GREEN)
def T_fruit(k): f = list(FRUIT); heaps(k, [q for q in ('orange', 'apple', 'lemon', 'pear', 'grape', 'tomato', 'peach') if q in f] or f)
def T_vegetables(k): f = list(FRUIT); heaps(k, [q for q in ('tomato', 'carrot', 'aubergine', 'lettuce', 'leek', 'pepper', 'potato', 'cabbage') if q in f] or f)
def T_barrel(k):
    k.lathe('wood', [(0, 0), (.24, 0), (.29, .22), (.31, .42), (.29, .62), (.24, .84), (.22, .84), (.22, .81), (0, .81)], 30, H('8a5a32')); [k.lathe('iron', [(r, z), (r + .006, z + .02), (r, z + .05)], 30, IRON) for r, z in ((.255, .06), (.288, .2), (.288, .6), (.255, .74))]
    [bottle(k, x, y, .81, GLASSC[i % 3]) for i, (x, y) in enumerate(((-.12, .02), (-.02, .1), (.09, .06)))]; glassw(k, .05, -.12, .81); glassw(k, .15, -.06, .81)
    with k.at(.48, 0, .0): k.box('wood', -.17, .17, -.15, .15, 0, .3, PINE); [bottle(k, x, y, .1, GLASSC[(i + 1) % 3]) for i, (x, y) in enumerate([(-.1, -.06), (0, -.06), (.1, -.06), (-.05, .06), (.06, .06)])]
def T_wine_cases(k):
    for x, z, n in ((-.3, 0, 0), (.3, 0, 1), (-.3, .34, 1), (.3, .34, 0), (0, .68, 1)):
        k.box('wood', x - .28, x + .28, .12, .14, z, z + .32, PINE); [k.box('wood', *q, -.16, .14, *r, PINE) for q, r in (((x - .28, x + .28), (z, z + .015)), ((x - .28, x + .28), (z + .305, z + .32)), ((x - .28, x - .265), (z, z + .32)), ((x + .265, x + .28), (z, z + .32)))]
        for i in range(5):
            for j in range(3): k.cyl('bottle', .001, 0, .001) if False else None; q = x - .2 + .1 * i, z + .07 + .09 * j; k.tube('bottle', [(q[0], .1, q[1]), (q[0], -.02, q[1]), (q[0], -.08, q[1]), (q[0], -.15, q[1])], .038, 10, GLASSC[(i * 7 + j + n) % 3], 0, [1, 1, .4, .36]); k.ball('satin', q[0], -.15, q[1], .016, .006, .016, [RED, BRASS, BLACK][(i + j) % 3], 8)
    [bottle(k, x, 0, 1.0, GLASSC[i % 3]) for i, x in enumerate((-.12, 0, .12))]
def hang(k, kind, c): k.H = .8; pendant(k, 0, 0, .3, kind, c)
def T_lamp_black(k): hang(k, 'dome', BLACK)
def T_lamp_globe(k): hang(k, 'globe', BRASS)
def T_lamp_basket(k): k.tube('satin', [(0, 0, .8), (0, 0, .45)], .006, 5, BLACK); [k.tube('wood', [((.06 + .22 * math.sin(t * 1.5)) * math.cos(a), (.06 + .22 * math.sin(t * 1.5)) * math.sin(a), .47 - .27 * t) for t in np.linspace(0, 1, 7)], .005, 5, H('c79a5a')) for a in np.arange(26) / 26 * TAU]; [k.tube('wood', [((.06 + .22 * math.sin(t * 1.5)) * math.cos(a), (.06 + .22 * math.sin(t * 1.5)) * math.sin(a), .47 - .27 * t) for a in np.linspace(0, TAU, 30)], .006, 5, H('c79a5a')) for t in np.linspace(.05, 1, 8)]; k.ball('lamp', 0, 0, .3, .05, col=WARM)
def T_palm(k): plant(k, 0, 0, 0, .95, H('b5694a'), 1); leafy(k, 0, 0, .3, .8, 26, H('3d6a2c'), 0)
def T_pot_small(k): plant(k, 0, 0, 0, .36, WHITE)
def T_ducks(k):
    k.tube('steel', [(-.56, 0, 1.14), (.56, 0, 1.14)], .01, 8, STEEL)
    for i in range(5):
        x = -.44 + .22 * i; c = H('a8481a') * k.rnd(.8, 1.25); k.tube('steel', [(x, 0, 1.14), (x, 0, 1.04)], .004, 5, STEEL); k.tube('gloss', [(x, 0, 1.06), (x + .015, 0, .95), (x, 0, .86)], .022, 9, c, 1)
        with k.at(x, 0, 0): k.lathe('gloss', [(0, .46), (.035, .47), (.078, .56), (.082, .68), (.055, .80), (.025, .87), (0, .88)], 18, c); [k.tube('gloss', [(q * .06, -.03, .56), (q * .085, -.03, .46), (q * .07, -.03, .40)], .016, 7, c * .8, 1) for q in (-1, 1)]; [k.tube('gloss', [(q * .07, 0, .74), (q * .1, -.01, .66), (q * .085, -.02, .60)], .014, 7, c * .85, 1) for q in (-1, 1)]
def T_sausages(k):
    k.tube('steel', [(-.56, 0, 1.14), (.56, 0, 1.14)], .01, 8, STEEL); [(k.tube('satin', [(x, 0, 1.14), (x, 0, 1.08)], .003, 4, PINE), k.tube('leather', [(x, 0, 1.08), (x, 0, 1.0), (x, 0, .9), (x, 0, 1.08 - L)], .045, 10, k.pick([H('6a2a20'), H('b08a78'), H('8c4a34')]), 0, [.25, .95, 1, .3])) for x, L in ((-.5 + .115 * i, k.rnd(.3, .55)) for i in range(7))]
    with k.at(.38, 0, 0, 0, (1, .55, 1)): k.lathe('leather', [(0, .42), (.07, .44), (.13, .58), (.11, .78), (.045, .98), (.02, 1.08), (0, 1.1)], 20, H('9a5038'))
def T_garland(k):
    k.T.append(k.T[-1]); P = [(x, 0, 1.40 - .16 * math.sin((x + .75) / 1.5 * math.pi * 2) ** 2) for x in np.linspace(-.72, .72, 60)]; k.tube('leaf', P, .012, 6, LEAF)
    for i, (x, y, z) in enumerate(P): leafy(k, x, y, z, .11, 7, LEAF, 0); (i % 5 == 2 and k.ball('lamp', x, -.05, z - .03, .012, col=np.array([1, .7, .35]) * .6, seg=8))
def T_spectacles(k):
    for j in range(3): z = .22 + .2 * j; k.box('gloss', -.38, .38, -.1 + .05 * j, .08 + .05 * j, z - .012, z, WHITE); [(k.box('gloss', x - .02, x + .02, -.03 + .05 * j, -.01 + .05 * j, z, z + .05, WHITE), frames_(k, x, -.05 + .05 * j, z + .065, [BLACK, H('6a3a1a'), H('8c2f27'), H('27405f'), BRASS][(i + j * 2) % 5], 1.25)) for i, x in enumerate((-.26, 0, .26))]
    [k.box('gloss', x - .01, x + .01, .1, .16, 0, .66, WHITE) for x in (-.39, .39)]
def T_jewels(k): plinth(k, 0, .7, .22, H('26222a')); bust(k, -.2, 0, .22, 1.35); bust(k, .08, .04, .22, 1.7); [k.rbox('velvet', x - .05, x + .05, -.14, -.05, .22, .26, .01, H('5a1a28')) for x in (.0, .15, .27)]; [k.tube('brass', [(x + .02 * math.cos(a), -.10, .28 + .02 * math.sin(a)) for a in np.linspace(0, TAU, 14)], .004, 6, BRASS) for x in (.0, .15, .27)]
def T_toys(k):
    plinth(k, 0, .9, .25, H('e0a02a')); [k.box('gloss', x, x + .13, -.1, .03, z, z + .13, BRIGHT[i % 9]) for i, (x, z) in enumerate(((-.42, .25), (-.28, .25), (-.35, .38), (.28, .25)))]; c = H('8d5a30')
    with k.at(.05, 0, .25, 0, 1.3): k.ball('velvet', 0, 0, .1, .09, .08, .1, c, 16); k.ball('velvet', 0, -.02, .24, .07, .065, .065, c * 1.1, 16); [k.ball('velvet', q * .055, 0, .295, .025, .015, .025, c, 10) for q in (-1, 1)]; [k.ball('velvet', q * .08, -.05, .13, .03, .05, .03, c, 10) for q in (-1, 1)]; [k.ball('velvet', q * .06, -.09, .035, .035, .06, .035, c, 10) for q in (-1, 1)]; k.ball('velvet', 0, -.08, .225, .03, .025, .022, CREAM, 10); [k.ball('gloss', q * .025, -.08, .26, .008, col=BLACK, seg=6) for q in (-1, 1)]
def main():
    os.makedirs(opt['out'], exist_ok=True); sc = bpy.context.scene; r = sc.render; r.engine = 'CYCLES'; c = sc.cycles; c.device = 'CPU'; c.samples = int(opt['spp']); c.use_adaptive_sampling = True; c.use_denoising = True; c.max_bounces = 6; r.film_transparent = True; r.resolution_x = r.resolution_y = int(opt['px']); r.threads_mode = 'FIXED'; r.threads = int(opt['threads'])
    sc.view_settings.view_transform = 'Standard'; r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND').inputs[0].default_value = (.95, .97, 1, 1); next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND').inputs[1].default_value = .55
    kit.M['checkr'] = (None, 1, .85, 0, 0); mk = kit.material
    def material(name):
        m = mk('fabric' if name == 'checkr' else name)
        if name == 'checkr':   # red and white squares, by where a point is
            m.name = 'checkr'; t = m.node_tree; N, L = t.nodes, t.links; g = N.new('ShaderNodeTexCoord'); s = N.new('ShaderNodeTexChecker'); s.inputs['Scale'].default_value = 16; s.inputs['Color1'].default_value = (.62, .03, .03, 1); s.inputs['Color2'].default_value = (.85, .82, .76, 1); L.new(g.outputs['Object'], s.inputs[0]); p = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); L.new(s.outputs[0], p.inputs['Base Color'])
        return m
    kit.material = material
    for i, (n, size) in enumerate(NAMES):
        if opt['only'] and str(i) not in opt['only'].split(',') and n not in opt['only'].split(','): continue
        for o in list(bpy.data.objects): bpy.data.objects.remove(o)
        try:
            k = kit.Kit(100 + i, 5, 3.4, 6); globals()['T_' + n](k); k.bake()
            def lamp(p, e, s, col): l = bpy.data.lights.new('l', 'AREA'); l.energy = e; l.size = s; l.color = col; o = bpy.data.objects.new('l', l); o.location = p; import mathutils; o.rotation_euler = (mathutils.Vector((0, 0, .6)) - mathutils.Vector(p)).to_track_quat('-Z', 'Y').to_euler(); o.visible_camera = False; sc.collection.objects.link(o)
            lamp((-1.6, -2.6, 2.8), 85, 1.2, (1, .93, .84)); lamp((1.4, .9, 2.9), 45, .5, (1, .85, .66))
            t = math.radians(7); d = 6.0; cam = bpy.data.cameras.new('c'); cam.lens_unit = 'FOV'; cam.angle = 2 * math.atan(size / 2 / d); o = bpy.data.objects.new('c', cam); z = size / 2; o.location = (0, -d * math.cos(t), z + d * math.sin(t)); o.rotation_euler = (math.radians(90) - t, 0, 0); sc.collection.objects.link(o); sc.camera = o
            r.filepath = f"{opt['out']}/{n}.png"; bpy.ops.render.render(write_still=True); print('THING', n, flush=True)
        except Exception: import traceback; print('FAILED', n, traceback.format_exc()[-500:], flush=True)
main()
