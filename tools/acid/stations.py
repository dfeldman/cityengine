"""Round 9, "stations, stadium, fort, far massing" (CHECKLIST.md). TRUE places x 120..1490, y 850..2330 (north of all the rest), and the fort under the Golden Gate Bridge at (-361,-1690).
make.py uses it. stations.json: outlines of the real stations and grounds, metres round their middle (the Kezar stands: from the field's), cut from OSM once."""
import json, math, os
HERE = os.path.dirname(os.path.realpath(__file__)); LM = os.path.join(HERE, "../../public/landmarks"); RINGS = json.load(open(os.path.join(HERE, "stations.json")))
NORTH_EDGE = 2350                                            # the map's box
OWN, OWN_REL = 2_100_000_001, 950_000_001                    # our own numbers for buildings (over all of OpenStreetMap's; a relation's building is 2 n + 1, so it stays under 2^30)
FORT = (-361, -1690)                                         # the middle of the arch between the pylons S1 and S2 (sf_bridges.hpp: 983 to 1095 m from the bridge's middle)
SPIT, LEDGE, SHORE_H = (-412, -1742, -1638), (-2010, -1738), 3.5      # the fort's point: x of its tip, y from, to; the road along the shore under the bluff: y from, to
LANES = "asphalt concrete concrete:plates paving_stones sett cobblestone unhewn_cobblestone brick grass_paver metal wood fine_gravel gravel pebblestone compacted dirt sand grass woodchips tartan".split()
HEAVY_KEZAR = (190, -1660)
MODELS = [   # builder, (east, north), the side it faces, size (None: its outline, under our own number)
    ("gareDeLest", (270, 1095), 180, [203, 378]), ("oraclePark", (1245, 1030), None, [271, 206]), ("stadeCharlety", (570, 1605), 280.5, [220, 184]), ("accorArena", (812, 1605), 51, [168, 196]), ("jeanBouin", (1040, 1605), 187, None),
    ("heliport", (880, 1090), 0, [130, 130]), ("ceintureStation", (480, 1212), None, None), ("ceintureStationBrick", (556, 1212), None, None), ("ceintureStationPlain", (632, 1212), None, None), ("ceintureStation#2", (706, 1212), None, None),
    ("tiburonDepot", (806, 1212), None, None), ("pontCardinet", (885, 1212), 180, [57.9, 42]), ("fireStation35", (1440, 1212), "street", None),
    ("ediculeDauphine", (150, 912), 180, [7.4, 12.1]), ("kiosqueNoctambules", (150, 940), 180, [7.6, 4]), ("gareAlmaStreet", (145, 975), 90, [26.9, 10.3]), ("powellTurntable", (1000, 1466), 341, [10, 10]), ("fortPoint", FORT, 0, [66, 56])]
ENTRANCES = {"Terminus": (420, 889), "Surface Row": (752, 889), "Heliport": (992, 1172), "Ballpark": (1090, 889)}
HELIPORT = (880, 1090)


def flat(n):
    for e in json.load(open(os.path.join(LM, n))):
        if "include" in e: yield from flat(e["include"])
        else: yield e


def shore(x, y, h, coast):
    """the ground round the fort: a flat point with a sea wall, and a ledge for the road to it"""
    if SPIT[0] < x < coast + 22 and SPIT[1] < y < SPIT[2]: return SHORE_H
    if coast + 1 < x < coast + 40 and LEDGE[0] - 60 < y < LEDGE[1]:                       # (down to it over 50 m; never under it)
        t = max(0, min(1, (LEDGE[0] + 50 - y) / 50)) if x < coast + 22 else 1; return max(SHORE_H, SHORE_H + (h - SHORE_H) * t)
    return h


def coastline(pts):
    """the coast with the fort's point in it (pts: true places, from north to south)"""
    out = [p for p in pts if p[1] >= SPIT[2]]; rest = [p for p in pts if p[1] <= SPIT[1]]
    return out + [(out[-1][0], SPIT[2]), (SPIT[0], SPIT[2]), (SPIT[0], SPIT[1]), (rest[0][0], SPIT[1])] + rest


