#!/usr/bin/env python3
"""letters_check.py — the large name signs (assets/signs/letters.json) as the game placed them: for each part the gap to its host, its height over the street, and whether it faces a street.
Feed it the log of a game started with GP_LETTERLOG=1 that has been to the places:   python3 runtime/tests/letters_check.py paris-centre < log
The gap is measured by rays from the back of the finished sign (its board included) to the drawn building; `held` is the share of the sign with the building right behind it
(a blade: its two arms that reach the wall; a roof sign: its posts that find a roof): four fifths at least; its face must look at a street within 60 m (the nearest one that lies before it is named)."""
import json, math, os, re, sys
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); city = sys.argv[1]; P = f'{REPO}/public/cities/{city}/v3/'
if not os.path.exists(P): P = f'/Users/dfeldman/cityengine/public/cities/{city}/v3/'
ix = json.load(open(P + 'index.json')); N = ix['dict']['names']; tiles = {}
def ways(tx, tz):
    if (tx, tz) not in tiles:
        o = []
        try:
            d = json.load(open(f'{P}{tx}_{tz}.json')); n = d['nodes']
            for w in d['ways']:
                if w.get('role') == 'street': o.append((N[w['name']] if isinstance(w.get('name'), int) and w['name'] >= 0 else '(unnamed)', [(tx * 200 + n[k * 3] / 100, tz * 200 + n[k * 3 + 1] / 100) for k in w['nodes']]))
        except OSError: pass
        tiles[tx, tz] = o
    return tiles[tx, tz]
def street(x, z, face):
    nx, nz = math.sin(math.radians(face)), math.cos(math.radians(face)); best = None
    for i in range(-1, 2):
        for j in range(-1, 2):
            for name, l in ways(math.floor(x / 200) + i, math.floor(z / 200) + j):
                for a, b in zip(l, l[1:]):
                    vx, vz = b[0] - a[0], b[1] - a[1]; L = vx * vx + vz * vz or 1; t = max(0, min(1, ((x - a[0]) * vx + (z - a[1]) * vz) / L)); dx, dz = a[0] + vx * t - x, a[1] + vz * t - z; d = math.hypot(dx, dz)
                    if d > 0.5 and (dx * nx + dz * nz) / d > 0.6 and (best is None or d < best[0]): best = d, name, math.degrees(math.acos(min(1, (dx * nx + dz * nz) / d)))
    return best
pat = re.compile(r"\[letters\] (.*) #(\d+) (\w+) '(.*)' (placed|NO-HOST) x=(\S+) y=(\S+) z=(\S+) over_street=(\S+) gap=(\S+) rough=(\S+) face=(\S+)(?: tris=\d+ hold=(\S+) over=(\S+))?"); seen = {}; bad = 0
for l in sys.stdin:
    m = pat.search(l)
    if m and not (m[5] != 'placed' and seen.get((m[1], m[2]), ['', '', '', '', 'x'])[4] == 'placed'): seen[m[1], m[2]] = [m[i] for i in range(1, 15)]
for (name, i), q in seen.items():
    ok, note = q[4] == 'placed', ''
    if ok:
        x, y, z, over, gap, rough, face = map(float, q[5:12]); hold, up = float(q[12] or 1), float(q[13] or 0); s = street(x, z, face); high = over > 60
        if not (-0.3 <= gap <= (2.1 if over > 60 else 1.3)): ok, note = False, 'gap'
        if hold < (0.8 if q[2] != 'blade' else 0.5): ok, note = False, 'hangs past its host'
        if q[2] == 'wall' and rough > 1.2: note = 'uneven wall behind it'
        if s is None and not high: ok, note = False, 'faces no street'
        print(f"{'ok ' if ok else 'BAD'} {name} #{i} {q[2]} '{q[3]}': gap {gap:.2f} m, held {hold * 100:.0f} %, wall uneven {rough:.2f},  {over:.1f} m over the street, faces {face:.0f} -> {s[1] + f' {s[0]:.0f} m, {s[2]:.0f} deg off' if s else 'open ground'} {note}")
    else: print(f'BAD {name} #{i} {q[2]}: found no host')
    bad += not ok
print(f'{len(seen)} parts, {bad} bad'); sys.exit(bad > 0)
