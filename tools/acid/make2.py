#!/usr/bin/env python3
"""AcidCity2: 600 x 600 m that hold only the hard cases (port/data/cities/acidcity1/WISHLIST.md), each once, along one street in a loop.

    make2.py --lists          only the city's own files (port/data/cities/acidcity2, the recipe, its zone, cases.json, what is laid over): nothing shared
    make2.py --dry FOLDER     that, and the ground's tiles and the map into FOLDER: nothing is pinned or unpinned
    make2.py [CACHE]          all, and pins it (default tools/cache/acidcity2, deleted and made again). ALWAYS run the fetch and the bake after it:
    python3 bakery/tools/downloads.py fetch acidcity2 --local --cache tools/cache/acidcity2 && python3 bakery/bake acidcity2
    --vary=N                  the house of case 10 is N metres higher: a small change, to time the bake of one case

Metres: x east, y north of the centre (the game's z); heights over the sea, the flat ground is G. The classes for the map and the tiles are make.py's.
"""
import datetime, json, math, os, shutil, sys

HERE = os.path.dirname(os.path.realpath(__file__)); sys.path.insert(0, HERE); sys.dont_write_bytecode = True
args = sys.argv[1:]; sys.argv = sys.argv[:1]          # (make.py looks at them)
import make                                            # describes acidcity1 in memory and writes nothing; its map is not used
CITY, LAT, LON = "acidcity2", 45.0, -30.0              # never moves; in the strip of the acid cities, 1060 km west of acidcity1
G, HALF = 8.0, 300                                     # the flat ground; half the map's side
VARY = next((float(a[7:]) for a in args if a.startswith("--vary=")), 0.0)
make.LAT, make.LON, make.R, make.BACK = LAT, LON, (lambda y: y), (lambda y: y)     # make.py's river stretches its places; here a place is a place
O = make.O = make.Osm()
from make import BRIDGE, REPO, UNDER, box, ll, oval, ramp, rect, street
HOME = os.path.join(REPO, "port/data/cities", CITY); LM = os.path.join(REPO, "public/landmarks"); LAID = os.path.join(REPO, "tools/cache", CITY + "-laid-over")
band = lambda v, a, b, c, d: ramp(v, a, b) * (1 - ramp(v, c, d))      # 0 at a, 1 from b to c, 0 at d

# ---------------------------------------------------------------- the numbers to tune
A, B, C, D = 200, 140, 0, -140                         # the four rows of the street (y)
WEST, EAST = -285, 275                                 # its two ends (x)
RIDGE = dict(x=170, mouth=75, crest=45, wide=45, y=(98, 115, 222, 244))            # as levels.py: mouths 75 m from the crest, but lower by the height it has there, so that the street before them is level
STEP = dict(x=(-275, -265, -185, -175), y=213, high=13)                            # case 2
# case 1. The bake blurs its ground (posts of 4 m, bareEarthF): a step comes out some 12 m wide and what is narrow loses half its height. So strips and hollow are wide and deep here to be a 3 m path and a drop of 4 m there
PATH = dict(x=(-190, -112), ends=(-122, 186, 167), start=(-186, 186), half=4.0, hollow=5.5, fall=1.0, low=6.5, edge=1.0, out=(146, 154))     # two paths from `start`, to y 186 and y 167 at x -122; half a strip; the hollow and the ground beyond them lie so much lower; a step is `edge` wide
BANK = dict(x=(-108, -76), y=174, half=4.0, low=5.5, edge=1.0, out=(13, 20))       # plain: one path on a bank, a drop on both sides
PIT = dict(x=(-85, -25), y=(214, 282), deep=8)                                     # case 4
HUMP = dict(x=(-272, -242, -150, -128), y=(10, 65, 75, 130), high=10)              # cases 10, 11
YARD = dict(x=-100, y=104, half=11, deep=6)                                        # case 12
WAVES = dict(x=(-280, -265, 35, 50), y=(-112, -100, -36, -20), high=2.5)           # case 13: uneven ground
HALL = (-115, -68, 307.6, 72)                                                      # case 13: x, y, length, depth
DECK, DECK_S = G + 6.5, G + 7.3                                                    # case 7: the raised road, and its southern branch
BASIN = (-15, 95, 12, 8)                                                           # case 14
RIVER, CANAL, BAY = rect(-292, -250, 20, -215), rect(48, -285, 60, -200), rect(110, -290, 290, -205)      # case 15
WATER = 5.0


