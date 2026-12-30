#!/usr/bin/env python3
"""pack.py -- tone.py's pictures -> what the game loads: public/shop-interiors/<city>.webp (the layers, room * 3 + layer, COLS across), <city>-depth.webp (one cell a room, lossless),
<city>-m.webp / -m-depth.webp (a phone's, half the size), and runtime/geo/shop_rooms.hpp (which rooms there are).   python3 tools/shop-interiors/pack.py DIR [--partial] [--q=84]"""
import json, os, subprocess, sys
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.normpath(HERE + '/../..'); OUT = f'{REPO}/public/shop-interiors'; D = sys.argv[1]; Q = next((a[4:] for a in sys.argv if a.startswith('--q=')), '84'); QM = '80'
COLS, ACOLS, NAMES = 12, 8, ('french', 'american')
os.makedirs(OUT, exist_ok=True); runs = {}; phone = {}; size = None
FRESH = {'living': 2, 'desks': 1, 'lobby': 1, 'mall': 1, 'kitchen': 1, 'bedroom': 1}   # a phone has PER rooms of a kind at most (some take no more than 256 layers): this one and the last
PER = 2
NOPHONE = {'hotelbar', 'cocktail', 'dive', 'sportsbar', 'winebar', 'dimsum', 'sushi', 'whitecloth', 'inn', 'mhotel', 'tower', 'musehall'}   # kinds a phone goes without (its cap on memory): geo/shop_interiors.hpp insteadOf() names what stands in
NOPHONE_ROOM = {('american', 'gallery2'), ('american', 'gallery3'), ('american', 'hotel1')}
def webp(im, name, *how):
    t = f'{D}/_sheet.png'; im.save(t, compress_level=1); subprocess.run(['cwebp', '-quiet', '-mt', *how, t, '-o', f'{OUT}/{name}.webp'], check=True); os.remove(t); print(f'{name}.webp {im.width} x {im.height}, {os.path.getsize(f"{OUT}/{name}.webp") / 1e6:.2f} MB')
for city in NAMES:
    L = [r for r in json.load(open(f'{D}/{city}.json'))] if os.path.exists(f'{D}/{city}.json') else []; first = {k: i for i, (_, k) in reversed(list(enumerate(L)))}; L.sort(key=lambda r: first[r[1]]); have = [r for r in L if os.path.exists(f'{D}/{city}/{r[0]}_d.png')]   # (a kind's rooms side by side)
    if len(have) < len(L) and '--partial' not in sys.argv: sys.exit(f'{city}: no pictures of {[r[0] for r in L if r not in have]}')
    def runsof(rs):
        o = []
        for i, (rid, kind) in enumerate(rs):
            if o and o[-1][0] == kind: o[-1][2] += 1
            else: o.append([kind, i, 1])
        return o
    few = []
    slim = [r for r in have if r[1] not in NOPHONE and (city, r[0]) not in NOPHONE_ROOM]
    for k, i, n in runsof(slim): f = min(FRESH.get(k, 0), n - 2); few += slim[i:i + n] if n <= PER else [slim[i + f], slim[i + n - 1]]
    runs[city], phone[city] = runsof(have), runsof(few); assert len(few) * 3 <= 256, f'{city}: {len(few)} rooms are too many for a phone'
    if not have: continue
    op = lambda r, k: Image.open(f'{D}/{city}/{r[0]}_{k}.png').convert('RGBA'); w, h = op(have[0], 0).size; aw, ah = op(have[0], 'd').size; size = (w, h, aw, ah)
    for m, have in ((1, have), (2, few)):
        n = len(have) * 3
        cw, ch, a, b = w // m, h // m, aw // m, ah // m; sh = Image.new('RGBA', (COLS * cw, (n + COLS - 1) // COLS * ch)); dp = Image.new('RGBA', (ACOLS * a, (len(have) + ACOLS - 1) // ACOLS * b))
        for i, r in enumerate(have):
            for l in range(3): im = op(r, l); j = i * 3 + l; sh.paste(im if m == 1 else im.resize((cw, ch), Image.BOX), (j % COLS * cw, j // COLS * ch))
            im = op(r, 'd'); dp.paste(im if m == 1 else im.resize((a, b), Image.NEAREST), (i % ACOLS * a, i // ACOLS * b))
        e = '-m' if m == 2 else ''; webp(sh, city + e, '-q', Q if m == 1 else QM, '-alpha_q', '90', '-exact', '-sharp_yuv'); webp(dp, city + e + '-depth', '-near_lossless', '60', '-exact')
w, h, aw, ah = size
run = lambda c, runs=runs: ', '.join(f'{{"{k}", {a}, {n}}}' for k, a, n in runs[c]) or '{"", 0, 0}'
open(f'{REPO}/runtime/geo/shop_rooms.hpp', 'w').write(f'''// shop_rooms.hpp -- written by tools/shop-interiors/pack.py: the rooms in public/shop-interiors/<city>.webp, by kind. Do not edit.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace geo {{
namespace shop_interiors {{
constexpr int ROOM_LAYERS = 3, ROOM_COLS = {COLS}, ROOM_PX_W = {w}, ROOM_PX_H = {h}, AUX_COLS = {ACOLS}, AUX_PX_W = {aw}, AUX_PX_H = {ah};   // (a phone's sheets, -m, are half of each, with fewer rooms: phoneSheet)
inline bool phoneSheet = false;   // set before anything asks for a room (shop_interiors_port.h init)
struct RoomRun {{ const char* kind; int first, count; }};
/** city 0 Paris, 1 San Francisco */
inline const std::vector<RoomRun>& roomRuns(int city) {{
  static const std::vector<RoomRun> frenchSet{{{run('french')}}};
  static const std::vector<RoomRun> americanSet{{{run('american')}}};
  static const std::vector<RoomRun> frenchM{{{run('french', phone)}}};
  static const std::vector<RoomRun> americanM{{{run('american', phone)}}};
  return phoneSheet ? (city ? americanM : frenchM) : city ? americanSet : frenchSet;
}}
inline int roomCount(int city) {{ const auto& r = roomRuns(city); return r.back().first + r.back().count; }}
/** first room and count of a kind; count 0: the city has none */
inline std::pair<int, int> roomsOf(int city, const std::string& kind) {{ for (const RoomRun& r : roomRuns(city)) if (kind == r.kind) return {{r.first, r.count}}; return {{0, 0}}; }}
}}  // namespace shop_interiors
}}  // namespace geo
'''); print('rooms:', {c: sum(r[2] for r in runs[c]) for c in NAMES})
