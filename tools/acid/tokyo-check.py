#!/usr/bin/env python3
"""Round 7 measured in the last bake: every ridden way of the Tokyo corner, its heights over the sea against the ground, slope, joined; what is drawn and not ridden; the canal.   tokyo-check.py [--all]"""
import collections, json, math, os, subprocess, sys, tempfile
sys.dont_write_bytecode = True; HERE = os.path.dirname(os.path.realpath(__file__)); tmp = tempfile.mkdtemp()
subprocess.run([sys.executable, os.path.join(HERE, "../../bakery/bake"), "lay", "acidcity1", tmp], check=True, stdout=subprocess.DEVNULL)
V = next(r for r, _, f in os.walk(tmp) if "ride-bike.json" in f); load = lambda n: json.load(open(os.path.join(V, n)))
D = float(load("index.json")["datumMsl"]); edges = load("ride-bike.json")["edges"]; box = lambda x, y: 1000 < x < 1490 and -900 < y < -170
near = collections.defaultdict(set)
for e in edges: near[e["a"]].add(e["b"]); near[e["b"]].add(e["a"])
part = {}
for n in near:
    if n in part: continue
    todo = [n]; part[n] = n
    while todo:
        for m in near[todo.pop()]:
            if m not in part: part[m] = n; todo.append(m)
main = collections.Counter(part.values()).most_common(1)[0][0]; out = []
for e in edges:
    p = list(zip(e["points"][::2], e["points"][1::2]))
    if not box(*p[0]) and not box(*p[-1]): continue
    h = [v + D for v in e["heights"]]; st = max([abs(b - a) / math.dist(q, r) for a, b, q, r in zip(h, h[1:], p, p[1:]) if math.dist(q, r) > 1] or [0])
    out.append((e.get("name") or "-", e, p, h, st))
print(len(out), "ridden ways here; keys", list(out[0][1])[:20]); print("not joined:", [(n, tuple(map(round, p[0]))) for n, e, p, h, s in out if part[e["a"]] != main][:20])
for n, e, p, h, s in sorted(out, key=lambda o: o[0]):
    if n != "-" and "Shops" not in n and (max(abs(v - 7) for v in h) > .5 or s > .1) or n == "-" and (max(abs(v - 7) for v in h) > .5 or s > .1) or "--all" in sys.argv: print(f"{n:18} {p[0][0]:.0f},{p[0][1]:.0f} > {p[-1][0]:.0f},{p[-1][1]:.0f}  {len(p)} pts  h {' '.join(f'{v:.1f}' for v in h[::max(1, len(h) // 14)])}  {s:.0%} {'bore' if e.get('bore') else ''}")
print("drawn, by name:"); I = load("index.json"); names = I["dict"]["names"]; W = collections.defaultdict(list); seen = 0
for f in sorted(os.listdir(V)):
    if f[0] in "-0123456789" and f.endswith(".json"):
        t = load(f)
        for e in t.get("ways", []):
            if not seen: print("  a way's keys", {k: (v if not hasattr(v, "__len__") else len(v)) for k, v in e.items()}); seen = 1
            nm = names[e["name"]] if e.get("name") is not None else "-"
            if nm in ("Shuto Expressway", "Nakamise Arcade"): W[nm].append((t["tx"], t["ty"], e))
for nm, l in W.items():
    for tx, ty, e in l: print(f"  {nm} tile {tx},{ty} layer {e.get('layer')} flags {e.get('flags')} width {e.get('width')} n {len(e.get('points', e.get('nodes', [])))} h {[round(v / 100 + D, 1) if isinstance(v, int) else v for v in (e.get('heights') or [])][:24]}")
