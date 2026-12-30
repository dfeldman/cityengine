#!/usr/bin/env python3
"""AcidCity1: an invented city that has every feature once, in about 1 km x 1 km. One description, below; everything else follows from it.

    make.py [CACHE]       CACHE: default cache/acidcity1 (not in git; the folder is deleted and made again)

Writes CACHE/tiles (ground, terrarium), CACHE/osm/acidcity1.osm.pbf, pins it as the source osm-area-acidcity1, and the lists of
places in runtime/data/cities/acidcity1/places. It takes what we pinned before out of the sources first (unpin.py), so a bake needs the fetch after it. Then:
    python3 bakery/tools/downloads.py fetch acidcity1 --local --cache CACHE && python3 bakery/bake acidcity1
Metres everywhere: x east, y north of the centre. What each feature stands for: runtime/data/cities/acidcity1/CHECKLIST.md
"""
import datetime, json, math, os, shutil, subprocess, sys
from xml.sax.saxutils import quoteattr
from PIL import Image

HERE = os.path.dirname(os.path.realpath(__file__)); REPO = os.path.dirname(os.path.dirname(HERE)); BAKERY = os.path.join(REPO, "bakery")
CITY = "acidcity1"
sys.path.insert(0, HERE); sys.dont_write_bytecode = True
import faubourg, greenery, heavy, levels, stations, tokyo
# The city lies in the empty Atlantic and stays there. A pinned download is never changed, so each run first takes our own files out of the
# pinned sources (unpin.py), and downloads.py adds them anew.
LISTS = "--lists" in sys.argv      # only the lists (places/, laid over), at the place where the city lies already
LAT, LON = 45.0, -16.5
RAD = math.pi / 180 * 6378137; KX = RAD * math.cos(math.radians(LAT))   # as src/city/geo.ts
FIRST_ID = 2_000_000_001   # over every id of OpenStreetMap, under 2^31
# The river was 30 m wide and is 90 now: what is written in this file between y -135 and -105 is stretched, what lies south of it moves 60 m
# south. R: from what is written to the place itself (shoot.py and the check take that), BACK: back.
R = lambda y: y if y > -105 else y - 60 if y < -135 else -105 + 3 * (y + 105)
BACK = lambda y: y if y > -105 else y + 60 if y < -195 else -105 + (y + 105) / 3
ll0 = lambda x, y: [round(LAT + y / RAD, 7), round(LON + x / KX, 7)]
ll = lambda x, y: ll0(x, R(y))

# ---------------------------------------------------------------- the ground
LAND = 2700                             # how far the coast goes north and south
HILL = (330, 330, 88, 140)              # x, y, height, sigma
PLATEAU, PLATEAU_X, PLATEAU_Y = 26, (130, 290), (-60, -150)      # the lake's park: ramps over these
HEAD, HEAD_X, HEAD_Y = 26, (-20, -150), (170, 260)               # the headland with the cliffs
CLIFFS_FROM, BEACH_FROM, COAST = 160, -150, -330
# round 4, water and shore: San Francisco's own outlines (shore.json: metres from an anchor), each group set down as it lies there, only moved: (true) place of the anchor
SHORE = json.load(open(os.path.join(HERE, "shore.json")))
AT = {"alcatraz": (-1010, -60), "pier39": (-600, 330), "hyde": (450, 64), "pier35": (-1236, 487), "docks": (-580, -520)}
MIRRORED = {"wharf": (37.8100, -122.4104), "alcatraz": (37.8267, -122.4229), "sausalito": (37.861127, -122.481682)}     # those anchors on the earth
ROCK = [(AT["alcatraz"][0] + a, AT["alcatraz"][1] + b) for a, b in SHORE["alcatraz"]["295140461"]["pts"]]                 # Alcatraz's coast
COVE = (500, 530, 705, 740)             # north of the cliffs the land comes down to a small beach: y from, whole, whole to, end
# The Seine reach (true places, not stretched): two high quays, two low ones, with ramps down to them. The ground is flat across the river
UP, LOW = 6.6, 1.4                      # the high quays and the low ones, over the water
WALL_N, WALL_S, EDGE_N, EDGE_S = -104, -196, -126, -183                 # the quay walls; the water's edge along the low quays
RAMP_W, RAMP_E, RAMP_S = (-248, -188), (72, 126), (64, 124)             # north bank from the west and to the east, south bank to the east
RIVER_E, LOW_N, LOW_S = 130, -190, -238                                 # the river's east end; where the low quays begin
RIVER = [(-345, WALL_N), (-252, WALL_N), (-252, -114), (LOW_N, -114), (LOW_N, EDGE_N), (RIVER_E, EDGE_N), (RIVER_E, EDGE_S), (LOW_S, EDGE_S), (LOW_S, WALL_S), (-345, WALL_S)]
LAKE = (390, -330, 70, 45, 25)          # x, y, rx, ry, level
POOLS = [(290, -325, 16, 9, 21.5), (243, -300, 16, 9, 16.5), (200, -262, 16, 9, 11.5), (158, -215, 16, 9, 7)]   # steps of the stream, 2.5 m and more
HOLE = (-140, 60, 11, 8)                # x, y, half its side, depth
FINE_PARK = (330, 480, -270, -160)      # mounds of a metre, some 25 m apart


def ramp(v, a, b):
    t = min(1, max(0, (v - a) / (b - a))); return t * t * (3 - 2 * t)


def coast(y):
    if y > CLIFFS_FROM: return COAST + 14 * math.sin(y / 23) + 6 * math.sin(y / 7)
    return COAST + 45 * ramp(y, BEACH_FROM, BEACH_FROM - 60) + (8 * math.sin(y / 30) if y < BEACH_FROM - 60 else 0)


def inside(p, ring):
    o = False
    for (ax, ay), (bx, by) in zip(ring, ring[1:] + ring[:1]):
        if (ay > p[1]) != (by > p[1]) and p[0] < (bx - ax) * (p[1] - ay) / (by - ay) + ax: o = not o
    return o


def quays(x, y, h):
    """the ground of the Seine reach; h: what it would be without it"""
    line = lambda v, a, b: min(1, max(0, (v - a) / (b - a)))
    if -345 < x < RIVER_E and WALL_S < y < WALL_N:
        if inside((x, y), RIVER): return -3
        if y > -114: return LOW + (UP - LOW) * max(1 - line(x, *RAMP_W), line(x, *RAMP_E))
        if y < -189: return LOW + (UP - LOW) * line(x, *RAMP_S)
        return LOW
    k = line(x, -322, -285) * line(x, 156, 132) * (line(y, -36, -76) if y > -150 else line(y, -265, -225))
    return h + max(0, UP - h) * k


def rock(x, y):
    """Alcatraz: a step at the shore, a cliff, a flat top 34 m high; None: open sea, far from it"""
    if not (-1400 < x < -640 and -390 < y < 280): return None
    d = min(math.hypot(x - ax - (t := min(1, max(0, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2 or 1)))) * (bx - ax), y - ay - t * (by - ay)) for (ax, ay), (bx, by) in zip(ROCK, ROCK[1:]))
    if not inside((x, y), ROCK[:-1]): return -min(14, 1 + 0.12 * d)
    return 0.5 + 3 * min(1, d / 4) + 15 * ramp(d, 6, 28) + 16 * ramp(d, 28, 50)


def ground(x, y):                       # (true places)
    if y < -1600: return stations.shore(x, y, heavy.ground(x, y, land(x, BACK(y)), coast(BACK(y))), coast(BACK(y)))          # round 9: the fort
    if y < -890 and x > 982: return heavy.ground(x, y, ground(x, -890), coast(BACK(y)))
    if y < -925: return heavy.ground(x, y, land(x, BACK(y)), coast(BACK(y)))          # round 8
    if (r := rock(x, y)) is not None: return max(r, land(x, BACK(y))) if r < 0 else r
    h = land(x, BACK(y))
    if y < -560 and x > 100: return tokyo.ground(x, y, links(x, y, h))
    if x > 620: return tokyo.ground(x, y, levels.ground(x, y, h))                     # rounds 7 and 6
    return h if x < coast(BACK(y)) and not -345 < x else quays(x, y, h) + greenery.hill(x, y, ramp)


# round 5 (true places): a cemetery on a hill, and a golf course: greens and tees raised, bunkers dug, a pond, a swell in the fairways
GRAVE_HILL = (394, -680, 15, 42)        # x, y, height, sigma
GOLF = (512, -922, 982, -588)
HOLES_ = [((548, -612), (548, -872)), ((622, -872), (622, -640)), ((700, -612), (716, -730)), ((716, -790), (716, -898)), ((800, -898), (800, -625))]     # tee, green
GREEN, POND = (13, 10), (708, -686, 30, 17, 25.6)                        # radii; x, y, rx, ry, level
BUNKERS = [(x + a, y + b, rx, ry) for (_, (x, y)), l in zip(HOLES_, (((-20, 4, 7, 5), (17, 12, 6, 5)), ((19, 0, 5, 8), (-19, -8, 7, 5)), ((19, 6, 6, 8), (-20, 2, 6, 7)), ((-20, 0, 6, 8), (0, 17, 9, 4)), ((20, -4, 6, 8), (-14, -17, 8, 5)))) for a, b, rx, ry in l] + [(561, -745, 8, 12), (609, -760, 7, 11), (786, -770, 7, 13)]


def links(x, y, h):
    h += GRAVE_HILL[2] * math.exp(-((x - GRAVE_HILL[0]) ** 2 + (y - GRAVE_HILL[1]) ** 2) / 2 / GRAVE_HILL[3] ** 2)
    k = min(ramp(x, GOLF[0], GOLF[0] + 25), 1 - ramp(x, GOLF[2] - 25, GOLF[2]), ramp(y, GOLF[1], GOLF[1] + 25), 1 - ramp(y, GOLF[3] - 25, GOLF[3]))
    if k <= 0: return h
    h += k * (1.2 + 1.2 * math.sin(x / 17) * math.sin(y / 23))
    for t, g in HOLES_:
        for (px, py), up, r in ((t, 0.9, 8), (g, 1.1, 15)): h += up * (1 - ramp(math.hypot(x - px, y - py), r, r + 9))
    for px, py, rx, ry in BUNKERS: h -= 1.0 * (1 - ramp(math.hypot((x - px) / rx, (y - py) / ry), 0.45, 1.05))
    px, py, rx, ry, level = POND; e = math.hypot((x - px) / rx, (y - py) / ry)
    return level - 1.5 if e < 1 else level + 0.4 + (h - level - 0.4) * ramp(e, 1.15, 1.6)


def land(x, y):
    inland = x - coast(y)
    if inland <= 0:
        return -min(14, (2 if y > CLIFFS_FROM else 0.05 if y < BEACH_FROM else 4) + (0.05 if y < BEACH_FROM else 0.1) * -inland)
    h = 4 + 3 * ramp(x, -300, 500)
    h += (PLATEAU - h) * ramp(x, *PLATEAU_X) * ramp(y, *PLATEAU_Y)
    h += (HEAD - h) * ramp(x, *HEAD_X) * ramp(y, *HEAD_Y)
    if COVE[0] < y < COVE[3] and x < -130:
        low = min(3, 0.1 + inland * 0.08) + 23 * min(1, max(0, (x + 255) / 125)); h += (low - h) * ramp(y, *COVE[:2]) * (1 - ramp(y, *COVE[2:]))
    h += HILL[2] * math.exp(-((x - HILL[0]) ** 2 + (y - HILL[1]) ** 2) / 2 / HILL[3] ** 2)
    if FINE_PARK[0] < x < FINE_PARK[1] and FINE_PARK[2] < y < FINE_PARK[3]: h += 1.1 * math.sin(x / 4) * math.sin(y / 4.5)
    for px, py, rx, ry, level in [LAKE, *POOLS]:
        e = math.hypot((x - px) / rx, (y - py) / ry); edge = 1 + 6 / ry
        if e < 1: return level - 1.5
        if e < edge: h = level + 0.5 + (h - level - 0.5) * max(0, (e - 1) / (edge - 1) - 0.5) * 2
    if y < BEACH_FROM: h = min(h, 0.05 + inland * 0.07)
    return h


