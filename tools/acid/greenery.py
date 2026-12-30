"""Rounds 13 and 14: forests, groves, street trees, rows and clumps of AcidCity1. Used by make.py. True places, metres.

Two ways of planting (runtime/data/cities/acidcity1/CHECKLIST.md, round 14):
- by ZONE, as San Francisco is: ZONES below goes into data/zones/<city>.json, and the bake plants every wood, park, lawn and (where a zone has a `street` rule) street by itself.
  A zone sees areas and ways alone, never the lists of the game: where animals, tombs, fountains or garden pieces stand, its density is 0.
- by HAND, in data/trees/<city>.json, what no zone can say: a grove of each form, rows and avenues, an orchard, trees between things in a list, street trees of one kind a street.
The game thickens a park tree with small ones round it when others stand within 14 m; street trees by hand are kept further apart than that.
"""
import json, math, os, random
from PIL import Image, ImageDraw

WOOD_STEP, WOOD_KEEP = 10.4, 0.96       # metres between trunks of a wood planted by hand, and how many are kept
CLUMP_STEP, CLUMP_FROM = 11, 0.56       # clumps in parks: a tree where the noise is over this
STREET_STEP, STREET_APART, KERB = 16.5, 14.05, 1.4     # along a side; from every other street tree; from the carriageway's edge
HILL = (-150, 1010, 28, 120)             # Mount Tannin: x, y, height, sigma
SIZES = {"plane": (13, 18), "evergreen": (8, 12), "laurel": (7, 11), "ficus": (8, 12), "myrtle": (7, 10), "olive": (5, 8), "bottlebrush": (4, 6), "plum": (5, 8), "blossom": (5, 8), "pear": (6, 9), "flowering": (6, 10),
         "deciduous": (12, 18), "columnar": (14, 20), "weeping": (8, 12), "eucalyptus": (18, 30), "pine": (14, 22), "cypress": (13, 22), "canary": (9, 14), "fan": (13, 20), "queen": (9, 13), "spiky": (4, 7), "windmill": (4, 8),
         "oak": (10, 15), "treefern": (3, 5), "ficusGiant": (12, 16)}