def ground(x, y):
    r = RIDGE; hill = lambda d: r["crest"] * math.exp(-d * d / 2 / r["wide"] ** 2); h = G + max(0, hill(x - r["x"]) - hill(r["mouth"])) * band(y, *r["y"])
    h += HUMP["high"] * band(x, *HUMP["x"]) * band(y, *HUMP["y"])
    if y >= STEP["y"]: h += STEP["high"] * band(x, *STEP["x"])
    p, (sx, sy), (ex, yn, ys) = PATH, PATH["start"], PATH["ends"]
    if p["x"][0] < x < p["x"][1] and p["out"][0] < y < A - 6:                     # sides of the two strips, measured across them
        south = sy + (ys - sy) * (x - sx) / (ex - sx); slant = math.hypot(ex - sx, ys - sy) / (ex - sx); a, b = (yn - y) - p["half"], (y - south) / slant - p["half"]; step = lambda d: ramp(d, 0, p["edge"])
        h -= (p["hollow"] + p["fall"] * ramp(x, sx, ex)) * min(step(a), step(b), step(ex - x)) if y > south else p["low"] * step((south - y) / slant - p["half"]) * ramp(y, *p["out"]) * band(x, sx, sx + 6, ex - 1, ex)
    b = BANK; d = abs(y - b["y"])
    if b["x"][0] < x < b["x"][1]: h -= b["low"] * ramp(d, b["half"], b["half"] + b["edge"]) * (1 - ramp(d, *b["out"])) * min(ramp(x - b["x"][0], 0, 3), ramp(b["x"][1] - x, 0, 3))
    if PIT["x"][0] < x < PIT["x"][1] and PIT["y"][0] < y < PIT["y"][1]: h -= PIT["deep"]
    h += WAVES["high"] * math.sin(x / 23) * math.sin(y / 17) * band(x, *WAVES["x"]) * band(y, *WAVES["y"])
    for ring in (RIVER, CANAL, BAY):
        (x0, y0), (x1, y1) = ring[0], ring[2]; e = max(x0 - x, x - x1, y0 - y, y - y1)     # metres outside the water
        if e < 0: return WATER - 1.5
        if e < 9: h = WATER + 0.5 + (h - WATER - 0.5) * ramp(e, 1, 9)
    return h


# ---------------------------------------------------------------- the street, in the order of the ride
WALKS, LAID_OVER, LOOKS = [], [], {}
CASE = dict(width=8, lanes=2, sidewalk="both", surface="asphalt")
xe = PATH["x"][1] + 1; m0, m1 = RIDGE["x"] - RIDGE["mouth"], RIDGE["x"] + RIDGE["mouth"]
street("Acid Tunnel", "secondary", [(60, A), (m0, A), (m1, A), (EAST, A)], {(1, 2): UNDER()}, width=10, lanes=2, surface="asphalt")                 # 3
street("Broadway", "secondary", [(EAST, B), (m1, B), (m0, B), (60, B)], {(1, 2): UNDER()}, width=15, lanes=4, surface="asphalt")                    # 5
street("Case Street", "tertiary", [(WEST, A), (-190, A), (xe, A), (BANK["x"][1] + 3, A), (15, A), (60, A)], **CASE)
street("Case Street", "tertiary", [(EAST, A), (EAST, B)], **CASE)
street("Case Street", "tertiary", [(60, B), (15, B), (-66, B), (-200, B)], **CASE)
street("Case Street", "tertiary", [(-200, y) for y in (B, 120, 100, 80, 60, 38, 20, C)], **CASE)
for a, b in zip(row := (-200, -120, -60, -20, 20, 70, 130, 200, EAST), row[1:]): street("Case Street", "tertiary", [(a, C), (b, C)], **CASE)        # 17: many map edges, the start in the middle of one
street("Case Street", "tertiary", [(EAST, C), (EAST, D), (215, D)], **CASE)
street("Case Street", "tertiary", [(-95, D), (WEST, D), (WEST, C), (WEST, A)], **CASE)
street("Case Street", "tertiary", [(WEST, C), (-200, C)], **CASE)