# ---------------------------------------------------------------- OpenStreetMap
class Osm:
    def __init__(self):
        self.nodes, self.ntags, self.ways, self.rels, self.next = {}, {}, {}, [], FIRST_ID

    def id(self): self.next += 1; return self.next - 1

    def at(self, x, y):
        k = (round(x, 2), round(y, 2))
        if k not in self.nodes: self.nodes[k] = self.id()
        return k

    def node(self, x, y, **tags):
        k = self.at(x, R(y))
        while k in self.ntags and tags: k = self.at(k[0] + 0.05, k[1])
        self.ntags[k] = tags

    def way(self, pts, tags, id=None):
        id = id or self.id(); self.ways[id] = ([self.at(x, R(y)) for x, y in pts], {k: str(v) for k, v in tags.items() if v is not None}); return id

    def ring(self, pts, id=None, **tags): return self.way([*pts, pts[0]] if pts[0] != pts[-1] else pts, tags, id)

    def noded(self):
        """a node where two ways of one level cross: a junction, or a level crossing"""
        lines = [w for w in self.ways.values() if ("highway" in w[1] and "area" not in w[1]) or w[1].get("railway") in ("rail", "tram")]
        level = lambda t: (t.get("layer", "0"), t.get("tunnel", "no") != "no")
        for i, (a, ta) in enumerate(lines):
            for b, tb in lines[:i]:
                if level(ta) != level(tb): continue
                j = 1
                while j < len(a):
                    k = 1
                    while k < len(b):
                        p = cross(a[j - 1], a[j], b[k - 1], b[k])
                        if p:
                            p = self.at(*p)
                            if p not in a[j - 1:j + 1]: a.insert(j, p)
                            if p not in b[k - 1:k + 1]: b.insert(k, p)
                            if (ta.get("railway") == "rail") != (tb.get("railway") == "rail") and "tram" not in (ta.get("railway"), tb.get("railway")): self.ntags.setdefault(p, {"railway": "level_crossing"})
                        k += 1
                    j += 1

    def write(self, path):
        self.noded()
        xml, meta = path[:-4] + ".xml", 'version="1" timestamp="2026-12-29T00:00:00Z" changeset="1" uid="1" user="acid"'
        tags = lambda t: "".join(f"<tag k={quoteattr(k)} v={quoteattr(str(v))}/>" for k, v in t.items())
        with open(xml, "w") as f:
            f.write('<?xml version="1.0" encoding="UTF-8"?>\n<osm version="0.6" generator="tools/acid/make.py">\n')
            (s, w), (n, e) = ll0(-6000, -6000), ll0(6000, 6000); f.write(f'<bounds minlat="{s}" minlon="{w}" maxlat="{n}" maxlon="{e}"/>\n')
            for k, i in self.nodes.items():
                la, lo = ll0(*k); f.write(f'<node id="{i}" lat="{la}" lon="{lo}" {meta}>{tags(self.ntags.get(k, {}))}</node>\n')
            for i, (p, t) in self.ways.items():
                f.write(f'<way id="{i}" {meta}>' + "".join(f'<nd ref="{self.nodes[k]}"/>' for k in p) + tags(t) + "</way>\n")
            for i, (members, t) in enumerate(self.rels): f.write(f'<relation id="{t.pop("@id", 900_000_001 + i)}" {meta}>' + "".join(f'<member type="way" ref="{w}" role="{role}"/>' for w, role in members) + tags(t) + "</relation>\n")   # (2 n + 1 names it)
            f.write("</osm>\n")
        subprocess.run(["osmium", "sort", xml, "-o", path, "--overwrite", "--no-progress", "-f", "pbf", "--output-header", "osmosis_replication_timestamp=2026-12-29T00:00:00Z"], check=True)
        os.remove(xml)


def cross(a, b, c, d):
    e, f = (b[0] - a[0], b[1] - a[1]), (d[0] - c[0], d[1] - c[1]); n = e[0] * f[1] - e[1] * f[0]
    if abs(n) < 1e-9: return None
    t = ((c[0] - a[0]) * f[1] - (c[1] - a[1]) * f[0]) / n; u = ((c[0] - a[0]) * e[1] - (c[1] - a[1]) * e[0]) / n
    return (a[0] + t * e[0], a[1] + t * e[1]) if -1e-6 <= t <= 1 + 1e-6 and -1e-6 <= u <= 1 + 1e-6 else None


O = Osm()
rect = lambda x0, y0, x1, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
oval = lambda x, y, rx, ry, n=28: [(x + rx * math.cos(i / n * 2 * math.pi), y + ry * math.sin(i / n * 2 * math.pi)) for i in range(n)]
box = lambda x, y, w, d: rect(x - w / 2, y - d / 2, x + w / 2, y + d / 2)
BRIDGE = lambda layer=1, **t: {"bridge": "yes", "layer": layer, **t}
UNDER = lambda layer=-1, **t: {"tunnel": "yes", "layer": layer, **t}


def street(name, kind, pts, spans={}, **tags):
    """spans: {(from point, to point): more tags}: a bridge or a tunnel; the rest is on the ground"""
    base = {"highway": kind, "name": name or None, **tags}; at = 0
    for (a, b), more in sorted(spans.items()):
        if a > at: O.way(pts[at:a + 1], base)
        O.way(pts[a:b + 1], {**base, **more}); at = b
    if at < len(pts) - 1: O.way(pts[at:], base)


def rail(kind, pts, spans={}, **tags):
    at = 0
    for (a, b), more in sorted(spans.items()):
        if a > at: O.way(pts[at:a + 1], {"railway": kind, **tags})
        O.way(pts[a:b + 1], {"railway": kind, **tags, **more}); at = b
    if at < len(pts) - 1: O.way(pts[at:], {"railway": kind, **tags})


# ---------------------------------------------------------------- water and coast
west = [(x, BACK(y)) for x, y in stations.coastline([(coast(y), R(y)) for y in range(LAND, -LAND - 1, -10)])]
O.way(west, {"natural": "coastline"})     # (land on its left; a closed ring would be an island: the bake wants one line across the box)
true = lambda *pts: [(x, BACK(y)) for x, y in pts]      # places as they are, for the things of the Seine reach
O.ring(true(*RIVER), natural="water", water="river", name="River Acid")
for i, (x, y, rx, ry, level) in enumerate([LAKE, *POOLS]):
    O.ring(oval(x, y, rx, ry), natural="water", water="lake" if i == 0 else "pond", name="Lake Litmus" if i == 0 else f"Step Pool {i}")
STREAM = [(LAKE[0] - LAKE[2] + 4, LAKE[1])] + [p[:2] for p in POOLS] + [(116, -165), (116, -130)]
O.way(STREAM, {"waterway": "stream", "name": "Litmus Brook"})
O.ring([(coast(y), y) for y in range(-156, -720, -8)] + [(coast(y) + 42, y) for y in range(-716, -150, 8)], natural="beach", surface="sand", name="Neutral Beach")
O.way([(coast(y) + 1, y) for y in range(166, 500, 6)], {"natural": "cliff", "name": "Corrosion Cliffs"})
O.ring([(coast(y) - 1, y) for y in range(166, 500, 6)] + [(coast(y) + 10, y) for y in range(496, 160, -6)], natural="bare_rock")
for y, x0, x1 in ((WALL_N, -329, -253), (WALL_N, -246, 125), (WALL_S, -329, 123)): O.way(true((x0, y), (x1, y)), {"barrier": "retaining_wall", "height": 5})   # quay walls; open where the ramps begin
O.way([(-329, 150), (-329, -104)], {"barrier": "retaining_wall", "name": "Harbour wall"})
for y, x0, x1 in ((285, 215, 262), (365, 338, 392), (290, 338, 392)): O.way([(x0, y), (x1, y)], {"barrier": "retaining_wall", "height": 5})

# ---------------------------------------------------------------- streets: the left-hand traffic is in the direction of the one-ways
AVENUES = {-260: "Harbour Drive", -180: "Alkali Avenue", -100: "Tram Avenue", -20: "Underpass Avenue", 50: "Beaker Avenue"}
STREETS = {90: "Station Street", 30: "Lid Street", -30: "Overpass Street", -90: "North Quay", -150: "South Quay", -220: "Lantern Street", -300: "Paper Street", -380: "Pipette Street", -460: "Burette Street"}
# The five bridges of the Seine reach, west to east: each asks for one thing more than the one before (see "the Seine reach" below). A
# bridge has a name of its own and an outline, as in Paris
# (north ends 1 m behind the quay wall, south ends 7 m: how far a deck reaches inland is what the ground of 4 m can or cannot follow)
PONTS = {-260: "Pont du Pur", -180: "Pont des Berges", -100: "Pont du Tunnel", -20: "Pont de la Passerelle", 50: "Pont Royal Acide"}
for x, name in AVENUES.items():
    pts = [(x, 90), *true((x, -103), (x, -203)), (x, -460)]; w = 14 if x == -100 else 10 if x == -20 else 11
    PB = BRIDGE(name=PONTS[x])
    if name.startswith("Underpass"): street(name, "tertiary", [(x, 90), (x, 62), (x, -2), *pts[1:]], {(1, 2): UNDER(), (3, 4): PB}, width=10, surface="asphalt")
    else: street(name, "secondary" if x in (-260, -100) else "tertiary", pts, {(1, 2): PB}, width=w, lanes=2, **({"cycleway": "lane"} if x == -260 else {}))
    O.ring(true(*rect(x - w / 2 - 3.5, -203, x + w / 2 + 3.5, -103)), **{"man_made": "bridge", "layer": 1, "name": PONTS[x], "bridge:structure": "arch"})
for y, name in STREETS.items(): street(name, "tertiary" if y in (90, -90, -150) else "residential", [(-260, y), (50, y)], width=12 if y == -30 else 9, surface="sett" if y == -300 else "asphalt")
street("Postcard Street", "tertiary", [(50, 90), (72, 90), (140, 60), (500, 60)], width=10)
street("Postcard Street", "tertiary", [(500, 60), (640, 60)], width=10)
street("Promenade", "pedestrian", [(-275, -460), (-275, -160)], width=5, surface="paving_stones")
street("Wharf Walk", "footway", [(-318, 140), (-318, -95)], width=5, surface="paving_stones")
for y in (120, 40, -40): street("", "footway", [(-318, y), (-260, 90 if y == 120 else y)], width=3)
street("One Way North", "residential", [(-140, -380), (-140, -300)], oneway="yes", width=6)
street("One Way South", "residential", [(-60, -300), (-60, -380)], oneway="yes", width=6)
street("Roundabout Road", "tertiary", [(50, -460), (62, -478), (300, -492)], width=9)
O.way(list(reversed(oval(-60, -490, 16, 16, 16))) + [oval(-60, -490, 16, 16, 16)[-1]], {"highway": "tertiary", "junction": "roundabout", "name": "Litmus Circus", "width": "8"})
street("Circus Way", "tertiary", [(-60, -460), (-60, -474)], width=9)

# freeways: two carriageways, each keeping left; level 2 north-south, level 1 east-west over a street, a tunnel for cars only under the hill
M = dict(oneway="yes", lanes=2, width=8, bicycle="no", foot="no", maxspeed=100, surface="asphalt")
up = [(89, -700), (89, -30), (89, 150), (89, 228), (89, 640)]; down = [(103, y) for _, y in up]
street("Acid Freeway", "motorway", up, {(0, 2): BRIDGE(2), (3, 4): UNDER()}, ref="A 2", **M)
street("Acid Freeway", "motorway", down[::-1], {(0, 1): UNDER(), (2, 4): BRIDGE(2)}, ref="A 2", **M)
street("Base Freeway", "motorway", [(-90, -23), (30, -23), (300, -23), (640, -23)], {(0, 3): BRIDGE(1)}, ref="A 1", **M)
street("Base Freeway", "motorway", [(640, -37), (300, -37), (30, -37), (-90, -37)], {(0, 3): BRIDGE(1)}, ref="A 1", **M)
L = {**M, "lanes": 1, "width": 5}
street("", "motorway_link", [(-175, -30), (-150, -25), (-90, -23)], {(1, 2): BRIDGE(1)}, **L)
street("", "motorway_link", [(-90, -37), (-150, -35), (-175, -30)], {(0, 1): BRIDGE(1)}, **L)
street("", "motorway_link", [(30, -23), (60, -14), (76, 6), (89, 60)], {(0, 3): BRIDGE(1)}, **L)
street("", "motorway_link", [(103, 60), (92, -4), (70, -30), (30, -37)], {(0, 3): BRIDGE(1)}, **L)

# the Seine reach, tagged as Paris is (Invalides, Alma, Carrousel, Bir-Hakeim in Geofabrik's extract): the high quay on the ground; the road
# on the low quay on the ground too, down a ramp, in a tunnel of layer -1 behind the bridge's abutment; the walk by the water layer -1 without
# a tunnel (Promenade des Berges) or no layer at all (Port de Suffren); bridges layer 1, what crosses over them layer 2; stairs `steps`
for n, y in (("North Quay", -90), ("South Quay", -150)): street(n, "tertiary", [(50, y), (128, y)], width=9)
street("Voie Acide", "secondary", true((-252, -90), (-248, -108.5), (-188, -108.5), (-150, -108.5), (-128, -108.5), (-116, -99), (-4, -99), (8, -108.5), (28, -108.5), (36, -99), (64, -99), (70, -108.5), (124, -108.5), (128, -90)),
       {(4, 7): UNDER(), (8, 11): UNDER()}, width=7, lanes=2)
street("Berges Basses", "pedestrian", true((-188, -108.5), (-184, -120), (-150, -120), (14, -120), (68, -120), (70, -108.5)), width=6, layer=-1, bicycle="yes", surface="sett")
street("Port Basique", "service", true((-226, -189), (-215, -189), (60, -189), (64, -192.5), (124, -192.5), (128, -210)), width=5, foot="yes", bicycle="yes", surface="sett")
for x, top, wall, foot, end in ((-150, -90, -98, -107, -120), (14, -90, -98, -107, -120), (-215, -210, -202, -193, -189)):
    street("", "footway", true((x, top), (x, wall)), width=3); street("", "steps", true((x, wall), (x, foot)), width=3, incline="down", surface="stone"); street("", "footway", true((x, foot), (x, end)), width=3)
street("Passerelle Haute", "footway", true((-46, -97.5), (-34, -108), (-6, -108), (10, -97.5)), {(0, 3): BRIDGE(2)}, width=3)
for a, b in ((-46, -58), (10, 22)): street("", "steps", true((b, -97.5), (a, -97.5)), width=2.5, incline="up"); street("", "footway", true((b, -90), (b, -97.5)), width=2.5)

# the hill: steep streets, a road tunnel, stairs, a cable car on its street, a funicular
for x in (200, 270, 330, 400): street({200: "Foot Street", 270: "Cable Street", 330: "Summit Street", 400: "Precipice Street"}[x], "residential", [(x, 60), *[(x, y) for y in range(100, 431, 30)]], width=9)
for y in (250, 330, 410): street({250: "Lower Terrace", 330: "Steep Street", 410: "Upper Terrace"}[y], "residential", [(x, y) for x in range(140, 481, 20)], width=8)
street("Acid Tunnel", "secondary", [(50, 90), (50, 180), (165, 180), (478, 180), (500, 180), (500, 60)], {(2, 3): UNDER()}, width=10, lanes=2)
street("Alembic Steps", "steps", [(300, 255), (300, 326)], width=4, surface="stone", handrail="yes", step_count=140)
street("Alembic Steps", "steps", [(365, 335), (365, 406)], width=3, surface="concrete", **{"ramp:bicycle": "yes"})
street("Summit Path", "footway", [(330, 330), (345, 350), (330, 358)], width=2.5, surface="gravel")
rail("tram", [(270, 62), *[(270, y) for y in range(100, 401, 30)], (270, 408)], electrified="no", name="Cable Street line", gauge=1067)
rail("funicular", [(150, 344), (315, 344)], name="Funicular of the Summit")

