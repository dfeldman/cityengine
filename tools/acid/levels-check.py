#!/usr/bin/env python3
"""The bake's ride graph at the decks, tunnels and valley of round 6: is each way there, how high (over the sea), how steep, and joined to the town?   levels-check.py [--waldo: writes waldo.json]"""
import collections, json, math, os, subprocess, sys, tempfile
sys.dont_write_bytecode = True; sys.path.insert(0, os.path.dirname(os.path.realpath(__file__)))
import levels as L
B = os.path.join(L.HERE, "../../bakery/bake"); tmp = tempfile.mkdtemp(); subprocess.run([sys.executable, B, "lay", "acidcity1", tmp], check=True, stdout=subprocess.DEVNULL)
V = next(r for r, _, f in os.walk(tmp) if "ride-bike.json" in f); load = lambda n: json.load(open(os.path.join(V, n)))
edges = load("ride-bike.json")["edges"]; datum = float(load("index.json")["datumMsl"]); assert abs(datum - L.SEA) < .005, datum
near = collections.defaultdict(list)
for e in edges: near[e["a"]].append(e["b"]); near[e["b"]].append(e["a"])
part = {}
for n in near:
    if n not in part:
        todo = [n]; part[n] = n
        while todo: [(part.__setitem__(m, n), todo.append(m)) for m in near[todo.pop()] if m not in part]
main = collections.Counter(part.values()).most_common(1)[0][0]
NAMES = "Acid Tunnel|Embarcadero Deck|Maritime Plaza Ride|Lawn Ramp|South Deck Ride|Salesforce Park|Salesforce Park Lift|Salesforce Park Gondola|Bicycle Bore|Stockton Tunnel|Plain Bore|Broadway|Plain Bore Two|Basin Tunnel|Dwight D. Eisenhower Highway|Gradient Street|Steep Cross|Valley Road|High Valley Bridge|La Jetée d'Acide|Spirale|Passerelle Longue|Passerelle Oblique|Green Deck".split("|")
for n in NAMES:
    es = [e for e in edges if e.get("name") == n]
    if not es: print(f"{n}: NOT in the graph"); continue
    hs = [h + datum for e in es for h in e["heights"]]; steep = 0
    for e in es:
        p = e["points"]
        for i in range(1, len(e["heights"])):
            d = math.dist(p[2 * i - 2:2 * i], p[2 * i:2 * i + 2]); steep = max(steep, abs(e["heights"][i] - e["heights"][i - 1]) / d if d > 2 else 0)
    print(f"{n}: {len(es)} ways, {sum(e.get('length', 0) for e in es):.0f} m, {min(hs):.1f}..{max(hs):.1f} m high, steepest {steep:.0%}, joined {sum(part[e['a']] == main for e in es)}/{len(es)}, bore {sum(bool(e.get('bore')) for e in es)}")
names = load("index.json")["dict"]; names = names.get("names", names) if isinstance(names, dict) else names; TUNNEL = 8; drawn = collections.defaultdict(dict)
for f in os.listdir(V):
    if f[0] in "-0123456789" and f.endswith(".json"):
        t = load(f)
        for e in t.get("ways", []):
            if e.get("name") is not None and 0 <= e["name"] < len(names): drawn[names[e["name"]]][e["id"]] = e
print("drawn, not ridden:", {n: len(drawn[n]) for n in NAMES if not any(e.get("name") == n for e in edges)}); print("flags of Waldo Freeway:", collections.Counter(e["flags"] for e in drawn["Waldo Freeway"].values()))
if "--waldo" in sys.argv:
    ids = {i for i, e in drawn["Waldo Freeway"].items() if e["flags"] & TUNNEL}
    json.dump(sorted(ids), open(os.path.join(L.HERE, "waldo.json"), "w")); print("waldo", sorted(ids))
