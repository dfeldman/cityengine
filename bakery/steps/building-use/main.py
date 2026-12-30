# What each building of a city is used for, from the tags of the map, so that the rooms behind its windows fit. A building's own tags first,
# then the grounds it stands on (a school's, a hospital's), then a place mapped as a point inside it.
# File, read by geo/building_use.hpp: "USE1", u32 count, then for each building, by id: u64 OSM id, u8 use (its place in USES).
# Copied from runtime/tools/building-use.py, which knew two cities by name and wrote into the checkout.
import collections, math, re, struct
import job, osm

USES = ["", "homes", "office", "school", "library", "theatre", "hotel", "museum", "church", "mall", "store", "gym", "hospital", "none"]   # geo/building_use.hpp has the same list
RULES = [(use, re.compile(rx)) for use, rx in [   # the first that fits, on "key=value" of each tag
    ("school", r"(amenity|building)=(school|kindergarten|college|university|prep_school|music_school|language_school)$"),
    ("library", r"(amenity|building)=library$"),
    ("theatre", r"(amenity|building)=(theatre|cinema|concert_hall|arts_centre|music_venue)$"),
    ("hotel", r"(tourism|building)=(hotel|hostel|motel)$"),
    ("museum", r"(tourism|building)=(museum|gallery)$"),
    ("church", r"(amenity=place_of_worship|building=(church|cathedral|chapel|synagogue|temple|mosque|basilica))$"),
    ("mall", r"(shop|building)=mall$"),
    ("store", r"(shop|building)=department_store$"),
    ("gym", r"leisure=(fitness_centre|sports_centre|sports_hall)$"),
    ("hospital", r"(amenity|building)=(hospital|clinic|nursing_home)$"),
    ("none", r"(building|amenity|man_made)=(industrial|warehouse|garage|garages|parking|carport|shed|hangar|service|train_station|transportation|stadium|grandstand|greenhouse|roof|ruins"
             r"|prison|fire_station|barn|storage_tank|bunker|construction|police)$"),
    ("homes", r"building=(apartments|residential|house|detached|semidetached_house|terrace|dormitory|houseboat|bungalow)$"),
    ("office", r"(building=(office|commercial|government|public)|office=.+|amenity=(townhall|bank|courthouse|embassy))$")]]
POINTS = {"school", "library", "theatre", "hotel", "museum", "church", "mall", "store"}   # a place mapped as a point can say what its building is
WEAK = {"library", "museum", "school"}   # ... one of these only where the building is small: else it is one tenant
SMALL = 700.0        # m2
CELL = 60.0          # m, of the grids
TAGS = ["nwr/building", "nwr/amenity", "nwr/tourism", "nwr/office", "nwr/shop=mall,department_store", "nwr/leisure=fitness_centre,sports_centre,sports_hall"]


def use_of(tags, skip=()):
    return next((use for use, rx in RULES if use not in skip and any(rx.match(f"{k}={v}") for k, v in tags.items())), "")


def area(r):
    return abs(sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(r, r[1:] + r[:1]))) / 2


def inside(r, x, y):
    c, j = False, r[-1]
    for i in r:
        if (i[1] > y) != (j[1] > y) and x < (j[0] - i[0]) * (y - i[1]) / (j[1] - i[1]) + i[0]:
            c = not c
        j = i
    return c


def cells(r):
    xs, ys = [p[0] for p in r], [p[1] for p in r]
    return [(x, y) for x in range(int(min(xs) // CELL), int(max(xs) // CELL) + 1) for y in range(int(min(ys) // CELL), int(max(ys) // CELL) + 1)]


index = job.read("map", "index.json")
lat, lon, box = index["origin"]["lat"], index["origin"]["lon"], index["box"]
kx, ky = 111320 * math.cos(math.radians(lat)), 110574
place = lambda p: ((p[0] - lon) * kx, (p[1] - lat) * ky)

buildings, grounds, points = [], collections.defaultdict(list), collections.defaultdict(list)
for f in osm.features((lon + box["x0"] / kx, lat + box["z0"] / ky, lon + box["x1"] / kx, lat + box["z1"] / ky), TAGS, "-a", "type,id"):
    tags, shape = f["properties"], f["geometry"]
    id = tags.pop("@id")
    tags.pop("@type", 0)
    if shape["type"] == "Point":
        if use := use_of(tags):
            p = place(shape["coordinates"])
            points[int(p[0] // CELL), int(p[1] // CELL)].append((p, use))
    elif shape["type"] in ("Polygon", "MultiPolygon"):
        for polygon in shape["coordinates"] if shape["type"] == "MultiPolygon" else [shape["coordinates"]]:
            r = [place(p) for p in polygon[0][:-1]]
            if tags.get("building") not in (None, "no"):
                buildings.append((id, r, tags))
            elif use := use_of(tags, ("none", "homes", "office")):
                for c in cells(r):
                    grounds[c].append((r, use))

out = {}
for id, r, tags in buildings:
    use = own = use_of(tags)
    if use in ("", "office"):
        x, y = sum(p[0] for p in r) / len(r), sum(p[1] for p in r) / len(r)
        if on := [g for g in grounds.get((int(x // CELL), int(y // CELL)), ()) if inside(g[0], x, y)]:
            use = min(on, key=lambda g: area(g[0]))[1]
        else:
            near = {v for c in cells(r) for p, v in points.get(c, ()) if inside(r, *p)}
            use = next((v for v in USES if v in near & POINTS and (v not in WEAK or area(r) < SMALL)), own)
    if use:
        out[id] = USES.index(use)
job.write(index["id"] + "-use.bin", b"USE1" + struct.pack("<I", len(out)) + b"".join(struct.pack("<QB", *q) for q in sorted(out.items())))
