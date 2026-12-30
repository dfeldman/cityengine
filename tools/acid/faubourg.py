"""Round 10: a Paris faubourg north of the stations (true places, x 0..430, y 1315..2300, flat at 5 to 7 m): Haussmann blocks, courts behind arches, one house of each style,
every kind of parisCivic, a dirty quarter for posters, graffiti and murals, a square and a wood. make.py calls build() for OpenStreetMap, models() for the laid-over landmarks,
LISTS for places/ and litter() for the dirt. What is said for the whole city (people, traffic, sky, posters) stands in PROFILE and goes into city.json."""
import json, math, os
HERE = os.path.dirname(os.path.realpath(__file__)); REPO = os.path.join(HERE, "../..")
OWN = 2_100_000_101                     # our own numbers (stations.py has those from 2_100_000_001)
X, Y = (20, 115, 225, 330, 430), (1740, 1850, 1960, 2070, 2180, 2290)
NX = ("Rue des Lilas-Acides", "Boulevard Haussacide", "Rue du Soufre", "Rue de l'Iode", None)
NY = ("Rue de l'Alambic", "Rue du Tartre", "Rue des Cours", "Rue des Affiches", "Rue des Bêtes", "Rue de la Fin")
HALF = {115: 17, 430: 9}                # from the middle of a street to the fronts; the others 8.5
half = lambda v: HALF.get(v, 8.5)
rect = lambda x0, y0, x1, y1: [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
TRADES = [("shop", "bakery", "Boulangerie du Levain"), ("amenity", "cafe", "Café de l'Éprouvette"), ("shop", "newsagent", "Maison de la Presse"), ("amenity", "pharmacy", "Pharmacie du Faubourg"), ("shop", "florist", "Fleurs d'Oxalis"),
          ("amenity", "restaurant", "Brasserie du Citron"), ("shop", "cheese", "Fromagerie Lactique"), ("shop", "tobacco", "Tabac du Coin"), ("shop", "books", "Librairie du Réactif"), ("shop", "wine", "Cave Tartrique"),
          ("amenity", "bar", "Bar du pH"), ("shop", "clothes", "Mode Acétate"), ("shop", "hairdresser", "Coiffure Peroxyde"), ("shop", "greengrocer", "Primeurs Verjus"), ("shop", "bicycle", "Cycles Vitriol")]
# kind, APUR's period, word on the front, OpenStreetMap's building=: every kind of the kit (runtime/geo/landmarks/paris_kit_recipes.hpp), most in two periods; a church's `word` is its faith
CIVIC = [("mairie", 3, "MAIRIE DU FAUBOURG", "civic"), ("ecole", 3, "ÉCOLE DE GARÇONS", "school"), ("ecole", 5, "ÉCOLE DE FILLES", "school"), ("eglise", 3, "", "church"), ("tribunal", 2, "TRIBUNAL", "government"), ("poste", 5, "POSTES", "public"),
         ("caserne", 4, "CASERNE", "public"), ("eglise", 1, "", "church"), ("lycee", 3, "LYCÉE LAVOISIER", "school"), ("lycee", 7, "LYCÉE CURIE", "school"), ("hopital", 3, "HÔPITAL DU SEL", "hospital"), ("hopital", 7, "HÔPITAL NEUF", "hospital"),
         ("ministere", 2, "MINISTÈRE DES ACIDES", "government"), ("bibliotheque", 3, "BIBLIOTHÈQUE", "public"), ("bibliotheque", 7, "MÉDIATHÈQUE", "public"), ("eglise", 5, "", "church"),
         ("fac", 3, "FACULTÉ DE CHIMIE", "university"), ("fac", 7, "UNIVERSITÉ", "university"), ("hotel", 2, "", "yes"), ("hotel", 4, "", "yes"), ("salle", 3, "SALLE DES FÊTES", "public"), ("eglise", 7, "", "church"), ("police", 5, "POLICE", "public"), ("police", 8, "COMMISSARIAT", "public"),
         ("equipement", 99, "PISCINE", "public"), ("equipement", 6, "GYMNASE", "public"), ("hospice", 2, "HOSPICE", "hospital"), ("mairie", 5, "MAIRIE ANNEXE", "civic"), ("eglise", 3, "synagogue", "synagogue"), ("eglise", 4, "temple", "church"), ("eglise", 8, "mosque", "mosque"), ("eglise", 2, "chapelle", "chapel")]
WIDE, CIVIC_X = 41, ((20, -1), (20, 1), (205, -1), (205, 1))
PLACE, WOOD, LOT = rect(123.5 + 8.5, 2078.5, 216.5, 2171.5), rect(28, 2188.5, 216, 2281.5), rect(338.5, 2188.5, 421, 2281.5)


TREES = []                              # (form, x, y): the bake ignores a tree's species, so known-trees.json names the form of each (else most are palms)
FORM = {"Platanus x hispanica": "plane", "Tilia cordata": "deciduous", "Aesculus hippocastanum": "deciduous", "Quercus robur": "oak", "Fagus sylvatica": "deciduous", "Pinus nigra": "pine"}


def painted_ids(first):
    """numbers of our own whose houses get a mural: in a painted quarter the game paints 5 of 100 fit walls, chosen by the building's number (runtime/geo/building_ivy.hpp hash01, salt 211)"""
    i32 = lambda v: (v + 2**31) % 2**32 - 2**31; i = first
    while True:
        if (i32(i * 131 + 211) ^ 0x2c1b3c6d) * 0x85ebca6b % 2**32 % 10007 / 10007 < .045: yield i
        i += 1


def civic_lots():
    """(kind, p, word, tag, ring, the side it faces, height)"""
    for n, (kind, p, word, tag) in enumerate(CIVIC):
        x, side = CIVIC_X[n // 8]; y0 = 1336 + 45 * (n % 8); church = kind == "eglise"; w = 20 if church else WIDE
        deep = 34 if church and (x, side) != (205, 1) else 22 if (x, side) != (205, 1) else 17
        a = x + side * 9; b = a + side * deep; y0 += (WIDE - w) / 2
        yield kind, p, word, tag, rect(min(a, b), y0, max(a, b), y0 + w), 90 if side < 0 else -90, 15 if church else 22 if kind in ("ministere", "mairie", "hopital") else 17


def build(O, street, LOOKS, STYLES, court):
    look = lambda style, id: LOOKS.setdefault(style, []).append(id); n = 0; painted = painted_ids(OWN + 100); TREES.clear()
    def tree(x, y, species, **k): O.node(x, y, natural="tree", species=species, **k); TREES.append((FORM[species], x, y))
    s = lambda name, kind, pts, spans={}, **k: street(name, kind, pts, spans, **k)
    row = lambda a, b, step: [a + step * i for i in range(int((b - a) / step) + 1)]
    # ---- streets
    for x, name in zip(X, NX):
        if name: s(name, "secondary" if x == 115 else "residential", [(x, 1315 if x in (20, 115) else 1740), *((x, y) for y in Y)][0 if x in (20, 115) else 1:], width=14 if x == 115 else 8, surface="asphalt", **({"lanes": 4, "cycleway:both": "lane"} if x == 115 else {"parking:both": "lane"}))
    for y, name in zip(Y, NY): s(name, "tertiary" if y == 1740 else "residential", [(x, y) for x in X], width=9 if y == 1740 else 8, surface="sett" if y == 1960 else "asphalt")
    s("Rue des Institutions", "residential", [(20, 1315), (115, 1315)], width=9); s("Rue Civique", "residential", [(205, 1315), (205, 1740)], width=9)
    # ---- the boulevard: trees, columns, kiosks, lamps, stops
    for i, y in enumerate(row(1332, 2280, 12)):
        for d in (-1, 1): tree(115 + 10.5 * d, y, species="Platanus x hispanica", height=11) if min(abs(y - v) for v in Y) > 14 else None
    THINGS = [dict(advertising="column"), dict(shop="kiosk", name="Presse"), dict(highway="bus_stop", name="Haussacide", shelter="yes"), dict(amenity="bench"), dict(advertising="column"), dict(amenity="waste_basket"), dict(amenity="toilets", access="yes"), dict(amenity="bicycle_rental"),
              dict(amenity="drinking_water", name="Fontaine Wallace"), dict(amenity="recycling", recycling_type="container"), dict(amenity="motorcycle_parking"), dict(amenity="bicycle_parking")]
    for i, y in enumerate(row(1338, 2276, 12)):
        if min(abs(y - v) for v in Y) > 13: O.node(115 + (9.6 if i % 2 else -9.6), y, **THINGS[i % len(THINGS)])
    for y in Y[1:-1]:
        for x in X[:-1]: O.node(x + 6.5, y - 6.5, highway="traffic_signals" if x == 115 else "stop")
    for x in X[:-1]:
        for y in row(1754, 2280, 28): O.node(x + (13 if x == 115 else 5.6), y, highway="street_lamp")
    # ---- one house of each style, on both sides of the boulevard's south end
    for i, style in enumerate(STYLES):
        side = -1 if i % 2 else 1; y = 1336 + 21 * (i // 2); h = STYLES[style]; a = 115 + side * 17; b = a + side * (16 if h < 40 else 20); w = 20.4 if h < 40 else 20.6; t = {"building": "apartments", "name": f"Style {style}", "height": h, "building:levels": max(1, int(h / 3.3))}
        if style in ("haussmann", "opera", "operaGlass", "vosges", "marais"): t["roof:shape"] = "hipped" if style == "marais" else "mansard"
        look(style, O.ring(rect(min(a, b), y, max(a, b), y + w), **t)); k, v, name = TRADES[i % len(TRADES)]
        if i % 3 == 0: O.node(a + side * .6, y + 10, **{k: v}, name=name)
    # ---- parisCivic: outlines under our own numbers; the models come from models()
    for i, (kind, p, word, tag, ring, _, h) in enumerate(civic_lots()): O.ring(ring, id=OWN + i, building=tag, height=h, name=f"{kind} {p}", **({"amenity": "place_of_worship"} if kind == "eglise" else {}))
    # ---- Haussmann blocks: a closed row round a court; the corner houses with cut corners
    def block(x0, y0, x1, y1, style, shops=True, arch=None):
        nonlocal n; D = 13; c = 4; k = max(3, round((x1 - x0) / 17)); m = max(1, round((y1 - y0 - 2 * D) / 17)); w, v = (x1 - x0) / k, (y1 - y0 - 2 * D) / m; H = STYLES[style]
        def house(ring, front):
            nonlocal n; n += 1; id = O.ring(ring, building="apartments", height=H + (n * 7 % 4) * .6 - .9, start_date=1855 + n % 40, **{"building:levels": max(2, round(H / 3.3)), "roof:shape": "mansard" if style != "marais" else "hipped", "addr:housenumber": n}); look(style if n % 9 or style != "haussmann" else ("opera", "marais", "parismodern", "aptluxe")[n // 9 % 4], id)
            if shops and n % 4: key, val, name = TRADES[n % len(TRADES)]; O.node(*front, **{key: val}, name=name, **({"outdoor_seating": "yes"} if val in ("cafe", "restaurant", "bar") else {}))
        for i in range(k):
            a, b = x0 + i * w, x0 + (i + 1) * w; l, r = i == 0, i == k - 1
            house(([(a, y0 + c), (a + c, y0)] if l else [(a, y0)]) + ([(b - c, y0), (b, y0 + c)] if r else [(b, y0)]) + [(b, y0 + D), (a, y0 + D)], ((a + b) / 2 + 3, y0 + .6))
            house([(a, y1 - D), (b, y1 - D)] + ([(b, y1 - c), (b - c, y1)] if r else [(b, y1)]) + ([(a + c, y1), (a, y1 - c)] if l else [(a, y1)]), ((a + b) / 2 + 3, y1 - .6))
        for j in range(m):
            a, b = y0 + D + j * v, y0 + D + (j + 1) * v
            for q0, q1, f in ((x0, x0 + D, x0 + .6), (x1 - D, x1, x1 - .6)): house(rect(q0, a, q1, b), (f, (a + b) / 2 + 3))
        if arch:                        # an arch through the middle of a front, a paved court with a tree behind it: `thru`: out at the other side
            i = k // 2; cx = x0 + (i + .5) * w - 2; O.ring(rect(x0 + D + 2, y0 + D + 2, x1 - D - 2, y1 - D - 2), highway="pedestrian", area="yes", surface="sett", name=f"Cour {arch}")
            pts = [(cx, y0 - 8.5), (cx, y0), (cx, y0 + D), (cx, y1 - D), (cx, y1), (cx, y1 + 8.5)]; hole = {"tunnel": "building_passage", "covered": "yes"}
            if arch.endswith("*"): pts, spans = pts[:3] + [(cx, y0 + D + 28)], {(1, 2): hole}
            else: spans = {(1, 2): hole, (3, 4): hole}
            s(f"Passage {arch.strip('*')}", "service", pts, spans, width=3.5, bicycle="yes", surface="sett"); tree(cx + 9, (y0 + y1) / 2, species="Tilia cordata")
    net = lambda i, j: (X[i] + half(X[i]), Y[j] + 8.5, X[i + 1] - half(X[i + 1]), Y[j + 1] - 8.5)
    for i in range(4):
        for j in range(2): block(*net(i, j), "marais" if (i, j) == (3, 1) else "vosges" if (i, j) == (3, 0) else "haussmann", arch=("du Nitre", None, "du Phénol*", None, "du Salpêtre*", "du Sel Ammoniac", None, "du Vieux Vinaigre")[2 * i + j])
    # ---- courts with arches: straight through; three in a row; round a corner; a blind one; four arches; a long covered passage
    K = [net(i, 2) for i in range(4)]; mans = {"building:levels": 6, "roof:shape": "mansard"}; y0, y1 = Y[2], Y[3]; x0, a, x1, b = K[0]; m = (x0 + x1) / 2; third = (b - a) / 3
    for q in range(3):                  # three houses one behind the other, one line through all of them
        c0, c1 = a + q * third, a + (q + 1) * third; line = [(m, c0), (m, c0 + 7), (m, c1 - 7), (m, c1)]; ends = ([(m, y0)] if q == 0 else []), ([(m, y1)] if q == 2 else []); o = len(ends[0])
        court(f"Cour des Trois Frères {q + 1}", rect(x0, c0, x1, c1), rect(x0 + 9, c0 + 7, x1 - 9, c1 - 7), [(o, o + 1), (o + 2, o + 3)], [*ends[0], *line, *ends[1]], ("haussmann", "marais", "classical")[q], height=(20, 15, 18)[q], **mans)
    x0, a, x1, b = K[1]; m, h = (x0 + x1) / 2, (a + b) / 2; half_ = m - 1
    court("Cour du Coude", rect(x0, a, half_, b), rect(x0 + 10, a + 12, half_ - 9, b - 12), [(1, 2), (4, 5)], [(x0 + 18, y0), (x0 + 18, a), (x0 + 18, a + 12), (x0 + 18, h), (x0 + 10, h), (x0, h), (X[1], h)], "haussmann", height=20, **mans)
    court("Cour Aveugle", rect(half_ + 2, a, x1, b), rect(half_ + 11, a + 12, x1 - 9, b - 12), [(1, 2)], [((half_ + x1) / 2 + 1, y0), ((half_ + x1) / 2 + 1, a), ((half_ + x1) / 2 + 1, a + 12), ((half_ + x1) / 2 + 1, b - 20)], "vosges", height=16, **mans)
    x0, a, x1, b = K[2]; m, h = (x0 + x1) / 2, (a + b) / 2
    court("Cour des Quatre Vents", rect(x0, a, x1, b), rect(x0 + 13, a + 13, x1 - 13, b - 13), [(1, 2), (4, 5)], [(m, y0), (m, a), (m, a + 13), (m, h), (m, b - 13), (m, b), (m, y1)], "haussmann", height=21, **mans)
    s("Passage des Quatre Vents", "service", [(X[2], h), (x0, h), (x0 + 13, h), (m, h), (x1 - 13, h), (x1, h), (X[3], h)], {(1, 2): {"tunnel": "building_passage", "covered": "yes"}, (4, 5): {"tunnel": "building_passage", "covered": "yes"}}, width=4, bicycle="yes", surface="sett")
    x0, a, x1, b = K[3]; m = (x0 + x1) / 2; look("haussmann", O.ring(rect(x0, a, x1, b), building="apartments", name="Galerie Couverte", height=19, **mans))
    s("Galerie Couverte", "pedestrian", [(m, y0), (m, a), (m, b), (m, y1)], {(1, 2): {"tunnel": "building_passage", "covered": "yes"}}, width=4, bicycle="yes", surface="paving_stones")
    # ---- the dirty quarter: works and tenements with gaps between them: bare side walls for murals, blank fronts for bills, tags by litter()
    for i in (0, 2):
        x0, a, x1, b = net(i, 3); k = 3; w = (x1 - x0) / k
        for r, (c0, c1) in enumerate(((a, a + 17), (b - 17, b))):
            for q in range(k): style = ("brick", "tenement", "brutalist", "bauhaus", "towerblock", "stucco")[(q + 3 * r + i) % 6]; look(style, O.ring(rect(x0 + q * w, c0, x0 + q * w + w - 11, c1), id=next(painted), building="warehouse" if (q + r) % 2 else "industrial", height=10 + 3 * ((q + i) % 3), **{"building:levels": 3 + (q + i) % 3}))
        for q in range(2): look("brick", O.ring(rect(x0 + q * (x1 - x0 - 15), a + 30, x0 + q * (x1 - x0 - 15) + 15, b - 30), id=next(painted), building="warehouse", height=11, **{"building:levels": 3}))
    # ---- the square, for people: stands, market, columns, kiosks, figures; the wood, for animals; the car park, for billboards and two-wheelers
    x0, a, x1, b = PLACE[0][0], PLACE[0][1], PLACE[2][0], PLACE[2][1]; m, h = (x0 + x1) / 2, (a + b) / 2; O.ring(PLACE, highway="pedestrian", area="yes", place="square", name="Place des Habits", surface="sett")
    s("Place des Habits", "pedestrian", [(m, Y[3]), (m, h), (m, Y[4])], width=6, bicycle="yes", surface="sett"); s("Place des Habits", "pedestrian", [(115, h), (m, h), (225, h)], width=6, bicycle="yes", surface="sett")
    for i in range(16):
        g = i / 16 * 2 * math.pi + .2; x, y = m + 33 * math.cos(g), h + 36 * math.sin(g); O.node(x, y, **(THINGS[(0, 3, 1, 5, 3, 4, 8, 3)[i % 8]])); tree(m + 25 * math.cos(g + .2), h + 27 * math.sin(g + .2), species="Aesculus hippocastanum")
    O.node(m + 12, h + 14, amenity="marketplace"); O.node(m - 12, h - 14, historic="memorial", memorial="statue", name="Figure du Faubourg")
    x0, a, x1, b = net(3, 3); block(x0, a, x1, b, "haussmann")
    O.ring(WOOD, natural="wood", name="Bois des Bêtes"); x0, a, x1, b = 28, 2188.5, 216, 2281.5
    for name, pts in (("Sentier du Renard", [(20, 2215), (60, 2225), (90, 2205), (115, 2212)]), ("Sentier du Lapin", [(20, 2262), (55, 2248), (90, 2265), (115, 2255)]), ("Sentier du Coyote", [(60, 2225), (55, 2248)]), ("Sentier de l'Écureuil", [(115, 2212), (150, 2222), (185, 2208), (225, 2218)]), ("Sentier du Chat", [(115, 2255), (160, 2262), (190, 2250), (225, 2258)]), ("Sentier du Lièvre", [(150, 2222), (160, 2262)])): s(name, "cycleway", pts, width=2.5, surface="fine_gravel")
    for i in range(70):
        x, y = 32 + (i * 61.8) % 180, 2192 + (i * 37.7) % 86
        if abs(x - 115) > 15: tree(x, y, species=("Quercus robur", "Fagus sylvatica", "Tilia cordata", "Pinus nigra")[i % 4], height=9 + i % 6)
    x0, a, x1, b = net(2, 4); O.ring(rect(x0, a, x1, b), amenity="parking", surface="asphalt", name="Parking des Réclames"); s("Parking des Réclames", "service", [(X[2], a + 40), (X[3], a + 40)], width=6)
    for i in range(3): O.node(x0 + 15 + 30 * i, a + 12, advertising="billboard", support="pole"); O.node(x0 + 15 + 30 * i, b - 14, advertising="billboard", support="ground")
    for i in range(8): O.node(x0 + 6 + 11 * i, b - 2, **(dict(amenity="motorcycle_parking") if i % 2 else dict(amenity="bicycle_parking")))
    x0, a, x1, b = net(3, 4); O.ring(rect(x0, a, x1, b), leisure="park", name="Square du Scooter"); s("Square du Scooter", "cycleway", [(X[3], a + 40), ((x0 + x1) / 2, a + 50), (X[4], a + 40)], width=3)
    for i in range(14): tree(x0 + 5 + (i * 29) % 74, a + 6 + (i * 17) % 28, species="Platanus x hispanica")
    print(f"round 10: {n} houses in Haussmann's blocks, {len(CIVIC)} parisCivic, {len(STYLES)} styles in a row")


def models(ll):
    """parisCivic: an entry for each outline, as Paris's own list has them (public/landmarks/paris/civic.json). San Francisco's list, which this city reads, has none: hence `parisCivic 0` in the log"""
    out = []
    for i, (kind, p, word, _, _, front, h) in enumerate(civic_lots()): out.append({"osm": [f"way/{OWN + i}"], "name": f"Acid civic {kind} {p} {i}", "procedural": "parisCivic", "kit": {"kind": kind, "p": p, "seed": 1000 + 37 * i, **({"word": word} if word else {})}, "height": h, "front": front, "sign": False})
    return out


DIRTY = [("the dirty quarter", 67, 2125, 90), ("the dirty quarter", 277, 2125, 90), ("Lantern Quarter", -180, -245, 150)]


def litter(folder, ll):
    """assets/litter/litter.json with this city's dirt in San Francisco's place (the game asks by the region): laid over by shoot.py, never into the checkout"""
    o = json.load(open(os.path.join(REPO, "runtime/assets/litter/litter.json"))); o["places"]["san-francisco"] = o["places"]["acidcity1"] = {"litter": .6, "tags": .45, "leaves": .8, "zones": [{"lat": ll(x, y)[0], "lon": ll(x, y)[1], "r": r, "litter": 1, "tags": 1, "leaves": 1} for _, x, y, r in DIRTY]}
    d = os.path.join(folder, "runtime/assets/litter"); os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, "litter.json"), "w") as f: json.dump(o, f)


CATS = [(174, 2125), (60, 2125), (277, 2125), (60, 2235), (190, 2235), (380, 2235)]
BIRDS = [("pigeon", 160, 2110, 25), ("pigeonChecker", 190, 2140, 25), ("sparrow", 174, 2150, 25), ("crow", 90, 2235, 40), ("blackbird", 60, 2240, 40), ("robin", 180, 2235, 40), ("greatTit", 150, 2240, 40), ("jay", 200, 2215, 40), ("woodPigeon", 380, 2230, 35), ("magpie", 370, 2215, 35)]
BALLOONS = [("faubourg", "Ballon du Faubourg", "net", 380, 2262, .4), ("vasque", "Vasque Acide", "fire bowl", 174, 2160, .1)]
KIOSKS = [(131, 1990, 1.57), (131, 1880, 1.57), (99, 1770, 1.57), (150, 2164, 0), (200, 2086, 0)]


# what is so in the whole city: every key is one the profile reads (runtime/geo/profile/*.hpp)
def profile():
    R = {r: json.load(open(os.path.join(REPO, f"runtime/data/regions/{r}.json"))) for r in ("default", "paris")}; D, P = R["default"]["air"], R["paris"]
    more = [["sedan", 5, "taxi-dark"], ["pickup", 5], ["convertible", 4], ["smart", 4], ["coupe", 4], ["stepvan", 2, "delivery"], ["truckus", 2], ["sedan", 1, "police"], ["suv", 1, "police"], ["boxambulance", 1, "ambulance"], ["postvan", 1, "mail"]]
    return {"people": {"density": 2.2, "cycling": 1.8, "wardrobe": "layers", "warmShare": .45, "helmets": .5, "schoolBags": True, "carry": [0, 12, 9, 8, 6, 7, 6, 5, 6, 6, 0], "tops": P["people"]["tops"] + ["#ff6b35", "#2ec4b6", "#ffd23f", "#9b5de5", "#e71d36", "#ffffff"], "bottoms": P["people"]["bottoms"] + ["#7a4b2a", "#5f6f52", "#a83232"],
                       "buskers": [3, 3, 3], "acts": [2, 2, 2, 2, 2, 2]},
            "traffic": {"side": "left", "mix": P["traffic"]["mix"] + more, "twoWheelers": [6, 8, 5, 4], "refuseTrucks": 6, "towTrucks": True},
            "air": {"jetHeadings": [0, 45, 90, 135, 180, 225, 270, 315], "jetAlt": [300, 900], "propAlt": [160, 420], "propRate": 5, "airship": True, "jets": D["jets"] + P["air"]["jets"], "props": D["props"] + P["air"]["props"], "helicopters": D["helicopters"] + P["air"]["helicopters"],
                    "balloons": D["balloons"] + P["air"]["balloons"], "floatPlanes": D["floatPlanes"], "flocks": D["flocks"] + P["air"]["flocks"]}}


FURNITURE = {"wildPosters": 3, "column": "morris", "billboard": "on-posts"}