def build(O, street, rail, BACK, BRIDGE, looks, coast):
    t = lambda pts: [(x, BACK(y)) for x, y in pts]; s = lambda name, kind, pts, spans={}, **k: street(name, kind, t(pts), spans, **k); node = lambda x, y, **k: O.node(x, BACK(y), **k)
    rect = lambda x0, y0, x1, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]; area = lambda b, id=None, **k: O.ring(t(rect(*b)), id=id, **k)
    # ---- the outlines, under our own numbers
    n = 0
    for m, (x, y), _, size in MODELS:
        if size: continue
        rings = [t([(x + a, y + b) for a, b in r]) for r in RINGS[m]]; tags = {"building": "stadium" if m == "jeanBouin" else "yes" if "fire" in m else "train_station", "height": 9}
        if len(rings) == 1: O.ring(rings[0], id=OWN + n, **tags)
        else: O.rels.append(([(O.ring(r), "inner" if i else "outer") for i, r in enumerate(rings)], {"@id": OWN_REL, "type": "multipolygon", **tags}))
        n += 1
    for m, id in (("kezarNorthStand", 476260391), ("kezarSouthStand", 476260390)): O.ring(t([(HEAVY_KEZAR[0] + a, HEAVY_KEZAR[1] + b) for a, b in RINGS[m][0]]), id=id, building="grandstand", height=9)
    # ---- streets
    s("Deck Street", "tertiary", [(1000, 762), (1000, 880), (1000, 1180), (1000, 1315), (1000, 1480)], width=10); s("Far Street", "tertiary", [(1480, 762), (1480, 880), (1480, 1180), (1480, 1315), (1480, 1480), (1480, 1720)], width=10)
    bus = {"bus:lanes": "designated|yes|yes|designated", "lanes": 4}
    s("Terminus Street", "secondary", [(115, 880), (430, 880), (760, 880), (1000, 880), (1480, 880)], width=15, **bus)
    for y, name, k in ((1180, "Depot Road", {"width": 13}), (1315, "Viaduct Street", {"width": 9}), (1480, "Stadium Way", {"width": 10}), (1720, "Suburb Road", {"width": 9})): s(name, "tertiary", [(x, y) for x in (430, 760, 1000, 1480) if y < 1720 or x != 1000], **k)
    s("Cour de l'Est", "tertiary", [(115, 880), (115, 1100), (115, 1315), (430, 1315)], width=8)
    s("Platform Street", "tertiary", [(430, y) for y in (880, 1180, 1315, 1480, 1720)], width=9); s("Rotor Street", "tertiary", [(760, y) for y in (880, 1180, 1315, 1480)], width=9)
    # ---- the terminus: four tracks out of the Gare de l'Est; two tracks with wayside stations of every kind; the elevated metro; light rail; a cable car to its turntable
    for x in (247, 259, 281, 293): rail("rail", t([(x, 1130), (x, 1400), (x, 1725)]), electrified="contact_line", gauge=1435)
    for x in (253, 287): area((x - 2.5, 1325, x + 2.5, 1425), railway="platform", surface="concrete", public_transport="platform")
    for y in (1240, 1244.6): rail("rail", t([(435, y), (1475, y)]), gauge=1435, electrified="no")
    area((1040, 1204, 1078, 1220), id=OWN + 20, building="train_station", name="Plain Station", height=7, **{"building:levels": 1, "roof:shape": "gabled", "roof:height": 3})
    area((1040, 1231, 1140, 1236), building="roof", name="Platform roof", height=4.4, min_height=4)
    area((1200, 1200, 1262, 1224), id=OWN + 21, building="train_station", name="Modern Station", height=14, **{"building:levels": 2, "building:material": "glass"})
    for x0, x1, name in ((445, 740, "Ceinture"), (780, 920, "Depot"), (1040, 1160, "Plain"), (1200, 1290, "Modern"), (1330, 1400, "Halt")):
        for y0, y1 in ((1232, 1237.4), (1247.2, 1252)): area((x0, y0, x1, y1), railway="platform", public_transport="platform", surface="paving_stones", name=name)
        node((x0 + x1) / 2, 1239, railway="halt" if name == "Halt" else "station", public_transport="station", train="yes", name=f"{name} Station")
    node(1365, 1249.5, amenity="shelter", shelter_type="public_transport")
    for y in (1296, 1299.6): rail("subway", t([(440, y), (1470, y)]), {(0, 1): BRIDGE(1)}, gauge=1435)
    for x in (600, 1150): node(x, 1298, railway="station", station="subway", name=f"Elevated {x}"); area((x - 36, 1291, x + 36, 1304.6), building="train_station", name=f"Elevated {x}", height=9, min_height=5, layer=1)
    rail("light_rail", t([(440, 1178), (1000, 1178), (1470, 1178)]), electrified="contact_line"); rail("light_rail", t([(440, 1182), (1000, 1182), (1470, 1182)]), electrified="contact_line")
    for x in (520, 700, 880, 1120, 1300, 1420): node(x, 1178, railway="tram_stop", name=f"Depot Road {x}"); node(x, 1182, railway="tram_stop", name=f"Depot Road {x}")
    rail("tram", t([(1000, 1190), (1000, 1315), (1000, 1466)]), electrified="no", gauge=1067)
    for y in (1200, 1455): node(1000, y, railway="tram_stop", name="Turntable" if y > 1400 else "Depot Road")
    for name, (x, y) in ENTRANCES.items(): node(x, y, railway="subway_entrance", name=name)
    # ---- buses: lanes and stops on Terminus Street, a bus station with bays and a roof, a road for buses only, a garage
    for i, x in enumerate(range(200, 1480, 80)):
        if abs(x - 1000) > 20 and abs(x - 760) > 20 and abs(x - 430) > 20: node(x, 889 if i % 2 else 871, highway="bus_stop", name=f"Terminus {i}", shelter="yes" if i % 4 < 2 else "no", bus="yes")
    area((775, 896, 985, 990), amenity="bus_station", name="Acid Bus Station", surface="asphalt")
    s("Bus Loop", "busway", [(790, 880), (790, 975), (970, 975), (970, 880)], width=7, surface="concrete")
    for i in range(6): x = 812 + 26 * i; s("", "service", [(x, 880), (x, 975)], width=5, access="no", bus="designated", service="bus"); area((x + 7, 900, x + 11, 955), highway="platform", public_transport="platform", surface="paving_stones"); node(x + 9, 926, highway="bus_stop", name=f"Bay {i + 1}", shelter="yes")
    area((818, 912, 955, 944), building="roof", name="Bus station roof", height=6, min_height=5.4)
    area((1110, 1146, 1190, 1168), building="garage", name="Bus garage", height=8)
    # ---- the heliport's own tags, beside its model
    area((812, 1022, 948, 1158), aeroway="heliport", name="Acid Heliport", surface="asphalt")
    for x, y in ((905, 1150), (925, 1150)): node(x, y, aeroway="helipad", name="Pad")
    # ---- one lane of each surface
    for i, f in enumerate(LANES):
        x = 442 + 15.6 * i; car = i < 9; s(f"{f.replace(':', ' ').replace('_', ' ').title()} Lane", "residential" if car else "track" if f in ("compacted", "gravel", "dirt", "sand") else "path", [(x, 880), (x, 1030), (x, 1180)], width=6 if car else 3.5, surface=f, bicycle="yes", **({} if car else {"foot": "yes"}))
    for i, f in enumerate(("sett", "cobblestone", "unhewn_cobblestone", "sett", "sett", "brick", "paving_stones", "grass_paver")): area((446 + 38 * i, 1262, 476 + 38 * i, 1286), highway="pedestrian", area="yes", surface=f, name=f"Square of {f} {i + 1}")
    # ---- the wood with the odd paths: a bridle trail as San Francisco tags it, one as OSM's wiki says, and others
    area((436, 1330, 1474, 1466), natural="wood", name="Bridle Wood")
    loop = [(470 + 0, 1398)] + [(972 + 480 * math.cos(a), 1398 + 52 * math.sin(a) + 6 * math.sin(5 * a)) for a in (math.pi - i * math.pi / 18 for i in range(1, 36))] + [(470, 1398)]
    s("Bridle Trail", "path", loop[:19], width=3, surface="dirt", horse="designated", foot="designated", bicycle="designated"); s("Bridle Path", "bridleway", loop[18:], width=3, surface="sand", horse="designated", foot="yes", bicycle="yes")
    s("", "bridleway", [(430, 1398), (470, 1398)], width=3, surface="dirt", horse="designated"); s("", "path", [(loop[18][0], loop[18][1]), (1480, loop[18][1])], width=3, surface="dirt")
    for i, (kind, k) in enumerate((("track", {"tracktype": "grade5", "surface": "grass"}), ("path", {"surface": "woodchips", "mtb:scale": 2}), ("path", {"surface": "wood", "bridge": "boardwalk"}), ("path", {"surface": "rock", "sac_scale": "alpine_hiking", "trail_visibility": "bad"}), ("footway", {"surface": "stepping_stones", "bicycle": "no"}),
                                   ("steps", {"surface": "wood", "ramp:bicycle": "yes"}), ("cycleway", {"surface": "asphalt", "foot": "no"}), ("path", {"surface": "mud", "informal": "yes"}), ("footway", {"surface": "brick", "covered": "yes"}), ("living_street", {"surface": "unhewn_cobblestone"}))):
        x = 520 + 92 * i; s(f"Odd Path {i + 1}", kind, [(x, 1315), (x + 10, 1370), (x - 10, 1425), (x, 1480)], width=2.5 if i != 9 else 5, **{"bicycle": "yes", **k})
    # ---- a stadium the map knows and no model does
    area((1195, 1510, 1435, 1700), leisure="stadium", name="Plain Stadium"); oval = [(1315 + (52 if math.cos(a) > 0 else -52) + 38 * math.cos(a), 1605 + 38 * math.sin(a)) for a in (i * math.pi / 16 + .01 for i in range(32))]
    O.ring(t(oval), leisure="track", sport="running", surface="tartan", name="Plain Track"); area((1265, 1572, 1365, 1638), leisure="pitch", sport="soccer", surface="grass")
    for b in ((1225, 1656, 1405, 1684), (1225, 1526, 1405, 1554)): area(b, building="grandstand", height=12, name="Plain Stand")
    # ---- the suburb far from everything: plain blocks, for the far massing
    m = 0
    for x in (430, 760, 1090, 1480): s(f"Suburb Street {x}", "residential", [(x, 1720 if x != 1090 else 1720), (x, 1920), (x, 2120), (x, 2320)], width=9)
    for y in (1920, 2120, 2320): s(f"Suburb Lane {y}", "residential", [(430, y), (760, y), (1090, y), (1480, y)], width=8)
    for i, x0 in enumerate((430, 760, 1090)):
        for j, y0 in enumerate((1720, 1920, 2120)):
            w = ((330, 330, 390)[i] - 30) / 4
            for a in range(4):
                for b in range(3): h = (9, 15, 21, 30, 48, 75)[(3 * a + 5 * b + i + 2 * j) % 6]; x, y = x0 + 15 + w * a, y0 + 14 + 58 * b; looks.setdefault("brutalist" if h > 40 else "bauhaus", []).append(area((x + 4, y + 4, x + w - 4, y + 50), building="apartments", height=h, **{"building:levels": round(h / 3)})); m += 1
    # ---- the road to the fort, along the shore under the bluff
    s("Marine Drive", "tertiary", [(75, -2042), (-90, -2042), (-215, -2038), (coast(BACK(-2020)) + 14, -2020), *((coast(BACK(y)) + 11, y) for y in range(-2000, -1739, 20)), (coast(BACK(-1732)) + 8, -1732), (-300, -1731)], width=6)
    s("Fort Walk", "cycleway", [(-300, -1731), (-403, -1731), (-403, -1648)], width=4, surface="concrete"); s("Fort Walk", "cycleway", [(-403, -1648), (-300, -1648), (-300, -1731)], width=4, surface="concrete")      # (a ring: the ride graph cuts dead ends of over 80 m)
    print(f"round 9: {n} outlines under our own numbers, {m} blocks in the suburb")


def models(ll):
    lists = {e["procedural"]: e for c in ("san-francisco", "paris") for e in flat(c + ".json") if e.get("procedural")}; out, n = [], 0
    for m, (x, y), front, size in MODELS:
        e = {k: v for k, v in lists[m.split("#")[0]].items() if k not in ("osm", "lat", "lon", "size", "front", "note", "madeBy", "baseY", "offset" if m == "x" else "")}
        e |= {"name": f"Acid {e['name']}" + (" 2" if "#" in m else "")}
        if front is not None: e["front"] = front
        if size: e |= {"size": size, **dict(zip(("lat", "lon"), ll(x, y)))}
        else: e["osm"] = [f"relation/{OWN_REL}" if len(RINGS[m]) > 1 else f"way/{OWN + n}"]; n += 1
        if m == "heliport": e["offset"] = [0, .55, 0]      # (a model without an outline is set .5 m into the ground, its apron is .3 m high: without this only the hangar shows)
        out.append(e)
    return out
