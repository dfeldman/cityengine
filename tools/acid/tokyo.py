"""Round 7 of make.py: a corner of Tokyo, to test what the bake and the game have already. South-east, TRUE places x 1000..1490, y -900..-180, flat at 7 m over the sea.
Everything is tagged as OpenStreetMap would; no heights are given by hand (no walkways.json), so what comes out is the bake's own."""
import math
G, WATER = 7.0, 3.0                      # the ground; the canal's water (its bed 1.5 m lower)
CANAL = [(1253, -870), (1267, -870), (1267, -317), (1490, -317), (1490, -303), (1253, -303)]
CUT = (1085, -706, 1215, -678, 1.0)      # a real cutting in the ground for the second station, and its floor
HOLE = (1090, -570, 1200, -530, 1.2)     # the first station's hole: listed in places/holes.json, the ground is flat there; 5.8 m deep (at 0.0, the level of the sea, its floor looked like water)
ramp = lambda v, a, b: (t := min(1, max(0, (v - a) / (b - a)))) * t * (3 - 2 * t)
def inside(p, r): return sum((a[1] > p[1]) != (b[1] > p[1]) and p[0] < (b[0] - a[0]) * (p[1] - a[1]) / (b[1] - a[1]) + a[0] for a, b in zip(r, r[1:] + r[:1])) % 2 == 1


def ground(x, y, h):
    if x < 1000 or y > -180 or y < -960: return h
    if inside((x, y), CANAL): return WATER - 1.5
    if CUT[0] < x < CUT[2] and CUT[1] < y < CUT[3]: return CUT[4]
    return h + (G - h) * ramp(x, 1000, 1020) * ramp(y, -960, -900)


def holes(ll):
    x0, y0, x1, y1, f = HOLE; return [{"id": "acid-hole-station", "name": "the pit: Yotsuya", "ring": [ll(*p) for p in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))], "y": round(f - 5.29, 2)}]


