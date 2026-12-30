"""Round 8, "heavy and odd landmarks" (CHECKLIST.md): the heaviest models of Paris and San Francisco side by side, monuments that carry statues, the Golden Gate Bridge out over the sea, a Chinatown.
South of all the rest, TRUE places x -300..1490, y -960..-1900. make.py uses it; the outlines come from heavy.json:    heavy.py cut FOLDER    (FOLDER: what rank-marks.py wrote)"""
import json, math, os, sys
HERE = os.path.dirname(os.path.realpath(__file__)); LM = os.path.join(HERE, "../../public/landmarks"); R = math.pi / 180 * 6378137
SEA, G = 5.29, 7.0                                       # the city's zero over the sea; the ground here
DY = 130          # everything here is written 130 m further north than it stands (room for the slope down from the golf course)
GATE = (-1400, -1560); BLUFF = (-190, -1560); FALL_S = 0.0286      # the bridge's middle, the hill it starts from (sf_bridges.hpp: goldenGateDeckY)
BOX, DETAIL = {"west": 2500, "east": 1560, "south": 1960 + DY, "north": 2350}, {"west": 2450, "east": 1500, "south": 1920 + DY, "north": 2330}
WALKS = []                                               # as in levels.py
# group: (latitude, longitude) it hangs on, where that comes to stand, the builders (their real places round it are kept)
GROUPS = {
    "louvre": ((48.86103, 2.336399), (1010, -1383), "louvrePalace louvrePyramid louvrePyramidBasins louvreInverted louvreMoat carrouselArch"),
    "hotel": (None, (320, -1090), "hotelDeVille"), "sfhall": (None, (175, -1090), "cityHall"), "sacre": (None, (450, -1085), "sacreCoeurFull"),
    "vosges": ((48.8556179, 2.3655421), (232, -1315), "placeVosges"), "arts": ((37.8029, -122.4485), (465, -1345), "palaceOfFineArts_3301_lyon palacePeristyle palaceHall"),
    "kezar": ((37.76687, -122.45599), (190, -1530), "kezarField"), "etoile": (None, (330, -1525), "arcDeTriomphe"), "music": (None, (455, -1715), "philharmonie"),
    "opera": ((48.8719245, 2.3317536), (155, -1720), "palaisGarnier"), "dame": (None, (300, -1720), "notreDameFull"), "plants": ((48.843535, 2.360312), (845, -1770), "jardinPerspective jardinAnnexes"),
    "concorde": ((48.865476, 2.321129), (1370, -1757), "placeConcorde"),
    "tea": ((37.770273, -122.470089), (1392, -1090), "teaGardenGrounds teaGardenLandscape teaGardenPagoda teaGardenMainGate teaGardenTeaHouse teaGardenTempleGate teaGardenGiftShop teaGardenSouthGate"),
    "gate": ((37.819756, -122.478558), GATE, "goldenGateBridgeNear"), "obscura": (None, (-232, -1515), "cameraObscura_168942987"), "dragon": ((37.790688, -122.405594), (-60, -990), "dragonGate"), "empress": (None, (-22, -1150), "empressOfChina")}
SAME = {"teaGardenGiftShop", "arcDeTriomphe"}            # (builders used for several buildings of one group)
KEEP = ("building", "building:part", "building:levels", "height", "min_height", "building:min_level", "roof:shape", "roof:height", "name", "layer", "amenity", "tourism", "historic")
SQUARE = (1300, -1590, 1480, -1190)                      # the square of the monuments that carry statues: 5 x 10 of them
CHINA = (-112, -1194, -8, -1000)                         # Chinatown
HAN = {"Golden Dragon": "金龍酒家", "Jade Palace": "玉堂飯店", "Lucky Garden": "福興餐館", "Precious Forest": "寶林藥房", "Silver Swan": "銀星珠寶", "Happy Horse": "天馬麵館", "Sun Wah": "新華海鮮", "Lucky Sea": "福海茶莊", "East Wind": "東風旅社", "Fragrant Rice": "香米粉麵", "Golden Hill": "金山茶館", "Great Ocean": "大海水餃", "Splendid China": "麗華餐館", "Auspicious Wood": "祥林茶莊", "Gold and Jade": "金玉珠寶", "Eastern Sea": "東海海鮮", "Capital House": "京華酒家", "Canton Fragrance": "粵香飯店", "Precious Flower": "寶華藥房", "Lucky Grove": "福林麵館"}


