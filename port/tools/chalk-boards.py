#!/usr/bin/env python3
"""chalk-boards.py -- the sandwich boards' faces (12 texts and more a city) and the printed fronts of the machines by a corner shop's door: assets/signs/boards-CITY.png, 4 x 5 cells of 256 x 384.
Cells 0-15 boards, 16-19 fronts (San Francisco: ice, drinks machine, propane, water; Paris: drinks fridge, gas cage, crate, -). All words and names are ours. geo/shop_goods_mesh.hpp G_BOARD shows them.
Fonts: build/poi-src/fonts (free, licences in assets/signs/licences). python3 tools/chalk-boards.py [sheet.jpg]"""
import math, random, sys
LANG = {"paris-centre": "fr", "san-francisco": "en"}   # a sheet belongs to the language
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont
W, H, S = 256, 384, 3
F = 'build/poi-src/fonts/'
def font(n, s): return ImageFont.truetype(f'{F}{n}/{n}.ttf', int(s * S))
HAND, THIN, PEN, PRINT = 'caveatbrush', 'amaticsc', 'permanentmarker', 'oswald'
WHITE, YEL, PINK, BLUE, GRN, ORG = (226, 224, 212), (242, 206, 88), (236, 146, 160), (142, 192, 226), (150, 206, 150), (238, 160, 84)
def arc(cx, cy, rx, ry, a, b, n=22): return [(cx + rx * math.cos(math.radians(a + (b - a) * i / n)), cy + ry * math.sin(math.radians(a + (b - a) * i / n))) for i in range(n + 1)]
D = {  # little drawings in a box of 100 x 60, middle (0, 0), y down
 'cup': [[(-26, -12), (-20, 22), (14, 22), (20, -12), (-26, -12)], arc(22, 2, 11, 9, -80, 90), [(-34, 28), (28, 28)]] + [[(x, -18), (x + 4, -23), (x - 2, -28), (x + 3, -34)] for x in (-14, -2, 10)],
 'croissant': [arc(0, 22, 42, 36, 180, 360), arc(0, 26, 20, 16, 190, 350), [(-42, 22), (-20, 24)], [(42, 22), (20, 24)], [(-14, 12), (-24, -8)], [(14, 12), (24, -8)], [(-5, 10), (-8, -13)], [(5, 10), (8, -13)]],
 'glass': [arc(0, -8, 17, 24, 0, 180), [(-17, -8), (-13, -32), (13, -32), (17, -8)], [(0, 16), (0, 32)], [(-13, 33), (13, 33)], [(-16, -8), (16, -8)]],
 'pot': [[(-32, -6), (-28, 24), (28, 24), (32, -6), (-32, -6)], [(-36, -10), (36, -10)], arc(0, -10, 28, 12, 180, 360), arc(0, -25, 4, 4, 0, 360), [(-32, 2), (-42, 2)], [(32, 2), (42, 2)]],
 'fish': [arc(-6, 0, 32, 15, 0, 360), [(24, -4), (42, -16), (38, 0), (42, 16), (24, 4)], arc(-24, -4, 2, 2, 0, 360), arc(-14, 0, 6, 11, -70, 70), arc(2, 0, 5, 9, -70, 70)],
 'bread': [arc(0, 10, 40, 24, 180, 360), [(-40, 10), (-36, 24), (36, 24), (40, 10)], [(-20, -6), (-12, 6)], [(-4, -10), (4, 4)], [(12, -8), (20, 6)]],
 'bike': [arc(-24, 12, 17, 17, 0, 360), arc(24, 12, 17, 17, 0, 360), [(-24, 12), (-10, -12), (16, -12), (-2, 12), (-24, 12)], [(-2, 12), (-13, -18), (-20, -18), (-7, -18)], [(24, 12), (14, -22), (24, -24)]],
 'cat': [arc(0, 8, 26, 21, 0, 360), [(-23, -2), (-24, -26), (-9, -12)], [(23, -2), (24, -26), (9, -12)], arc(-9, 4, 4, 2, 0, 180), arc(9, 4, 4, 2, 0, 180), [(-3, 12), (3, 12), (0, 15), (-3, 12)], [(-12, 15), (-40, 11)], [(-12, 18), (-39, 21)], [(12, 15), (40, 11)], [(12, 18), (39, 21)]],
 'dog': [arc(0, 0, 20, 23, 0, 360), arc(-23, 0, 7, 19, 60, 300), arc(23, 0, 7, 19, -120, 120), arc(-7, -5, 2, 2, 0, 360), arc(7, -5, 2, 2, 0, 360), arc(0, 5, 5, 3, 0, 360), arc(0, 9, 8, 7, 10, 170)],
 'sun': [arc(0, 0, 15, 15, 0, 360)] + [[(21 * math.cos(a * .785), 21 * math.sin(a * .785)), (32 * math.cos(a * .785), 32 * math.sin(a * .785))] for a in range(8)],
 'fog': [[(-44 + 8 * k, y)] + [(-44 + 8 * k + i * 6, y + 4 * math.sin(i * 1.3 + k)) for i in range(1, 13)] for k, y in enumerate((-20, -5, 10, 25))],
 'bowl': [arc(0, 0, 36, 28, 0, 180), [(-38, 0), (38, 0)], [(8, -2), (36, -30)], [(15, -2), (43, -26)], [(-20, -8), (-16, -15), (-21, -22), (-17, -30)], [(-6, -8), (-2, -15), (-7, -22), (-3, -30)]],
 'heart': [[(0, 26), (-28, -2), (-30, -16), (-18, -26), (-4, -20), (0, -10), (4, -20), (18, -26), (30, -16), (28, -2), (0, 26)]],
 'arrow': [[(-40, 0), (38, 0)], [(20, -16), (40, 0), (20, 16)]],
}
# (background, [(words, face, size, colour)], drawing, its colour); background: slate, or a painted colour
SL = (30, 33, 32); GREEN = (28, 62, 46); CREAM = (222, 210, 180); NAVY = (32, 46, 74); RED = (128, 34, 30); TEAL = (44, 104, 104)
INK = (40, 36, 34); INKR = (150, 34, 28)
def menu(t, a, b, p, d, c, bg=SL): return (bg, [(t, HAND, 44, c)] + [(x, HAND, 33, WHITE) for x in a] + [('- ' + x if x else ' ', THIN, 34, WHITE) for x in b] + [(p, PEN, 40, c)], d, c)
PARIS = [
 menu('Plat du jour', ['Blanquette', 'de veau'], ['riz, carottes'], '14,50 €', 'pot', YEL), menu('Formule midi', ['Entrée + plat', 'ou plat + dessert'], ['café compris'], '17 €', 'glass', PINK),
 menu('Plat du jour', ['Dos de cabillaud'], ['beurre blanc', 'poireaux'], '16,50 €', 'fish', BLUE), menu('Formule', ['Croque + salade'], ['avec une boisson'], '11,90 €', 'cup', GRN),
 menu('Ce midi', ['Parmentier', 'de canard'], ['salade verte'], '15 €', 'pot', ORG), menu('Goûter', ['Boisson chaude', '+ tarte maison'], ['de 15h à 18h'], '7,50 €', 'croissant', PINK, GREEN),
 menu("L'ardoise", ['Oeufs mayo 5 €', 'Bavette 16 €', 'Île flottante 7 €'], [], 'fait maison', 'heart', YEL), menu('Petit déj', ['Café, jus', 'tartine beurrée'], ["jusqu'à 11h30"], '8,50 €', 'croissant', YEL),
 menu('Apéro', ['Verre de vin', '+ planche'], ['de 17h à 20h'], '12 €', 'glass', PINK), menu('Soupe du jour', ['Potimarron', 'et châtaigne'], ['pain au levain'], '8 €', 'bowl', ORG),
 menu('Plat du jour', ['Saucisse-purée'], ['jus au thym', '(comme mamie)'], '13,50 €', 'pot', GRN), menu('Formule vélo', ['Expresso', '+ tartine'], ['pompe gratuite'], '5 €', 'bike', BLUE),
 (CREAM, [('Terrasse', HAND, 50, INKR), ('au soleil', HAND, 44, INK), ('(sur demande', THIN, 34, INK), ('au soleil)', THIN, 34, INK)], 'sun', INKR), menu('Végétarien', ['Curry de pois', 'chiches'], ['riz, coriandre'], '13 €', 'bowl', GRN),
 (GREEN, [('Ouvert !', PEN, 48, YEL), ('Entrez, le chat', HAND, 34, WHITE), ("s'ennuie", HAND, 38, WHITE)], 'cat', WHITE), menu('Dessert', ['Tarte Tatin', 'crème crue'], ['il en reste 3'], '6,50 €', 'croissant', YEL)]