REDWOOD = {"cypress": (22, 32)}
STREET_FORMS = "plane deciduous ficus plane evergreen blossom deciduous laurel columnar plane pear flowering myrtle deciduous plum fan oak olive canary bottlebrush weeping queen eucalyptus windmill".split()
# name, outline, the tags of the wood, its mix, own sizes
WOODS = [
    ("Mount Tannin Wood", [(-292, 742), (-120, 730), (100, 730), (100, 1285), (-292, 1285)], dict(natural="wood", leaf_type="needleleaved"), {"cypress": 5, "eucalyptus": 2, "pine": 2, "oak": 2, "laurel": 1}, REDWOOD),
    ("Bois de Benzène", [(125, 484), (660, 484), (660, 566), (862, 566), (862, 604), (975, 604), (975, 868), (125, 868)], dict(natural="wood", leaf_type="broadleaved", leaf_cycle="deciduous"), {"oak": 5, "deciduous": 5, "plane": 2, "pine": 2, "weeping": 1}, {}),
    ("Precipice Wood", [(514, 192), (676, 192), (676, 480), (514, 480)], dict(landuse="forest", leaf_type="mixed"), {"pine": 3, "oak": 3, "deciduous": 2}, {}),
    ("Fort Wood", [(-250, -1350), (48, -1350), (48, -1570), (-60, -1640), (-215, -1655)], dict(landuse="forest", leaf_type="mixed"), {"eucalyptus": 3, "cypress": 3, "pine": 3}, {}),
    ("Battery Wood", [(-222, -1765), (48, -1735), (48, -2022), (-222, -2022)], dict(natural="wood", leaf_type="mixed"), {"cypress": 4, "pine": 3, "eucalyptus": 1}, {}),
    ("Forêt de Fontacide", [(552, -1735), (1275, -1735), (1275, -2030), (552, -2030)], dict(landuse="forest", leaf_type="mixed"), {"oak": 5, "pine": 4, "deciduous": 2, "columnar": 1}, {}),
    ("Fir Slope", [(262, -936), (492, -936), (492, -1078), (262, -1078)], dict(natural="wood", leaf_type="needleleaved"), {"pine": 3, "cypress": 2}, REDWOOD),
    ("Links Wood", [(510, -936), (1048, -936), (1048, -1078), (510, -1078)], dict(natural="wood", leaf_type="mixed"), {"pine": 2, "eucalyptus": 2, "oak": 3, "deciduous": 2}, {}),
]
ROWED = {"Fort Wood": 0.12}             # planted in lines, as the Army did in the Presidio: how far a trunk strays from its line, of the step
HAND_WOODS = ("Fort Wood",)              # by hand for its lines: a zone cannot plant in lines
GLADES = [(610, 700, 46, 30), (330, 610, 34, 24), (-155, 1035, 22, 18), (900, -1890, 45, 32), (-90, -1880, 26, 22)]      # x, y, rx, ry: meadows, the first one a hole in the wood's own outline
ARBORETUM = (-214, -1050, 50, 48, 5)    # x, y of the south-west corner, a grove's width and depth, groves in a row: one grove of each form
ORCHARD = (560, -1206, 700, -1104)
PATH = dict(bicycle="yes")
RIDES = [   # name, kind, points, tags. "+": that end is carried to the nearest street
    ("Tannin Ridge Road", "unclassified", ["+", (112, 1000), (50, 965), (25, 880), (-30, 815), (-95, 830), (-130, 900), (-165, 935), (-200, 1000), (-205, 1060), (-180, 1110), (-225, 1080), (-250, 990), (-245, 890), (-200, 810), (-170, 750), (-168, 690), "+"], dict(width=6, surface="asphalt")),
    ("Redwood Trail", "path", ["+", (112, 1180), (40, 1165), (-30, 1120), (-70, 1060), (-128, 1025), (-125, 960), (-130, 900), "+"], dict(width=2.5, surface="dirt", **PATH)),
    ("Fern Trail", "track", ["+", (-180, 1110), (-120, 1165), (-150, 1230), (-60, 1245), (30, 1220), (112, 1240), "+"], dict(width=3, surface="gravel", **PATH)),
    ("Allée du Phénol", "cycleway", ["+", (200, 880), (420, 700), (640, 520), (668, 497)], dict(width=5, surface="asphalt")),
    ("Allée du Toluène", "cycleway", ["+", (800, 880), (610, 745), (420, 700), (250, 600), (150, 545), (150, 690), (136, 880), "+"], dict(width=5, surface="asphalt")),
    ("Route des Lacs", "track", ["+", (400, 430), (408, 500), (440, 580), (420, 700), (400, 790), (430, 880), "+"], dict(width=4, surface="gravel", **PATH)),
    ("Sentier de l'Ozone", "path", ["+", (640, 520), (720, 600), (700, 690), (740, 780), (850, 790), (930, 740), (930, 640), (800, 620), (720, 600)], dict(width=2.5, surface="dirt", **PATH)),
    ("Precipice Trail", "path", ["+", (500, 200), (560, 230), (620, 300), (570, 360), (630, 430), (668, 497), (640, 520), "+"], dict(width=3, surface="gravel", **PATH)),
    ("Eucalyptus Walk", "cycleway", ["+", (60, -1400), (-40, -1420), (-120, -1480), (-180, -1560), (-120, -1610), (-60, -1585), (30, -1535), (60, -1530), "+"], dict(width=4, surface="asphalt")),
    ("Battery Trail", "path", ["+", (60, -1800), (-30, -1800), (-130, -1830), (-170, -1920), (-90, -1980), (0, -1930), (60, -1940), "+"], dict(width=3, surface="dirt", **PATH)),
    ("Route du Carrefour", "cycleway", ["+", (560, -2040), (700, -1930), (900, -1840), (1100, -1790), (1270, -1722), "+"], dict(width=4, surface="asphalt")),
    ("Sentier des Pins", "path", ["+", (700, -1722), (720, -1800), (700, -1930), (860, -1980), (1020, -1970), (1120, -1900), (1100, -1790), "+"], dict(width=2.5, surface="dirt", **PATH)),
    ("Fir Lane", "track", ["+", (253, -1000), (330, -985), (410, -1030), (500, -1005), "+"], dict(width=3.5, surface="gravel", **PATH)),
    ("Links Wood Lane", "cycleway", ["+", (500, -1005), (620, -1040), (760, -985), (900, -1040), (1060, -1000), "+"], dict(width=4, surface="asphalt")),
]
AVENUES = {"Allée du Phénol": ("plane", 9), "Allée du Toluène": ("deciduous", 9), "Route du Carrefour": ("columnar", 8), "Links Wood Lane": ("blossom", 8)}     # rows along both sides: the form, metres apart
NO_STREET_TREES = [(-130, -98, 70, -94), (1000, -900, 1500, -180), (425, 885, 775, 1195)]     # beside the Voie Acide in its cut; Tokyo's alleys; the test lanes
NO_CLUMPS = [(700, -420, 960, -200)]     # the row of fountains
FOOT = ("footway", "path", "steps", "track", "cycleway", "bridleway", "pedestrian")
WIDTH = {"motorway": 9, "primary": 11, "secondary": 11, "tertiary": 9, "residential": 8, "unclassified": 7, "service": 5, "living_street": 5}


