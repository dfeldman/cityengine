#!/usr/bin/env python3
"""Measures the Seine reach of AcidCity1 in a bake: does each bridge meet its land, and does who rides over it stay up?

    bridges-check.py [BAKE] [--save=FILE] [-v]       BAKE: an ID, a map (its current bake) or a folder with ride-bike.json in it

Heights are metres against the high quay (make.py UP), so 0 is right for a street up there and LOW - UP = -5.2 for the low quay.
 land     the ground on the road's line, 10 to 20 m inland of the deck's end: what the deck should meet
 end      the deck's end against that land                                                     fails over END either way
 hole     how far inland the ground is still more than END lower than the land: the pit between deck and land    fails over HOLE m
 step     the greatest rise or fall within 2 m along the road, from 15 m inland to 15 m out                       fails over STEP
 air      the road over the ground on those 15 m inland (- : under it)                         fails over END either way
          L: the tunnel is under it with its slab over the trench; those metres are left out of hole and air
 over     the way over the bridge from 60 m inland to 60 m inland, routed as the game does (shortest, ride-bike): the road's lowest point
          from quay to quay (y -82 to -218), against the high quay                            fails under -SAG, or when it leaves its streets
 ride     the lowest point where the bicycle stands (y -82 to -218; a dip of over 1 m length): on the ground, unless the road is more than 1.5 m off it, or 0.3 on a bridge (DECK_GAP,
          runtime/geo/ride/free_world.hpp:64 and 214-222); so a pit under the road is ridden through while it is shallower than that
 quay     the lowest point of the high quay past the bridge, 35 m to each side, north / south
 low      room between the deck and what passes under it: V road (tunnel or not), B walk north, P walk south   fails under CLEAR
 top      room between the footbridge and the deck under it                                    fails under CLEAR
"""
import heapq, json, math, os, subprocess, sys, tempfile
sys.dont_write_bytecode = True; sys.path.insert(0, os.path.dirname(os.path.realpath(__file__)))
import make as M
END, HOLE, STEP, SAG, CLEAR = 0.4, 2, 0.5, 0.8, 3
args = [a for a in sys.argv[1:] if a[0] != "-"]; opt = dict((a.lstrip("-").split("=") + [""])[:2] for a in sys.argv[1:] if a[0] == "-"); bake = args[0] if args else M.CITY
if os.path.exists(os.path.join(bake, "ride-bike.json")): V = bake
else:
    tmp = tempfile.mkdtemp(); subprocess.run([sys.executable, os.path.join(M.BAKERY, "bake"), "lay", bake, tmp], check=True, stdout=subprocess.DEVNULL); V = os.path.join(tmp, "public/cities", M.CITY, "v3")
load = lambda n: json.load(open(os.path.join(V, n)))
index = load("index.json"); TOP = M.UP - float(index["datumMsl"]); tiles = {}


def ground(x, y):
    k = (math.floor(x / 200), math.floor(y / 200))
    if k not in tiles: tiles[k] = load(f"{k[0]}_{k[1]}.json")["terrain"]
    t = tiles[k]; n, s = t["cols"], t["step"]; u, v = (x - k[0] * 200) / s, (y - k[1] * 200) / s; c, r = min(int(u), n - 2), min(int(v), n - 2); u -= c; v -= r
    z = lambda i, j: (t["z"][j * n + i] + index["zFloor"]) / 100
    return (z(c, r) * (1 - u) + z(c + 1, r) * u) * (1 - v) + (z(c, r + 1) * (1 - u) + z(c + 1, r + 1) * u) * v - TOP