def deck(pts, **k):                                    # pts with heights: walkways.json lays them so, else every layer is 5.5 m
    WALKS.append((O.way([p[:2] for p in pts], {"highway": "tertiary", "name": "Case Street", "surface": "asphalt", **BRIDGE(), **k}), pts))


# 7, 8: one raised road, two decks 0.8 m apart in height, one road again. West on the north deck, east on the south one
FULL = dict(width=12, lanes=2, sidewalk="both", **{"parking:both": "lane", "parking:lane:both": "parallel"}); HALFWAY = dict(width=6, lanes=1, oneway="yes", sidewalk="right")
deck([(215, D, G), (150, D, DECK), (110, D, DECK)], **FULL)
deck([(110, D, DECK), (90, D + 10, DECK), (30, D + 10, DECK), (10, D, DECK)], **HALFWAY)
deck([(10, D, DECK), (30, D - 10, DECK_S), (90, D - 10, DECK_S), (110, D, DECK)], **HALFWAY)
deck([(10, D, DECK), (-30, D, DECK), (-95, D, G)], **FULL)
street("Under Street", "residential", [(130, C), (130, -100), (130, -185)], width=7, sidewalk="both")                                             # 6

# 1: two paths with a hollow between them, and one on a bank. No wall in the map: the game puts walls where the ground steps
(sx, sy), (ex, yn, ys), PAVED = PATH["start"], PATH["ends"], dict(width=3, surface="paving_stones", bicycle="yes")
street("Wall Path", "footway", [(-190, A), (sx, sy), (ex, yn), (xe, yn), (xe, A)], **PAVED); street("Hollow Path", "footway", [(sx, sy), (ex, ys), (xe, BANK["y"]), (xe, yn)], **PAVED)
street("Bank Path", "footway", [(xe, BANK["y"]), (BANK["x"][1] + 3, BANK["y"]), (BANK["x"][1] + 3, A)], **PAVED)
# 3: a painted mouth on the east mouth of Acid Tunnel; the west one stays plain
entry = lambda f, k: next(e for e in json.load(open(os.path.join(LM, "paris", f + ".json"))) if e.get("procedural") == k)
bare = lambda e: {k: v for k, v in e.items() if k not in ("note", "madeBy")}; spot = lambda x, y: dict(zip(("lat", "lon"), ll(x, y)))
LAID_OVER.append({**bare(entry("portals", "roadPortal")), "name": "Acid2 blind mouth", **spot(m1, A), "front": 270, "size": [14, 6]})
# 4: a museum half over a pit (a plain building without the list laid over it), and a plain one
O.ring(rect(PIT["x"][0] - 50.5, 220.5, PIT["x"][0] + 50.5, 235.5), id=54188996, building="museum", name="Orangerie Acide", height=14)
LAID_OVER.append({**bare(entry("museums", "orangerie")), "name": "Acid2 Orangerie", "front": 180})
O.ring(box(PIT["x"][0], 262, 70, 26), building="office", name="Pit House", height=16, **{"building:levels": 4})
# 9: an arcade as east of the Rue de l'Échelle: the house, the raised strip before it, the walk under the strip. And acidcity1's Nakamise, shorter
ax0, ax1, front, back = -62, -12, 149, 153.5; ar = {"height": 20, "building:levels": 6, "roof:shape": "flat"}
LOOKS["haussmann"] = [O.ring(rect(ax0, back, ax1, 175), building="apartments", name="Arcade House", **ar), O.ring(rect(ax0, front, ax1, back), **{"building:part": "yes", "min_height": 6.5, "building:min_level": 2, **ar})]
mid = (front + back) / 2; street("Arcade Walk", "footway", [(ax0 - 4, B), (ax0 - 4, mid), (ax0, mid), (ax1, mid), (ax1 + 4, mid), (ax1 + 4, B)], {(2, 3): {"covered": "arcade"}}, width=3.5)
for i, (k, v) in enumerate((("shop", "bakery"), ("shop", "books"), ("amenity", "cafe"), ("shop", "clothes"))): O.node(ax0 + 6 + 12 * i, back + 0.6, name=f"{v.title()} Arcade", **{k: v})
street("Nakamise Arcade", "pedestrian", [(15, B), (15, 150), (15, 170), (15, 190), (15, A)], {(1, 2): {"covered": "yes"}}, width=6)
O.ring(rect(11, 171, 19, 189), building="roof", layer=1, height=9, min_height=7.5, name="Nakamise Roof")
for x in (3.5, 26.5):
    O.ring(box(x, 170, 14, 38), building="retail", height=7, **{"building:levels": 2})
    for y, v in ((158, "convenience"), (170, "tea"), (182, "stationery")): O.node(x + (6.4 if x < 15 else -6.4), y, shop=v, name=f"{v.title()} {int(x)}")
