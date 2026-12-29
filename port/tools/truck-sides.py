#!/usr/bin/env python3
"""tools/truck-sides.py — the painted sides of the delivery trucks: tools/truck-sides.txt (who, what they say, which half is for words) + the pictures (flux.py, build/truck-sides/truck_<city>-<id>.png)
-> build/truck-sides/<city>.jpg, COLS x ROWS panels, left to right, top to bottom, in the list's order.   python3 tools/truck-sides.py [--part]   (--part: leave out what has no picture yet)
Every company is invented. The sheets are not for git (assetmgr)."""
import os, sys
from PIL import Image, ImageDraw, ImageFont, ImageStat
PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); D = PORT + '/build/truck-sides'; F = PORT + '/engine/third_party/fonts/OpenSans-'
W, H, COLS, ROWS = 608, 256, 4, 8          # a panel; a sheet is 2432 x 2048
EDGE = .055                                # of the half's width: kept free round the words
NAME, LINE = 62, 25                        # px at most, at SCALE 1
SCALE = 2                                  # drawn so much larger, then made small
def font(kind, px): return ImageFont.truetype(F + kind + '.ttf', px)
def wide(f, t): return f.getlength(t)
def broken(t, f, most):                    # into lines no wider than most
    out = ['']
    for w in t.split():
        q = (out[-1] + ' ' + w).strip()
        if wide(f, q) <= most or not out[-1]: out[-1] = q
        else: out.append(w)
    return out
def even(t, f, n):                          # the same number of lines, the widest as narrow as it can be: no word left alone
    w = t.split()
    if n != 2 or len(w) < 3: return broken(t, f, 1e9) if n == 1 else [' '.join(w[:1]), ' '.join(w[1:])]
    return min(([' '.join(w[:i]), ' '.join(w[i:])] for i in range(1, len(w))), key=lambda b: max(wide(f, l) for l in b))
def fit(t, kind, px, most, lines):         # the largest size at which it takes so few lines, none too wide
    while px > 14:
        f = font(kind, px); b = broken(t, f, most)
        if len(b) <= lines and all(wide(f, l) <= most for l in b): return f, even(t, f, len(b))
        px -= 2
    return f, b
def panel(im, name, line, side):
    im = im.convert('RGB').resize((W * SCALE, H * SCALE), Image.LANCZOS); half = W * SCALE // 2; x0 = 0 if side == 'left' else half; e = int(half * EDGE); most = half - 2 * e
    r, g, b = ImageStat.Stat(im.crop((x0 + e, e, x0 + half - e, H * SCALE - e))).median; light = .3 * r + .6 * g + .1 * b
    ink = (250, 247, 238) if light < 140 else tuple(int(c * .22) for c in (r, g, b)); d = ImageDraw.Draw(im)
    a, A = fit(name, 'ExtraBold', NAME * SCALE, most, 2); c, C = fit(line, 'SemiBold', LINE * SCALE, most, 2); ha, hc = a.size * 1.04, c.size * 1.25; gap = a.size * .32
    y = (H * SCALE - (ha * len(A) + gap + hc * len(C))) / 2 - a.size * .12; cx = x0 + half / 2
    for l in A: d.text((cx, y), l, ink, a, 'ma'); y += ha
    y += gap
    for l in C: d.text((cx, y), l, ink, c, 'ma'); y += hc
    return im.resize((W, H), Image.LANCZOS)
def main():
    rows = [[q.strip() for q in l.split('|')] for l in open(PORT + '/tools/truck-sides.txt') if l.strip() and l[0] != '#']; miss = 0
    for city in ('sf', 'fr'):
        L = [r for r in rows if r[0] == city]; assert len(L) == COLS * ROWS, (city, len(L)); sheet = Image.new('RGB', (W * COLS, H * ROWS), (200, 200, 200))
        for i, (_, i_d, name, line, side, _p) in enumerate(L):
            p = f'{D}/truck_{city}-{i_d}.png'
            if not os.path.exists(p): miss += 1; print('no picture', p) if '--part' not in sys.argv else None; continue
            sheet.paste(panel(Image.open(p), name, line, side), (i % COLS * W, i // COLS * H))
        sheet.save(f'{D}/{city}.jpg', quality=88); print(f'{city}.jpg {sheet.width} x {sheet.height}, {os.path.getsize(f"{D}/{city}.jpg") / 1e6:.2f} MB'); sheet.save(f'{PORT}/assets/cars/sides-{'en' if city == 'sf' else city}.webp', quality=84, method=6)
    if miss and '--part' not in sys.argv: sys.exit(1)
main()
