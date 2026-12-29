import json, math, os
import job
from testing import check, done, few, note

index, folder, most = job.read("tested", "index.json"), job.folder("tested"), job.params["step"]
T = index["tile"]
WIDE = 0.3   # m: a gap one could see
names = {f"{t['tx']}_{t['ty']}.json" for t in index["tiles"]}
there = {f for f in os.listdir(folder) if "_" in f and f.endswith(".json")}
check("every tile of the index is there", names <= there, f"{len(names)} tiles; missing: {few(sorted(names - there))}")
check("no tile is there that the index does not know", there <= names, few(sorted(there - names)))

ground, wrong = {}, []
for name in sorted(names & there):
    try:
        t = job.read("tested", name)
    except json.JSONDecodeError:
        wrong.append(name)
        continue
    if f"{t.get('tx')}_{t.get('ty')}.json" != name:
        wrong.append(name)
    g = t.get("terrain")
    if g:
        if len(g["z"]) != g["cols"] ** 2 or (g["cols"] - 1) * g["step"] != T:
            wrong.append(name)
        else:
            ground[t["tx"], t["ty"]] = (g["step"], g["cols"], g["z"])
check("every tile can be read and is the one its name says", not wrong, few(wrong))


def edge(block, side):
    """the heights along one side, in metres, and their spacing"""
    step, n, z = block
    row = {"west": z[::n], "east": z[n - 1::n], "south": z[:n], "north": z[-n:]}[side]
    return step, [v / 100 for v in row]


def at(line, s):
    step, h = line
    i = min(len(h) - 2, int(s / step))
    f = s / step - i
    return h[i] * (1 - f) + h[i + 1] * f


gaps, between = [], []   # at heights that both have; anywhere on the edge (a wall between two heights of the coarser one)
for (x, y), block in ground.items():
    for other, mine, theirs in (((x + 1, y), "east", "west"), ((x, y + 1), "north", "south")):
        if other in ground:
            a, b = edge(block, mine), edge(ground[other], theirs)
            name = f"{x}_{y} and {other[0]}_{other[1]}"
            for found, step, limit in ((gaps, math.lcm(a[0], b[0]), most), (between, min(a[0], b[0]), WIDE)):
                gap = max(abs(at(a, s) - at(b, s)) for s in range(0, T + 1, step))
                if gap > limit:
                    found.append((round(gap, 2), name))


def worst(found):
    return few(f"{g} m between {n}" for g, n in sorted(found, reverse=True))


check(f"neighbours have the same ground, within {most} m, where both have a height", not gaps, f"{worst(gaps)}; {len(ground)} tiles with ground")
note(f"gaps over {WIDE} m between the heights, where a fine tile meets a coarser one", worst(between))
done()