# 10, 11: a steep street, a cross street in the middle of the slope, two houses with a shop half in the ground
street("Steep Cross", "residential", [(-240, 38), (-200, 38), (-150, 38)], width=7, sidewalk="both", kerb="raised")
O.node(-200, 34, highway="crossing", crossing="marked")
for n, x, y, side in ((1, -183, 53, -1), (2, -217, 23, 1)):
    O.ring(box(x, y, 14, 13), building="apartments", height=10 + (VARY if n == 1 else 0), **{"building:levels": 3, "addr:housenumber": 10 * n, "addr:street": "Case Street"})
    O.node(x + side * 6.4, y, shop=("bakery", "florist")[n - 1], name=("Slope Bakery", "Slope Flowers")[n - 1])
# 12: a plaza with a sunken yard; stand, acts and a paddock at its edge (holes, entertainers, zoo-herds below)
hx, hy, hh = YARD["x"], YARD["y"], YARD["half"]
O.ring(rect(hx - 25, hy - 24, hx + 14, hy + 26), highway="pedestrian", area="yes", name="Yard Plaza", surface="paving_stones")
O.node(hx - hh - 1.5, hy, amenity="motorcycle_parking", capacity=8); O.node(hx - hh - 1.5, hy + 6, amenity="bicycle_parking", capacity=6); PADDOCK = rect(hx + hh + 1, hy - 10, hx + hh + 19, hy + 10)
# 13: a hall of 308 m over two tile borders, on waves of the ground (its outline has the number by which its model is found)
O.ring(box(*HALL), id=540442288, building="commercial", name="Halle Acide", height=14)
LAID_OVER.append({**bare(entry("palaces", "halleFreyssinet")), "name": "Acid2 Halle", **spot(*HALL[:2]), "rotateDeg": 0, "size": [*HALL[2:]]})
# 14: a basin in a park
O.ring(rect(-58, 62, 40, 126), leisure="park", name="Basin Park"); O.ring(oval(*BASIN), natural="water", water="basin", name="Bassin Acide")
street("", "footway", [(-15, B), (-15, 107)], width=3); street("", "footway", (o := oval(-15, 95, 16, 12)) + o[:1], width=2.5, surface="gravel")
# 15: three waters, a boat of our own list on each
for n, ring, kind in (("Acid River", RIVER, "river"), ("Acid Canal", CANAL, "canal"), ("Acid Bay", BAY, "lagoon")): O.ring(ring, natural="water", water=kind, name=n)
BOATS = [("houseboat", -145, -232, -127, -232, 5), ("sailboat", 190, -245, 200, -245, 3.4), ("dutch", 54, -250, 54, -236, 3.6)]        # kind, bow, stern, width
# 16: two flat roofs on posts
O.ring(box(-5, 221, 26, 14), building="roof", name="Bus station roof", height=6, min_height=5.4)
O.ring(box(38, 221, 24, 22), amenity="fuel", name="Acid Fuel"); O.ring(box(38, 221, 16, 10), building="roof", name="Fuel canopy", height=5.2, min_height=4.7); O.node(38, 221, highway="service", name="pump")

