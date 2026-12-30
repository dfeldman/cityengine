#!/usr/bin/env python3
"""look.py -- what each room of rooms.py is made of, without a render: runtime/geo/shop_room_look.hpp (its colours by surface, its lamps, how much of the floor behind the glass is free).
python3 tools/shop-interiors/look.py [--list]     after pack.py (it follows the order of runtime/geo/shop_rooms.hpp)"""
import collections, json, os, re, sys, types
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); PORT = os.path.normpath(HERE + '/../../runtime'); sys.path.insert(0, HERE)
sys.modules['bpy'] = types.ModuleType('bpy')   # (nothing is drawn here)
import kit, props, rooms
LOG = []
def spy(name, note):   # every module that took the prop by name gets the noting one
    for m in (props, rooms, rooms.rooms_more, rooms.rooms_home, rooms.rooms_fast):
        if hasattr(m, name):
            f = getattr(m, name)
            def g(k, *a, _f=f, **kw): LOG.append(note(k, *a, **kw)); return _f(k, *a, **kw)
            setattr(m, name, g)
arr = lambda c: np.asarray(c, float)
BRICK = arr((.36, .13, .085))   # the bricks' own colour: the other textures are near white
def _shell(k, floor='herring', fc=props.OAK, wall=('paint', props.H('e9e2d2')), dado=None, dh=1.05, ceil=None, cornice=True, back=None, left=None, right=None, skirting=None, panels=None, **kw): return ('shell', floor, arr(fc), (left or wall)[0], arr((left or wall)[1]), None if dado is None else arr(dado[1]), dh)
spy('shell', _shell)
spy('banquette', lambda k, w, c=props.H('6a1f1c'), h=1.05, wood=props.WALNUT: ('seat', 3.0 * w, arr(c)))
spy('chair', lambda k, x, y, rot=0, kind='bentwood', c=props.WALNUT, seat=None: ('seat', .5, arr(c if seat is None else seat)))
spy('stool', lambda k, x, y, h=.75, c=props.WALNUT, m='wood', seat=None: ('seat', .3, arr(c if seat is None else seat)))
spy('armchair', lambda k, x, y, rot=0, c=props.H('7a5a3a'), w=.75, m='leather': ('seat', 1.0, arr(c)))
spy('sofa', lambda k, x, y, rot=0, w=2.0, c=props.H('274038'), m='velvet', cush=(), **kw: ('seat', 2.5, arr(c)))
DIM = {'lobby': (12, 8.5, 15), 'mall': (12, 8.5, 15), **rooms.rooms_more.HALLS}
def look(kind, fn, v, seed, paris):
    LOG.clear(); W, H, D = DIM.get(kind, (5.0, 3.4, 6.0)); k = kit.Kit(seed, W, H, D); fn(k, v, paris)
    sh = next((q for q in LOG if q[0] == 'shell'), ('shell', '', arr([.5] * 3), '', arr([.7] * 3), None, 1.05)); seats = collections.defaultdict(float)
    for q in LOG:
        if q[0] == 'seat': seats[tuple(np.round(np.minimum(q[2], 1), 3))] += q[1]
    near, disp = D, 0.0
    for (layer, mat), parts in k.b.items():
        for V, F, *_ in parts:
            c = V[(abs(V[:, 0]) < W / 2 - .35) & (V[:, 2] > .06) & (V[:, 2] < 2.4)]
            if len(c): near, disp = (near, max(disp, float(c[:, 1].max()))) if layer == 2 else (min(near, float(c[:, 1].min())), disp)
    L = []
    for p, w, size, col, aim, sy in k.lights:   # the strongest first, near ones as one
        p = arr(p[:3]); m = next((q for q in L if np.linalg.norm(q[0] - p) < .5), None)
        if m: m[1] += w
        else: L.append([p, w, arr(col)])
    return dict(floor=sh[2], floorOf=sh[1], wall=np.minimum(sh[4] * (BRICK if sh[3] == 'brick' else 1), 1), wallOf=sh[3], dado=sh[5], seat=arr(max(seats, key=seats.get)) if seats else None, clear=near, display=disp, light=(lambda c: c / c.max())(sum(q[1] * q[2] for q in L)) if L else arr([1, 1, 1]), lamps=sorted(L, key=lambda q: -q[1])[:6])