class Graph:
    def __init__(self, mode):
        self.edges = []; self.at = {}
        for e in load(f"ride-{mode}.json")["edges"]:
            p = e["points"]; e["p"] = [(p[2 * i], p[2 * i + 1], h - TOP) for i, h in enumerate(e["heights"])]
            e["s"] = [0]; [e["s"].append(e["s"][-1] + math.dist(a[:2], b[:2])) for a, b in zip(e["p"], e["p"][1:])]
            self.edges.append(e); self.at.setdefault(e["a"], []).append((e, e["b"])); self.at.setdefault(e["b"], []).append((e, e["a"]))

    def snap(self, x, y, names):
        best = None
        for e in self.edges:
            if e.get("name") not in names: continue
            for i, (a, b) in enumerate(zip(e["p"], e["p"][1:])):
                dx, dy = b[0] - a[0], b[1] - a[1]; t = max(0, min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy or 1))); d = math.hypot(a[0] + t * dx - x, a[1] + t * dy - y)
                if best is None or d < best[0]: best = (d, e, e["s"][i] + t * (e["s"][i + 1] - e["s"][i]))
        return best

    def part(self, e, s0, s1):
        lo, hi = sorted((s0, s1)); out = []
        def h(s):
            for i in range(1, len(e["s"])):
                if s <= e["s"][i] + 1e-9: t = (s - e["s"][i - 1]) / ((e["s"][i] - e["s"][i - 1]) or 1); return tuple(a + t * (b - a) for a, b in zip(e["p"][i - 1], e["p"][i]))
            return e["p"][-1]
        ss = sorted({lo, hi, *(s for s in e["s"] if lo < s < hi), *(lo + k for k in range(1, int(hi - lo) + 1))})
        out = [(*h(s), e) for s in ss]; return out if s0 <= s1 else out[::-1]

    def route(self, a, b, names):
        """[(x, y, height, edge)] of the shortest way; None: there is none"""
        A, B = self.snap(*a, names), self.snap(*b, names)
        if not A or not B or max(A[0], B[0]) > 3: return None
        if A[1] is B[1]: return self.part(A[1], A[2], B[2])
        q = [(A[2], A[1]["a"], [(A[1], A[2], 0)]), (A[1]["s"][-1] - A[2], A[1]["b"], [(A[1], A[2], A[1]["s"][-1])])]; done = set(); n = 0; q = [(d, i, node, path) for i, (d, node, path) in enumerate(q)]; n = 2; heapq.heapify(q)
        while q:
            d, _, node, path = heapq.heappop(q)
            if node == "end": return [p for e, s0, s1 in path for p in self.part(e, s0, s1)]
            if node in done: continue
            done.add(node)
            for e, other in self.at.get(node, []):
                L = e["s"][-1]; fromA = e["a"] == node
                if e is B[1]: n += 1; heapq.heappush(q, (d + (B[2] if fromA else L - B[2]), n, "end", path + [(e, 0 if fromA else L, B[2])]))
                n += 1; heapq.heappush(q, (d + L, n, other, path + [(e, 0 if fromA else L, L if fromA else 0)]))


def crossings(g, names, a, b, not_=()):
    """heights of the edges with these names where they cross the line a-b, with the place along it"""
    out = []
    for e in g.edges:
        if e.get("name") in names and e["id"] not in not_:
            for p, q in zip(e["p"], e["p"][1:]):
                c = M.cross(p[:2], q[:2], a, b)
                if c: t = math.dist(c, p[:2]) / (math.dist(q[:2], p[:2]) or 1); out.append((c[1], p[2] + t * (q[2] - p[2])))
    return out


SUNK = []


def lid(q):
    """is the place over the road in the tunnel? The ground there is the open trench, and a slab lies over it (make.py WALL_N: only behind the wall)"""
    if q[1] <= M.WALL_N: return False
    if not SUNK: SUNK.extend(c for e in run.edges if e.get("name") == "Voie Acide" for c in run.part(e, 0, e["s"][-1]))
    d, z = min((math.dist(q[:2], c[:2]), c[2]) for c in SUNK); return d < 6 and q[2] - z > CLEAR