# no case: the bake's step `courts` stops at a map without boules, table tennis, skate park or baseball (osmium's answer is an empty line)
O.ring(box(235, 50, 14, 5), leisure="pitch", sport="boules", surface="gravel")

# ---------------------------------------------------------------- the list: case, place, camera (as shoot.py takes it), what must be seen
V = lambda bearing, dist, up=2, aim=1.5, **k: dict(bearing=bearing, dist=dist, up=up, aim=aim, **k)
CASES = [
    ("1", -138, 178, V(90, 30, 9, -1), "two paths parting, both paved over their full 3 m; between them a hollow 4 m deep with a wall on each side; beyond the outer (south) path a drop of 6 m; no grass across a path"),
    ("1-out", -140, 170, V(215, 26, 9, -2), "the same from below, outside: a nearly upright wall under the outer path"),
    ("1-bank", (BANK["x"][0] + BANK["x"][1]) / 2, BANK["y"], V(200, 24, 5, -1), "one paved path of 3 m on a bank, a drop of 4 m on both sides"),
    ("2", -225, 207, V(180, 34, 6, 5), "one straight wall 13 m high with a coping; the pavement ends at its foot; no teeth, no ragged stone. Twice: as San Francisco, and with --look=paris (limestone)"),
    ("3", m1, A, V(90, 26, 3), "the way into the tunnel is open: no painted wall across it"),
    ("3-inside", m1 - 10, A, V(90, 9, 1.5, 1.2), "the tube is open and lit, no slab"),
    ("3-plain", m0, A, V(270, 26, 3), "the other mouth, without the painted one: open"),
    ("4", PIT["x"][0], 228, V(180, 70, 14, 5), "both houses stand at the street's level, their east halves over the pit; not sunk to the eaves"),
    ("4-pit", -45, 242, V(90, 34, 16, 2), "the pit of 8 m under their east halves: walls down to its floor, nothing in the air"),
    ("5", m1, B, V(90, 32, 4), "two tubes with one pier between them, both open"),
    ("5-inside", m1 - 10, B - 4, V(90, 9, 1.5), "road in both tubes, no wall across, no ride line in the pier"),
    ("5-west", m0, B, V(270, 32, 4), "the same from the west"),
    ("6", 130, D, V(0, 24, 1.6, 5), "the underside of the bridge from the street below: whole, no black teeth, no road paint under it"),
    ("7-fork", 100, D, V(90, 40, 16, 7), "one road becomes two decks, the south one 0.8 m higher: no step, neither goes through the other"),
    ("7-merge", 20, D, V(270, 40, 16, 7), "the two become one again"),
    ("8", -20, D, V(60, 9, 8, 6.8), "from the kerb of the raised road: wheels and feet on its surface"),
    ("8-far", -20, D, V(270, 180, 20, 6), "the same from 180 m: no flicker of the road (take two pictures)"),
    ("9", -37, front, V(200, 14, 2.5, 3), "shop fronts behind the arches; no blank wall, no thin beams in the air"),
    ("9-walk", -37, mid, V(270, 12, 1.7), "under the arcade: a clear walk, shops on the left, posts on the right"),
    ("9-roofed", 15, 170, V(180, 34, 3), "acidcity1's Nakamise: a covered street with shops"),
    ("10", -190, 53, V(290, 13, 2.5, 1.2), "door and window of the bakery at the pavement, not sunk into the slope"),
    ("11", -200, 38, V(180, 26, 6), "a crossing on the slope: no kerb across the way"),
    ("12", hx, hy, V(180, 34, 14, -1), "the sunken yard is open; stand, acts and fence keep to its edge, nothing hangs over it"),
    ("13", HALL[0], HALL[1], V(180, 110, 40, 4), "one whole hall, once, not buried"),
    ("13-far", HALL[0] + 100, HALL[1], V(80, 300, 30, 5), "the same from afar, and while riding towards it"),
    ("14", BASIN[0], BASIN[1], V(180, 26, 8, 0), "still water with a rim; no lanes of a swimming pool"),
    ("15-river", -136, -232, V(0, 30, 8, -2), "a houseboat, afloat"),
    ("15-bay", 195, -245, V(0, 30, 8, -2), "a sailing boat, afloat"),
    ("15-canal", 54, -243, V(90, 24, 8, -2), "a Dutch barge, afloat"),
    ("16", 15, 219, V(0, 38, 5, 3), "two flat roofs on posts: bus station and petrol station, open under them"),
    ("17", 0, C, V(270, 25, 4), "start a ride WITHOUT GP_START_XZ (cases.py --start): it begins here, on Case Street"),
]

