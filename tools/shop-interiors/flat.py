#!/usr/bin/env python3
"""flat.py -- the browser's rooms: each room of the phone's sheet (<city>-m.webp, pack.py) in one flat picture, what stands free and the window's display laid over the shell.
  python3 -I tools/shop-interiors/flat.py        writes public/shop-interiors/<city>-web.webp (HIGH, 320 x 216 a room) and <city>-web-s.webp (MIDDLE, 160 x 108). Run it after pack.py.
Read by runtime/godot/src/shop_interiors_port.h (browser only), looked at once a pixel by runtime/engine/tools/lite_shaders.py (toldRoom_)."""
import os, re
from PIL import Image
P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); W, H, COLS, FLAT = 320, 216, 12, 9
src = open(P + '/runtime/geo/shop_rooms.hpp').read()
for city, name in (('french', 'frenchM'), ('american', 'americanM')):
    runs = re.findall(r'\{"(\w+)", (\d+), (\d+)\}', re.search(name + r'\{(.*)\};', src)[1]); n = int(runs[-1][1]) + int(runs[-1][2])
    s = Image.open('%s/public/shop-interiors/%s-m.webp' % (P, city)).convert('RGBA'); assert s.size[0] == W * COLS and s.size[1] // H * COLS >= n * 3, s.size
    o = Image.new('RGB', (W * FLAT, H * -(-n // FLAT)))
    for r in range(n):
        c = None
        for l in range(3):
            i = r * 3 + l; q = s.crop((i % COLS * W, i // COLS * H, i % COLS * W + W, i // COLS * H + H)); a = q.split()[3]; q = q.convert('RGB'); c = q if c is None else Image.composite(q, c, a)
        o.paste(c, (r % FLAT * W, r // FLAT * H))
    for tail, k in (('-web', 1), ('-web-s', 2)):
        f = '%s/public/shop-interiors/%s%s.webp' % (P, city, tail); (o if k == 1 else o.resize((o.width // 2, o.height // 2), Image.LANCZOS)).save(f, quality=82, method=6); print(city, n, 'rooms', o.width // k, o.height // k, os.path.getsize(f) // 1000, 'kB')