# rails
rail("tram", [(-101.6, 86), *true((-101.6, -103), (-101.6, -203)), (-101.6, -456)], {(1, 2): BRIDGE()}, electrified="contact_line", name="Tram 1")
rail("tram", [(-98.4, 86), *true((-98.4, -103), (-98.4, -203)), (-98.4, -456)], {(1, 2): BRIDGE()}, electrified="contact_line", name="Tram 1")
for y in (128, 132.5): rail("rail", [(-58, y), (118, y), (470, y), (700, y)], {(1, 2): UNDER()}, electrified="contact_line", usage="main", gauge=1435, name="Main line")
rail("rail", [(700, -100), (500, -110), (300, -118), (150, -120)], usage="branch", gauge=1435, name="Freight branch")
O.ring(rect(-62, 121, 118, 139), landuse="railway")
for i, (x, y) in enumerate(((-98, 60), (-98, -60), (-98, -200), (-98, -340))): O.node(x, y, railway="tram_stop", name=f"Tram Avenue {i + 1}")

# decks and footbridges: a green deck to ride on, through a building; bridges for walkers over a street, the freeway and the river
DECK = [(-236, -190), (-214, -190), (-214, -260), (-120, -260), (-10, -260), (30, -260), (30, -170)]
street("Green Deck", "cycleway", DECK, {(1, 5): BRIDGE(1)}, width=6, foot="designated", bicycle="designated", surface="paving_stones")
O.ring(rect(-206, -266, 22, -254), **{"man_made": "bridge", "layer": 1, "name": "Green Deck"})
street("Reagent Footbridge", "footway", [(-60, -152), (-60, -145), (-60, -95), (-60, -88)], {(1, 2): BRIDGE(1)}, width=4, surface="wood")
street("Freeway Footbridge", "footway", [(66, -200), (74, -200), (118, -200), (126, -200)], {(1, 2): BRIDGE(1)}, width=3)
O.way([(66, -200), (50, -200)], {"highway": "footway"})
street("Skyway", "footway", [(-66, -345), (-60, -345), (-20, -345), (-12, -345)], {(0, 3): BRIDGE(1)}, width=3)
for x in (-66, -12): street("", "steps", [(x, -345), (x, -330)], width=2)

# ---------------------------------------------------------------- piers, boats
for i, y in enumerate((130, 70, 10, -60)):
    O.ring(rect(-405, y - 8, -329, y + 8), man_made="pier", name=f"Pier {i + 1}", surface="concrete" if i % 2 else "wood")
    street(f"Pier {i + 1}", "footway", [(-318, y), (-329, y), (-400, y)], {(1, 2): BRIDGE(1)}, width=5, surface="wood")
    if i != 3: O.ring(box(-368, y + 3, 40, 8), building=("warehouse", "retail", "boathouse")[i], name=("Cargo Shed", "Crab House", "Boat Shed")[i], **{"building:levels": 2, "height": 8})
# round 4: the real groups; ways keep their own numbers, by which the library knows the buildings
for g, ways in SHORE.items():
    for k, w in ways.items(): O.way(true(*((AT[g][0] + a, AT[g][1] + b) for a, b in w["pts"])), w["tags"], id=int(k))
def houseboats():
    """homes on both sides of the docks: OpenStreetMap has the docks and few of the boats"""
    seg = [(a, b) for w in SHORE["docks"].values() if w["tags"].get("man_made") == "pier" for a, b in zip(w["pts"], w["pts"][1:])]; put = [tuple(map(lambda v: sum(v) / len(v), zip(*w["pts"]))) for w in SHORE["docks"].values() if "building" in w["tags"]]
    off = lambda p, a, b: abs((p[0] - a[0]) * (b[1] - a[1]) - (p[1] - a[1]) * (b[0] - a[0])) / math.dist(a, b) if min(a[0], b[0]) - 9 < p[0] < max(a[0], b[0]) + 9 and min(a[1], b[1]) - 9 < p[1] < max(a[1], b[1]) + 9 and a != b else 99
    for a, b in seg:
        L = math.dist(a, b)
        if L < 40: continue
        u = ((b[0] - a[0]) / L, (b[1] - a[1]) / L)
        for k in range(int((L - 8) // 14)):
            for side in (-1, 1):
                t = 10 + 14 * k; w, l = 5.5 + (k * 7 + side) % 3, 9 + (k * 5 + side) % 4; d = 2.2 + l / 2; p = (a[0] + u[0] * t - u[1] * d * side, a[1] + u[1] * t + u[0] * d * side)
                if min(off(p, *s) for s in seg) < w / 2 + 1 or min((math.dist(p, q) for q in put), default=99) < 12: continue
                put.append(p); v = (-u[1], u[0])
                O.ring(true(*((AT["docks"][0] + p[0] + v[0] * i * l / 2 + u[0] * j * w / 2, AT["docks"][1] + p[1] + v[1] * i * l / 2 + u[1] * j * w / 2) for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1)))), building="houseboat", **{"building:levels": 1 + k % 2})
    print("houseboats at the docks:", len(put))


houseboats()
deck = lambda ring, name, **t: O.ring(true(*ring), man_made="pier", name=name, surface="wood", **t)
deck(rect(-860, 133, -405, 149), "The Long Wharf"); street("The Long Wharf", "cycleway", [(-400, 130), (-405, 131), (-420, 141), (-612, 141), (-780, 141), (-858, 141)], {(1, 5): BRIDGE(1)}, width=8, surface="wood", foot="yes")
deck(rect(-800, 149, -440, 184), "Pier 39 Apron")
for x in (-612, -580, -640): street("", "footway", [(x, 141), (x, 184)], {(0, 1): BRIDGE(1)}, width=5, surface="wood")
deck(rect(-904, 149, -840, 494), "Pier 35 Deck"); street("Pier 35", "footway", [(-842, 141), (-842, 490), (-600, 497)], {(0, 2): BRIDGE(1)}, width=4, surface="wood")
street("Prison Causeway", "cycleway", true((-780, 141), (-800, 40), (-827, -64), (-841, -60)), {(0, 2): BRIDGE(1)}, width=5, surface="wood", foot="yes")
deck([(-783, 140), (-803, 40), (-831, -66), (-823, -68), (-797, 40), (-777, 140)], "Prison Causeway")
deck(rect(-478, -236, -283, -228), "Marina Pier"); street("Marina Pier", "footway", true((-275, -232), (-283, -232), (-474, -232)), {(1, 2): BRIDGE(1)}, width=4, surface="wood")
O.ring(true(*box(-560, -230, 179, 134)), leisure="marina", name="Acid Marina")
deck(rect(-430, -523, -283, -517), "Houseboat Walk"); street("Houseboat Walk", "footway", true((-275, -520), (-283, -520), (-430, -520)), {(1, 2): BRIDGE(1)}, width=4, surface="wood")
# the cove: a small beach, a road down to it, wooden houses up its slope
O.ring([(coast(y), y) for y in range(690, 535, -8)] + [(coast(y) + 34, y) for y in range(538, 691, 8)], natural="beach", surface="sand", name="Catalyst Cove")
street("Bridgeway", "residential", [(-210, 475), (-165, 500), (-150, 535), (-150, 640), (-168, 690), (-215, 694), (-262, 680), (-262, 540)], width=7)
street("Princess Lane", "residential", [(-150, 585), (-205, 600), (-262, 610)], width=6)
for i, x in enumerate((-240, -218, -190, -168)):
    for k, y in enumerate((545, 560, 575, 622, 637, 652, 667)): O.ring(box(x, y, 11, 10), building=("house", "detached", "cabin")[(i + k) % 3], **{"building:levels": 2 + (i + k) % 2, "roof:shape": ("gabled", "hipped", "flat")[(i * 2 + k) % 3]})
# on the sand: ball courts, showers, a bar
for y in (-300, -330, -470): O.ring(true(*box(-262 - 6, y, 18, 9)), leisure="pitch", sport="beachvolleyball", surface="sand")
for i, y in enumerate((-250, -350, -450)): O.node(-270, BACK(y), amenity="shower"); O.ring(true(*box(-266, y - 12, 8, 6)), building=("kiosk", "toilets", "retail")[i], name=("Surf Kiosk", None, "Salt Bar")[i], **{"building:levels": 1})
for i, x in enumerate((-225, -205, -152, -130, -78, -42)): O.ring(true(*box(x, -130, 15, 5)), building="houseboat", name=f"Houseboat {i + 1}", **{"building:levels": 1})
for i, x in enumerate((-215, -140, -60, 15)): O.ring(true(*box(x, -178, 28, 6)), building="ship" if i % 2 else "boat", name=f"Barge {i + 1}")

# ---------------------------------------------------------------- plaza, park, gardens, zoo
O.ring(rect(-172, 38, -108, 82), highway="pedestrian", area="yes", name="Pyramid Plaza", surface="paving_stones")
O.ring(rect(-32, 14, -8, 24), place="square", name="Lid Square", surface="paving_stones")
O.ring(rect(-172, -82, -108, -46), highway="pedestrian", area="yes", name="Terrace Square", surface="sett")
O.node(-160, 48, historic="memorial", memorial="statue", name="The Alchemist"); O.node(-120, 72, tourism="artwork", artwork_type="statue", name="Titrating Woman")
O.node(-120, 48, tourism="artwork", artwork_type="sculpture", name="Double Helix"); O.node(-160, 72, tourism="artwork", artwork_type="bust", name="Bust of Arrhenius"); O.node(-150, -64, amenity="fountain", name="Phenol Fountain")
PARK = [(132, -485), (490, -485), (490, -152), (180, -152), (132, -190)]
O.ring(PARK, leisure="park", name="Catalyst Park")
walks = [("Lake Walk", "footway", [(150, -190), (300, -250), (330, -265), (470, -270), (478, -340), (430, -395), (330, -385), (300, -300), (330, -265)], dict(bicycle="yes", surface="fine_gravel", width=4)),
         ("Newt Trail", "path", [(330, -265), (345, -200), (400, -185), (460, -205), (470, -270)], dict(bicycle="no", surface="dirt", width=1.5)),
         ("Zoo Walk", "footway", [(300, -385), (330, -385), (300, -455), (140, -455), (140, -360), (300, -385)], dict(bicycle="no", surface="asphalt", width=4)),
         ("Fair Walk", "footway", [(126, -200), (150, -190), (230, -175), (330, -175), (400, -185)], dict(bicycle="yes", surface="asphalt", width=5)),
         ("Park Gate", "service", [(300, -492), (300, -455)], {})]