def flat(n):
    for e in json.load(open(os.path.join(LM, n))):
        if "include" in e: yield from flat(e["include"])
        else: yield e


def statues():
    """host -> its statues, Paris before San Francisco"""
    out = {}
    for c in ("paris", "san-francisco"):
        for e in json.load(open(os.path.join(LM, c + "-statues.json"))):
            if isinstance(e.get("attach"), dict): out.setdefault(e["attach"].get("to"), []).append(e)
    return out


def cut(folder):
    """heavy.json: every entry with its place and outlines, metres from the group's point"""
    rings = json.load(open(os.path.join(folder, "rings.json"))); lists = {c: [e for e in flat(c + ".json") if e.get("procedural")] for c in ("paris", "san-francisco")}; out = {}
    size = {}
    for l in open(os.path.join(folder, "ranked.tsv")):
        f = l.rstrip("\n").split("\t"); x, z = ([float(v) for v in p.split("..")] for p in f[7].split(",")); size[f[6]] = (f[3], max(x[1] - x[0], z[1] - z[0]), int(f[0]))
    where = lambda e: ((e["lat"], e["lon"]) if "lat" in e else next((rings[i]["at"] for i in sorted((i for i in e.get("osm", []) if i in rings), key=lambda i: -spread(rings[i]))), None))
    spread = lambda g: max(p[0] for p in g["outer"][0]) - min(p[0] for p in g["outer"][0])
    def group(entries, anchor, at):
        anchor = anchor or where(entries[0]); k = R * math.cos(math.radians(anchor[0])); xy = lambda la, lo: ((lo - anchor[1]) * k, (la - anchor[0]) * R); got = {}
        for e in entries:
            for i in e.get("osm", []):
                if i in rings: g = rings[i]; dx, dy = xy(*g["at"]); got[i] = {"tags": {a: v for a, v in g["tags"].items() if a in KEEP}, **{r: [[[round(x + dx, 2), round(y + dy, 2)] for x, y in q] for q in g[r]] for r in ("outer", "inner")}}
        return {"at": at, "entries": [{**{a: v for a, v in e.items() if a not in ("note", "madeBy")}, **(dict(zip(("lat", "lon"), [round(v, 2) for v in xy(e["lat"], e["lon"])[::-1]])) if "lat" in e else {})} for e in entries], "rings": got}
    for n, (anchor, at, names) in GROUPS.items():
        own = [e for l in lists.values() for e in l if e["procedural"] in names.split()]; own = [e for i, e in enumerate(own) if e["procedural"] in SAME or e["procedural"] not in [q["procedural"] for q in own[:i]]]
        out[n] = {**group(own, anchor, at), "city": "paris" if own[0] in lists["paris"] else "san-francisco"}
    taken = {e["name"] for g in out.values() for e in g["entries"]}; hosts = sorted(((len(s), h) for h, s in statues().items()), key=lambda p: (-p[0], str(p[1]))); k = 0
    for n, h in hosts:
        e = next((e for l in lists.values() for e in l if e["name"] == h), None)
        if not e or h in taken or "Père-Lachaise" in h or "Mausolée" in h or "Parvis" in h or h not in size or size[h][0] != "ok" or size[h][1] > 40 or e["procedural"] in ("tartarugheFountain", "dancingSpritesFountain") or not where(e) or k >= 50: continue
        x, y = SQUARE[0] + 18 + 36 * (k % 5), SQUARE[3] - 20 - 40 * (k // 5); out[f"m{k:02}"] = {**group([e], None, (x, y)), "city": "paris" if e in lists["paris"] else "san-francisco", "statues": n}; k += 1
    json.dump(out, open(os.path.join(HERE, "heavy.json"), "w"), ensure_ascii=False, separators=(",", ":")); print(len(out), "groups,", sum(len(g["rings"]) for g in out.values()), "outlines,", k, "monuments with", sum(g.get("statues", 0) for g in out.values()), "statues")


def deck_y(z): a = abs(z); return 67 + 2.5 * (a / 640) ** 2 if a <= 640 else 69.5 - (FALL_S if z < 0 else 0.004) * (a - 640)


END = -983 - 112 - 38 - 21; TOP = deck_y(END)            # the bridge's land end (its south) and the deck's height there
LAND_X = GATE[0] - END


def ground(x, y, h, coast):
    lie = lambda t: min(1, max(0, t)); t = lie((-925 - y) / 150); t = t * t * (3 - 2 * t) * lie((x + 170) / 30); y += DY; h += (G - h) * t                                # flat, but for the beach
    d = math.hypot(x - BLUFF[0], y - BLUFF[1]); top = G + (TOP - .3 - G) * lie((310 - d) / 262); inland = x - coast                       # the bluff: a cone, cut off by the sea as a cliff
    if inland > 0 and d < 310 and top > h: h = h + (top - h) * lie(inland / 28)
    lx, ly = x - 1010, y + 1383                                                                                                        # the Louvre's ground: 0.95 before the pyramid, 2.4 in the Cour Carrée, 1.4 along the Colonnade (Paris's own heights, laid 1 m higher)
    if -470 < lx < 290 and -210 < ly < 310: e = min(1, (lx + 470) / 20, (290 - lx) / 20, (ly + 210) / 20, (310 - ly) / 20); v = 2.4 if math.hypot(lx - 165, ly + 72) < 66 else 1.4 if lx > 90 else .95; h += (v + 1 + SEA - h) * lie(e)
    return h


def build(O, street, BACK, looks):
    D = json.load(open(os.path.join(HERE, "heavy.json"))); t = lambda pts: [(x, BACK(y - DY)) for x, y in pts]; todo = []; s = lambda name, kind, pts, **k: todo.append([name, kind, pts, k])
    ring = lambda pts, **k: O.ring(t(pts), **k); node = lambda x, y, **k: O.node(x, BACK(y - DY), **k); rect = lambda x0, y0, x1, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]; n = 0
    # ---- the outlines, under their own numbers
    for g in D.values():
        ax, ay = g["at"]; put = lambda r: t([(ax + x, ay + y) for x, y in r])
        for i, w in g["rings"].items():
            kind, id = i.split("/"); n += 1
            if kind == "way": O.ring(put(w["outer"][0]), id=int(id), **w["tags"])
            else: O.rels.append(([(O.ring(put(r)), role) for role in ("outer", "inner") for r in w[role]], {"@id": int(id), "type": "multipolygon", **w["tags"]}))
    # ---- the streets
    X, Y = (75, 543, 1288, 1487), (-965, -1200, -1592, -1912)
    s("Heavy Avenue", "secondary", [(-150, Y[0]), (-60, Y[0]), (75, Y[0]), (251, Y[0]), (497, Y[0]), (543, Y[0]), (1060, Y[0]), (1288, Y[0]), (1487, Y[0])], width=11)
    for x, name in zip(X, ("Rue du Poids", "Triangle Street", "Vertex Street", "Rue des Statues")): s(name, "tertiary", [(x, y) for y in (Y[:3] if x == 1288 else Y)], width=9)
    s("Rue du Louvre", "tertiary", [(75, Y[2]), (543, Y[2]), (1288, Y[2]), (1487, Y[2])], width=9); s("Quai Lourd", "tertiary", [(75, Y[3]), (543, Y[3]), (1288, Y[3]), (1487, Y[3])], width=9)
    s("Dome Street", "residential", [(75, Y[1]), (543, Y[1])], width=8); s("Tea Garden Drive", "residential", [(1288, Y[1] + 22), (1487, Y[1] + 22)], width=7)
    for x, y, name in ((497, -924, "Mourning Lane"), (251, -914, "Pershing Walk"), (1060, -880, "Uchibori Road")): s(name, "residential", [(x, y + DY), (x, Y[0])], width=8)
    s("Pyramid Walk", "cycleway", [(1288, -1383), (1240, -1383)], width=4); s("Cour Napoléon", "cycleway", [(543, -1385), (700, -1385), (900, -1385), (975, -1410), (1000, -1383), (975, -1356), (900, -1385)], width=5); s("Cour Napoléon", "cycleway", [(975, -1410), (975, -1356)], width=5)
    s("Jardin Walk", "cycleway", [(543, -1770), (640, -1740), (845, -1770), (1080, -1850), (1120, Y[3])], width=4, surface="fine_gravel")
    ring(rect(*SQUARE), highway="pedestrian", area="yes", name="Place des Monuments", surface="paving_stones"); ring(rect(1297, -1896, 1479, -1606), highway="pedestrian", area="yes", name="Place de la Concorde", surface="sett"); ring(rect(895, -1440, 1050, -1328), highway="pedestrian", area="yes", name="Cour du Louvre", surface="paving_stones")
    for i in range(6): x = SQUARE[0] + 36 * i if 0 < i < 5 else 1288 if not i else 1487; i % 5 and s("Allée des Statues", "cycleway", [(x, Y[1] + 22), (x, Y[2])], width=4)
    for y in (-1310, -1430, -1550): s("Allée des Lions", "cycleway", [(1288, y), (1487, y)], width=4)
    # ---- the bluff and the bridge: its two walks, joined at both ends, so a rider who lets go comes back
    s("Bluff Road", "tertiary", [(75, -1470), (30, -1500), (-60, -1540), (-130, -1560), (-205, -1560), (LAND_X + 10, GATE[1])], width=9); s("Obscura Lane", "cycleway", [(-205, -1560), (-215, -1530), (-216, -1500)], width=4)
    side = (9.5 + 13.62) / 2; far = 1034; zs = [END - 4, END + 8, -1000, *range(-900, 1000, 100), 1000, far]
    for k in (-1, 1): s("Golden Gate Bridge", "cycleway", [(LAND_X + 10, GATE[1]), (LAND_X + 5, GATE[1] + k * side)], width=4); deck = [(GATE[0] - z, GATE[1] + k * side, deck_y(z)) for z in zs]; deck[0] = (LAND_X + 5, deck[0][1], TOP - .3); WALKS.append((O.way(t([p[:2] for p in deck]), {"highway": "cycleway", "name": "Golden Gate Bridge", "bridge": "yes", "layer": 1, "width": 3.5, "surface": "concrete", "bicycle": "designated", "foot": "designated"}), "Golden Gate Bridge", [(x, y - DY, z) for x, y, z in deck]))
    cross = lambda z, out=0: [(GATE[0] - z, GATE[1] - side, deck_y(z)), (GATE[0] - z - out, GATE[1], deck_y(z)), (GATE[0] - z, GATE[1] + side, deck_y(z))]
    for turn in (cross(-1000), cross(900), cross(far, 6)): WALKS.append((O.way(t([p[:2] for p in turn]), {"highway": "cycleway", "name": "Golden Gate Bridge", "bridge": "yes", "layer": 1, "width": 3.5, "surface": "concrete"}), "Golden Gate Bridge", [(x, y - DY, z) for x, y, z in turn]))      # (three ways across: the ride graph drops a loop that hangs on one point)
    # ---- Chinatown: Dragon Street with its gate, two alleys; every shop with a Latin and a Chinese name
    s("Dragon Street", "residential", [(-60, Y[0]), (-60, -1010), (-60, -1060), (-60, -1130), (-60, -1200)], width=8, surface="asphalt"); s("Jade Alley", "living_street", [(-150, -1095), (-60, -1095), (75, -1095)], width=5); s("Lantern Alley", "residential", [(-150, Y[0]), (-150, -1200), (-60, -1200), (75, -1200)], width=7)
    kinds = [dict(amenity="restaurant", cuisine="chinese"), dict(shop="tea"), dict(shop="herbalist"), dict(shop="jewelry"), dict(shop="seafood"), dict(shop="bakery"), dict(amenity="restaurant", cuisine="dim_sum"), dict(shop="greengrocer"), dict(shop="gift")]; m = 0; names = list(HAN.items())
    for side_ in (-1, 1):
        for i in range(15):
            y0 = -1012 - 12 * i; y1 = y0 - 11.6
            if y0 > -1101 and y1 < -1089 or side_ > 0 and i >= 9: continue                       # the alley; the Empress of China
            x0, x1 = sorted((-60 + side_ * 8.5, -60 + side_ * 30)); id = ring(rect(x0, y1, x1, y0), building="commercial", height=10 + 3.2 * (i * 7 % 3), **{"building:levels": 3 + i * 7 % 3}); looks.setdefault("chinatown" if side_ < 0 or i % 2 else "shopflats", []).append(id)
            la, zh = names[m % len(names)]; node(-60 + side_ * 8.9, (y0 + y1) / 2, name=f"{la} {zh}", **{"name:zh": zh, "name:en": la}, **kinds[m % len(kinds)]); m += 1
    for i in range(8): node(-60 + (6.6 if i % 2 else -6.6), -1025 - 22 * i, natural="tree", **{"species": ("Ginkgo biloba", "Ficus microcarpa nitida")[i // 2 % 2], "height": 6})
    ends = {p for _, _, pts, _ in todo for p in (pts[0], pts[-1])}                                  # an end on another street's line: the two share that point
    for name, kind, pts, k in todo:
        got = [pts[0]]
        for a, b in zip(pts, pts[1:]):
            L = math.dist(a, b); on = lambda p: ((p[0] - a[0]) * (b[0] - a[0]) + (p[1] - a[1]) * (b[1] - a[1])) / L; got += sorted((p for p in ends if .5 < on(p) < L - .5 and abs((p[0] - a[0]) * (b[1] - a[1]) - (p[1] - a[1]) * (b[0] - a[0])) / L < .3), key=on) + [b]
        street(name, kind, t(got), {}, **k)
    print(f"round 8: {n} outlines, {m} shops in Chinatown, bridge from x {LAND_X:.0f} (deck {TOP:.1f} m) to {GATE[0] - far}")


TREES = [(f, -60 + (6.6 if i % 2 else -6.6), -1025 - 22 * i - DY) for i in range(8) for f in [("columnar", "ficus")[i // 2 % 2]]]
LISTS = {"viewpoints": [("the Camera Obscura", -232, -1515 - DY, {"top": 6, "reach": 45, "obscura": True}), ("the Tea Garden's pagoda", 1364.6, -1108 - DY, {"top": 22, "reach": 22})]}


def models(ll):
    """the entries for the laid-over list and their statues. A name the code asks for (the Camera Obscura) needs no copy: it is found by its outline"""
    D = json.load(open(os.path.join(HERE, "heavy.json"))); S = statues(); out, figures = [], []
    for k, g in D.items():
        for e in g["entries"]:
            if g["city"] == "san-francisco" and "lat" not in e: host = e["name"]                       # already on the list, by number
            else:
                host = "Acid " + e["name"]; o = {**e, "name": host}
                if "lat" in e: o |= dict(zip(("lat", "lon"), ll(g["at"][0] + e["lon"], g["at"][1] + e["lat"] - DY)))
                if k == "gate": o |= {"rotateDeg": -90, "baseY": -SEA}
                elif "baseY" in e: o["baseY"] = round(e["baseY"] + 1, 2)
                if "beside" in e: o["beside"] = "Acid " + e["beside"]
                out.append(o)
            for f in S.get(e["name"], []):
                q = {a: v for a, v in f.items() if a not in ("clear", "note")}; figures.append({**q, "id": "acid8-" + f["id"], "attach": {**f["attach"], "to": host}})
                if "replaces" in q and host.startswith("Acid"): figures[-1]["replaces"] = q["replaces"]
    for side, b in ((-1, 336), (1, 6)): lion = next(e for e in json.load(open(os.path.join(LM, "san-francisco-statues.json"))) if e["id"] == "dragon-gate-lion-west"); figures.append({**lion, "id": f"acid8-lion-{side}", "bearing": b, **dict(zip(("lat", "lon"), ll(-60 + side * 5.6, -984 - DY)))})
    return out, figures


if __name__ == "__main__" and sys.argv[1:2] == ["cut"]: cut(sys.argv[2])