src = open(f'{PORT}/geo/shop_rooms.hpp').read(); SRC = open(HERE + '/pack.py').read(); NOPHONE, NOPHONE_ROOM = (eval(re.search(rf'^{q} = (\{{.*?\}})', SRC, re.M).group(1)) for q in ('NOPHONE', 'NOPHONE_ROOM')); FRESH = eval(re.search(r'^FRESH = (\{.*?\})', open(HERE + '/pack.py').read(), re.M).group(1))
runs = {n: [(a, int(b), int(c)) for a, b, c in re.findall(r'\{"(\w+)", (\d+), (\d+)\}', re.search(rf'RoomRun> {n}\{{(.*?)\}};', src).group(1))] for n in ('french', 'american', 'frenchM', 'americanM')}
def srgb(c): c = np.clip(c, 0, 1); return np.where(c < .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)
def code(c): return -1 if c is None else int(np.dot(np.round(srgb(c) * 255), (65536, 256, 1)))
hx = lambda c: '      -' if c is None else '#%06x' % code(c)
out = {}
for city in ('french', 'american'):
    by = collections.defaultdict(list)
    for rid, kind, fn, v, seed in rooms.ROOMS[city]: by[kind].append((rid, kind, fn, v, seed))
    looks = {}
    for kind, first, n in runs[city]:
        assert n == len(by[kind]), (city, kind, n, len(by[kind]))
        for i, r in enumerate(by[kind]): looks[first + i] = (r[0], look(*r[1:], city == 'french'))
    out[city] = [looks[i] for i in range(len(looks))]; few = []
    for kind, first, n in runs[city]:   # as pack.py
        slim = [i for i in range(first, first + n) if kind not in NOPHONE and (city, looks[i][0]) not in NOPHONE_ROOM]; n = len(slim); f = min(FRESH.get(kind, 0), n - 2); few += slim if n <= 2 else [slim[f], slim[-1]]
    assert len(few) == sum(r[2] for r in runs[city + 'M']); out[city + 'M'] = [looks[i] for i in few]
if '--list' in sys.argv:
    for city in ('french', 'american'):
        for i, (rid, q) in enumerate(out[city]): print(f"{city:5} {i:3} {rid:13} wall {hx(q['wall'])} {q['wallOf']:8} floor {hx(q['floor'])} {q['floorOf']:9} base {hx(q['dado'])} seats {hx(q['seat'])} free {q['clear']:.1f} m, display to {q['display']:.1f}, lamps " + ' '.join('(%.1f %.1f %.1f)' % tuple(l[0]) for l in q['lamps'][:4]))
def row(rid, q):
    l = ', '.join('{%.2ff, %.2ff, %.2ff}' % tuple(p[0]) for p in q['lamps'])
    return f'    {{{code(q["wall"])}, {code(q["floor"])}, {code(q["dado"])}, {code(q["seat"])}, {q["clear"]:.2f}f, {q["display"]:.2f}f, {code(q["light"])}, {len(q["lamps"])}, {{{{{l}}}}}}},   // {rid}'
tab = '\n'.join(f'  static const std::vector<RoomLook> {n}{{\n' + '\n'.join(row(*r) for r in out[n]) + '\n  };' for n in out)
open(f'{PORT}/geo/shop_room_look.hpp', 'w').write(f'''// shop_room_look.hpp -- written by tools/shop-interiors/look.py: what each room of shop_rooms.hpp is made of. Do not edit.
#pragma once
#include <array>
#include <vector>
#include "shop_rooms.hpp"

namespace geo {{
namespace shop_interiors {{
/** colours as 0xrrggbb (sRGB), -1: it has none. Metres: x along the shopfront from the room's middle, y into the room from the glass, z over the floor (a room is 5 wide, 6 deep, 3.4 high, and is
 *  drawn as wide as its shop; one in two stands mirrored: roomMirrored) */
struct RoomLook {{ int wall, floor, base, seat; float clear, display; int light, lamps; std::array<std::array<float, 3>, 6> lamp; }};   // base: the panelling to 1.05 m; clear: free floor behind the glass without the window's display; display: how deep that is; light: the lamps' colour
inline const RoomLook& roomLook(int city, int room) {{
{tab}
  const auto& t = phoneSheet ? (city ? americanM : frenchM) : city ? americanSet : frenchSet; return t[(size_t)(room < 0 || room >= (int)t.size() ? 0 : room)];
}}
}}  // namespace shop_interiors
}}  // namespace geo
''')