for name, kind, pts, tags in walks: street(name, kind, pts, **tags)
O.ring(rect(330, -480, 480, -405), natural="wood", leaf_type="mixed", name="Pine Barren")
O.ring(rect(440, -395, 485, -290), natural="scrub"); O.ring(rect(150, -250, 185, -225), natural="wetland", wetland="reedbed"); O.ring(rect(240, -240, 290, -205), landuse="meadow")
GARDEN = (190, -222, 14)                # x, y and step of the formal garden: one bed of each kind
FLOWERS = ("rose", "dahlia", "tulip", "iris", "mixed", "lavender", "box", "annual")
O.ring(rect(-172, -372, -148, -308), leisure="garden", name="Jardin des Acides", **{"garden:type": "formal"})
for i, f in enumerate(FLOWERS):
    x, y = -166 + 12 * (i % 2), -364 + 15 * (i // 2)
    O.ring(rect(x - 3, y - 5, x + 3, y + 5), landuse="flowerbed", name=f"Bed of {f}", species=f)
    O.way([(x - 4, y - 6), (x + 4, y - 6)], {"barrier": "hedge", "height": 0.6 + 0.3 * (i % 4)})
O.way([(-172, -372), (-172, -308), (-148, -308)], {"barrier": "hedge", "height": 2}); O.way([(-146, -372), (-146, -308)], {"natural": "tree_row", "species": "Tilia cordata"}); O.ring(oval(-160, -312, 4, 2, 10), natural="shrubbery")
O.way([(132, -485), (490, -485), (490, -152), (180, -152)], {"barrier": "fence", "fence_type": "railing"})
TREES = "Platanus x hispanica,Tilia cordata,Aesculus hippocastanum,Quercus robur,Quercus agrifolia,Prunus serrulata,Magnolia grandiflora,Ginkgo biloba,Acer platanoides,Betula pendula,Populus nigra,Salix babylonica,Pinus radiata,Pinus pinea,Cupressus macrocarpa,Sequoia sempervirens,Cedrus libani,Taxus baccata,Phoenix canariensis,Washingtonia robusta,Eucalyptus globulus,Ficus microcarpa,Olea europaea,Robinia pseudoacacia,Fagus sylvatica,Ulmus minor,Lophostemon confertus,Cordyline australis".split(",")
for i, s in enumerate(TREES):          # an arboretum, and the same along the quays
    leaf = "needleleaved" if s.split()[0] in ("Pinus", "Cupressus", "Sequoia", "Cedrus", "Taxus") else "broadleaved"
    for x, y in ((160 + 13 * (i % 14), -160 - 12 * (i // 14)), (-248 + 10.6 * i, -99 if i % 2 else -141)): O.node(x, y, natural="tree", species=s, genus=s.split()[0], leaf_type=leaf, height=9 + i % 7)
PADDOCKS = "bear bison deer doe elephant fawn flamingo giraffe goose lion peacock rabbit swan".split()
paddock = lambda i: rect(146 + 21 * (i % 7), -449 + 34 * (i // 7), 162 + 21 * (i % 7), -425 + 34 * (i // 7))
O.ring(rect(136, -478, 305, -362), tourism="zoo", name="Acid Zoo")
for x, y, sport in ((-230, -335, "basketball"), (-230, -410, "tennis"), (-60, -420, "soccer")): O.ring(box(x, y, 26, 15), leisure="pitch", sport=sport)
O.ring(box(-230, -365, 20, 16), leisure="playground"); O.ring(rect(20, -450, 44, -390), amenity="parking", parking="surface", surface="asphalt")
O.ring(box(310, -205, 14, 5), leisure="pitch", sport="boules"); O.node(326, -210, leisure="pitch", sport="table_tennis")
for y in (-430, -410): street("", "service", [(50, y), (24, y)], service="parking_aisle")

# ---------------------------------------------------------------- buildings: every kind OSM has, lot after lot, a shop below every other
KINDS = "apartments residential house terrace detached semidetached_house bungalow cabin dormitory hotel office commercial retail supermarket kiosk warehouse industrial factory church cathedral chapel mosque synagogue temple school university college kindergarten hospital civic public government fire_station police train_station transportation museum theatre cinema stadium sports_hall garage garages parking greenhouse shed barn farm service construction ruins water_tower yes".split()
SHOPS = "bakery pastry chocolate butcher cheese greengrocer seafood deli supermarket convenience wine alcohol coffee tea clothes shoes jewelry bag books stationery music art antiques florist optician hairdresser beauty massage tattoo cosmetics laundry dry_cleaning bicycle hardware electronics mobile_phone toys gift sports furniture pet travel_agency estate_agent tobacco newsagent variety_store ice_cream".split()
FOOD = "cafe restaurant bar pub restaurant fast_food pharmacy bank theatre cinema library post_office ice_cream".split()
CUISINE = "french italian japanese mexican chinese pizza burger seafood indian vietnamese".split()
ROOFS, SPECIAL = "flat gabled hipped mansard pyramidal skillion dome gambrel half-hipped round".split(), {"church": 18, "cathedral": 28, "water_tower": 25, "garage": 3, "shed": 3, "kiosk": 3, "stadium": 14}
ZH = ["龍鳳餐廳", "金門書店", "幸福麵包", "東方茶莊", "長城藥房", "新月花店", "福記燒臘", "明珠珠寶"]
CHINATOWN = (-256, -216, -104, -154)
WORLD = ["寿司 海", "ラーメン横丁", "서울 식당", "Чайная Комната", "Ταβέρνα Οξύ", "Café Éther", "Straßenbäckerei", "ร้านอาหารไทย", "مطعم الشام", "Phở Axít"]
count = {"lot": 0, "shop": 0, "food": 0, "world": 0, "look": 0}
# Every style of runtime/data/buildings/styles.json by the list hand-looks.json, which takes a building's number: two lots of each, at a height that suits it
STYLES = dict(haussmann=20, brownstone=12, classical=18, brick=16, bauhaus=14, parismodern=24, brutalist=26, skyscraper=70, marais=16, tenement=18, chicago=45, victorian=11, vosges=15, opera=24, operaGlass=24, stucco=9, sfapartment=20,
              chinatown=14, edwardian=12, towerblock=48, presidio=9, presidioBrick=11, presidioStucco=9, capecod=8, wharf=7, shopflats=13, storefront=6, aptclassical=22, aptbrick=22, aptmed=20, aptmodern=24, aptluxe=30, flatsstucco=12, shopflatsstucco=13) | {"skyscraper-banded": 64}
LOOKS = {}                              # style -> numbers of buildings


def shop(x, y, level=None):
    n = count["shop"]; count["shop"] += 1; east = CHINATOWN[0] < x < CHINATOWN[2] and CHINATOWN[1] < y < CHINATOWN[3]
    more = {"level": level} if level else {}
    if n % 6 == 1 and not east: ZHW = WORLD[count["world"] % len(WORLD)]; count["world"] += 1
    else: ZHW = None
    if n % 3 == 2:
        k = FOOD[count["food"] % len(FOOD)]; count["food"] += 1; name = f"{k.replace('_', ' ').title()} Number {n}"
        if k in ("cafe", "restaurant", "bar", "pub"): more |= {"outdoor_seating": "yes"}
        if k == "restaurant": more |= {"cuisine": CUISINE[n % len(CUISINE)]}
        O.node(x, y, amenity=k, name=ZH[n % 8] if east else name, **more)
    else:
        k = SHOPS[n % len(SHOPS)]; O.node(x, y, shop=k, name=ZH[n % 8] if east else ZHW or f"{k.replace('_', ' ').title()} & Co", **more)


def block(x0, y0, x1, y1, lots=4, gap=0):
    """two rows of houses back to back, their fronts on the south and the north"""
    w, mid = (x1 - x0) / lots, (y0 + y1) / 2
    for row, (a, b, front) in enumerate(((y0, mid - 3, y0), (mid + 3, y1, y1))):
        for i in range(lots):
            n = count["lot"]; count["lot"] += 1; k = KINDS[n % len(KINDS)]; x = x0 + i * w
            t = {"building": k, "height": SPECIAL.get(k, 7 + 3.2 * (n * 7 % 6)), "addr:housenumber": 2 * n + 1, "start_date": 1880 + n * 13 % 140}
            if k not in SPECIAL: t["building:levels"] = max(1, int(t["height"] / 3.3))
            if n % 3: t["roof:shape"] = ROOFS[n % len(ROOFS)]
            style = None
            if k not in SPECIAL and count["look"] < 2 * len(STYLES):
                style = list(STYLES)[count["look"] % len(STYLES)]; count["look"] += 1
                t["height"] = STYLES[style]; t["building:levels"] = max(1, int(t["height"] / 3.3))
                if style in ("haussmann", "opera", "operaGlass", "marais", "vosges"): t["roof:shape"] = "mansard" if style != "marais" else "hipped"
                elif t["height"] > 20: t.pop("roof:shape", None)
            i_ = O.ring(rect(x + gap, a, x + w - gap, b), **t)
            if style: LOOKS.setdefault(style, []).append(i_)
            if n % 2 == 0:
                shop(x + w / 2, front + (0.6 if row == 0 else -0.6))
                if n % 4 == 0 and k not in SPECIAL: shop(x + w / 2 + 2, front + (1.2 if row == 0 else -1.2), 1)


E = 11                                  # from the middle of a street to the fronts
for x0, x1 in ((-260, -180), (-180, -100), (-100, -20), (-20, 50)):
    for y0, y1 in ((30, 90), (-30, 30), (-90, -30), (-220, -150), (-300, -220), (-380, -300), (-460, -380)):
        if (x0, y0) in ((-180, 30), (-180, -90), (-100, 30), (-180, -380), (-20, 30), (-260, -380), (-20, -460), (-100, -460)): continue   # (plazas, garden, pitches, the tall ones)
        south, north = y0 + (16 if y0 == -30 else E), y1 - (16 if y1 == -30 else E)
        if y0 == -300: north, south = -270, -289     # one row under the deck's north side is left out
        block(x0 + E, south, x1 - E, north, 4 if y1 - y0 > 65 else 5, 0 if x0 != -260 else 1)
O.ring(box(-60, 62, 26, 26), building="office", name="Acid Tower", height=320, **{"building:levels": 80, "tourism": "attraction"})
O.ring(box(-82, 47, 14, 14), building="hotel", name="Hotel Solvent", height=90, **{"building:levels": 28})
O.ring(box(16, 62, 40, 24), building="apartments", name="Stacked House", **{"building:levels": 14, "height": 45})
O.ring(box(320, 38, 330, 14), building="apartments", name="The Long House", height=24, **{"building:levels": 7})
street("Long House Passage", "service", [(230, 60), (230, 45), (230, 31), (230, 10), (300, 10)], {(1, 2): {"tunnel": "building_passage"}}, width=5)
O.ring(box(-70, -260, 16, 22), building="office", name="Deck House", height=26, **{"building:levels": 7})
street("", "steps", [(-120, -260), (-120, -272)], width=2)
O.ring(box(-40, -345, 18, 10), building="commercial", name="Skyway House", height=18, **{"building:levels": 5})
O.ring(box(-140, 108, 0.1, 0.1), building="no")
O.ring(box(-78, 130, 28, 34), building="train_station", name="Acid Terminus", height=16)
O.ring(box(150, -100, 40, 20), building="warehouse", name="Freight Hall", height=9)
for i in range(12): O.ring(box(150 + 28 * i, 76 + (4 if i % 2 else 0), 12, 11), building="house", **{"building:levels": 2, "roof:shape": "gabled", "addr:housenumber": 20 + i}) if not 5 <= i <= 7 else None
for x in (215, 285, 345, 385, 415):
    for y in (228, 268, 312, 348, 392, 428):
        if (x, y) not in ((285, 348), (345, 348)): O.ring(box(x, y, 13, 11), building="house", **{"building:levels": 3, "roof:shape": "gabled"})

# the Heights: a town of supertalls on the headland. A tower is an outline and its parts (Simple 3D Buildings): a part starts at min_height
HX, HY = {60: "Zenith Avenue", -40: "Spire Avenue", -140: "Setback Avenue", -210: "Shaft Street"}, {210: "Podium Street", 300: "Curtain Street", 390: "Mullion Street", 475: "Cornice Street"}
for x, name in HX.items(): street(name, "residential", [(x, 210), (x, 300), (x, 390), (x, 475)], width=9)
for y, name in HY.items(): street(name, "tertiary" if y == 210 else "residential", [(-210, y), (-140, y), (-40, y), (60, y)], width=9)
street("Zenith Avenue", "tertiary", [(50, 180), (60, 210)], width=9); street("Cliff Road", "tertiary", [(-260, 90), (-270, 112), (-268, 185), (-210, 210)], width=8)


def tower(name, outline, parts, style, **tags):
    """parts: (ring, from, to[, more tags])"""
    top = max(p[2] for p in parts); base = {"building": "office", "name": name, "height": top, "building:levels": int(top / 3.6), "tourism": "attraction"} | tags
    ids = [O.ring(outline, **base)]
    for ring, low, high, *more in parts:
        ids.append(O.ring(ring, **{"building:part": "yes", "height": high, "building:levels": int(high / 3.6)}, **({"min_height": low, "building:min_level": int(low / 3.6)} if low else {}), **(more[0] if more else {})))
    LOOKS.setdefault(style, []).extend(ids)


SPIRE = lambda h: {"roof:shape": "pyramidal", "roof:height": h}
turned = lambda x, y, w, d, deg: [(x + a * math.cos(math.radians(deg)) - b * math.sin(math.radians(deg)), y + a * math.sin(math.radians(deg)) + b * math.cos(math.radians(deg))) for a, b in box(0, 0, w, d)]
wing = lambda x, y, deg, w, r: [(x + a * math.cos(math.radians(deg)) - b * math.sin(math.radians(deg)), y + a * math.sin(math.radians(deg)) + b * math.cos(math.radians(deg))) for a, b in rect(0, -w / 2, r, w / 2)]
twin = lambda x: [(oval(x, 255, 13, 13, 16), 18, 300), (oval(x, 255, 10.5, 10.5, 16), 300, 360), (oval(x, 255, 7.5, 7.5, 16), 360, 400), (oval(x, 255, 3.5, 3.5, 8), 400, 452, SPIRE(45))]
tower("Acid Twin Towers", box(10, 255, 80, 44), [(box(10, 255, 80, 44), 0, 18), *twin(-12), *twin(32), (rect(0.6, 252, 19.4, 258), 170, 179)], "skyscraper-banded")
burj = [(oval(-90, 255, 12, 12, 18), 0, 640)]
for w, (deg, tops) in enumerate(((90, (90, 230, 390, 540)), (210, (140, 280, 440, 580)), (330, (180, 330, 490, 610)))):
    for i, top in enumerate(tops): burj.append((wing(-90, 255, deg, 15 - i, 36 - 7 * i), 0 if i == 0 else tops[i - 1], top))
tower("Acid Khalifa", oval(-90, 255, 27, 27, 24), burj + [(oval(-90, 255, 7, 7, 12), 640, 720), (oval(-90, 255, 3, 3, 8), 720, 830, SPIRE(100))], "skyscraper")
tower("Secretariat Slab", box(-175, 255, 18, 56), [(box(-175, 255, 18, 56), 0, 260), (box(-175, 255, 10, 40), 260, 268)], "brutalist")
old = [(76, 52, 25), (60, 42, 90), (46, 34, 200), (34, 27, 320), (22, 20, 381), (10, 10, 410)]
tower("Empire of Acid", box(10, 345, 76, 52), [(box(10, 345, w, d), old[i - 1][2] if i else 0, h) for i, (w, d, h) in enumerate(old)] + [(oval(10, 345, 2.5, 2.5, 8), 410, 443, SPIRE(30))], "chicago", start_date=1931)
tower("The Test Tube", oval(-90, 345, 22, 22, 32), [(oval(-90, 345, 22, 22, 32), 0, 420, {"roof:shape": "dome", "roof:height": 22})], "skyscraper")
tower("The Twist", turned(-175, 345, 40, 40, 0), [(turned(-175, 345, 40 - 1.5 * i, 40 - 1.5 * i, 6 * i), 30 * i, 30 * i + 30) for i in range(16)] + [(turned(-175, 345, 14, 14, 96), 480, 550, SPIRE(70))], "skyscraper-banded")
LOOKS.setdefault("aptluxe", []).append(O.ring(box(-10, 432, 28, 28), building="apartments", name="432 Acid Avenue", height=426, **{"building:levels": 118}))
tower("Gate House", rect(-66, 216, -14, 230), [(rect(-66, 216, -52, 230), 0, 100), (rect(-28, 216, -14, 230), 0, 100), (rect(-66, 216, -14, 230), 78, 100)], "parismodern")
O.ring(box(71, -332, 16, 235), building="industrial", name="The Cable Works", height=14, **{"building:levels": 3})


def court(name, outer, inner, passages, inside, style, **tags):
    """a house round a courtyard, open to riders: arches through its wings, a paved court"""
    n = len(O.rels); O.rels.append(([(O.ring(outer), "outer"), (O.ring(inner), "inner")], {"type": "multipolygon", "building": "apartments", "name": name, **{k: str(v) for k, v in tags.items()}}))
    LOOKS.setdefault(style, []).append(2 * (900_000_001 + n) + 1)
    O.ring(inner, highway="pedestrian", area="yes", name=name + " Court", surface="sett")
    street(name + " Passage", "service", inside, {p: {"tunnel": "building_passage", "covered": "yes"} for p in passages}, width=5, bicycle="yes")
    x, y = (sum(q[i] for q in inner) / 4 for i in (0, 1)); O.node(x, y + 5, natural="tree", species="Tilia cordata"); O.node(x - 6, y + 5, amenity="bench"); O.node(x + 6, y + 5, amenity="drinking_water", name="Fontaine Wallace")


court("Cour des Bases", rect(-38, 143, 38, 172), rect(-26, 152, 26, 164), [(1, 2), (3, 4)], [(54, 157), (38, 157), (26, 157), (-26, 157), (-38, 157), (-44, 162), (-44, 196), (-40, 210)], "haussmann", height=20, **{"building:levels": 6, "roof:shape": "mansard"})
O.way([(50, 157), (54, 157)], {"highway": "service"})
court("Mission Court", rect(136, -86, 200, -46), rect(148, -76, 188, -56), [(1, 2), (3, 4)], [(50, -72), (136, -66), (148, -66), (188, -66), (200, -66), (206, -48), (212, -44), (280, -44)], "aptmed", height=11, **{"building:levels": 3, "roof:shape": "flat"})
U = [(-9, -390), (-9, -442), (17, -442), (17, -390), (10, -390), (10, -434), (-2, -434), (-2, -390)]      # a court open to the street, cars inside
LOOKS.setdefault("vosges", []).append(O.ring(U, building="residential", name="Hof Lithium", height=15, **{"building:levels": 4}))
O.ring([(10, -391), (10, -433), (-2, -433), (-2, -391)], highway="pedestrian", area="yes", surface="sett", name="Hof Lithium"); street("Hof Lithium", "living_street", [(4, -380), (4, -428)], width=4)
street("Exchange Street", "residential", [(280, 10), (280, -44), (400, -46), (490, -46)], width=6)
arc = lambda r: [(400 + dx, 266 - math.sqrt(r * r - dx * dx)) for dx in range(-85, 86, 10)]
LOOKS.setdefault("brownstone", []).append(O.ring(arc(265) + arc(254)[::-1], building="apartments", name="Alkali Crescent", height=16, **{"building:levels": 4}))
LANDMARKS = {"588355355": (357, -78), "288511106": (452, -78), "944990390": (-118, 432), "445566153": (-70, 432), "72963089": (-175, 432), "1258748458": (40, 432), "32946628": (-121, -340), "1206216224": (152, 14),
             "1458363734": (-160, -66), "120479810": (262, -335), "24222973": (-215, 135), "431972186": (-138, 140), "288485994": (15, 108), "28824850": (330, 375), "32946942": (260, -75), "30675038": (425, -178), "287921407": (-230, 330), "109141788": (300, -190),
             **{k: (292 + 9.5 * i, 82) for i, k in enumerate(("261412896", "261412895", "261412900", "261412894", "261412879", "261412899", "261412887"))}}
MARKS = json.load(open(os.path.join(HERE, "landmarks.json")))
for k, m in MARKS.items():     # real outlines under their own numbers: the library knows them by these
    if k in LANDMARKS: O.ring([(LANDMARKS[k][0] + a, LANDMARKS[k][1] + b) for a, b in m["ring"]], id=int(k), **m["tags"])

# ---------------------------------------------------------------- street furniture: one of each, over and over along four streets
THINGS = [dict(amenity="bench"), dict(amenity="waste_basket"), dict(advertising="column"), dict(shop="kiosk"), dict(amenity="bicycle_rental"), dict(highway="bus_stop", name="Bus", shelter="yes"), dict(amenity="post_box"), dict(emergency="fire_hydrant"),
          dict(emergency="fire_alarm_box"), dict(amenity="clock", support="pole"), dict(amenity="bicycle_parking"), dict(amenity="motorcycle_parking"), dict(amenity="recycling", recycling_type="container"), dict(amenity="toilets", access="yes"), dict(amenity="drinking_water", name="Fontaine Wallace"), dict(amenity="drinking_water"),
          dict(advertising="billboard", support="ground"), dict(tourism="information", information="map"), dict(amenity="shelter"), dict(man_made="flagpole"), dict(amenity="marketplace"), dict(historic="wayside_cross"), dict(man_made="obelisk")]
for i in range(66): O.node(*((-250 + 14 * i % 300, (96.5, -84, -156.5, -453.5)[i % 4])), **THINGS[i % len(THINGS)])
for y in STREETS:
    for x in range(-240, 40, 28): O.node(x, y + 6.3, highway="street_lamp")
    for x in AVENUES: O.node(x + 7, y - 7, highway="stop" if y in (-220, 30) else "traffic_signals")
FIGURES = [dict(historic="memorial", memorial=k) if i % 2 else dict(tourism="artwork", artwork_type=k) for i, k in enumerate(("statue", "bust", "sculpture") * 4)]
for i, (x, y) in enumerate(((-166, 76), (-154, 76), (-126, 76), (-114, 48), (-166, 60), (-114, 60), (-114, -52), (-126, -76), (-140, -78), (-30, 219), (-128, 312), (-50, 402))): O.node(x, y, name=f"Figure {i + 1}", **FIGURES[i])
METRO = {"Pyramide": (-104, 84), "Lantern Street": (-172, -226), "Zoo": (128, -210)}
for name, (x, y) in METRO.items(): O.node(x, y, railway="subway_entrance", name=name)

# ---------------------------------------------------------------- the lists only the game knows
at = lambda x, y, **m: {"at": ll(x, y), **m}
line = lambda pts: [ll(*p) for p in pts]

# ---------------------------------------------------------------- Ferment Gardens (round 3): a flat park east of Catalyst Park, one band for each group of kinds
GARDENS = rect(505, -512, 985, -152)
O.ring(GARDENS, leisure="park", name="Ferment Gardens")
street("Garden Avenue", "residential", [(300, -492), (496, -492), (496, -145), (490, -46)], width=8)
for i, (a, b) in enumerate((((496, -260), (980, -260)), ((496, -342), (980, -342)), ((496, -437), (980, -437)), ((496, -477), (980, -477)), ((706, -156), (706, -508)), ((880, -156), (880, -508)), ((980, -156), (980, -508)))):
    street(f"Garden Walk {i + 1}", "footway", [a, b], bicycle="yes", surface="fine_gravel" if i % 2 else "asphalt", width=4)
FORMS = "plane evergreen laurel ficus myrtle olive bottlebrush plum blossom pear flowering deciduous columnar weeping eucalyptus pine cypress canary fan queen spiky windmill oak treefern ficusGiant".split()   # src/city/tree-forms.ts
FORM_OF = dict(zip(TREES, "plane deciduous deciduous oak oak blossom laurel deciduous deciduous deciduous columnar weeping pine pine cypress cypress pine cypress canary fan eucalyptus ficus olive flowering deciduous deciduous evergreen spiky".split()))
KNOWN = [(FORM_OF[s], x, y) for i, s in enumerate(TREES) for x, y in ((160 + 13 * (i % 14), -160 - 12 * (i // 14)), (-248 + 10.6 * i, -99 if i % 2 else -141))]
def tree(form, x, y, h=10):
    KNOWN.append((form, x, y)); O.node(x, y, natural="tree", height=h, leaf_type="needleleaved" if form in ("pine", "cypress") else "broadleaved")
for i, f in enumerate(FORMS):           # the second arboretum: three of each form, one behind the other
    for k in range(3): tree(f, 516 + 14.5 * (i % 13), -166 - 44 * (i // 13) - 13 * k, 14 if f in ("eucalyptus", "ficusGiant", "queen") else 9)
# parterres: a plan of the garden pass for each way of laying one out
def parterre(i, x, y, w=44, d=36):
    r = lambda a, b, c, e: line(rect(x + a, y + b, x + c, y + e)); p = {"name": f"Parterre {i + 1}", "ring": r(0, 0, w, d), "clearMapped": True}
    quarters = [(a, b, a + w / 2 - 5, b + d / 2 - 5) for a in (3, w / 2 + 2) for b in (3, d / 2 + 2)]
    if i in (0, 1, 3, 5): p["gravel"] = [r(0, 0, w, d)]
    if i in (0, 2, 3): p["lawn"] = [r(*q) for q in quarters]
    if i in (0, 1, 4): p["beds"] = [{"ring": r(a + 3, b + 3, c - 3, e - 3), "rim": i != 4} for a, b, c, e in quarters]
    if i in (0, 1): p["hedges"] = [{"line": line([*rect(*q), (q[0], q[1])]), "h": 0.5, "w": 0.5} for q in quarters]
    p["topiary"] = [{"at": ll(x + a, y + b), "shape": s, "h": 1.4 + 0.4 * k} for k, s in enumerate(("ball", "cone", "box", "shrub")) for a, b in ((3 + 12 * k, 1.5), (3 + 12 * k, d - 1.5))]
    if i == 2: p["outlineHedge"] = {"h": 2.2, "w": 1.2}
    if i == 3: p["pleached"] = [{"line": line([(x + 2, y + b), (x + w - 2, y + b)]), "w": 4, "h": 4, "y0": 2.6} for b in (4, d - 4)]
    if i == 5: p["rows"] = [{"line": line([(x + 3, y + b), (x + w - 3, y + b)]), "spacing": 8, "h": 9} for b in (9, 18, 27)]
    if i == 4: p["pathWalls"] = {"h": 2.4, "w": 0.9, "gap": 0.6}; street("", "footway", [(x + 2, y + 18), (x + w - 2, y + 18)], width=2.5); street("", "footway", [(x + 22, y + 2), (x + 22, y + d - 2)], width=2.5)
    return p
PARTERRES = [parterre(i, 714 + 54 * (i % 3), -210 - 44 * (i // 3)) for i in range(6)]

BEDS = []
for i in range(24):                     # flower beds: every flower three times, each with an edge of another height
    x, y, f = 516 + 15.5 * (i % 12), -286 - 34 * (i // 12), FLOWERS[i % 8]; BEDS.append((f, x, y))
    O.ring(box(x, y, 11, 18), landuse="flowerbed", name=f"Bed of {f}", species=f); O.way([(x - 6, y - 11), (x + 6, y - 11)], {"barrier": "hedge", "height": 0.4 + 0.3 * (i % 5)})
# courts: every sport the game draws
COURTS = [("tennis", 24, 11), ("basketball", 28, 15), ("volleyball", 18, 9), ("padel", 20, 10), ("pickleball", 13.4, 6.1), ("handball", 20, 14), ("four_square", 6, 6), ("tennis", 24, 11, "clay"), ("boules", 15, 4), ("skateboard", 26, 18), ("beachvolleyball", 16, 8, "sand")]
for i, (sport, w, d, *surface) in enumerate(COURTS): O.ring(box(526 + 32 * (i % 5) + (8 if i % 5 == 4 else 0), -356 - 27 * (i // 5), w, d), leisure="pitch", sport=sport, surface=(surface or ["asphalt"])[0])
O.node(560, -410, leisure="pitch", sport="table_tennis"); O.node(566, -410, leisure="pitch", sport="table_tennis")
O.ring(box(655, -412, 90, 40), leisure="pitch", sport="rugby", surface="grass"); O.ring(box(760, -390, 90, 60), leisure="pitch", sport="soccer", surface="grass"); O.ring(box(843, -385, 55, 80), leisure="pitch", sport="baseball", surface="grass")
O.ring(box(930, -390, 90, 48), id=32839492, leisure="pitch", sport="american_football", surface="grass")      # (San Francisco's list courtSports knows this number)
for x, w in ((520, 18), (545, 24), (575, 30)): O.ring(box(x, -424, w, 16), leisure="playground")
O.ring(box(640, -495, 50, 26), highway="pedestrian", area="yes", name="Pit Place", surface="asphalt")
HOLES = [("pyramid", *HOLE[:2], HOLE[2], -HOLE[3]), ("asphalt", 640, -495, 8, 18), ("lawn", 580, -495, 9, 16)]       # x, y, half its side, the floor's height (the ground is 26 here)
# walls and fences: every value of `barrier` the bake reads, and more; rocks; a wood and a scrub for the animals
for i, t in enumerate((dict(barrier="wall"), dict(barrier="city_wall", height=4), dict(barrier="retaining_wall", height=1.5), dict(barrier="fence", fence_type="railing"), dict(barrier="fence", fence_type="chain_link"), dict(barrier="fence", fence_type="wood"), dict(barrier="fence", fence_type="picket"), dict(barrier="wall", material="brick"), dict(barrier="hedge", height=1.6), dict(barrier="guard_rail"), dict(barrier="handrail"), dict(barrier="seawall"))):
    O.way([(716 + 13 * i, -505), (716 + 13 * i, -485), (724 + 13 * i, -485)], t)
O.ring(rect(885, -508, 930, -480), natural="wood", leaf_type="mixed", name="Fox Wood"); O.ring(rect(934, -508, 976, -480), natural="scrub", name="Coyote Scrub"); O.ring(oval(530, -495, 14, 10), natural="bare_rock")
# birds: a colony of each kind; cats
BIRDS = "pigeon pigeonChecker pigeonDark pigeonPale dove crow gull gullWestern sparrow sparrowHen woodPigeon magpie blackbird blackbirdHen brewers brewersHen starling mourningDove bhGull bhGullHooded raven jackdaw houseFinch houseFinchHen americanRobin junco whiteCrowned chaffinch chaffinchHen greatTit robin scrubJay jay parakeet redMasked blackPhoebe heron greatEgret snowyEgret cormorant cormorantSF".split()
HERDS = [("peacock", 4, 890, -250, 975, -165), ("peacock", 3, 520, -335, 700, -265), ("doe", 5, 712, -335, 790, -265), ("rabbit", 6, 890, -470, 975, -440), ("goose", 6, 600, -470, 700, -440)]      # free, without a fence
# ---------------------------------------------------------------- round 5: cemeteries and a golf course, south of all (true places)
troad = lambda name, kind, pts, **t: street(name, kind, true(*pts), **t)
troad("Mourning Lane", "residential", [(436, -552), (436, -572), (497, -572), (497, -780), (497, -924)], width=8)
troad("Requiem Road", "residential", [(497, -780), (292, -780), (200, -780), (46, -780)], width=8)
# name, style (runtime/geo/cemeteries.hpp), ring, tags of a second area under it (landuse=cemetery alone gives no ground)
CEMETERIES = [("Cimetière du Père-Lachaux", "garden-old", rect(302, -770, 488, -584), None), ("Cimetière du Mont-Acide", "avenue-classic", rect(208, -770, 294, -604), None),
              ("Cimetière Nouveau", "granite-rows", rect(124, -770, 200, -604), None), ("Acid National Cemetery", "military-tablet", rect(302, -920, 488, -790), dict(landuse="grass")),
              ("Acid American Cemetery", "military-cross", rect(208, -920, 294, -790), dict(landuse="grass")), ("Mission Dolorosa Cemetery", "us-old", rect(124, -920, 200, -790), dict(leisure="park")),
              ("Acid Pet Cemetery", "pet", rect(66, -836, 112, -794), dict(leisure="park")), ("Saint Solvent's Churchyard", "us-old", rect(58, -920, 114, -852), dict(landuse="grass"))]
CHURCH = rect(76, -894, 96, -884); KEEP_OFF = []
for n, s, r, under in CEMETERIES:
    O.ring(true(*r), **({"amenity": "grave_yard"} if "Churchyard" in n else {"landuse": "cemetery"}), name=n)
    if under: O.ring(true(*r), **under, name=n)
    O.way(true(*r, r[0]), {"barrier": "hedge", "height": 1.2} if s == "pet" else {"barrier": "wall", "height": 2.2} if s in ("garden-old", "avenue-classic", "granite-rows") else {"barrier": "fence", "fence_type": "railing"})
O.ring(true(*CHURCH), building="church", name="Saint Solvent's", height=11, **{"roof:shape": "gabled", "roof:height": 5})
walk = lambda name, *pts, kind="footway", w=3.5: troad(name, kind, pts, bicycle="yes", width=w, surface="fine_gravel" if kind == "footway" else "asphalt")
walk("Avenue Principale", (394, -780), (394, -745), (394, -590), kind="service", w=5); walk("Avenue Circulaire", *[(394 + 62 * math.cos(a / 8 * math.pi), -680 + 62 * math.sin(a / 8 * math.pi)) for a in range(17)]); walk("Avenue Transversale", (308, -680), (482, -680))
walk("Avenue du Nord", (251, -780), (251, -610), kind="service", w=5); walk("Avenue Thierry", (214, -690), (288, -690)); walk("Allée Neuve", (162, -780), (162, -610)); walk("", (130, -690), (194, -690), w=2)
walk("Sheridan Drive", (395, -780), (395, -850), (395, -914), kind="service", w=5); walk("McDowell Walk", (308, -850), (482, -850)); walk("Pershing Walk", (251, -780), (251, -914)); walk("Dolorosa Path", (162, -780), (162, -914)); walk("Good Dog Path", (89, -780), (89, -830)); walk("Church Path", (50, -780), (50, -873), (108, -873))
for i in range(9):
    for x in (388.5, 400.5): tree("deciduous", x, BACK(-752 + 19 * i), 9)
for i in range(7): tree("cypress", 257, BACK(-750 + 22 * i), 11); tree("cypress", 484, BACK(-912 + 19 * i), 12)
# the tombs of Paris that are models of their own, on Père-Lachaux and Mont-Acide; the statues that stand on graves; the crematorium, Thiers, San Francisco's columbarium by their real numbers
TOMBS = {"tombeHeloiseAbelard": (404, -640), "tombeDragon": (386, -652), "tombeLaFontaineMoliere": (404, -655), "tombeGaspardMonge": (384, -636), "monumentAssistancePublique": (404, -704), "monumentHenrionBertier": (385, -704), "tombeAbbeDelille": (404, -718), "tombeDantan": (385, -716),
         "tombeLegruLhenoret": (404, -730), "murDesFederes": (350, -762), "tombeCenotapheBaudelaire": (258, -700), "puteauxCemetery": (-80, -755)}
TOMB_STATUES = {"rond-genie": (258.5, -651), "offenbach-tombe": (245, -676), "bartholdi-tombe": (257, -676)}
KEEP_OFF = [(x, y, 25 if m == "murDesFederes" else 5) for m, (x, y) in {**TOMBS, **TOMB_STATUES}.items() if m != "puteauxCemetery"] + [(334, -722, 27), (440, -632, 9), (180, -815, 17)]
for k, (x, y) in {"24781731": (334, -722), "156649519": (440, -632), "273493901": (180, -815)}.items():
    m = MARKS[k]; O.ring([(x + a, BACK(y) + b) for a, b in m["ring"]], id=int(k), **m["tags"])
# golf: OpenStreetMap's own tags, with the ground each needs beside them; hole 1 has the usual landuse=grass, and the game's rule for greens
# may set a hedge or a fence round each piece of it (runtime/geo/fences.hpp:26); the others are sports grounds, mown and never fenced; the second green is a kept garden
MOWN = [dict(landuse="grass")] + [dict(leisure="pitch", sport="golf")] * 4
gx0, gy0, gx1, gy1 = GOLF
O.ring(true(*rect(*GOLF)), leisure="golf_course", name="Acid Links"); O.ring(true(*rect(*GOLF)), leisure="park", name="Acid Links")
for i, (t, g) in enumerate(HOLES_):
    dx, dy = g[0] - t[0], g[1] - t[1]; n = math.hypot(dx, dy); u, v = (dx / n, dy / n), (-dy / n, dx / n); put = lambda a, b: (t[0] + a * u[0] + b * v[0], t[1] + a * u[1] + b * v[1])
    O.ring(true(*[put(a, b) for a, b in ((-6, -4), (6, -4), (6, 4), (-6, 4))]), golf="tee", **MOWN[i])
    a0, wide = (POND[3] * 2 + 45 if i == 2 else 30), 15; bend = lambda a: 6 * math.sin(a / 40)
    if i != 2: O.ring(true(*[put(a, bend(a) - wide) for a in range(a0, int(n) - 8, 12)], *[put(a, bend(a) + wide) for a in range(a0, int(n) - 8, 12)][::-1]), golf="fairway", **MOWN[i])
    O.ring(true(*oval(*g, *GREEN)), golf="green", **(dict(leisure="garden") if i == 1 else MOWN[i]))
    O.way(true(t, g), {"golf": "hole", "ref": i + 1, "par": 4 if n > 200 else 3}); O.node(*true(g)[0], golf="pin", ref=i + 1)
for x, y, rx, ry in BUNKERS: O.ring(true(*oval(x, y, rx, ry, 16)), golf="bunker", natural="sand")
O.ring(true(*oval(*POND[:4])), golf="water_hazard", natural="water", water="pond", name="The Reagent")
for a in ((574, -870, 594, -650), (648, -880, 672, -770), (752, -905, 772, -700), (840, -905, 858, -640)): O.ring(true(*rect(*a)), natural="wood", leaf_type="mixed")
# (a wood gets its trees from a zone's `plant` mix alone, and the zones file must not change: so each tree by hand)
for i, (x0, y0, x1, y1) in enumerate(((574, -870, 594, -650), (648, -880, 672, -770), (752, -905, 772, -700), (840, -905, 858, -640), (887, -506, 928, -482))):      # (the last: Fox Wood of round 3, given as written)
    for k in range(n := round((x1 - x0) * abs(y1 - y0) / 110)):
        x, y = x0 + (k * 0.618 % 1) * (x1 - x0), y0 + (k + 0.5) / n * (y1 - y0); tree(("pine", "cypress", "eucalyptus", "oak")[k * 7 % 11 % 4], x, BACK(y) if i < 4 else y, 11 + k * 5 % 8)
O.ring(true(*rect(872, -905, 972, -690)), golf="driving_range", landuse="grass", name="Acid Range"); O.ring(true(*box(924, -676, 90, 8)), golf="tee", leisure="pitch", sport="golf")
O.ring(true(*box(880, -618, 40, 16)), building="yes", name="Acid Golf Club", height=7, **{"building:levels": 2, "roof:shape": "hipped"}); O.ring(true(*box(940, -615, 50, 26)), amenity="parking", surface="asphalt")
troad("Links Drive", "service", [(497, -600), (560, -598), (700, -597), (880, -600), (940, -598)], width=5, bicycle="yes")
cart = lambda *p: troad("", "path", p, golf="cartpath", bicycle="yes", surface="asphalt", width=2.5)
cart((585, -598), (569, -650), (569, -780), (572, -885), (600, -897), (640, -897)); cart((640, -897), (642, -780), (645, -700), (662, -640), (668, -597)); cart((640, -897), (690, -910), (740, -905), (746, -780), (748, -700), (742, -640), (745, -597)); cart((740, -905), (780, -914), (828, -912), (830, -700), (828, -600))
PINS = [{"flag": f, "pole": 2.4, **dict(zip(("lat", "lon"), ll0(*g)))} for (_, g), f in zip(HOLES_, ("streamer_red", "streamer_yellow", "banner", "jp", "pl"))] + [{"flag": "us", "pole": 18, **dict(zip(("lat", "lon"), ll0(402, -842)))}, {"flag": "us", "pole": 12, **dict(zip(("lat", "lon"), ll0(258, -800)))}, {"flag": "california", "pole": 8, **dict(zip(("lat", "lon"), ll0(860, -603)))}]

# what only a list beside San Francisco's can say (LAID; shoot.py lays it over the game's folder): fountains, falls, sea lions, statues
MODELS = "yodaFountain leviPlazaFountain auroraFountain vaillancourtFountain asawaMermaidFountain dandelionFountain lottasFountain unPlazaFountain legionFountain tartarugheFountain dancingSpritesFountain hearstFountain stahlyFourSeasons graceLabyrinth".split()
LAID = os.path.join(REPO, "cache", CITY + "-laid-over", "public", "landmarks")


def shore_models(real):
    """the models that have a place and no outline (galleries, docks, sea lions, signs), moved with their groups; and single ones"""
    off = {"pier39": ("wharf", (-207, -150, 256, 172)), "hyde": ("wharf", (-1105, -150, -860, 62)), "alcatraz": ("alcatraz", (-260, -200, 230, 200)), "docks": ("sausalito", (-3, -3, 3, 3))}
    single = {"municipalPier": (-589, 500), "seaStacks": [(-420, -330), (-455, -372), (-510, -300)], "s1_sutro_baths_32776564": (-345, 760), "marina": (-560, -230), "mooringField": (-745, -330), "plazaDeck": (-430, -60), "pierBarrelHouse": (-300, 25)}
    ships = ("balclutha", "caThayer", "eureka", "hercules", "alma", "tajMahalHouseboat"); out, n = [], {}
    def put(e, x, y): out.append({**e, "name": "Acid " + e["name"], **dict(zip(("lat", "lon"), ll0(x, y))), **({"baseY": round(e["baseY"] + 84.51 - 5.29, 2)} if "baseY" in e else {})})      # (both seas lie `datumMsl` under the city's zero: v3/index.json)
    for e in real:
        if "lat" not in e or "osm" in e or not e.get("procedural") or e["procedural"] in ships: continue
        m = e["procedural"]; k = n.get(m, 0); at_ = single.get(m); at_ = at_ if isinstance(at_, list) else [at_] if at_ else []
        if k < len(at_): n[m] = k + 1; put({**e, **({"size": [179, 134], "rotateDeg": 0} if m == "marina" else {"size": [160, 160], "rotateDeg": 0} if m == "mooringField" else {})}, *at_[k]); continue
        for g, (a, (x0, y0, x1, y1)) in off.items():
            la, lo = MIRRORED[a]; x, y = (e["lon"] - lo) * RAD * math.cos(math.radians(la)), (e["lat"] - la) * RAD
            if x0 < x < x1 and y0 < y < y1: put(e, AT[g][0] + x, AT[g][1] + y)
    print("shore models:", [e["procedural"] for e in out]); return out


def laid_over():
    real = os.path.join(REPO, "public", "landmarks"); get = lambda n: json.load(open(os.path.join(real, n)))
    def flat(n):
        for e in get(n):
            if "include" in e: yield from flat(e["include"])
            else: yield e
    known = {e.get("procedural"): e for e in flat("san-francisco.json") if "lat" in e and "osm" not in e}
    spots = {m: (722 + 37 * (i % 7), -285 - 36 * (i // 7)) for i, m in enumerate(MODELS)} | {"mlkWaterfall": (932, -205), "huntingtonFalls": (245, -335), "dahliaDell": (445, -230), "ggpRoseGarden": (375, -232)}
    more = [{**known[m], "name": "Acid " + known[m]["name"], "lat": ll(x, y)[0], "lon": ll(x, y)[1]} for m, (x, y) in spots.items() if m in known]
    more += shore_models(flat("san-francisco.json"))
    more += levels.models(list(flat("san-francisco.json")), get("paris/portals.json"), ll0)
    paris = [e for n in ("monuments", "minor", "worship") for e in get(f"paris/{n}.json")]; theirs = [e["name"] for e in paris if e.get("procedural") in TOMBS]        # round 5
    more += [{**{k: v for k, v in e.items() if k != "osm"}, "name": "Acid " + e["name"], **dict(zip(("lat", "lon"), ll0(*TOMBS[e["procedural"]])))} for e in paris if e.get("procedural") in TOMBS]
    more += [e for e in paris if e.get("procedural") in ("cremationPereLachaise", "tombeThiers")]
    heavy_marks, heavy_figures = heavy.models(ll0); more += heavy_marks + stations.models(ll0) + faubourg.models(ll0)          # rounds 8 to 10
    faubourg.litter(os.path.dirname(os.path.dirname(LAID)), ll0)
    print("laid over:", len(more), "landmarks; not on the list:", [m for m in spots if m not in known])
    away = lambda e, x, y: {**{k: v for k, v in e.items() if k not in ("y", "clear", "model", "beside", "raise", "deckAbove", "replaces", "note", "attach")}, "id": f"acid-{e.get('id', 'f')}", "lat": ll(x, y)[0], "lon": ll(x, y)[1]}
    near = lambda a, b: math.hypot((a["lat"] - b["lat"]) * 111000, (a["lon"] - b["lon"]) * 78000) < 4
    generic = [e for c in ("paris", "san-francisco") for e in get(c + "-statues-generic.json") if "lat" in e]
    figures, fountains, seen, k = [], [], {}, 0
    for e in generic:                   # one of every general figure
        if e.get("asset") and e["asset"] not in seen: seen[e["asset"]] = 1; figures.append(away(e, 512 + 13 * (k % 36), -446 - 11 * (k // 36))); k += 1
    named = [e for c in ("san-francisco", "paris") for e in get(c + "-statues.json") if "lat" in e and e.get("asset") and not e.get("float") and "attach" not in e]
    for e in named[::max(1, len(named) // 60)][:60]: figures.append(away(e, 512 + 13 * (k % 36), -446 - 11 * (k // 36))); k += 1
    for e in get("paris-statues.json"):         # round 5: what stands on graves
        if e.get("asset") in TOMB_STATUES: x, y = TOMB_STATUES[e["asset"]]; figures.append(away(e, x, BACK(y)))
        elif isinstance(e.get("attach"), dict) and e["attach"].get("to") in theirs: figures.append({**e, "id": "acid-" + e["id"], "attach": {**e["attach"], "to": "Acid " + e["attach"]["to"]}})
    figures += heavy_figures
    kinds = {}
    for e in (e for c in ("paris", "san-francisco") for e in get(c + "-fountains-generic.json")):
        base = next((s for s in generic if near(s, e)), None); sort = (tuple(sorted({p["kind"] for p in e["pieces"]})), base and base.get("asset"))
        if kinds.setdefault(sort, 0) >= 2: continue
        kinds[sort] += 1; x, y = 890 + 15 * (len(fountains) % 6), -275 - 18 * (len(fountains) // 6)
        fountains.append({**e, "lat": ll(x, y)[0], "lon": ll(x, y)[1]})
        if base: figures.append({**away(base, x, y), "id": f"acid-basin-{len(fountains)}"})
    os.makedirs(LAID, exist_ok=True)
    for n, o in (("san-francisco.json", get("san-francisco.json") + more), (f"{CITY}-statues.json", figures), (f"{CITY}-fountains.json", fountains),
                 (f"{CITY}-cemeteries.json", [{"name": n, "osm": "", "style": s, "ring": [ll0(*p) for p in [*r, r[0]]], **({"holes": [[ll0(*p) for p in [*CHURCH, CHURCH[0]]]]} if "Churchyard" in n else {})} for n, s, r, _ in CEMETERIES])):
        with open(os.path.join(LAID, n), "w") as f: json.dump(o, f, ensure_ascii=False)
    flags = os.path.join(os.path.dirname(LAID), "flags"); os.makedirs(flags, exist_ok=True)
    with open(os.path.join(flags, f"{CITY}.json"), "w") as f: json.dump(PINS, f)
    print(f"laid over: {len(figures)} statues and basins, {len(fountains)} fountains of {len(kinds)} sorts")

levels.build(O, street, BACK, BRIDGE, UNDER)       # round 6
tokyo.build(O, street, BACK, BRIDGE, UNDER)        # round 7
heavy.build(O, street, BACK, LOOKS); levels.WALKS += heavy.WALKS        # round 8
stations.build(O, street, rail, BACK, BRIDGE, LOOKS, coast)        # round 9
faubourg.build(O, street, LOOKS, STYLES, court)                    # round 10

# every boat the routes know (runtime/geo/river_traffic.hpp, routeFleet), true places
ROUTES = [("Prison ferry", ["ferry", "island boat"], [(-460, -98), (-660, -112), (-800, -118)]), ("Harbour round", ["water taxi", "tug", "kayak", "kayak"], [(-690, -190), (-722, -40), (-725, 60), (-690, 118)]),
          ("Bathers", ["swimmer"] * 4, [(-312, -260), (-322, -340), (-318, -440)]), ("Paddlers", ["kayak"] * 3, [(-350, -290), (-365, -400), (-345, -470)]),
          ("Bay sailing", ["sailboat", "speedboat", "sailboat", "motor yacht", "sailboat", "speedboat"], [(-760, -250), (-1000, -420), (-1180, -620), (-900, -660), (-770, -450), (-760, -250)]),
          ("Round the rock", ["cruise boat"], [(-700, -170), (-860, -330), (-1200, -330), (-1340, -50), (-1250, 230), (-1000, 240)]), ("Lake Litmus", ["model yacht"] * 2, [(350, -390), (425, -390)]),
          ("Near lane", ["small container ship", "feeder", "panamax"], [(-1500, -1500), (-1500, 1500)]), ("Middle lane", ["destroyer", "cruise ship", "assault ship", "large container ship"], [(-1750, 1900), (-1750, -1900)]), ("Far lane", ["carrier", "ocean liner", "large cruise ship"], [(-2200, -2300), (-2200, 2300)])]
SHIPS = [("pampanito", -440, 20, 0), ("jeremiah-obrien", -826, 300, 0), *((m, 450 + x, 64 + y, 134) for m, x, y in (("balclutha", -1003, -39), ("ca-thayer", -997, -91), ("eureka", -1068, -27), ("hercules", -1062, 15), ("alma", -1092, 40))), ("taj-mahal-houseboat", -583, -522, 305)]
FAR = {"oakland": (6500, 1500), "emeryville": (6000, 4000), "berkeley": (6500, -1500), "burlingame": (5500, -4200), "port-cranes": (3600, -3000)}


def far_towns():
    """San Francisco's towns across the bay, at new places"""
    d = json.load(open(os.path.join(REPO, "runtime/data/cities/san-francisco/places/far-towns.json")))
    for k, p in FAR.items(): d[k]["anchor"] = dict(zip(("lat", "lon"), ll(*p)))
    return d


# far models (the map's `skyline`); with names of their own, since a name on San Francisco's list would send them to its place
SKYLINE = [dict(zip(("name", "procedural", "heightM", "bearing"), (n, m, h, b)), lat=ll(x, y)[0], lon=ll(x, y)[1]) for n, m, h, b, x, y in (
    ("Acid Eiffel", "eiffelTower", 330, 0, -2600, 1500), ("Acid Montparnasse", "montparnasse", 210, 0, 2600, -900), ("Acid Arche", "grandeArche", 110, 60, 2300, 900), ("Acid Mast", "sutroTower", 298, 0, 2000, 2400),
    ("Acid Gate Bridge", "goldenGateBridge", 227, 20, -2600, 2600), ("Acid Sacred Heart", "sacreCoeur", 83, 0, 1500, -1900), ("Acid Dome", "invalidesDome", 86, 0, 1600, 1800), ("Acid Triangle", "tourTriangle", 180, 46, 2700, 200), ("Acid First", "tourFirst", 231, 0, 2500, -2000), ("Acid Hekla", "hekla", 221, 12, 1200, 2600))]
for s in SKYLINE:
    if s["procedural"] in ("tourTriangle", "hekla"): s |= {"hx": 21, "hz": 90} if s["procedural"] == "tourTriangle" else {"hx": 28, "hz": 38}
PLACES = {
    "cemeteries": {"keepOff": [{"at": ll0(x, y), "radius": r} for x, y, r in KEEP_OFF]},
    "golf-courses": {"courses": [{"name": "Acid Links", "osm": "invented", "ring": [ll0(*p) for p in rect(*GOLF)]}]},
    "bridges": {"_about": "How a bridge over water is built, by name (runtime/geo/places/bridges.hpp): the last of the five has the build of Pont Alexandre III, the first four the plain stone one.", "overWater": "stone",
                "bridges": [{"name": "Pont Royal Acide", "kind": "iron", "arches": 1, "rise": 0.2, "shape": "segment", "parapet": "balustrade", "lamps": "candelabra", "ribs": 9, "iron": [0.42, 0.47, 0.44], "gilt": True, "pylons": {"height": 17, "width": 4.2}}]},
    "stations": {"metro": "Metro", "stations": [*({"name": n, **at(*p)} for n, p in METRO.items()), *({"name": n, "at": ll0(*p)} for n, p in stations.ENTRANCES.items()), {"name": "Acid Wharf", **at(-325, -20), "ferry": True, "to": ["Litmus Island"]}, {"name": "Litmus Island", **at(-822, -70), "ferry": True, "island": True, "to": ["Acid Wharf"]}]},
    "boat-routes": {"routes": [{"name": n, "line": [ll0(*p) for p in l], "fleet": f} for n, f, l in ROUTES]},
    "moored-ships": {"ships": [{"model": m, "stands": m, "at": ll0(x, y), "bearing": b} for m, x, y, b in SHIPS]},
    "calm-beaches": {"beaches": [{"name": n, **dict(zip(("south", "west"), ll0(x0, y0))), **dict(zip(("north", "east"), ll0(x1, y1)))} for n, x0, y0, x1, y1 in (("Neutral Beach", -350, -600, -230, -225), ("Catalyst Cove", -360, 530, -270, 700))]},
    "hand-boats": [{"name": "harbour", "frame": [*ll(-360, -30), 200, 1400], "up": 0, "boats": [{"a": ll(-345 - 9 * i, -30), "b": ll(-345 - 9 * i, -42), "w": 4, "kind": k} for i, k in enumerate(("houseboat", "motorYacht", "sailboat", "cruiser", "tourBoat", "dutch"))]}],
    "entertainers": {"hotspots": [{"name": "Pyramid Plaza", **at(-140, 44), "acts": ["mime", "juggler", "painter", "statue", "slackline", "unicycle"], "radius": 25}, {"name": "Terrace Square", **at(-140, -64), "acts": ["painter", "statue"], "radius": 20}, {"name": "Place des Habits", "at": ll0(174, 2125), "acts": ["mime", "juggler", "painter", "statue", "slackline", "unicycle"], "radius": 30}]},
    "wildlife": {"birds": [{"kind": "redMasked", **at(-140, -340), "radius": 60, "least": 1, "most": 2}, *({"kind": k, **at(530 + 34 * (i % 14), -272 - 90 * (i // 14)), "radius": 16, "least": 1, "most": 2} for i, k in enumerate(BIRDS)), *({"kind": k, **dict(zip(("lat", "lon"), ll0(x, y))), "radius": r, "least": 2, "most": 5} for k, x, y, r in (*faubourg.BIRDS, ("gullWestern", -1010, -60, 90), ("cormorantSF", -1100, 40, 50), ("gull", -300, -350, 60), ("gullWestern", -600, 330, 80), ("snowyEgret", -330, -560, 30)))],
                 "cats": [*({**dict(zip(("lat", "lon"), ll0(x, y))), "radius": 30, "least": 2, "most": 4} for x, y in ((394, -660), (251, -700), *faubourg.CATS)), {**at(-230, -350), "radius": 60, "least": 2, "most": 3}, *({**at(x, y), "radius": 30, "least": 2, "most": 4} for x, y in ((560, -495), (690, -240), (850, -440), (-140, -60), (20, -200), (330, -210)))],
                 "ponds": [{"name": "Lake Litmus", **at(*LAKE[:2]), "radius": 80, "times": 8}, *({"name": f"Step Pool {i + 1}", **at(*p[:2]), "radius": 20, "times": 6} for i, p in enumerate(POOLS))]},
    "street-lamps": {"rules": [{"name": n, "lamp": n, "streets": [s], "ring": line([(-300, -480), (100, 120)]), "pitch": 24, "stand": "walk", "paired": True, "noPoles": n == "dragon"} for n, s in (("dragon", "Lantern Street"), ("crowned mast", "Station Street"), ("boulevard mast", "North Quay"))]},
    "sky": {"heliports": [{"name": "Acid Heliport", "at": ll0(*stations.HELIPORT)}, {"name": "Beach pad", **at(-250, -480)}], "soaring": [at(330, 330, radius=300), at(-140, 60, radius=400), at(174, 2125, radius=400), at(740, -330, radius=400)], "seaPlanes": 4, "seaRoute": [at(-720, -640, height=0), at(-720, -390, height=0), at(-720, -100, height=70), at(-900, 100, height=90), at(-500, -600, height=60)]},
    "balloons": {"balloons": [{"id": "acid", "name": "Acid Balloon", "look": "net", "home": "Catalyst Park", **at(265, -222), "moored": 0.55, "top": 150, "dwell": 50, "climb": 80, "hover": 45, "descend": 80, "phase": 0}, *({"id": i, "name": n, "look": l, "home": "the Faubourg", "at": ll0(x, y), "moored": m, "top": 120, "dwell": 40, "climb": 60, "hover": 60, "descend": 60, "phase": 0.5} for i, n, l, x, y, m in faubourg.BALLOONS)]},
    "ferris-wheels": {"wheels": [{"id": "acidwheel", "name": "Acid Wheel", **at(205, -190), "heading": 180, "hub": 25.8, "rim": 18, "count": 36, "turn": 150, "cabins": "capsule", "legs": False}]},
    "viewpoints": {"viewpoints": [*({"name": n, **at(x, y), "top": t} for n, x, y, t in (("Acid Khalifa", -90, 255, 832), ("the Twin Towers", 32, 255, 454), ("the Empire of Acid", 10, 345, 445))), {"name": "the Acid Tower", **at(-60, 62), "top": 322}, {"name": "the Summit Tower", **at(330, 375), "top": 62}, {"name": "Hotel Solvent", **at(-82, 47), "top": 92}, *({"name": n, "at": ll0(x, y), **k} for n, x, y, k in heavy.LISTS["viewpoints"])]},
    "cliffs": {"cliffs": [{"name": "Corrosion Cliffs", "ring": line([(coast(y) - 4, y) for y in range(166, 500, 12)] + [(coast(y) + 8, y) for y in range(490, 160, -12)])}]},
    "holes": [{"id": f"acid-hole-{n}", "name": f"the pit: {n}", "ring": line(box(x, y, 2 * h, 2 * h)), "y": floor} for n, x, y, h, floor in HOLES] + tokyo.holes(ll0),
    "known-trees": {"trees": [{"form": f, **at(x, y)} for f, x, y in KNOWN] + [{"form": f, "at": ll0(x, y)} for f, x, y in heavy.TREES + faubourg.TREES]},
    "rocks": {"hills": [{**at(530, -495), "radius": 22}, {**at(330, 330), "radius": 60}], "banks": [{"line": line([(-335, -300), (-335, -200)]), "half": 30}]},
    "rowing-lakes": {"lakes": [{"name": "Lake Litmus", **at(*LAKE[:2]), "radius": 70, "boats": 5}]},
    "shore-gardens": {"gardens": [{"name": f"Step Pool {i + 1}", "style": s, **at(*POOLS[i][:2])} for i, s in enumerate(("japanese", "english", "woodland", "alpine"))]},
    "flower-gardens": {"gardens": [{"name": f"Bed of {f}", "flower": f, "edgeLawns": False, "ring": line(rect(-170 + 12 * (i % 2), -370 + 15 * (i // 2), -162 + 12 * (i % 2), -358 + 15 * (i // 2)))} for i, f in enumerate(FLOWERS[:4])] + [{"name": f"Bed of {f}", "flower": f if f in ("dahlia", "tulip", "iris") else "lawn", "edgeLawns": False, "ring": line(box(x, y, 11, 18))} for f, x, y in BEDS if f in ("dahlia", "tulip", "iris", "box")]},
    "metro-entrances": {"listed": [ll(*METRO["Pyramide"]), ll(*METRO["Lantern Street"]), ll0(*stations.ENTRANCES["Terminus"]), ll0(*stations.ENTRANCES["Surface Row"])], "canopies": [ll(*METRO["Lantern Street"])], "pavilions": [ll0(*stations.ENTRANCES["Surface Row"])]},
    "old-setts": {"ovals": [{"name": "Old lanes", "at": ll0(500, 1030), "wide": 40, "deep": 160}]},
    "markets": {"markets": [{"name": "Terrace Square", **at(-140, -50), "bearing": 0, "stalls": 8}, {"name": "Place des Habits", "at": ll0(186, 2139), "bearing": 0, "stalls": 10}]},
    "hand-looks": {"palettes": [{"name": "own"}], "entries": [{"name": s, "palette": "own", "style": s, "ids": ids} for s, ids in LOOKS.items()], "areas": []},
    "ad-quarters": {"quarters": [{**at(-100, 0), "radius": 400, "topics": "work drink style show"}, {**at(-100, -300), "radius": 300, "topics": "food stage bike trip"}, {"at": ll0(115, 1800), "radius": 250, "topics": "stage style show"}, {"at": ll0(174, 2150), "radius": 250, "topics": "show drink bike"}]},
    "mural-quarters": {"quarters": [{"name": "Lantern Quarter", **at(-180, -250), "radius": 150}, *({"name": "Dirty Quarter", "at": ll0(x, y), "radius": 80} for _, x, y, _ in faubourg.DIRTY[:2])]},
    "night-lights": {"places": [{"name": "Pyramid Plaza", **at(-140, 60), "radius": 45}, {"name": "Terrace Square", **at(-140, -64), "radius": 40}]},
    "locked-bikes": {"quarters": [{"name": "Lantern Quarter", "ring": line([(-260, -150), (-20, -300)])}]},
    "square-benches": {"source": "invented", "squares": [{**at(-140, 60), "type": "davioud", "pattern": "", "n": 0, "name": "Pyramid Plaza"}, {**at(-140, -64), "type": "stone", "pattern": "osm", "n": 5, "name": "Terrace Square"}]},
    "kiosks": {"spots": [{**at(x, y), "bearing": b, "news": i % 2 == 0, "mapped": False} for i, (x, y, b) in enumerate(((-90, 81, 0), (-170, 21, 0), (-30, -141, 3.14), (-90, -229, 0)))] + [{"at": ll0(x, y), "bearing": b, "news": True, "mapped": False} for x, y, b in faubourg.KIOSKS]},
    "far-towns": far_towns(),
    "map-names": {"names": [{"name": n, "kind": "district", **at(x, y), "rank": 6} for n, x, y in (("Downtown", -100, 0), ("Summit", 330, 330), ("Catalyst Park", 330, -300), ("Lantern Quarter", -180, -185), ("The Necropolis", 300, -720), ("Tokyo Corner", 1240, -540), ("Acid Links", 740, -700), ("Heavy Quarter", 700, BACK(-1300 - heavy.DY)), ("Chinatown", -60, BACK(-1100 - heavy.DY)), ("Terminus", 600, 1000), ("The Stadiums", 900, 1600), ("Far Suburb", 950, 2050), ("Faubourg", 220, 1950))]},
    "zoo-herds": {"herds": [{"name": f"acid-{s}", "species": s, "draw": i, "sizes": [1, 0.92, 0.85], "fence": 1 + i % 2, "ring": line(paddock(i))} for i, s in enumerate(PADDOCKS)] + [{"name": f"acid-free-{i}", "species": s, "draw": 20 + i, "sizes": [round(0.9 + 0.04 * k, 2) for k in range(n)], "ring": line(rect(*b))} for i, (s, n, *b) in enumerate(HERDS)]},
}


# round 13: woods, groves, street trees; last of all, so that every number given above stays
GREENERY = greenery.add(O, true, inside, PLACES, lambda la, lo: ((lo - LON) * KX, (la - LAT) * RAD), ground)


# ---------------------------------------------------------------- files
def tiles(folder):
    edge = 256
    for zoom, reach in ((12, 1500), (15, 3400)):
        n = 2 ** zoom
        tx = lambda lon: (lon + 180) / 360 * n
        ty = lambda lat: (1 - math.asinh(math.tan(math.radians(lat))) / math.pi) / 2 * n
        (n0, w0), (s0, e0) = ll(-reach, reach), ll(reach, -reach)
        for i in range(int(tx(w0)) - 2, int(tx(e0)) + 3):
            xs = [(((i + (c + .5) / edge) / n * 360 - 180) - LON) * KX for c in range(edge)]
            for j in range(int(ty(n0)) - 2, int(ty(s0)) + 3):
                ys = [(math.degrees(math.atan(math.sinh(math.pi * (1 - 2 * (j + (r + .5) / edge) / n)))) - LAT) * RAD for r in range(edge)]
                px = bytearray()
                for y in ys:
                    for x in xs:
                        v = round((ground(x, y) + 32768) * 256)
                        px += bytes((v >> 16, v >> 8 & 255, v & 255))
                os.makedirs(os.path.join(folder, str(zoom), str(i)), exist_ok=True)
                Image.frombytes("RGB", (edge, edge), bytes(px)).save(os.path.join(folder, str(zoom), str(i), f"{j}.png"))


def city_files():
    """what else has the place in it: the city, its map, its profile"""
    home = os.path.join(REPO, "runtime/data/cities", CITY)
    for path, change in (("city.json", lambda o: (o.update(lat=LAT, lon=LON), o["profile"].update(faubourg.profile()), o["profile"]["furnitureSet"].update(faubourg.FURNITURE), o["profile"]["sound"]["ocean"].update(coast=ll(COAST, 0)[1], south=ll(0, -900)[0], north=ll(0, 900)[0]))),
                         (f"maps/{CITY}.json", lambda o: o.update(centre={"lat": LAT, "lon": LON}, skyline=SKYLINE, box=heavy.BOX, detail=heavy.DETAIL)),
                         ("profile/streets.json", lambda o: o.update(shopDistricts=[{"lang": "zh", "name": n, "ring": [ll0(*p) for p in r]} for n, r in (("Lantern Quarter", [(x, R(y)) for x, y in rect(*CHINATOWN)]), ("Chinatown", [(x, y - heavy.DY) for x, y in rect(*heavy.CHINA)]))], lanternStreets=[{"street": "Dragon Street", "from": ll0(-60, -1000 - heavy.DY), "to": ll0(-60, -1195 - heavy.DY)}]))):
        o = json.load(open(os.path.join(home, path))); change(o)
        with open(os.path.join(home, path), "w") as f: f.write(json.dumps(o, ensure_ascii=False, indent=2) + "\n")


def write_places():
    places = os.path.join(REPO, "runtime/data/cities", CITY, "places"); os.makedirs(places, exist_ok=True)
    for name, data in PLACES.items():
        with open(os.path.join(places, f"{name}.json"), "w") as f: f.write(json.dumps(data, ensure_ascii=False, indent=1) + "\n")
    levels.write(os.path.dirname(places), ll0)


def main(cache):
    shutil.rmtree(cache, ignore_errors=True) if os.path.basename(cache) == CITY else None
    city_files()
    pbf = os.path.join(cache, "osm", f"{CITY}.osm.pbf"); os.makedirs(os.path.dirname(pbf), exist_ok=True)
    tiles(os.path.join(cache, "tiles")); O.write(pbf)
    fixes = os.path.join(REPO, "runtime/data/cities", CITY, "fixes"); os.makedirs(fixes, exist_ok=True)       # Paris's table of what a tag becomes in the street, and stands
    kinds = json.load(open(os.path.join(REPO, "runtime/data/cities/paris-centre/fixes/street-furniture.json")))["kinds"]
    stands = [dict(zip(("lat", "lon"), ll(x, y)), kind=k) for k, x, y in (("crepes", -150, 74), ("glaces", -120, 44), ("souvenirs", -128, 74), ("painter", -150, -54), ("painter", -146, -54), ("crepes", -30, 26), ("glaces", -268, -300), ("souvenirs", -268, -240))]
    with open(os.path.join(fixes, "street-furniture.json"), "w") as f: f.write(json.dumps({"_": "Made by tools/acid/make.py: the kinds are Paris's.", "kinds": kinds, "stands": stands}, ensure_ascii=False, indent=1) + "\n")
    for name, data in (("quays", {"_": "Made by tools/acid/make.py. low: roads on the low quays; banks: streets along the banks (Paris's list says more).", "low": "^(North Quay|South Quay|Voie |Port |Berges )", "banks": "^(North|South) Quay"}),
                       ("river-bridges", {"_": "Made by tools/acid/make.py: small buildings on the outline of a bridge with such a name go.", "names": "^(Pont|Passerelle)\\b", "pylons": []})):
        with open(os.path.join(fixes, f"{name}.json"), "w") as f: f.write(json.dumps(data, ensure_ascii=False, indent=1) + "\n")
    os.makedirs(os.path.join(fixes, "gardens"), exist_ok=True); laid_over()
    with open(os.path.join(fixes, "gardens", "plans.json"), "w") as f: f.write(json.dumps({"_": "Made by tools/acid/make.py: a plan for each way the gardens pass can lay out a parterre.", "list": PARTERRES}, ensure_ascii=False, indent=1) + "\n")
    write_places(); greenery.write(REPO, CITY, GREENERY, ll0)
    with open(pbf + ".source.json", "w") as f: json.dump({"url": "tools/acid/make.py", "fetched": "2026-12-29"}, f)
    sys.dont_write_bytecode = True; sys.path.insert(0, os.path.join(BAKERY, "runner"))
    import store as stores
    from sources import Sources
    source = f"osm-area-{CITY}"; path = os.path.join(BAKERY, "sources", source + ".json")
    if not os.path.exists(path):
        with open(path, "w") as f:
            json.dump({"name": source, "what": "An invented city in OpenStreetMap's format (tools/acid/make.py); the outlines of some fifteen real landmarks in it are OpenStreetMap's.", "maker": "cityengine; OpenStreetMap contributors",
                       "license": "ODbL-1.0", "credit": "© OpenStreetMap contributors", "url": "https://www.openstreetmap.org/copyright", "redistribute": True}, f, indent=2, ensure_ascii=False); f.write("\n")
    import unpin; unpin.unpin()
    today = datetime.date.today().isoformat(); src = Sources(stores.Store(), REPO); shot = f"{today[:7]}-{stores_hash(pbf)}"
    src.add(source, shot, [pbf], accessed=today)
    o = json.load(open(path)); o["use"] = shot
    with open(path, "w") as f: json.dump(o, f, indent=2, ensure_ascii=False); f.write("\n")
    print(f"{len(O.nodes)} nodes, {len(O.ways)} ways, {count['lot']} lots, {count['shop']} shops; {source}@{shot}")


def stores_hash(path):
    import hashlib
    return hashlib.sha256(open(path, "rb").read()).hexdigest()[:8]


if __name__ == "__main__" and LISTS: laid_over(); write_places()
elif __name__ == "__main__":
    main(os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(REPO, "cache", CITY))
