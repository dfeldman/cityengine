# Floor area over ground area of each tile, a tile and its eight neighbours together, from the map's own buildings.
# {"x0", "z0": the first tile, "rows": one text for each row of tiles from z0 on, a letter for each tile from x0 on: its code less that of "0" = tenths}
# Copied from runtime/tools/town-heat.py, which knew one city by name and wrote a C++ header.
import os, re
import job

DENSE = 1        # the table reaches as far as there are tiles with this much
MOST = 75        # tenths: the highest value a letter holds
STOREY = 350     # cm, where a building has a height but no number of storeys; HEIGHT where it has neither
HEIGHT = 400


def floor_area(tile):
    """m2; the points of a tile are cm"""
    nodes, ways, total = tile["nodes"], tile["ways"], 0
    for b in tile["buildings"]:
        way = b.get("way")
        if isinstance(way, int) and way < len(ways) and not b.get("part"):
            ring = [(nodes[i * 3], nodes[i * 3 + 1]) for i in ways[way]["nodes"] if i * 3 + 1 < len(nodes)]
            total += abs(sum(ring[i - 1][0] * ring[i][1] - ring[i][0] * ring[i - 1][1] for i in range(len(ring)))) / 2e4 * max(1, b.get("levels") or b.get("h", HEIGHT) / STOREY)
    return total


side, own = job.read("map", "index.json")["tile"], {}
for name in os.listdir(job.folder("map")):
    if m := re.fullmatch(r"(-?\d+)_(-?\d+)\.json", name):
        own[int(m[1]), int(m[2])] = floor_area(job.read("map", name)) / side ** 2
near = {(x, z): (h + sum(own.get((x + i, z + j), 0) for i in (-1, 0, 1) for j in (-1, 0, 1))) / 10 for (x, z), h in own.items()}   # (its own counts twice)
dense = [k for k in near if near[k] >= DENSE]
xs, zs = [k[0] for k in dense] or [0], [k[1] for k in dense] or [0]
letter = lambda v: chr(48 + min(MOST, int(v * 10 + .5)))
rows = ["".join(letter(near.get((x, z), 0)) for x in range(min(xs), max(xs) + 1)) for z in range(min(zs), max(zs) + 1)] if dense else []
job.write("town-heat.json", {"x0": min(xs), "z0": min(zs), "rows": rows})