CATALYST, FERMENT, LINKS = (132, -545, 490, -212), (505, -572, 985, -212), (512, -922, 982, -588)
STREET_RULES = [   # where the streets are planted by a zone and not by hand: ref, box, the rule, its mix
    ("plant-east-streets", (905, 90, 1565, 1250), dict(spacing=12, jitter=2, minWalk=2, minWidth=7), {"pear": 3, "plum": 2, "deciduous": 3, "columnar": 2, "evergreen": 1}),
    ("plant-south-streets", (1150, -2110, 1570, -1240), dict(spacing=15, jitter=4, minWalk=2, minWidth=6), {"fan": 3, "queen": 2, "bottlebrush": 2, "myrtle": 1}),
]
NO_STREETS = [("plant-tokyo-alleys", (1000, -900, 1500, -180)), ("plant-test-lanes", (425, 885, 775, 1195))]       # `street: false`


def mix(density, clump, forms, sizes={}, **more): return {"density": density, "clump": clump, "species": [{"form": f, "weight": w, "h": list(sizes.get(f) or SIZES[f])} for f, w in forms.items()], **more}
def bare(): return {"density": 0, "clump": 0, "species": []}
def bushes(density, shrubs, flowers=""): return {"density": density, "shrubs": shrubs.split(), "flowers": flowers.split()}
BARE = lambda: dict(wood=bare(), park=bare(), lawn=bare())
LOW = {f: (3.5, 7) for f in ("pine", "flowering", "blossom", "cypress", "laurel")}