# ---------------------------------------------------------------- files
line = lambda pts: [ll(*p) for p in pts]; at = lambda x, y, **k: {"at": ll(x, y), **k}
PLACES = {
    "tunnel-styles": lambda: {"tunnels": [t for t in json.load(open(os.path.join(REPO, "port/data/cities/san-francisco/places/tunnel-styles.json")))["tunnels"] if t["street"] == "Broadway"]},
    "holes": lambda: [{"id": "acid2-yard", "name": "the pit: Yard Plaza", "ring": line(box(hx, hy, 2 * hh, 2 * hh)), "y": -YARD["deep"]}],
    "entertainers": lambda: {"hotspots": [{"name": "Yard Plaza", **at(hx, hy - hh - 4), "acts": ["juggler", "painter", "statue"], "radius": 12}]},
    "zoo-herds": lambda: {"herds": [{"name": "acid2-doe", "species": "doe", "draw": 0, "sizes": [1, 0.92, 0.85], "fence": 1, "ring": line(PADDOCK)}]},
    "hand-boats": lambda: [{"name": "three waters", "frame": [*ll(0, -240), 300, 1400], "up": 0, "boats": [{"a": ll(a, b), "b": ll(c, d), "w": w, "kind": k} for k, a, b, c, d, w in BOATS]}],
    "hand-looks": lambda: {"palettes": [{"name": "own"}], "entries": [{"name": s, "palette": "own", "style": s, "ids": ids} for s, ids in LOOKS.items()], "areas": []},
    "map-names": lambda: {"names": [{"name": f"Case {n}", "kind": "district", **at(x, y), "rank": 6} for n, x, y, _, _ in CASES if n.isdigit()] + [{"name": f"Case {n}", "kind": "district", **at(x, y), "rank": 6} for n, x, y in ((7, 60, D), (15, -136, -232))]},
}
CITY_JSON = {
    "id": CITY, "_map": "an acid test, never in the menu: tools/acid/make2.py, CHECKLIST.md", "map": False, "name": "AcidCity2", "title": "AcidCity2", "tagline": "Only the hard cases", "shot": "", "order": 9,
    "lat": LAT, "lon": LON, "region": "san-francisco", "language": "en", "timeZone": "Atlantic/Azores",
    "profile": {"traits": ["woodHouses", "hillHouses", "downtownGrid", "seaWall", "frontGardens", "haussmann", "arcades"], "bike": {"frame": "#7bc043", "guard": "#2f3338", "letters": "#f3eee2", "basket": "#55585b", "name": "ACID", "number": "2"}}}
MAP_JSON = {"id": CITY, "name": "AcidCity2", "note": "An invented city, written by tools/acid/make2.py: only the hard cases (CHECKLIST.md beside the city).", "region": "san-francisco", "live": False, "test": True,
            "centre": {"lat": LAT, "lon": LON}, "radius": HALF, "ground": "grass", "styles": [{"id": "haussmann", "weight": 1}, {"id": "brick", "weight": 1}]}
