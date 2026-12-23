#!/usr/bin/env python3
"""pack.py -- tone.py's pictures -> what the game loads: public/shop-interiors/<city>.webp (the layers, room * 3 + layer, COLS across), <city>-depth.webp (one cell a room, lossless),
<city>-m.webp / -m-depth.webp (a phone's, half the size), and port/geo/shop_rooms.hpp (which rooms there are).   python3 tools/shop-interiors/pack.py DIR [--partial] [--q=84]"""
import json, os, subprocess, sys
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.normpath(HERE + '/../..'); OUT = f'{REPO}/public/shop-interiors'; D = sys.argv[1]; Q = next((a[4:] for a in sys.argv if a.startswith('--q=')), '84'); QM = '80'
COLS, ACOLS, NAMES = 12, 8, ('paris', 'sf')
os.makedirs(OUT, exist_ok=True); runs = {}; size = None
def webp(im, name, *how):
    t = f'{D}/_sheet.png'; im.save(t, compress_level=1); subprocess.run(['cwebp', '-quiet', '-mt', *how, t, '-o', f'{OUT}/{name}.webp'], check=True); os.remove(t); print(f'{name}.webp {im.width} x {im.height}, {os.path.getsize(f"{OUT}/{name}.webp") / 1e6:.2f} MB')
for city in NAMES:
    L = [r for r in json.load(open(f'{D}/{city}.json'))] if os.path.exists(f'{D}/{city}.json') else []; have = [r for r in L if os.path.exists(f'{D}/{city}/{r[0]}_d.png')]
    if len(have) < len(L) and '--partial' not in sys.argv: sys.exit(f'{city}: no pictures of {[r[0] for r in L if r not in have]}')
    runs[city] = []
    for i, (rid, kind) in enumerate(have):
        if runs[city] and runs[city][-1][0] == kind: runs[city][-1][2] += 1
        else: assert all(k[0] != kind for k in runs[city]), f'{city}: {kind} is in two runs'; runs[city].append([kind, i, 1])
    if not have: continue
    op = lambda r, k: Image.open(f'{D}/{city}/{r[0]}_{k}.png').convert('RGBA'); w, h = op(have[0], 0).size; aw, ah = op(have[0], 'd').size; size = (w, h, aw, ah); n = len(have) * 3
    for m in (1, 2):
        cw, ch, a, b = w // m, h // m, aw // m, ah // m; sh = Image.new('RGBA', (COLS * cw, (n + COLS - 1) // COLS * ch)); dp = Image.new('RGBA', (ACOLS * a, (len(have) + ACOLS - 1) // ACOLS * b))
        for i, r in enumerate(have):
            for l in range(3): im = op(r, l); j = i * 3 + l; sh.paste(im if m == 1 else im.resize((cw, ch), Image.BOX), (j % COLS * cw, j // COLS * ch))
            im = op(r, 'd'); dp.paste(im if m == 1 else im.resize((a, b), Image.NEAREST), (i % ACOLS * a, i // ACOLS * b))
        e = '-m' if m == 2 else ''; webp(sh, city + e, '-q', Q if m == 1 else QM, '-alpha_q', '90', '-exact', '-sharp_yuv'); webp(dp, city + e + '-depth', '-near_lossless', '60', '-exact')
w, h, aw, ah = size
run = lambda c: ', '.join(f'{{"{k}", {a}, {n}}}' for k, a, n in runs[c]) or '{"", 0, 0}'
open(f'{REPO}/port/geo/shop_rooms.hpp', 'w').write(f'''// shop_rooms.hpp -- written by tools/shop-interiors/pack.py: the rooms in public/shop-interiors/<city>.webp, by kind. Do not edit.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace geo {{
namespace shop_interiors {{
constexpr int ROOM_LAYERS = 3, ROOM_COLS = {COLS}, ROOM_PX_W = {w}, ROOM_PX_H = {h}, AUX_COLS = {ACOLS}, AUX_PX_W = {aw}, AUX_PX_H = {ah};   // (a phone's sheets, -m, are half of each)
struct RoomRun {{ const char* kind; int first, count; }};
/** city 0 Paris, 1 San Francisco */
inline const std::vector<RoomRun>& roomRuns(int city) {{
  static const std::vector<RoomRun> paris{{{run('paris')}}};
  static const std::vector<RoomRun> sf{{{run('sf')}}};
  return city ? sf : paris;
}}
inline int roomCount(int city) {{ const auto& r = roomRuns(city); return r.back().first + r.back().count; }}
/** first room and count of a kind; count 0: the city has none */
inline std::pair<int, int> roomsOf(int city, const std::string& kind) {{ for (const RoomRun& r : roomRuns(city)) if (kind == r.kind) return {{r.first, r.count}}; return {{0, 0}}; }}
}}  // namespace shop_interiors
}}  // namespace geo
'''); print('rooms:', {c: sum(r[2] for r in runs[c]) for c in NAMES})