def zones():
    """ref, priority, outline, what grows there. The highest zone that says anything about a key (wood, park, lawn, street, shrubs) answers for it"""
    box = lambda x0, y0, x1, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]; wood = {n: r for n, r, *_ in WOODS}
    meadow = lambda forms, d=0.0008: mix(d, 0.6, forms)
    out = [
        ("plant-acid-city", 1, box(-2000, -2300, 2200, 2500), dict(     # the ordinary city; its street trees are in the list by hand
            wood=mix(0.0072, 0.4, {"oak": 4, "pine": 3, "deciduous": 3, "laurel": 1}), park=mix(0.0026, 0.5, {"oak": 3, "deciduous": 2, "plane": 2, "laurel": 2, "blossom": 2, "pine": 1, "myrtle": 1}),
            lawn=mix(0.0006, 0.5, {"oak": 3, "plane": 2, "blossom": 2}), street="register", shrubs=bushes(1, "bush_green bush_flowering rhododendron hazel hydrangea nz_flax", "tulip daisy wildflower agapanthus"))),
        ("plant-tannin-redwoods", 100, wood["Mount Tannin Wood"], dict(
            wood=mix(0.0078, 0.1, {"cypress": 6, "eucalyptus": 1, "pine": 2, "oak": 2, "laurel": 1, "treefern": 1}, REDWOOD, trailside=True), park=mix(0.0078, 0.3, {"cypress": 3, "laurel": 1}, REDWOOD), lawn=meadow({"oak": 1}),
            shrubs=bushes(1.8, "fern fern fern bracken rhododendron azalea hazel monkeyflower", "clover buttercup"))),
        ("plant-benzene", 100, wood["Bois de Benzène"], dict(
            wood=mix(0.0078, 0.5, {"oak": 5, "deciduous": 5, "plane": 2, "pine": 2, "weeping": 1}), park=mix(0.004, 0.5, {"oak": 1, "deciduous": 1}), lawn=meadow({"oak": 2, "weeping": 1}),
            shrubs=bushes(1.4, "hazel hawthorn elder dogwood bramble nettle bracken fern cow_parsley", "wildflower buttercup cow_parsley dandelion"))),
        ("plant-benzene-scrub", 150, box(290, 580, 370, 640), dict(lawn=mix(0.0015, 0.7, {"olive": 1, "weeping": 1}), shrubs=bushes(4, "bramble hawthorn willow_scrub elder thistle"))),
        ("plant-precipice", 100, wood["Precipice Wood"], dict(
            wood=mix(0.0078, 0.15, {"pine": 3, "oak": 3, "deciduous": 2}), park=mix(0.004, 0.4, {"pine": 1}), lawn=meadow({"pine": 1}), shrubs=bushes(1.5, "heather heather juniper_scrub mugo_pine rockrose dry_grass"))),
        ("plant-fort", 100, wood["Fort Wood"], dict(**BARE(), shrubs=bushes(1.5, "coyote_brush ceanothus toyon sagebrush artemisia buckwheat", "lupine poppy"))),     # (its trees in lines, by hand)
        ("plant-battery", 100, wood["Battery Wood"], dict(
            wood=mix(0.0078, 0.3, {"cypress": 4, "pine": 3, "eucalyptus": 1}), park=mix(0.004, 0.5, {"cypress": 1}), lawn=meadow({"cypress": 1}, 0.0005), shrubs=bushes(1.5, "lupine buckwheat deer_grass dry_grass coyote_brush westringia", "ice_plant poppy"))),
        ("plant-fontacide", 100, wood["Forêt de Fontacide"], dict(
            wood=mix(0.0078, 0.15, {"oak": 5, "pine": 4, "deciduous": 2, "columnar": 1}), park=mix(0.005, 0.4, {"oak": 1, "pine": 1}), lawn=meadow({"oak": 1}), shrubs=bushes(1.5, "bracken bracken heather hazel fern goldenrod mullein", "wildflower goldenrod"))),
        ("plant-fir-slope", 100, wood["Fir Slope"], dict(
            wood=mix(0.0078, 0.2, {"pine": 3, "cypress": 2}, REDWOOD, trailside=True), park=mix(0.005, 0.2, {"pine": 1}), lawn=bare(), shrubs=bushes(1.6, "fern bracken mugo_pine juniper_scrub"))),
        ("plant-links-wood", 100, wood["Links Wood"], dict(
            wood=mix(0.0078, 0.45, {"pine": 2, "eucalyptus": 2, "oak": 3, "deciduous": 2}), park=mix(0.004, 0.4, {"oak": 1}), lawn=meadow({"oak": 1}), shrubs=bushes(1.4, "hawthorn bramble hazel prairie_grass meadow_tussock"))),
        ("plant-bridle-wood", 100, box(436, 1330, 1474, 1466), dict(wood=mix(0.0078, 0.3, {"oak": 3, "deciduous": 3, "ficusGiant": 1, "evergreen": 2, "ficus": 1}))),
        ("plant-catalyst", 100, box(*CATALYST), dict(       # `mapped`: a tree OpenStreetMap gives without a kind takes one of the park's
            wood=mix(0.0078, 0.1, {"pine": 5, "oak": 1}), park=mix(0.0026, 0.55, {"oak": 3, "plane": 2, "deciduous": 2, "myrtle": 1, "flowering": 1, "canary": 1, "weeping": 1, "spiky": 1}), lawn=mix(0.0008, 0.5, {"oak": 1, "canary": 1}), mapped=True,
            shrubs=bushes(1.4, "bush_flowering rhododendron azalea hydrangea fuchsia ceanothus lavender rosemary", "tulip daisy poppy agapanthus calla_lily"))),
        ("plant-catalyst-zoo", 150, box(132, -520, 310, -405), dict(wood=bare(), park=bare(), lawn=bare())),
        ("plant-catalyst-parterre", 150, box(176, -330, 240, -262), dict(park=bare(), lawn=bare())),
        ("plant-ferment", 100, box(*FERMENT), dict(**BARE(), shrubs=bushes(1, "bush_green oleander lantana bougainvillea", "dahlia sunflower"))),      # (garden pieces in rows: trees between them by hand)
        ("plant-fox-wood", 150, box(880, -570, 978, -538), dict(wood=mix(0.02, 0.2, {"oak": 1, "deciduous": 1}), lawn=mix(0.001, 0.5, {"olive": 1}), shrubs=bushes(3, "coyote_brush sagebrush toyon monkeyflower"))),
        ("plant-links", 100, box(*LINKS), dict(wood=mix(0.0078, 0.2, {"pine": 2, "cypress": 2, "eucalyptus": 1}), park=mix(0.0009, 0.7, {"cypress": 2, "pine": 2, "oak": 1}), lawn=bare(), shrubs=bushes(0.6, "dry_grass prairie_grass deer_grass"))),
        ("plant-cemeteries", 100, box(50, -925, 490, -600), dict(**BARE(), shrubs=bushes(0.7, "hydrangea lavender rosemary juniper_scrub", "calla_lily daisy"))),
        ("plant-scooter", 100, box(334, 2184, 425, 2286), dict(        # small and "heavily wooded": over a hectare's limit of density a small park may go higher
            park=mix(0.015, 0.2, {"pine": 3, "flowering": 3, "blossom": 2, "cypress": 1, "laurel": 2, "windmill": 1}, LOW, trailside=True), lawn=mix(0.003, 0.3, {"blossom": 1}, LOW),
            shrubs=bushes(2.5, "niwaki karikomi bamboo tamazukuri_juniper red_japanese_maple weeping_cherry black_pine_grand mondo_grass azalea", "japanese_iris tulip"))),
        ("plant-betes", 100, box(20, 2180, 222, 2290), dict(wood=bare())),       # (animals stand here: trees between them by hand)
        ("plant-orchard", 100, box(550, -1215, 710, -1095), dict(**BARE(), shrubs=bushes(3, "meadow_full meadow_grass meadow_short clover", "poppy sunflower dahlia wildflower dandelion daisy"))),
        ("plant-arboretum", 100, box(ARBORETUM[0] - 8, ARBORETUM[1] - 6, 44, -790), BARE()),
    ]
    gx, gy, gw, gd, row = ARBORETUM
    for k, (name, names, flowers) in enumerate((      # one garden of bushes under each row of groves
            ("desert", "agave aloe aeonium yucca saguaro barrel_cactus golden_barrel prickly_pear san_pedro", "echeveria ice_plant"), ("coast", "echium leucadendron westringia rockrose artemisia sagebrush buckwheat ceanothus lupine", "lupine poppy"),
            ("tropical", "strelitzia nz_flax bougainvillea fuchsia lantana oleander agapanthus calla_lily", "agapanthus calla_lily"), ("water", "reeds cattail willow_scrub bamboo deer_grass meadow_tussock", "japanese_iris"),
            ("sages", "mexican_sage lions_tail lavender rosemary thistle mullein goldenrod prairie_grass", "goldenrod dahlia"))):
        out.append((f"plant-arboretum-{name}", 150, box(gx - 6, gy + k * gd, gx + gw * row + 6, gy + (k + 1) * gd), dict(shrubs=bushes(2.5, names, flowers))))
    for ref, b, rule, forms in STREET_RULES: out.append((ref, 110, box(*b), dict(street={**rule, "species": mix(0, 0, forms)["species"]})))
    for ref, b in NO_STREETS: out.append((ref, 110, box(*b), dict(street=False)))
    return out