def build(O, street, BACK, BRIDGE, UNDER):
    t = lambda pts: [(x, BACK(y)) for x, y in pts]
    s = lambda name, kind, pts, spans={}, **k: street(name, kind, t(pts), spans, **{"sidewalk": "no", "surface": "asphalt", **k})
    rect = lambda x0, y0, x1, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    ring = lambda pts, **k: O.ring(t(pts), **k)
    node = lambda x, y, **k: O.node(x, BACK(y), **k)
    n = [0]
    def house(x0, y0, x1, y1, floors, kind="house"): n[0] += 1; return ring(rect(x0, y0, x1, y1), building=kind, height=round(floors * 3.1 + .6, 1), start_date=1960 + n[0] * 7 % 60, **{"building:levels": floors})
    # ---- what ties it to the town
    s("Uchibori Road", "tertiary", [(1060, -175), (1060, -880)], width=9, sidewalk="both"); s("Meiji Road", "tertiary", [(1470, -175), (1470, -290), (1470, -298), (1470, -322), (1470, -880)], {(2, 3): BRIDGE()}, width=9, sidewalk="both")
    s("Kaigan Road", "tertiary", [(1060, -880), (1470, -880)], width=9, sidewalk="both")
    s("", "residential", [(1060, -290), (1470, -290)], width=5)
    # ---- the stack: a dual carriageway kept LEFT, a street crossing it, a deck to ride, and an expressway of two decks (eastbound under westbound)
    A = dict(oneway="yes", lanes=2, width=7, sidewalk="left")
    s("Showa Avenue", "primary", [(1060, -243), (1245, -243), (1470, -243)], **A); s("Showa Avenue", "primary", [(1470, -257), (1245, -257), (1060, -257)], **A)
    s("Triple Crossing", "tertiary", [(1245, -175), (1245, -290)], width=8, sidewalk="both")
    s("First Deck", "secondary", [(1060, -250), (1078, -250), (1170, -250), (1350, -250), (1452, -250), (1470, -250)], {(1, 4): BRIDGE(1)}, width=7, lanes=2)
    M = dict(oneway="yes", lanes=2, width=8, bicycle="no", foot="no", maxspeed=60, ref="C1", sidewalk="none")
    s("Shuto Expressway", "motorway", [(1060, -608), (1030, -600), (1030, -570), (1030, -300), (1040, -268), (1072, -252), (1171, -250.4), (1349, -250.4), (1428, -254), (1452, -274), (1457, -320), (1457, -520), (1457, -560)], {(2, 11): BRIDGE(2)}, **M)
    s("Shuto Expressway", "motorway", [(1443, -560), (1443, -520), (1443, -320), (1438, -284), (1420, -258), (1351, -249.6), (1169, -249.6), (1078, -247), (1052, -276), (1044, -310), (1044, -570), (1044, -596), (1060, -600)], {(1, 10): BRIDGE(3)}, **M)
    for x, y in ((1060, -243), (1060, -257), (1245, -243), (1245, -257), (1470, -243), (1470, -257)): node(x, y, highway="traffic_signals")
    s("", "cycleway", [(1200, -175), (1200, -200), (1200, -234), (1200, -266), (1200, -290)], {(2, 3): UNDER()}, width=4, bicycle="designated")          # under all of them: five levels
    for i in range(12):
        x = 1070 + 32 * i
        if abs(x + 13 - 1200) > 20 and abs(x + 13 - 1245) > 20: house(x, -228, x + 26, -196, 8 + i * 5 % 9, "office")
    # ---- alleys: 2.0 to 3.9 m, no pavement, no names; crossings of four with a short dead end, and a gentle bend
    W, K = (3.9, 2.7, 3.5, 2.0, 3.0), ("residential", "service", "residential", "living_street", "residential")
    ys, xs = (-330, -357, -384, -411, -438, -465), (1085, 1122, 1159, 1196, 1230)
    for i, y in enumerate(ys): s("", K[i % 5], [(1060, y), (1159, y), (1247, y)], width=W[i % 5], noname="yes", **({"service": "alley"} if K[i % 5] == "service" else {}))
    for i, x in enumerate(xs): s("", K[(i + 2) % 5], [(x, -290), (x + (4 if i == 1 else 0), -384), (x, -485)], width=W[(i + 2) % 5], noname="yes", **({"service": "alley"} if K[(i + 2) % 5] == "service" else {}))
    s("", "residential", [(1060, -485), (1247, -485)], width=3.6, noname="yes")
    for a, b in zip((1060 + 4, *xs), (*xs, 1247)):
        for c, d in zip((*ys[1:], -485), ys):
            x0, x1, y0, y1 = a + 3.2, b - 3.2, c + 2.8, d - 2.8; m = max(1, round((x1 - x0) / 9)); w = (x1 - x0) / m; mid = (y0 + y1) / 2
            for i in range(m): house(x0 + i * w + .4, y0, x0 + (i + 1) * w - .4, mid - .4, 2 + n[0] % 2); house(x0 + i * w + .4, mid + .4, x0 + (i + 1) * w - .4, y1, 2 + n[0] % 3)
    for i in range(18): node(1070 + 10 * i, (-330, -384, -438)[i % 3] + 1.5, **({"power": "pole"} if i % 3 else {"amenity": "vending_machine", "vending": "drinks"}))
    # ---- the canal between its walls, with lanes along it and four bridges
    fine = [(p[0] + (q[0] - p[0]) * i / k, p[1] + (q[1] - p[1]) * i / k) for p, q in zip(CANAL, CANAL[1:] + CANAL[:1]) for k in (max(1, round(math.dist(p, q) / 12)),) for i in range(k)]      # (a point every 12 m: the bake takes the water's level from the ground at these)
    ring(fine, natural="water", water="canal", name="Acid Canal"); O.way(t([(1260, -870), (1260, -310), (1490, -310)]), {"waterway": "canal", "name": "Acid Canal"})
    for l in ([(1252.5, -870), (1252.5, -302.5), (1490, -302.5)], [(1267.5, -870), (1267.5, -317.5), (1490, -317.5)]): O.way(t(l), {"barrier": "retaining_wall", "material": "concrete", "height": 4})
    s("", "residential", [(1247, -290), (1247, -880)], width=4, noname="yes"); s("", "residential", [(1470, -323.5), (1273, -323.5), (1273, -880)], width=4, noname="yes")
    s("", "residential", [(1247, -411), (1251, -411), (1269, -411), (1273, -411), (1470, -411)], {(1, 2): BRIDGE()}, width=4)
    s("", "footway", [(1247, -760), (1251, -760), (1269, -760), (1273, -760)], {(1, 2): BRIDGE()}, width=3)
    # ---- a second crossing, ridden on every level: street, two viaducts, a cycle underpass
    s("Nakasendo", "secondary", [(1060, -620), (1251, -620), (1269, -620), (1330, -620), (1385, -620), (1470, -620)], {(1, 2): BRIDGE()}, width=9, sidewalk="both")
    s("Middle Viaduct", "secondary", [(1380, -411), (1380, -490), (1380, -760), (1380, -850), (1380, -880)], {(1, 3): BRIDGE(1)}, width=8, lanes=2)
    s("High Viaduct", "secondary", [(1330, -411), (1335, -430), (1376, -590), (1396, -660), (1420, -840), (1420, -880)], {(1, 4): BRIDGE(2)}, width=8, lanes=2)
    s("", "residential", [(1273, -560), (1470, -560)], width=5); s("", "residential", [(1273, -690), (1470, -690)], width=5)
    s("", "cycleway", [(1310, -560), (1310, -572), (1310, -606), (1310, -634), (1310, -668), (1310, -690)], {(2, 3): UNDER()}, width=4, bicycle="designated")
    # ---- a roundabout for traffic that keeps left (clockwise), on nameless streets
    c = [(1360 + 15 * math.cos(-i / 16 * 2 * math.pi), -365 + 15 * math.sin(-i / 16 * 2 * math.pi)) for i in range(16)]; O.way(t(c + c[:1]), {"highway": "tertiary", "junction": "roundabout", "oneway": "yes", "width": 7, "surface": "asphalt"})
    s("", "tertiary", [(1273, -365), c[8]], width=7); s("", "tertiary", [c[0], (1470, -365)], width=7); s("", "tertiary", [c[4], (1360, -411)], width=7); s("", "tertiary", [c[12], (1360, -323.5)], width=7)
    # ---- station one: rails in tunnels that come out into a listed hole; station two: a cutting in the ground itself, a street over it
    x0, y0, x1, y1, _ = HOLE
    for y in (-547, -553):
        for a, b, k in ((1010, x0, UNDER()), (x0, x1, {"layer": -1}), (x1, 1240, UNDER())): O.way(t([(a, y), (b, y)]), {"railway": "rail", "name": "Chuo Line", "electrified": "contact_line", **k})
    ring(rect(x0 + 8, -563, x1 - 8, -557), railway="platform", public_transport="platform", layer=-1, surface="concrete"); node(1145, -550, railway="station", name="Yotsuya Acid", layer=-1)
    for p in ([(1060, -520), (1247, -520)], [(1060, -580), (1247, -580)], [(1078, -520), (1078, -580)], [(1212, -520), (1212, -580)]): s("", "residential", p, width=5)
    O.way(t([(1206, -550), (1196, -560)]), {"highway": "steps", "level": "-1;0", "incline": "down"}); ring(rect(1202, -560, 1208, -540), building="train_station", name="Yotsuya Acid", height=5)
    x0, y0, x1, y1, _ = CUT
    for y in (-689, -695): O.way(t([(x0 + 1, y), (x1 - 1, y)]), {"railway": "rail", "name": "Yamanote Line", "electrified": "contact_line", "cutting": "yes"})
    ring(rect(x0 + 15, -684, x1 - 15, -680), railway="platform", public_transport="platform", surface="concrete"); node(1130, -692, railway="station", name="Ochanomizu Acid")
    for y in (-672, -712): s("", "residential", [(1060, y), (1247, y)], width=5)
    s("", "residential", [(1150, -672), (1150, -676), (1150, -708), (1150, -712)], {(1, 2): BRIDGE()}, width=6)
    # ---- shops one over the other, upright signs, and a shopping street under a roof (first half: only a tag; second half: a roof as a building)
    s("Ginza Acide", "residential", [(1060, -790), (1247, -790)], width=6)
    s("Nakamise Arcade", "pedestrian", [(1060, -840), (1150, -840)], covered="yes", width=6); s("Nakamise Arcade", "pedestrian", [(1150, -840), (1247, -840)], width=6); ring(rect(1154, -844, 1240, -836), building="roof", layer=1, height=9, min_height=7.5, name="Nakamise Roof")
    trades = ("shop", "convenience"), ("amenity", "restaurant"), ("shop", "clothes"), ("amenity", "bar"), ("shop", "books"), ("amenity", "cafe"), ("shop", "hairdresser"), ("amenity", "karaoke_box"); names = ("喫茶アシッド", "Izakaya Base", "本屋リトマス", "Bar Titration", "Ramen Molar", "薬局")
    q = 0
    for i in range(14):
        x = 1072 + 12 * i
        for y0, y1, front, up in ((-783, -760, -783, 1), (-820, -797, -797, -1), (-834, -824, -834, 1), (-866, -846, -846, -1)):
            tall = y0 in (-783, -820); floors = 4 + i * 3 % 6 if tall else 2; house(x, y0, x + 11, y1, floors, "retail")
            for f in range(-1 if i % 4 == 0 and tall else 0, floors if tall else 1):
                if tall and i % 5 == 4 and f == 0: continue                    # shops upstairs only
                k, v = trades[q % 8]; node(x + 5 + .3 * f, front + .8 * up, **{k: v, "name": names[q % 6], "level": f, **({"name:en": f"Acid {v} {q}"} if q % 3 == 0 else {})}); q += 1
            if tall: node(x + 10.5, front - .4 * up, advertising="sign", support="wall_mounted", height=8, visibility="street", message="commercial")
    print(f"tokyo: {n[0]} houses, {q} shops")