def joke(bg, lines, d, c, w=WHITE): return (bg, [(t, f, s, c if hi else w) for t, f, s, hi in lines], d, c)
H_, T_, P_ = HAND, THIN, PEN
SF = [
 joke(SL, [('Coffee', P_, 44, 1), ('because the hill', H_, 33, 0), ("isn't getting", H_, 33, 0), ('any flatter', H_, 38, 1)], 'cup', YEL), joke(SL, [("Today's soup:", H_, 36, 1), ('COFFEE', P_, 48, 0), ('(large)', T_, 38, 0)], 'bowl', ORG),
 joke(TEAL, [('It will be sunny', H_, 34, 0), ('two blocks', P_, 34, 1), ('from here', P_, 34, 1)], 'fog', YEL), joke(SL, [('Dogs welcome', P_, 32, 1), ('People also', H_, 38, 0), ('tolerated', H_, 38, 0)], 'dog', PINK),
 joke(SL, [('Our sourdough', H_, 38, 1), ('is older than', H_, 34, 0), ('your start-up', H_, 38, 0)], 'bread', ORG), joke(NAVY, [('Fog delay:', P_, 38, 1), ('have another', H_, 38, 0), ('espresso', H_, 44, 0)], 'cup', BLUE),
 joke(SL, [('Free wifi', H_, 44, 0), ('Costly oat milk', H_, 35, 1), ('Fair is fair', T_, 40, 0)], 'heart', PINK), joke(SL, [('You biked up', H_, 38, 0), ('THAT?', P_, 52, 1), ('Cookie. Now.', H_, 40, 0)], 'bike', GRN),
 joke(CREAM, [('Toast $6', P_, 42, 1), ('Rent did it,', H_, 36, 0), ('not us', H_, 36, 0)], 'bread', INKR, INK), joke(SL, [('Wear layers', P_, 36, 1), ('Eat layers', P_, 38, 0), ('(cake inside)', T_, 40, 0)], 'heart', ORG),
 joke(RED, [('Happy hour', P_, 36, 1), ('4 to 6', H_, 48, 0), ('Smug hour: 7 am', T_, 38, 0)], 'glass', YEL), joke(SL, [('Karma is real', H_, 38, 0), ('So is our', H_, 34, 0), ('banana bread', H_, 40, 1)], 'bread', YEL),
 joke(SL, [('The cat runs', H_, 38, 0), ('this place', H_, 38, 0), ('We just pour', H_, 36, 1)], 'cat', BLUE), joke(SL, [('Iced coffee', P_, 36, 1), ('in July?', H_, 40, 0), ('Tourist!', P_, 42, 0)], 'fog', BLUE),
 joke(GREEN, [('Lunch', P_, 46, 1), ('Soup + half', H_, 38, 0), ('sandwich $13', H_, 38, 0)], 'bowl', YEL), joke(SL, [('Yes,', P_, 44, 1), ('we are open', H_, 40, 0), ('Push harder', H_, 40, 0)], 'arrow', YEL)]