def hill(x, y, ramp):
    if not (-300 < x < 105 and 720 < y < 1300): return 0
    return HILL[2] * math.exp(-((x - HILL[0]) ** 2 + (y - HILL[1]) ** 2) / 2 / HILL[3] ** 2) * ramp(x, -300, -250) * (1 - ramp(x, 50, 105)) * ramp(y, 720, 780) * (1 - ramp(y, 1230, 1300))


def length(pts): return sum(math.dist(a, b) for a, b in zip(pts, pts[1:]))


def along(pts, step, first):
    """places every `step` metres: x, y and the direction there"""
    at, run = first, 0
    for a, b in zip(pts, pts[1:]):
        s = math.dist(a, b)
        while s and at < run + s: t = (at - run) / s; yield a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, (b[0] - a[0]) / s, (b[1] - a[1]) / s; at += step
        run += s


class Mask:
    """what is taken, half a metre a point"""
    X, Y, K = -480, 2420, 2
    def __init__(self): self.im = Image.new("1", (2060 * self.K, 4560 * self.K)); self.d = ImageDraw.Draw(self.im); self.px = self.im.load()
    def p(self, q): return ((q[0] - self.X) * self.K, (self.Y - q[1]) * self.K)
    def fill(self, pts): self.d.polygon([self.p(q) for q in pts], fill=1)
    def disc(self, q, r): x, y = self.p(q); r *= self.K; self.d.ellipse((x - r, y - r, x + r, y + r), fill=1)
    def line(self, pts, r):
        if r <= 0: return
        self.d.line([self.p(q) for q in pts], fill=1, width=round(2 * r * self.K))
        for q in pts: self.disc(q, r)
    def taken(self, x, y):
        x, y = self.p((x, y)); return not (0 <= x < self.im.width and 0 <= y < self.im.height) or bool(self.px[int(x), int(y)])