RECIPE = {
    "_": "The hard cases alone (tools/acid/make2.py), to bake again and again. The passes that acidcity1 has too, so that a case behaves the same.", "extends": "standard", "data": CITY,
    "_tests": "Without test-landmarks, as acidcity1: a map with its folder's name is taken for the whole region.", "tests": {"package": [], "map": ["test-map-complete"]},
    "params": {
        "city": {"without": ["usgs-lidar"], "pass-changes": {"1-city": [{"after": "bridges", "add": ["listed-walkways"]}, {"after": "covers", "add": ["overpasses"]}, {"after": "deck-ends", "add": ["stairs-at-deck-ends"]}, {"after": "tunnels", "add": ["lids-over-underpasses"]}]}},
        "shops-mapped": {"without": ["overture-places"]}, "shops": {"without": ["registers"]}, "courts": {"box": [-31, 44.9, -29, 45.1]}, "places": {"from-steps": ["courts", "zoo-herds"]}}}
# The bake reads data/zones by the region's and the map's name alone (steps/city/step.json), so acidcity1's zone does not reach this map
ZONES = {"v": 1, "_note": "AcidCity2: fine ground (4 m), as measured. Read by this map alone.", "zones": [{"ref": "acid2-all", "name": "AcidCity2", "priority": 0, "props": {"terrain": "fine", "relief": "raw"}, "ring": line(rect(-1500, -1500, 1500, 1500))}]}


def save(path, o):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f: f.write(json.dumps(o, ensure_ascii=False, indent=1) + "\n")


def lists():
    """all that is this city's alone"""
    save(f"{HOME}/city.json", CITY_JSON); save(f"{HOME}/maps/{CITY}.json", MAP_JSON); save(f"{REPO}/bakery/recipes/{CITY}.json", RECIPE); save(f"{REPO}/data/zones/{CITY}.json", ZONES)
    for n, f in PLACES.items(): save(f"{HOME}/places/{n}.json", f())
    save(f"{HOME}/fixes/walkways.json", {"_": "Made by tools/acid/make2.py: heights of the raised road, metres over the sea; datum: the ground at the centre.", "datum": G, "ways": {"walkways": [{"name": "Case Street", "style": "slab", "ways": [{"id": i, "nodes": [[*ll(x, y), h] for x, y, h in p]}]} for i, p in WALKS]}})
    save(f"{HOME}/known/landmarks.json", json.load(open(os.path.join(REPO, "port/data/cities/acidcity1/known/landmarks.json"))))       # San Francisco's own double entry
    save(f"{HOME}/cases.json", {"_": "Made by tools/acid/make2.py. x east, z north, metres; view: what shoot.py takes; see: what must be seen. All of them in one go: tools/acid/cases.py", "cases": [{"case": n, "x": x, "z": y, "view": f"x={x:g} z={y:g} " + " ".join(f"{k}={v:g}" for k, v in c.items()), "see": s} for n, x, y, c, s in CASES]})
    save(f"{LAID}/public/landmarks/san-francisco.json", json.load(open(os.path.join(LM, "san-francisco.json"))) + LAID_OVER)
    print(f"{CITY}: {len(CASES)} views, {len(LAID_OVER)} landmarks laid over")


SHARP, POST, PIXEL = 4, 4, 2 * math.pi * 6378137 / 2 ** 15 / 256 * math.cos(math.radians(LAT))      # rounds (0: as the bake blurs it; more than 8 only make spikes, which the bake throws out); the bake's posts and a pixel of zoom 15, m


