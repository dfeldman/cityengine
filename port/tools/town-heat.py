#!/usr/bin/env python3
"""town-heat.py — how built-up San Francisco is, tile by tile (floor area over ground, a tile and its eight neighbours), from the map's own buildings -> geo/town_heat.hpp, which geo/town.hpp reads.
Run again after a bake: python3 port/tools/town-heat.py"""
import glob, json, os, re
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); D = os.path.dirname(P) + '/public/cities/san-francisco/v3/'; H = {}
for p in glob.glob(D + '*_*.json'):
    m = re.match(r'(-?\d+)_(-?\d+)\.json$', os.path.basename(p))
    if not m: continue
    d = json.load(open(p)); f = 0; n = d['nodes']; W = d['ways']
    for b in d['buildings']:
        w = b.get('way')
        if not isinstance(w, int) or w >= len(W) or b.get('part'): continue
        q = [(n[i * 3], n[i * 3 + 1]) for i in W[w]['nodes'] if i * 3 + 1 < len(n)]
        f += abs(sum(q[i - 1][0] * q[i][1] - q[i][0] * q[i - 1][1] for i in range(len(q)))) / 2e4 * max(1, b.get('levels') or b.get('h', 400) / 350)
    H[(int(m[1]), int(m[2]))] = f / 4e4
S = {k: (H[k] + sum(H.get((k[0] + i, k[1] + j), 0) for i in (-1, 0, 1) for j in (-1, 0, 1))) / 10 for k in H}
K = [k for k in S if S[k] >= 1]; x0, x1 = min(k[0] for k in K), max(k[0] for k in K); z0, z1 = min(k[1] for k in K), max(k[1] for k in K)
rows = [''.join(chr(48 + min(75, int(S.get((x, z), 0) * 10 + .5))) for x in range(x0, x1 + 1)) for z in range(z0, z1 + 1)]
out = f'''// town_heat.hpp — made by tools/town-heat.py, not by hand: floor area over ground area of San Francisco's 200 m tiles (with the eight round each), x {x0}..{x1}, z {z0}..{z1}; a letter less '0' = tenths
#pragma once
namespace geo::town {{
constexpr int HX = {x0}, HZ = {z0}, HW = {x1 - x0 + 1}, HD = {z1 - z0 + 1};
inline const char* const HEAT[HD] = {{
''' + ',\n'.join('  R"~(' + r + ')~"' for r in rows) + '};\n}\n'
open(P + '/geo/town_heat.hpp', 'w').write(out); print(len(out), 'bytes', x0, x1, z0, z1)