bike, run = Graph("bike"), Graph("run"); rows = []; f = lambda v: "   -" if v is None else f"{v:+.1f}"
UNDER = {"V": "Voie Acide", "B": "Berges Basses", "P": "Port Basique"}
TESTS = [*((M.PONTS[x], x, bike, {M.AVENUES[x], M.PONTS[x]}) for x in M.PONTS), ("Reagent Footbridge", -60, run, {"Reagent Footbridge"})]
ASKS = {-260: "high quay only", -180: "+ low quays", -100: "+ road tunnel (+ tram)", -20: "+ footbridge over it", 50: "all but that, + own model", -60: "(foot) over all of it"}
for name, x, g, names in TESTS:
    why, r = [], {"bridge": name, "asks": ASKS[x]}
    decks = [e for e in g.edges if e.get("name") == name and e.get("bridge")]; pts = [p for e in decks for p in e["p"]]
    if not pts: rows.append({**r, "why": ["no deck in the ride graph"]}); continue
    for side, p, away in (("N", max(pts, key=lambda p: p[1]), 1), ("S", min(pts, key=lambda p: p[1]), -1)):
        land = sorted(ground(x, p[1] + away * d) for d in range(10, 21))[5]
        hole = next((d for d in range(0, 26) if all(ground(x, p[1] + away * k) > land - END or lid((x, p[1] + away * k, land)) for k in range(d, d + 4))), 25)
        far = 9 if g is run else 15; w = g.route((x, p[1] + away * min(far, 60)), (x, p[1] - away * 15), names) or []
        # a straight walk along the line: the footbridge has no street beyond its end
        step = max((abs(a[2] - b[2]) for i, a in enumerate(w) for b in w[i + 1:] if math.dist(a[:2], b[:2]) <= 2.01), default=None)
        on = [q for q in w if (q[1] - p[1]) * away > 0]; bare = [q for q in on if not lid(q)]; covered = len(bare) < len(on)
        air = max((q[2] - ground(q[0], q[1]) for q in bare), key=abs, default=None)
        r[side] = {"land": round(land, 2), "end": round(p[2] - land, 2), "hole": hole, "lid": covered, "step": step and round(step, 2), "air": air and round(air, 2)}
        if abs(p[2] - land) > END: why.append(f"{side} end {p[2] - land:+.1f}")
        if hole > HOLE: why.append(f"{side} hole {hole} m")
        if (step or 0) > STEP: why.append(f"{side} step {step:.1f}")
        if abs(air or 0) > END: why.append(f"{side} air {air:+.1f}")
    def stand(q):
        t = ground(q[0], q[1]); return q[2] if abs(q[2] - t) > (0.3 if q[3].get("bridge") or q[3].get("tunnel") else 1.5) else t
    def low(g, a, b, names, what):
        w = g.route(a, b, names)
        if not w: why.append(f"{what}: no way"); return None
        strays = sorted({q[3].get("name") or q[3].get("kind", "?") for q in w} - set(names)); run_ = [0]; [run_.append(run_[-1] + math.dist(p[:2], q[:2])) for p, q in zip(w, w[1:])]
        sag = min(q[2] - (w[0][2] + (w[-1][2] - w[0][2]) * s / (run_[-1] or 1)) for q, s in zip(w, run_))
        if what == "over": sag = min(q[2] for q in w if -218 < q[1] < -82)      # (its ends lie lower than the quays: the levee's slope)
        r["ride"] = round(min(max(stand(o) for o in w if math.dist(o[:2], q[:2]) < 0.6) for q in w if -218 < q[1] < -82), 2) if what == "over" else r["ride"]
        if what == "over" and r["ride"] < sag - END: why.append(f"the rider stands at {r['ride']:.1f}, {sag - r['ride']:.1f} under the road")
        if sag < -SAG: why.append(f"{what} drops {sag:.1f}")
        if strays: why.append(f"{what} goes by {', '.join(strays)}")
        if "v" in opt: what == "over" and print(name, sorted((round(stand(q), 1), round(q[1], 1), round(q[2], 1), round(ground(q[0], q[1]), 1)) for q in w if -218 < q[1] < -82)[:4]); print(name, what, [(round(q[0]), round(q[1]), round(q[2], 1)) for q in w[::3]])
        return round(sag, 2)
    r["over"] = low(g, (x, -90 + (2 if g is run else 30)), (x, -210 - (2 if g is run else 35)), names, "over") if g is bike else low(g, (x, -92), (x, -208), names, "over")
    r["quayN"] = low(bike, (max(x - 35, -258), -90), (x + 35, -90), {"North Quay"}, "north quay"); r["quayS"] = low(bike, (max(x - 35, -258), -210), (min(x + 35, 50), -210), {"South Quay"}, "south quay")
    line = ((x, -60), (x, -240)); deck = lambda y: min(((abs(q[1] - y), q[2]) for e in g.edges if e.get("name") in names for q in g.part(e, 0, e["s"][-1])), default=(0, 0))[1]
    r["low"] = {}
    for k, n in UNDER.items():
        for y, h in crossings(run, {n}, *line):
            c = deck(y) - h; r["low"][k] = round(c, 1)
            if c < CLEAR: why.append(f"{n} {c:.1f} m under it")
    for y, h in crossings(run, {"Passerelle Haute"}, *line) if g is bike else []:
        c = h - deck(y); r["top"] = round(c, 1)
        if c < CLEAR: why.append(f"footbridge {c:.1f} m over it")
    r["why"] = why; rows.append(r)

print(f"{'bridge':21}{'asks for':26}| N: end hole step  air  | S: end hole step  air  | over  ride | quay N   S | low V    B    P | top | verdict")
for r in rows:
    if "N" not in r: print(f"{r['bridge']:21}{r['asks']:26}| {r['why']}"); continue
    e = lambda s: f"{f(s['end']):>6} {s['hole']:>3} {f(s['step']):>5} {f(s['air']):>5}{'L' if s['lid'] else ' '}"; lo = lambda k: f"{r['low'][k]:4.1f}" if k in r["low"] else "   -"
    print(f"{r['bridge']:21}{r['asks']:26}| {e(r['N'])} | {e(r['S'])} | {f(r['over'])}  {f(r['ride'])} | {f(r['quayN'])} {f(r['quayS'])} | {lo('V')} {lo('B')} {lo('P')} | {r.get('top', '-'):>3} | {'pass' if not r['why'] else 'FAIL ' + str(len(r['why']))}")
for r in rows: print(f"  {r['bridge']}: {'; '.join(r['why']) or 'all right'}")
if "save" in opt: json.dump(rows, open(opt["save"], "w"), indent=1)
sys.exit(any(r["why"] for r in rows))
