#!/usr/bin/env python3
"""tools/facade-openings.py — where the opening is in every painted cell of public/facades/atlas.png, and how deep its window stands in the wall.
Writes shaders/facade-openings.gdshaderinc and geo/facade_openings.hpp.  python3 -I tools/facade-openings.py ATLAS_DIR   (needs PIL)"""
import json, os, sys
from PIL import Image
D = sys.argv[1]; HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
# metres from the wall's face to the window's frame, by the painting's family; a window sheet flush with its wall (curtain walls) is 0
DEPTH = {"haussmann": .32, "brownstone": .22, "classical": .30, "brick": .22, "bauhaus": .14, "brutalist": .34, "marais": .24, "tenement": .22, "chicago": .26, "victorian": .16, "opera": .32, "stucco": .24,
         "sfapartment": .20, "chinatown": .20, "edwardian": .17, "towerblock": .18, "presidio": .20, "presidioBrick": .22, "presidioStucco": .26, "capecod": .12, "wharf": .24}
KIND = {"shopfront": .18, "glazed": .10, "garage": .22, "carriage": .34, "arcade": .35}     # a ground storey's own
NONE = {"skyscraper/window", "skyscraper/glazed", "operaGlass/window", "operaGlass/glazed", "opera/glazed", "chicago/glazed", "bauhaus/glazed", "vosges/window", "vosges/arcade", "haussmann/dormer"}
ART = 240
a = json.load(open(D + "/atlas.json")); im = Image.open(D + "/atlas.png").convert("RGBA"); W, H = im.size; cells = {}; rows = []
for k, v in a["elements"].items():
    fam, el = k.split("/")
    if el in ("wall", "stoop", "recessed", "dormer") or k in NONE: continue
    d = KIND.get(el, DEPTH.get(fam, .2))
    for i, e in enumerate(v):
        x, y = round(e["u0"] * W), round(e["v0"] * H); p = im.crop((x, y, x + ART, y + ART)).split()[3].load(); glass = lambda q: 1 <= q <= 9
        g = [(i_, j) for j in range(ART) for i_ in range(ART) if (glass(p[i_, j]) if el not in ("garage", "carriage") else p[i_, j] < 128)]
        if len(g) < 200: continue
        x0, x1, y0, y1 = min(q[0] for q in g), max(q[0] for q in g) + 1, min(q[1] for q in g), max(q[1] for q in g) + 1; mx, my = (x0 + x1) // 2, (y0 + y1) // 2
        lim = 6 if fam == "marais" else 14; gx0, gx1 = x0, x1
        for _ in range(120):      # the frame round the glass goes back with it
            col = lambda x: 0 <= x < ART and sum(p[x, y] < 128 for y in range(y0, y1)) > .7 * (y1 - y0); row = lambda y: 0 <= y < ART and sum(p[x, y] < 128 for x in range(x0, x1)) > .7 * (x1 - x0)
            for st in range(1, 6):   # (over a painted line of light between glass and frame)
                if col(x0 - st) and x0 - st >= gx0 - lim: x0 -= st
                if col(x1 + st - 1) and x1 + st <= gx1 + lim: x1 += st
                if row(y0 - st): y0 -= st
                if row(y1 + st - 1): y1 += st
        cells[y // 256 * 8 + x // 256] = (x0 + 256 * x1, y0 + 256 * y1 + 65536 * round(d * 100))
        if i == 0: rows.append((k, x0 / ART, x1 / ART, y0 / ART, y1 / ART, d))
n = 8 * (H // 256)
open(HERE + "/shaders/facade-openings.gdshaderinc", "w").write("// written by tools/facade-openings.py: each atlas cell's opening. x: left + 256 right, y: top + 256 foot (of 240) + 65536 depth in cm; 0: none\n"
    f"vec2 foCell(int i) {{\n  const vec2 C[{n}] = vec2[{n}](" + ", ".join("vec2(%d.0, %d.0)" % cells.get(i, (0, 0)) for i in range(n)) + ");\n  return C[i];\n}\n")
open(HERE + "/geo/facade_openings.hpp", "w").write("// facade_openings.hpp — written by tools/facade-openings.py: a painted cell's opening (shares of the cell, y from its top) and its depth in metres\n#pragma once\nnamespace geo {\n"
    "struct Opening { const char* element; double x0, x1, y0, y1, depth; };\ninline constexpr Opening OPENINGS[] = {\n" + "".join('  {"%s", %.4f, %.4f, %.4f, %.4f, %.2f},\n' % r for r in rows) + "};\n}  // namespace geo\n")
for r in rows: print("%-26s %.2f-%.2f %.2f-%.2f %.2f" % r)