def points_in(o, unproject):
    """every place that a list names, whatever its form"""
    if isinstance(o, dict):
        if isinstance(o.get("lat"), (int, float)) and isinstance(o.get("lon"), (int, float)): yield unproject(o["lat"], o["lon"])
        for k, v in o.items():
            if k not in ("ring", "line", "trees"): yield from points_in(v, unproject)
    elif isinstance(o, (list, tuple)):
        if len(o) == 2 and all(isinstance(v, float) for v in o) and abs(o[0] - 45) < 0.1: yield unproject(*o)
        else:
            for v in o: yield from points_in(v, unproject)


def noise(x, y, size=38):
    h = lambda i, j: random.Random(i * 7919 + j * 104729).random()
    x, y = x / size, y / size; i, j = math.floor(x), math.floor(y); s, t = (v * v * (3 - 2 * v) for v in (x - i, y - j))
    return (h(i, j) * (1 - s) + h(i + 1, j) * s) * (1 - t) + (h(i, j + 1) * (1 - s) + h(i + 1, j + 1) * s) * t


def add(O, true, inside, places, unproject, ground):
    """woods and their paths into O; returns the trees (form, x, y, height, what for)"""
    O.noded()                           # (so that the numbers given so far stay)
    rnd = random.Random(13); w0 = set(O.ways); T = lambda pts: true(*pts)
    surface = lambda t: t.get("highway") and "area" not in t and t.get("tunnel", "no") == "no" and t.get("bridge", "no") == "no" and t.get("layer", "0") == "0"
    wide = lambda t: float(t.get("width") or max(WIDTH.get(t["highway"], 3), 3.7 * float(t.get("lanes") or 0) + 3))
    streets = [(p, t) for p, t in O.ways.values() if surface(t) and t["highway"] not in ("motorway", "motorway_link", "steps", "busway")]
    def join(q, lines):
        best = None
        for p in lines:
            for a, b in zip(p, p[1:]):
                dx, dy = b[0] - a[0], b[1] - a[1]; t = min(1, max(0, ((q[0] - a[0]) * dx + (q[1] - a[1]) * dy) / (dx * dx + dy * dy or 1))); c = (a[0] + t * dx, a[1] + t * dy); d = math.dist(q, c)
                if best is None or d < best[0]: best = (d, c, p, b)
        d, c, p, b = best; c = (round(c[0], 2), round(c[1], 2))
        if d > 45: print(f"greenery: an end at {q} is {d:.0f} m from any street")
        if c not in p: O.at(*c); p.insert(p.index(b), c)
        return c
    mine = []
    for name, kind, pts, tags in RIDES:
        lines = [p for p, _ in streets] + [p for _, p, _ in mine]
        a, b = pts[0] == "+", pts[-1] == "+"; pts = [q for q in pts if q != "+"]
        if a: pts[0] = join(pts[0], lines)
        if b: pts[-1] = join(pts[-1], lines)
        i = O.way(T(pts), {"highway": kind, "name": name, **tags}); mine.append((name, O.ways[i][0], O.ways[i][1]))
    gx, gy, gw, gd, row = ARBORETUM; forms = list(SIZES); rows = -(-len(forms) // row); gx1, gy1 = gx + gw * row, gy + gd * rows
    def walk(name, pts, ends=(False, False)):
        lines = [p for p, _ in streets] + [p for _, p, _ in mine]
        if ends[1]: pts = [*pts[:-1], join(pts[-1], lines)]
        i = O.way(T(pts), {"highway": "cycleway", "name": name, "width": "3.5", "surface": "fine_gravel", "foot": "yes"}); mine.append((name, O.ways[i][0], O.ways[i][1]))
    for k in range(0, rows + 1): walk("Arboretum Walk", [(gx - 3, gy + k * gd), (gx1 + 3, gy + k * gd)])
    for x in (gx - 3, gx1 + 3): walk("Arboretum Walk", [(x, gy), (x, gy1)])
    walk("Arboretum Gate", [(gx1 + 3, gy1), (44, -777)], (False, True))
    lawn = lambda ring, **t: O.ring(T(ring), **t)
    for name, ring, tags, _, _ in WOODS:        # the park gives a wood its bushes (the game plants them in parks alone), the wood its ground
        lawn(ring, leisure="nature_reserve" if name == "Mount Tannin Wood" else "park", name=name)
        cx, cy = sum(x for x, _ in ring) / len(ring), sum(y for _, y in ring) / len(ring); inner = [(x + (4 if x < cx else -4), y + (4 if y < cy else -4)) for x, y in ring]
        hole = GLADES[0]
        if name == "Bois de Benzène":
            o = O.ring(T(inner)); i = O.ring(T(glade(*hole))); O.rels.append(([(o, "outer"), (i, "inner")], {"type": "multipolygon", **tags}))
        else: lawn(inner, **tags)
    for k, g in enumerate(GLADES): lawn(glade(*g), **(dict(natural="scrub") if k == 1 else dict(landuse="meadow")))
    lawn([(gx - 6, gy - 4), (gx1 + 6, gy - 4), (gx1 + 6, gy1 + 4), (gx - 6, gy1 + 4)], leisure="park", name="Acid Arboretum")
    x0, y0, x1, y1 = ORCHARD; lawn([(x0 - 5, y0 - 5), (x1 + 5, y0 - 5), (x1 + 5, y1 + 5), (x0 - 5, y1 + 5)], leisure="garden", name="Orchard of Esters")

    # ---- what is taken
    green = lambda t: t.get("leisure") in ("park", "nature_reserve", "garden") or t.get("natural") in ("wood", "scrub") or t.get("landuse") in ("forest", "meadow", "grass")
    inner = {m for ms, t in O.rels for m, _ in ms if green(t)}
    thick, kerb = Mask(), Mask(); ends = {}
    for i, (p, t) in O.ways.items():
        closed = len(p) > 3 and p[0] == p[-1]
        if closed and "highway" not in t or t.get("area") == "yes" or t.get("place") == "square":
            if green(t) or i in inner or t.get("natural") == "coastline": continue
            if t.get("landuse") in ("residential", "commercial", "retail", "cemetery") or t.get("boundary") or t.get("place") in ("island", "neighbourhood"):
                if t.get("landuse") == "cemetery": thick.fill(p)
                continue
            house = "building" in t or not t
            for m, r in ((thick, 7 if house else 2.5), (kerb, 2.1 if house else 0.3)): m.fill(p); m.line(p, r)
        elif "highway" in t:
            if t.get("tunnel", "no") != "no" and length(p) > 130: continue      # (a short one may be an open cut)
            foot = t["highway"] in FOOT; w = wide(t) / 2; up = 5 if t.get("bridge", "no") != "no" else 0
            thick.line(p, w + up + (1.4 if foot else 3)); kerb.line(p, w + up + 0.6)
            if not foot:
                for q in p[1:-1]: ends[q] = ends.get(q, 0) + 2
                for q in (p[0], p[-1]): ends[q] = ends.get(q, 0) + 1
        elif "railway" in t and t.get("tunnel", "no") == "no": thick.line(p, 5); kerb.line(p, 3.2)
        elif "barrier" in t or "waterway" in t or t.get("natural") in ("coastline", "cliff"): thick.line(p, 2.5); kerb.line(p, 1.2)
    for q, n in ends.items():
        if n > 2: kerb.disc(q, 11)
    for q, t in O.ntags.items():
        if t and not ("railway" in t and t["railway"] == "level_crossing"): thick.disc(q, 5); kerb.disc(q, 3)
    for q in points_in(places, unproject): thick.disc(q, 6); kerb.disc(q, 3.5)
    for g in GLADES: thick.fill(glade(*g))
    # ---- trees
    out, grid = [], {}
    def put(form, x, y, what, apart=3.2, size=None):
        c = lambda v: math.floor(v / 15)
        for i in range(c(x) - 1, c(x) + 2):
            for j in range(c(y) - 1, c(y) + 2):
                if any(math.dist((x, y), (a, b)) < apart and (what != "street" or w == what or math.dist((x, y), (a, b)) < 5) for a, b, w in grid.get((i, j), ())): return
        if ground(x, y) < 0.6: return      # (the beach's foot, the sea)
        lo, hi = size or SIZES[form]; out.append((form, x, y, round(rnd.uniform(lo, hi), 1), what)); grid.setdefault((c(x), c(y)), []).append((x, y, what))
    def scatter(ring, step, stray, choose, what, sizes={}):
        x0, x1, y0, y1 = min(x for x, _ in ring), max(x for x, _ in ring), min(y for _, y in ring), max(y for _, y in ring)
        for j in range(int((y1 - y0) / step) + 1):
            for i in range(int((x1 - x0) / step) + 1):
                x, y = x0 + (i + .5 + rnd.uniform(-stray, stray)) * step, y0 + (j + .5 + rnd.uniform(-stray, stray)) * step
                if inside((x, y), ring) and not thick.taken(x, y) and (f := choose(x, y)): put(f, x, y, what, size=sizes.get(f))
    for name, p, t in mine:             # avenues first
        if name in AVENUES:
            form, step = AVENUES[name]; off = float(t["width"]) / 2 + 2
            for x, y, dx, dy in along(p, step, step / 2):
                for s in (-1, 1):
                    if not kerb.taken(x - dy * off * s, y + dx * off * s): put(form, x - dy * off * s, y + dx * off * s, "avenue", 5)
    for name, ring, _, mix, sizes in WOODS:
        if name not in HAND_WOODS: continue
        def choose(x, y, forms=list(mix), weights=list(mix.values())):      # (stands of one kind, mixed at their edges)
            if rnd.random() > WOOD_KEEP: return None
            k = [w * (0.25 + 3 * noise(x + 991 * i, y - 577 * i, 70) ** 2) for i, w in enumerate(weights)]; return rnd.choices(forms, k)[0]
        scatter(ring, WOOD_STEP, ROWED.get(name, 0.38), choose, name, sizes)
    for k, f in enumerate(forms):
        x, y = gx + gw * (k % row), gy + gd * (k // row); small = SIZES[f][1] <= 8
        scatter([(x + 2, y), (x + gw - 2, y), (x + gw - 2, y + gd), (x + 2, y + gd)], 6 if small else 8, 0.25, lambda *_: f, "arboretum")
    fruit = ("plum", "blossom", "pear", "olive")
    scatter([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], 7, 0.04, lambda x, y: fruit[int((x - x0) / 35.01)], "orchard")
    boxed = lambda x, y, l: any(a < x < c and b < y < d for a, b, c, d in l)
    town = "oak deciduous plane pine cypress blossom laurel".split()
    for (x0, y0, x1, y1), wood in ((FERMENT, False), ((30, 2190, 214, 2280), True)):     # between things that only the game's lists know
        scatter([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], WOOD_STEP if wood else CLUMP_STEP, 0.38, lambda x, y: None if boxed(x, y, [*NO_CLUMPS, (880, -570, 978, -538)]) or not wood and noise(x, y) < CLUMP_FROM else rnd.choice(("oak", "pine", "deciduous") if wood else (town[int(noise(x, y, 90) * 6.99)], "oak")), "between things")
    names = {}
    for p, t in streets:
        if t["highway"] not in ("residential", "tertiary", "secondary", "primary", "unclassified", "living_street") or wide(t) < 5.5 or t.get("name") == "Tannin Ridge Road": continue
        form = STREET_FORMS[names.setdefault(t.get("name") or id(p), len(names)) % len(STREET_FORMS)]; off = wide(t) / 2 + KERB
        step = max(STREET_STEP, 2.02 * math.sqrt(max(0, STREET_APART ** 2 - 4 * off * off)))      # (a narrow street: the two sides by turns, further apart)
        for s in (-1, 1):
            for x, y, dx, dy in along(p, step / 6, 8 if s < 0 else 8 + step / 2):        # (the first free place after the last tree)
                a, b = x - dy * off * s, y + dx * off * s
                if not boxed(a, b, NO_STREET_TREES + [r[1] for r in STREET_RULES]) and not kerb.taken(a, b): put(form, a, b, "street", STREET_APART)
    n = {}
    for *_, w in out: n[w] = n.get(w, 0) + 1
    print(f"greenery: {len(out)} trees:", ", ".join(f"{k} {v}" for k, v in n.items())); return out


def glade(x, y, rx, ry): return [(x + rx * math.cos(i / 9 * math.pi), y + ry * math.sin(i / 9 * math.pi)) for i in range(18)]


def write(repo, city, trees, ll0):
    path = os.path.join(repo, "data", "trees", f"{city}.json")
    rows = ",\n".join(json.dumps({"at": [round(v, 6) for v in ll0(x, y)], "form": f, "h": h}, separators=(",", ":")) for f, x, y, h, _ in trees)
    with open(path, "w") as f: f.write('{"_note": "Made by tools/acid/make.py (greenery.py): the woods, groves, avenues and street trees of the invented city.",\n"trees": [\n' + rows + "\n]}\n")
    write_zones(repo, city, ll0)


def write_zones(repo, city, ll0):
    path = os.path.join(repo, "data", "zones", f"{city}.json"); o = json.load(open(path))       # (this map alone reads it)
    o["zones"] = [z for z in o["zones"] if not z["ref"].startswith("plant-")] + [{"ref": r, "name": r[6:].replace("-", " ").capitalize(), "priority": p, "props": {"plant": plant}, "ring": [[round(v, 6) for v in ll0(*q)] for q in ring]} for r, p, ring, plant in zones()]
    with open(path, "w") as f: f.write(json.dumps(o, ensure_ascii=False, indent=1) + "\n")
