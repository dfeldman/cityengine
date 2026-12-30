"""Round 6 of make.py: levels, tunnels, a steep valley, La Défense's corner. East of all else; TRUE places (x, y), heights over the sea.
Two quarters of San Francisco come from levels.json (cut-levels.py) with their real way ids; what a deck's walks stand at goes into fixes/walkways.json."""
import json, math, os
HERE = os.path.dirname(os.path.realpath(__file__)); QUARTERS = json.load(open(os.path.join(HERE, "levels.json")))
G = 7.0                                  # the flat ground of these quarters
SEA = 5.29                               # the city's zero over the sea (v3/index.json datumMsl): watch it
AT = {"embarcadero": (1230, 250), "yerba": (1240, -34)}
BOX = {"embarcadero": (1000, 110, 1480, 370), "yerba": (1000, -175, 1480, 110)}
PODIUM = G + 7.9; LAWN, SOUTH = G + 4.06, G + 8.06
PARK = (945, 300); PARK_Y = G - .5 + 21.05                       # Salesforce Park: its middle, its paths
RIDGES, CREST, WIDE, NORTH = (1110, 1330), 45, 45, (540, 562, 772, 800)      # x of the two ridges; height; sigma; y from, whole, whole to, end
MOUTH = 75                               # tunnel mouths, from a ridge's crest
ramp = lambda v, a, b: (t := min(1, max(0, (v - a) / (b - a)))) * t * (3 - 2 * t)
ridge = lambda x: CREST * sum(math.exp(-(x - c) ** 2 / 2 / WIDE ** 2) for c in RIDGES)


def ground(x, y, h):
    if x < 620 or y < -260: return h
    h += (G - h) * ramp(x, 620, 690) * max(ramp(y, -60, -45), ramp(x, 985, 1000) * ramp(y, -260, -180))
    return h + (ridge(x) * ramp(y, *NORTH[:2]) * (1 - ramp(y, *NORTH[2:])) if y > NORTH[0] else 0)