def cell(bg, lines, draw, col, seed):
    r = random.Random(seed); painted = bg != SL; ink = Image.new('RGBA', (W * S, H * S), (0, 0, 0, 0)); d = ImageDraw.Draw(ink); hs = [s * (1.02 if f != THIN else .95) for _, f, s, _ in lines]; room = H - 40 - 84; k = min(1.18, room / sum(hs)); y = 20 + (room - k * sum(hs)) / 2
    up = r.random() < .35; y += 82 if up else 0
    for (t, f, s, c), h in zip(lines, hs):
        q = font(f, s * k); w = q.getlength(t); mx = (W - 34) * S
        if w > mx: q = font(f, s * k * mx / w); w = q.getlength(t)
        lay = Image.new('RGBA', ink.size, (*c, 0)); ImageDraw.Draw(lay).text((W * S / 2 - w / 2 + r.uniform(-4, 4) * S, (y + h * k / 2) * S), t, font=q, fill=(*c, 255), anchor='lm'); ink.alpha_composite(lay.rotate(r.uniform(-1.6, 1.6), Image.BICUBIC, center=(W * S / 2, y * S))); y += h * k
    cy = 56 if up else H - 58
    for ln in D[draw]:
        pts = [((W / 2 + x * 1.15 + r.uniform(-.7, .7)) * S, (cy + yy * 1.05 + r.uniform(-.7, .7)) * S) for x, yy in ln]; d = ImageDraw.Draw(ink); d.line(pts, fill=(*col, 255), width=int(3.4 * S), joint='curve')
        for p in (pts[0], pts[-1]): d.ellipse([p[0] - 1.6 * S, p[1] - 1.6 * S, p[0] + 1.6 * S, p[1] + 1.6 * S], fill=(*col, 255))
    ink = ink.resize((W, H), Image.LANCZOS); out = Image.new('RGB', (W, H), bg); rs = random.Random(seed + 5)
    dust = Image.effect_noise((W // 16, H // 16), 60).resize((W, H), Image.BICUBIC).filter(ImageFilter.GaussianBlur(9)); fine = Image.effect_noise((W, H), 70)
    ghost = ink.getchannel('A').filter(ImageFilter.GaussianBlur(5)); ghost = ImageChops.offset(ghost, 7, -9)   # (what the sponge left)
    veil = ImageChops.add(dust.point(lambda v: max(0, v - 112) * (.5 if painted else .7)), ghost.point(lambda v: v * .10)); out.paste((150, 150, 144) if not painted else tuple(int(v * .7) for v in bg), (0, 0), veil)
    a = ImageChops.multiply(ink.getchannel('A'), fine.point(lambda v: 255 if painted else min(255, max(70, int(v * 1.1 + 90))))); out.paste(ink.convert('RGB'), (0, 0), a); return out

def front(kind, seed=3):
    im = Image.new('RGB', (W * 2, H * 2), (235, 238, 238)); d = ImageDraw.Draw(im); r = random.Random(seed); w, h = im.size
    def say(t, f, s, x, y, c, turn=0):
        q = ImageFont.truetype(f'{F}{f}/{f}.ttf', s); d.text((x, y), t, font=q, fill=c, anchor='mm')
    def bottle(x, y, bw, bh, c, cap):
        d.rounded_rectangle([x, y - bh * .72, x + bw, y], bw * .2, fill=c); d.polygon([(x + bw * .05, y - bh * .7), (x + bw * .36, y - bh * .93), (x + bw * .64, y - bh * .93), (x + bw * .95, y - bh * .7)], fill=c); d.rectangle([x + bw * .33, y - bh, x + bw * .67, y - bh * .92], fill=cap); d.rectangle([x, y - bh * .55, x + bw, y - bh * .27], fill=cap); d.rectangle([x + bw * .14, y - bh * .7, x + bw * .24, y - 3], fill=tuple(min(255, v + 60) for v in c))
    if kind == 'ice':
        d.rectangle([0, 0, w, h], fill=(228, 234, 236)); d.rectangle([0, 0, w, 250], fill=(30, 92, 160)); say('ICE', PEN, 215, w / 2, 120, (240, 246, 250))
        for x in range(8, w, 38): d.polygon([(x, 250), (x + 30, 250), (x + 15, 250 + r.randint(24, 66))], fill=(30, 92, 160))
        d.rounded_rectangle([40, 370, w - 40, h - 40], 14, outline=(150, 160, 166), width=6); say('Polar Pete', HAND, 80, w / 2, 450, (30, 92, 160)); say('7 lb bag  $3.49', PRINT, 48, w / 2, 540, (170, 30, 30)); say('pay inside', HAND, 50, w / 2, 610, (60, 60, 66)); d.rectangle([w - 100, 640, w - 60, 720], fill=(120, 126, 130))
    elif kind == 'drinks':
        for y in range(h): d.line([(0, y), (w, y)], fill=(int(20 + 30 * y / h), int(96 - 40 * y / h), int(120 + 30 * y / h)))
        say('Fizz', HAND, 200, 180, 150, (250, 246, 230)); say('& Friends', HAND, 82, 215, 285, (250, 206, 80)); say('cold. mostly.', HAND, 50, 200, 350, (225, 235, 235))
        for k in range(26): x, y, q = r.randint(10, 350), r.randint(390, 740), r.randint(5, 24); d.ellipse([x, y, x + q, y + q], outline=(150, 206, 214), width=3)
        d.rectangle([376, 40, w - 22, h - 150], fill=(26, 28, 32))
        for k, c in enumerate([(200, 50, 40), (60, 150, 70), (230, 150, 40), (90, 70, 160), (60, 130, 190), (220, 215, 205)]): d.rounded_rectangle([388, 60 + k * 62, w - 34, 108 + k * 62], 6, fill=c)
        d.rectangle([396, 450, 470, 480], fill=(60, 160, 120)); d.rectangle([420, 510, 446, 570], fill=(150, 152, 156)); d.rounded_rectangle([60, h - 120, 350, h - 30], 10, fill=(14, 15, 18))
    elif kind == 'propane':
        d.rectangle([0, 0, w, h], fill=(238, 238, 232)); d.rectangle([0, 0, w, 270], fill=(190, 40, 30)); say('PROPANE', PRINT, 122, w / 2, 135, (250, 250, 246)); say('Swap your empty', PRINT, 62, w / 2, 360, (40, 40, 44)); say('$24', PRINT, 190, w / 2, 520, (190, 40, 30)); say('NO SMOKING', PRINT, 78, w / 2, 690, (40, 40, 44))
    elif kind == 'water':
        d.rectangle([0, 0, w, h], fill=(176, 208, 224)); d.rectangle([0, 240, w, 560], fill=(40, 110, 170)); say('Twin Creeks', HAND, 96, w / 2, 340, (245, 250, 252)); say('spring water  24 x', PRINT, 54, w / 2, 460, (245, 250, 252))
        for x in range(0, w, 64): bottle(x + 6, 232, 52, 215, (200, 224, 236), (60, 120, 180)); bottle(x + 6, h - 4, 52, 190, (200, 224, 236), (60, 120, 180))
    elif kind == 'fridge':
        d.rectangle([0, 0, w, h], fill=(40, 46, 50)); d.rectangle([0, 0, w, 96], fill=(178, 34, 34)); say('Boissons fraîches', HAND, 74, w / 2, 46, (250, 246, 236)); C = [((190, 60, 30), (230, 220, 200)), ((70, 130, 60), (240, 214, 70)), ((230, 150, 40), (250, 240, 220)), ((190, 216, 226), (50, 110, 180)), ((90, 40, 60), (220, 190, 120)), ((60, 40, 30), (190, 40, 36)), ((214, 190, 90), (60, 120, 70))]
        for k in range(5):
            y = 224 + k * 134; x = 14
            while x < w - 46:
                c, cap = r.choice(C); bw = r.choice([40, 46]); n = r.randint(2, 4); hh = r.choice([84, 104, 112])
                for _ in range(n):
                    if x < w - bw: bottle(x, y - 6, bw - 5, hh, c, cap); x += bw
            d.rectangle([0, y - 6, w, y + 6], fill=(214, 220, 222))
            for x in range(30, w, 120): d.rectangle([x, y - 5, x + 50, y + 14], fill=(246, 226, 90))
    elif kind == 'gaz':
        d.rectangle([0, 0, w, h], fill=(238, 238, 232)); d.rectangle([0, 0, w, 270], fill=(34, 78, 140)); say('GAZ', PRINT, 200, w / 2, 125, (250, 250, 246)); say('butane - propane', PRINT, 62, w / 2, 350, (40, 40, 44)); say('Échange 13 kg', PRINT, 72, w / 2, 470, (34, 78, 140)); say('voir à la caisse', HAND, 66, w / 2, 575, (60, 60, 66)); say('DÉFENSE DE FUMER', PRINT, 60, w / 2, 700, (180, 34, 30))
    else:
        d.rectangle([0, 0, w, h], fill=(200, 190, 170)); say('Limonade', HAND, 110, w / 2, 260, (150, 40, 34)); say('des Buttes', HAND, 90, w / 2, 400, (40, 70, 50))
    return im.resize((W, H), Image.LANCZOS)

for city, L, FR in (('paris-centre', PARIS, ['fridge', 'gaz', 'crate', 'crate']), ('san-francisco', SF, ['ice', 'drinks', 'propane', 'water'])):
    assert len(L) == 16; page = Image.new('RGB', (W * 4, H * 5))
    for i, q in enumerate(L): page.paste(cell(*q, seed=i * 7 + 3), (i % 4 * W, i // 4 * H))
    for i, k in enumerate(FR): page.paste(front(k), (i * W, 4 * H))
    page.save(f'assets/signs/boards-{LANG[city]}.png', optimize=True)
if len(sys.argv) > 1:
    s = Image.new('RGB', (1000, 940))
    for i, c in enumerate(('paris-centre', 'san-francisco')): s.paste(Image.open(f'assets/signs/boards-{LANG[c]}.png').resize((500, 937), Image.LANCZOS), (i * 500, 0))
    s.save(sys.argv[1], quality=80)
