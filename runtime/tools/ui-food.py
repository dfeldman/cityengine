#!/usr/bin/env python3
"""The pictures on the delivery cards: the emoji the kitchens' items name (runtime/data/cities/*/restaurants.json), Noto Emoji's artwork, one small atlas.
  python3 runtime/tools/ui-food.py          fetches what runtime/build/noto-emoji lacks (github.com/googlefonts/noto-emoji, the commit below), writes
                                         runtime/assets/ui/food.png and runtime/engine/app/ui/food_index.hpp (both built into the program: engine/CMakeLists.txt)
Run it again when a kitchen gets an item with a new emoji. Licence: runtime/ASSETS.md, "Pictures on the delivery cards"."""
import json, os, urllib.request
from PIL import Image
REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
COMMIT = '3f09871afd5de7289104b2feb6192f5c196af32a'
CELL, COLS, PAD = 80, 8, 2          # pixels of a cell, cells in a row, the empty edge that keeps neighbours out of the filter
EXTRA = ['\U0001F4E6', '\U0001F37D']  # a parcel (a job without an item), the plate (an item without a picture)
found = set(EXTRA)
for f in ('san-francisco', 'paris-centre'):
    for r in json.load(open(f'{REPO}/runtime/data/cities/{f}/restaurants.json'))['restaurants']:
        found |= {i['emoji'].replace('\ufe0f', '') for i in r['items']}
names = EXTRA + sorted(found - set(EXTRA)); cache = f'{REPO}/runtime/build/noto-emoji'; os.makedirs(cache, exist_ok=True)
rows = -(-len(names) // COLS); atlas = Image.new('RGBA', (CELL * COLS, CELL * rows))
for i, e in enumerate(names):
    f = 'emoji_u' + '_'.join(f'{ord(c):04x}' for c in e) + '.png'; p = f'{cache}/{f}'
    if not os.path.exists(p):
        with urllib.request.urlopen(f'https://raw.githubusercontent.com/googlefonts/noto-emoji/{COMMIT}/2D/png/128/{f}') as r: d = r.read()
        assert d[:8] == b'\x89PNG\r\n\x1a\n' and len(d) < 200000, f; open(p, 'wb').write(d)
    im = Image.open(p).convert('RGBA'); im.thumbnail((CELL - 2 * PAD, CELL - 2 * PAD), Image.LANCZOS)
    atlas.paste(im, (i % COLS * CELL + (CELL - im.width) // 2, i // COLS * CELL + (CELL - im.height) // 2))
os.makedirs(f'{REPO}/runtime/assets/ui', exist_ok=True); out = f'{REPO}/runtime/assets/ui/food.png'; atlas.save(out, optimize=True)
with open(f'{REPO}/runtime/engine/app/ui/food_index.hpp', 'w') as h:
    h.write('#pragma once\n// written by runtime/tools/ui-food.py: the cells of runtime/assets/ui/food.png, left to right, top to bottom\n'
            f'namespace app::ui {{ constexpr int FOOD_COLS = {COLS}, FOOD_ROWS = {rows}, FOOD_N = {len(names)};\nconstexpr const char* FOOD[FOOD_N] = {{' + ', '.join(json.dumps(n, ensure_ascii=False) for n in names) + '}; }\n')
print(f'{len(names)} pictures, {atlas.size[0]}x{atlas.size[1]}, {os.path.getsize(out) // 1024} KB')
