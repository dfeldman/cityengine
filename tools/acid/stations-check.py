#!/usr/bin/env python3
"""Round 9 in the last bake: each street and path of stations.py (ridden? surface, height, slope, joined to the town), the rails there, what stands on the pavements.    stations-check.py"""
import collections, json, math, os, re, subprocess, sys, tempfile
sys.dont_write_bytecode = True; HERE = os.path.dirname(os.path.realpath(__file__)); tmp = tempfile.mkdtemp()
subprocess.run([sys.executable, os.path.join(HERE, "../../bakery/bake"), "lay", "acidcity1", tmp], check=True, stdout=subprocess.DEVNULL)
V = next(r for r, _, f in os.walk(tmp) if "ride-bike.json" in f); load = lambda n: json.load(open(os.path.join(V, n))); index = load("index.json"); datum = float(index["datumMsl"])
names = index["dict"]; names = names.get("names", names) if isinstance(names, dict) else names
MINE = lambda pts: min(pts[1::2]) > 840 or any(pts[i] < -95 and -2060 < pts[i + 1] < -1702 for i in range(0, len(pts), 2))
for graph in ("ride-bike.json", "ride-run.json"):
    edges = load(graph)["edges"]; near = collections.defaultdict(list); part = {}
    for e in edges: near[e["a"]].append(e["b"]); near[e["b"]].append(e["a"])
    for n in near:
        if n not in part:
            todo = [n]; part[n] = n
            while todo: [(part.__setitem__(m, n), todo.append(m)) for m in near[todo.pop()] if m not in part]
    main = collections.Counter(part.values()).most_common(1)[0][0]; by = collections.defaultdict(list); [by[e.get("name") or "-"].append(e) for e in edges if MINE(e["points"])]
    print(f"== {graph}: {len(edges)} edges, {len(by)} names here")
    if graph == "ride-run.json": print("only on foot:", sorted(set(by) - set(bike))); continue
    bike = by
    for n, es in sorted(by.items()):
        hs = [h + datum for e in es for h in e["heights"]]; steep = max((abs(b - a) / d for e in es for p in [e["points"]] for i, (a, b) in enumerate(zip(e["heights"], e["heights"][1:])) if (d := math.dist(p[2 * i:2 * i + 2], p[2 * i + 2:2 * i + 4])) > 2), default=0)
        print(f"{n}: {len(es)}, {sum(e.get('length', 0) for e in es):.0f} m, {'/'.join(sorted({str(e.get('surface')) for e in es}))}, {'/'.join(sorted({str(e.get('kind')) for e in es}))}, {min(hs):.1f}..{max(hs):.1f}, {steep:.0%}, joined {sum(part[e['a']] == main for e in es)}/{len(es)}")
furn, keys = collections.Counter(), collections.Counter()
for f in os.listdir(V):
    if re.fullmatch(r"-?\d+_-?\d+\.json", f) and int(f.split("_")[1][:-5]) >= 4:
        t = load(f); keys.update({k: len(v) for k, v in t.items() if isinstance(v, list)})
        d = (t.get("items") or {}).get("data", []); furn.update(str(index["dict"]["items"][d[i + 4]]) for i in range(0, len(d), 8))
print("things on the pavement:", dict(furn)); print("tiles hold:", dict(keys))