WALKS = []                               # (way id, name, [(x, y, height)])
PORTALS = []                             # (model, x, y, front, width)
def inside(p, r): return sum((a[1] > p[1]) != (b[1] > p[1]) and p[0] < (b[0] - a[0]) * (p[1] - a[1]) / (b[1] - a[1]) + a[0] for a, b in zip(r, r[1:] + r[:1])) % 2 == 1
PROMENADE = [(-191, -77), (-137, -69), (-94, -61), (-43, -55), (22, -49), (65, -43), (96, -32), (147, -23), (197, -15)]
GARAGE = [(6, 91), (17, 21), (-23, 14), (-53, 9), (-94, 3), (-123, -2), (-163, -9), (-169, 27), (-174, 61), (-133, 68), (-104, 73), (-64, 79), (-25, 86)]
SOUTH_DECK = [(57, -4), (123, -70), (57, -136), (-9, -70)]
def off(p, line): return min(math.hypot(p[0] - ax - (t := min(1, max(0, ((p[0] - ax) * (bx - ax) + (p[1] - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2)))) * (bx - ax), p[1] - ay - t * (by - ay)) for (ax, ay), (bx, by) in zip(line, line[1:]))


def skin(x): return 28 * (1 + .058 * math.sin(x / 33) + .03 * math.sin(x / 12.5 + 1.1)) - 6.2
def park(x, z): return (PARK[0] + z, PARK[1] - x)                # the model's frame, turned 90: its front to the west
def stadium(more=0, step=8):
    a = 191; top = [(x, -skin(x) - more) for x in range(-a, a + 1, step)]; end = lambda s: [(s * a + s * math.sin(t) * (skin(s * a) + more), -s * math.cos(t) * (skin(s * a) + more) ) for t in [i / 10 * math.pi for i in range(1, 10)]]
    return [park(*p) for p in top + end(1) + [(x, skin(x) + more) for x in range(a, -a - 1, -step)] + end(-1)]


def build(O, street, BACK, BRIDGE, UNDER):
    t = lambda pts: [(x, BACK(y)) for x, y in pts]
    s = lambda name, kind, pts, spans={}, **k: street(name, kind, t(pts), spans, **k)
    def deck(name, kind, pts, layer=1, foot=False, **k):         # pts with heights; foot: it begins on the ground, so the map does not call it a bridge (else bridges.ts lifts the street at its foot by 5.5 m a layer; walkways.json makes it a deck all the same)
        WALKS.append((O.way(t([p[:2] for p in pts]), {"highway": kind, "name": name or None, **({} if foot else {"bridge": "yes", "layer": layer}), "width": 4 if kind == "cycleway" else 3, "surface": "paving_stones", **({"bicycle": "designated", "foot": "designated"} if kind == "cycleway" else {}), **k}), name, pts))
    house = lambda name, pts, levels, **k: O.ring(t(pts), building="yes", name=name, **{"building:levels": levels, **k})
    rect = lambda x0, y0, x1, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    # ---- the streets that tie it together
    s("Postcard Street", "tertiary", [(640, 60), (1000, 60)], width=10)
    s("Deck Street", "tertiary", [(1000, -175), (1000, 60), (1000, 762)], width=10); s("Far Street", "tertiary", [(1480, -175), (1480, 762)], width=10)
    for y, n in ((-175, "South Ring"), (110, "Middle Ring"), (370, "North Ring"), (540, "Valley Street")): s(n, "residential", [(1000 if y < 540 else 900, y), (1480, y)], width=9)
    # ---- the two quarters of San Francisco
    for g, q in QUARTERS.items():
        ax, ay = AT[g]; rings = {k: [tuple(p) for p in w["pts"]] for k, w in q["ways"].items()}; lawn = rings.get("28842443")
        def level(p):
            if g == "embarcadero": return PODIUM if inside(p, GARAGE) or off(p, PROMENADE) < 14 and -191 <= p[0] <= 197 else G
            return LAWN if inside(p, lawn) else SOUTH if inside(p, SOUTH_DECK) else G
        for k, w in q["ways"].items():
            tags, pts = w["tags"], w["pts"]; foot = tags.get("highway") in ("footway", "pedestrian", "steps", "path", "cycleway")
            if "building" in tags and g == "embarcadero" and min(p[0] for p in pts) < -205: continue
            if tags.get("highway") == "platform" or k == "109141769": continue      # (a footbridge cut off in the middle of South Ring: it lifted the street 5.5 m, round 7)
            id = O.way(t([(ax + x, ay + y) for x, y in pts]), tags, None if "#" in k else int(k))
            hs = [level(p) for p in pts]
            if foot and "area" not in tags and max(hs) > G and (g == "yerba" or tags.get("layer", "0") != "0" or tags["highway"] == "steps"): WALKS.append((id, tags.get("name", ""), [(ax + x, ay + y, h) for (x, y), h in zip(pts, hs)]))
    e = lambda *p: [(1230 + x, 250 + y, h) for x, y, h in p]; yb = lambda *p: [(1240 + x, -34 + y, h) for x, y, h in p]
    deck("Embarcadero Deck", "cycleway", e((-222, -140, G), (-222, -79, G + 5.1), *((x, y, PODIUM) for x, y in PROMENADE[:4])))
    deck("Embarcadero Deck", "cycleway", e(*((x, y, PODIUM) for x, y in PROMENADE[3:]), (236, -15, PODIUM - 2.4), (236, -95, G + .4), (250, -97, G)))
    deck("Maritime Plaza Ride", "cycleway", e((-43, -55, PODIUM), (-43, 25, PODIUM), (-43, 78, PODIUM), (-10, 80, PODIUM), (-10, 25, PODIUM), (-43, 25, PODIUM)))
    s("Lawn Ramp", "cycleway", [(1335, 80), (1318, 66)], width=4)
    deck("Lawn Ramp", "cycleway", yb((78, 100, G), (10, 45, LAWN), (-20, 40, LAWN), (-32, -40, LAWN), (-29, -70, LAWN), (12, -88, SOUTH), (40, -90, SOUTH)))
    deck("South Deck Ride", "cycleway", yb((40, -90, SOUTH), (60, -92, SOUTH), (90, -72, SOUTH), (116, -72, SOUTH), (228, -72, G + .3), (240, -72, G)))
    # ---- Salesforce Park on its roof: a loop, two lifts, and the gondola's way (its cabin: see the checklist)
    s("Natoma Street", "residential", [(900, 60), (900, 462), (900, 540)], width=8)
    loop = [(*p, PARK_Y) for p in stadium()]; lifts = []
    for i, (n, x) in enumerate((("Shaw Alley", 122.8), ("Fremont Alley", -95.6))):
        s(n, "residential", [(900, 300 - x), (1000, 300 - x)], width=7); foot, top = park(x, 0), park(x + 23, 0); hit = min(range(len(loop)), key=lambda j: math.hypot(loop[j][0] - top[0] + 22, loop[j][1] - top[1])); lifts.append(hit)
        deck("Salesforce Park Lift", "cycleway", [(*foot, G), (*top, PARK_Y)], 3, width=3); deck("Salesforce Park", "cycleway", [(*top, PARK_Y), loop[hit]], 3)
    low = park(-101, -67.5); hit = min(range(len(loop)), key=lambda j: math.hypot(loop[j][0] - low[0], loop[j][1] - low[1])); s("Salesforce Plaza", "cycleway", [low, (900, low[1])], width=4)
    deck("Salesforce Park Gondola", "cycleway", [(900, 462, G), (909, 456, G + 2.5), (909, 418, G + 14), loop[hit]], foot=True); cuts = sorted({*lifts, hit})
    for a, b in zip(cuts, cuts[1:] + [cuts[0] + len(loop)]): deck("Salesforce Park", "cycleway", [loop[j % len(loop)] for j in range(a, b + 1)], 3, width=4)
    # ---- the valley between two ridges, and every sort of tunnel through them
    (a, b), m = RIDGES, MOUTH; xs = (1000, a - m, a + m, b - m, b + m, 1480); ends = {(1, 2), (3, 4)}
    def road(y, kind, names, layers=(-1, -1), **k):
        pts = [(x, y) for x in xs]; s(names[0], kind, pts, {(1, 2): UNDER(layers[0], name=names[1]), (3, 4): UNDER(layers[1], name=names[2])}, surface="asphalt", **k)
    road(622, "cycleway", ("Bicycle Bore",) * 3, width=4, bicycle="designated")
    road(590, "secondary", ("Stockton Street", "Stockton Tunnel", "Plain Bore"), width=12, lanes=2)
    road(655, "secondary", ("Broadway", "Broadway", "Plain Bore Two"), width=15, lanes=4)
    road(722, "secondary", ("Basin Street", "Basin Tunnel", "Dwight D. Eisenhower Highway"), (-1, -2), width=12, lanes=2)
    M = dict(lanes=2, width=8, bicycle="no", foot="no", oneway="yes", ref="US 101", maxspeed=80)
    for y in (745, 757):
        pts = [(x, y) for x in xs]; pts = pts if y == 745 else pts[::-1]; s("Waldo Freeway", "motorway", pts, {k: UNDER() for k in ends}, surface="asphalt", **M)
    for y in (565, 569.5):
        O.way([(880, y), (a - m, y)], {"railway": "rail", "electrified": "contact_line", "name": "Valley line"}); O.way([(a + m, y), (b - m, y)], {"railway": "rail", "name": "Valley line"}); O.way([(b + m, y), (1490, y)], {"railway": "rail", "name": "Valley line"})
        for c in RIDGES: O.way([(c - m, y), (c + m, y)], {"railway": "rail", "tunnel": "yes", "layer": -1, "name": "Valley line"})
    PORTALS.extend((k, c + d * m, y, 270 if d > 0 else 90, w) for k, y, w in (("roadPortal", 751, 29), ("railPortal", 567.2, 14)) for c in RIDGES for d in (-1, 1))
    PORTALS.extend([("railPortal", 118, 130.2, 90, 14), ("railPortal", 470, 130.2, 270, 14)])      # the older ones
    s("Valley Road", "residential", [(1220, 540), (1220, 790)], width=8)
    s("Steep Cross", "residential", [(1110, 672), (1165, 672), (1220, 672), (1275, 672), (1330, 672)], width=7)
    for c, n, o in ((a, "West Rim", 1000), (b, "East Rim", 1480)): s(n, "residential", [(c, 672), (c, 770)], width=7); s("Gradient Street", "residential", [(o, 688), (c, 688)], width=8)
    s("High Valley Bridge", "cycleway", [(a, 704), (a + 8, 704), (b - 8, 704), (b, 704)], {(1, 2): BRIDGE(1)}, width=5, bicycle="designated")
    top = lambda x: ground(x, 688, G)
    O.way([(a + 3, 685), (b - 3, 685)], {"railway": "funicular", "name": "Valley Gondola"})
    deck("Salesforce Park Gondola", "cycleway", [(a, 685, top(a)), (b, 685, top(b))], 2)      # (by this name the game puts the rider aboard)
    # ---- La Défense's corner: walks on three levels over each other, two of them through houses, one down a spiral
    s("Boulevard Circulaire", "secondary", rect(690, 165, 880, 425) + [(690, 165)], width=10, lanes=2, oneway="yes")
    s("Esplanade Acide", "pedestrian", [(785, 60), (785, 165), (785, 425), (785, 540), (900, 540)], width=8); O.ring(rect(774, 178, 830, 412), highway="pedestrian", area="yes", surface="paving_stones", name="Parvis Acide")
    s("Rue de la Jonction", "residential", [(880, 300), (900, 300)], width=8)
    A = (850, 232, 14); turn = [(A[0] + (A[2] + i / 25) * math.cos(w), A[1] + (A[2] + i / 25) * math.sin(w), G + 18 * (1 - i / 66)) for i in range(67) for w in (math.pi / 2 + i / 66 * 5.5 * math.pi,)]
    deck("La Jetée d'Acide", "cycleway", [(702, 246, G + 18), (745, 246, G + 18), (850, 246, G + 18)], 5)
    for i, l in enumerate((4, 3, 2)): deck("Spirale", "cycleway", turn[24 * i:24 * i + 25], l)
    s("Spirale", "cycleway", [turn[-1][:2], (880, turn[-1][1])], width=4); s("", "footway", [(702, 215), (690, 215)], width=3)
    deck("", "steps", [(702, 246, G + 18), (702, 215, G)], 1)
    deck("Passerelle Oblique", "footway", [(712, 192, G + 12), (785, 260, G + 12), (862, 332, G + 12)], 3); deck("", "steps", [(712, 192, G + 12), (712, 170, G)], 1); deck("", "steps", [(862, 332, G + 12), (862, 354, G)], foot=True); s("", "footway", [(712, 170), (712, 165)], width=3); s("", "footway", [(862, 354), (880, 354)], width=3)
    deck("Passerelle Longue", "cycleway", [(760, 165, G), (760, 245, G + 6), (760, 280, G + 6)], 2)
    deck("Passerelle Longue", "cycleway", [(760, 280, G + 6), (760, 312, G + 6)], 2, bridge=None, tunnel="building_passage"); deck("Passerelle Longue", "cycleway", [(760, 312, G + 6), (760, 345, G + 6), (760, 425, G)], 2)
    house("Tour Jetée", rect(715, 236, 738, 258), 14, height=48); house("Immeuble Longue", rect(748, 282, 772, 310), 9, height=30)
    house("Tour Oblique", [(800, 262), (816, 254), (822, 282), (806, 290)], 22, height=74); house("Tour Penchée", [(840, 380), (868, 372), (872, 398), (844, 406)], 30, height=101)


def write(home, ll):
    j = lambda n, o: json.dump(o, open(os.path.join(home, n), "w"), ensure_ascii=False, indent=1)
    j("fixes/walkways.json", {"_": "Made by tools/acid/levels.py: heights of walks on decks, metres above the sea (bakery/lib/bake/city/listed-walkways.ts).", "datum": SEA, "ways": {"walkways": [{"name": n, "style": "slab", "ways": [{"id": i, "nodes": [[*ll(x, y), round(h, 2)] for x, y, h in p]}]} for i, n, p in WALKS]}})
    ring = lambda g, r: [ll(AT[g][0] + x, AT[g][1] + y) for x, y in r]; lawn = QUARTERS["yerba"]["ways"]["28842443"]["pts"][:-1]
    j("places/decks.json", [{"id": i, "name": n, "ring": r, "y": round(y - SEA, 2), "thick": k} for i, n, r, y, k in (("acid-park", "Salesforce Park", [ll(*p) for p in stadium(5)], PARK_Y, 1.5), ("acid-garage", "Maritime Plaza", ring("embarcadero", GARAGE), PODIUM, .9), ("acid-lawn", "Yerba Buena Gardens", ring("yerba", lawn), LAWN, 1), ("acid-south", "Moscone South Deck", ring("yerba", SOUTH_DECK), SOUTH, .9))])
    ids = os.path.join(HERE, "waldo.json")            # the bake's own numbers of the freeway's tunnel streets: known only after a bake (a "line" with heights is refused by the step places)
    j("places/tunnels.json", [{"id": "waldo", "name": "Waldo Tunnel", "ways": json.load(open(ids)), "clear": 5}] if os.path.exists(ids) else [])
    j("places/tunnel-styles.json", json.load(open(os.path.join(home, "../san-francisco/places/tunnel-styles.json"))))


def models(flat, paris, ll):
    """what is laid over the landmark lists: the quarters' models that have a place, the park, the mouths of the tunnels nobody rides"""
    out = []; put = lambda e, x, y, **k: out.append({**{a: v for a, v in e.items() if a not in ("osm", "note")}, "name": "Acid " + e["name"], **dict(zip(("lat", "lon"), ll(x, y))), **k})
    for e in flat:
        if "lat" not in e or not e.get("procedural"): continue
        if e["procedural"] == "salesforceTransitCenter": put(e, *PARK, rotateDeg=90, baseY=round(G - .5 - SEA, 2)); continue
        for g, q in QUARTERS.items():
            la, lo = q["at"]; x, y = (e["lon"] - lo) * math.pi / 180 * 6378137 * math.cos(math.radians(la)), (e["lat"] - la) * math.pi / 180 * 6378137; b = q["box"]
            if b[0] < x < b[2] and b[1] < y < b[3] and not ("osm" in e and not any(w.split("/")[-1] in q["ways"] for w in e["osm"])): 
                if "osm" in e: continue            # (found by the number of its outline)
                put(e, AT[g][0] + x, AT[g][1] + y, **({"baseY": round(e["baseY"] + 81.2 + G - SEA, 2)} if "baseY" in e else {}))
    mouth = {k: next(e for e in paris if e.get("procedural") == k) for k in ("roadPortal", "railPortal")}
    for i, (k, x, y, f, w) in enumerate(PORTALS): put({**mouth[k], "name": f"{k} {i}"}, x, y, front=f, size=[w, 6])
    print("levels: models", sorted({e["procedural"] for e in out})); return out