def sharpened():
    """The bake reads zoom 15 at posts of 4 m and blurs them twice (bareEarthF): a step of 1 m came out 16 m wide. So the pixels exaggerate, so that
    the BLURRED posts come nearer to the ground asked for: a step is then some 8 to 10 m wide."""
    n = 2 ** 15 * 256; px = lambda x: (LON + 180) / 360 * n + x / PIXEL - .5; py = lambda y: (1 - math.asinh(math.tan(math.radians(LAT))) / math.pi) / 2 * n - y / PIXEL - .5
    reach = HALF + 40; x0, y0 = math.floor(px(-reach)), math.floor(py(reach)); size = int(2 * reach / PIXEL) + 3; m = int(2 * reach / POST) + 1
    posts = [-reach + POST * i for i in range(m)]; lie = lambda v: (int(v), v - int(v)); clip = lambda v, top: max(0, min(top, v))
    col, row = [lie(clip(px(x) - x0, size - 1.001)) for x in posts], [lie(clip(py(y) - y0, size - 1.001)) for y in posts]                                     # posts among the pixels
    xs, ys = [(c + x0 - px(0)) * PIXEL for c in range(size)], [(py(0) - r - y0) * PIXEL for r in range(size)]
    pc, pr = [lie(clip((x + reach) / POST, m - 1.001)) for x in xs], [lie(clip((y + reach) / POST, m - 1.001)) for y in ys]                                    # pixels among the posts
    read = lambda g, rows, cols: [[(g[j][i] * (1 - f) + g[j][i + 1] * f) * (1 - e) + (g[j + 1][i] * (1 - f) + g[j + 1][i + 1] * f) * e for i, f in cols] for j, e in rows]
    along = lambda g: [[(a + 2 * b + c) / 4 for a, b, c in zip(l[:1] + l[:-1], l, l[1:] + l[-1:])] for l in g]; turn = lambda g: [list(l) for l in zip(*g)]
    want = [[ground(x, y) for x in posts] for y in posts]; P = [[ground(x, y) for x in xs] for y in ys]
    for _ in range(SHARP):
        F = turn(along(along(turn(along(along(read(P, row, col))))))); R = read([[w - f for w, f in zip(a, b)] for a, b in zip(want, F)], pr, pc); P = [[p + d for p, d in zip(a, b)] for a, b in zip(P, R)]

    def of_pixel(x, y):
        c, r = px(x) - x0, py(y) - y0; i, j = round(c), round(r)
        return P[j][i] if abs(x) < reach - 20 and abs(y) < reach - 20 and max(abs(c - i), abs(r - j)) < .2 else ground(x, y)          # (zoom 12's pixels lie between these: they stay as they are)
    return of_pixel


def ground_and_map(cache):
    make.ground = sharpened(); pbf = os.path.join(cache, "osm", f"{CITY}.osm.pbf"); os.makedirs(os.path.dirname(pbf), exist_ok=True)
    make.tiles(os.path.join(cache, "tiles")); O.write(pbf); save(pbf + ".source.json", {"url": "tools/acid/make2.py", "fetched": "2026-12-30"})
    print(f"{len(O.nodes)} nodes, {len(O.ways)} ways"); return pbf


def pin(pbf):
    sys.path.insert(0, os.path.join(REPO, "bakery", "runner"))
    import store as stores, unpin
    from sources import Sources
    source = f"osm-area-{CITY}"; path = os.path.join(REPO, "bakery", "sources", source + ".json")
    if not os.path.exists(path):
        save(path, {"name": source, "what": "An invented city in OpenStreetMap's format (tools/acid/make2.py).", "maker": "cityengine", "license": "ODbL-1.0", "credit": "© OpenStreetMap contributors", "url": "https://www.openstreetmap.org/copyright", "redistribute": True})
    for d, _, names in os.walk(HOME):                  # the fetch looks for hand-written files in the store and does not take them itself (only a bake does): a new or changed one stopped it
        for n in names: stores.Store().put(os.path.join(d, n))
    stores.Store().put(f"{REPO}/data/zones/{CITY}.json")
    unpin.unpin(True, CITY); today = datetime.date.today().isoformat(); src = Sources(stores.Store(), REPO); shot = f"{today[:7]}-{make.stores_hash(pbf)}"
    src.add(source, shot, [pbf], accessed=today); o = json.load(open(path)); o["use"] = shot; stores.save(path, o); print(f"{source}@{shot}")


if __name__ == "__main__":
    lists(); rest = [a for a in args if not a.startswith("--")]
    if "--lists" in args: pass
    elif "--dry" in args: ground_and_map(os.path.abspath(rest[0]))
    else:
        cache = os.path.abspath(rest[0]) if rest else os.path.join(REPO, "tools", "cache", CITY)
        if os.path.basename(cache) == CITY: shutil.rmtree(cache, ignore_errors=True)
        pin(ground_and_map(cache))
