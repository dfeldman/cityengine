"""The lists of single places of a city (golf courses, stairs, kiosks ...): checked, then copied next to its map.

Source, kept by hand: runtime/data/cities/<city>/places/<kind>.json (positions as lat, lon). Read by runtime/geo/places/<kind>.hpp.
A test map (...-mini) gets the lists of its big city. The names of the files go into profile.json (city_profile.py), so the
game asks for no file that is not there. Lists of a file that start with "_" are notes and are dropped.
"""
import glob, json, math, os
import city_profile, stamp

FAR_KM = 60   # a position further from the city's origin than this is a slip of the hand
KM_PER_DEGREE = 111.2


def folder(city):
    return os.path.join(city_profile.DATA, "cities", city, "places")


def kinds(city):
    return [name[:-5] for name in stamp.names(folder(city))]


def positions(o):
    """every [lat, lon] under the keys at, ring, line, or in a list of pairs that bears a name ending in s"""
    if isinstance(o, dict):
        for k, v in o.items():
            if k == "at":
                yield v
            elif k in ("ring", "line"):
                yield from v
            else:
                yield from positions(v)
    elif isinstance(o, list):
        for v in o:
            yield from positions(v)


def check(path, data, home):
    for p in positions(data):
        if len(p) != 2:
            raise SystemExit(f"{path}: {p} is not [lat, lon]")
        north = (p[0] - home["lat"]) * KM_PER_DEGREE
        east = (p[1] - home["lon"]) * KM_PER_DEGREE * math.cos(math.radians(home["lat"]))
        if math.hypot(north, east) > FAR_KM:
            raise SystemExit(f"{path}: {p} is {math.hypot(north, east):.0f} km from the city")


def pretty(data):
    """the source's layout: one entry of a list to a line, so that a change shows as one line in git"""
    def line(v):
        return json.dumps(v, ensure_ascii=False)
    out = []
    for k, v in data.items():
        if isinstance(v, list) and v and not all(isinstance(x, (str, int, float)) for x in v):
            out.append(f"  {line(k)}: [\n" + ",\n".join("    " + line(x) for x in v) + "\n  ]")
        else:
            out.append(f"  {line(k)}: {line(v)}")
    return "{\n" + ",\n".join(out) + "\n}\n"


def write_source(city, kind, data):
    """for the scripts that turn a table into a file"""
    os.makedirs(folder(city), exist_ok=True)
    with open(os.path.join(folder(city), kind + ".json"), "w", encoding="utf-8") as f:
        f.write(pretty(data))


def run(ctx):
    city = city_profile.city_for(ctx.city, ctx.index)
    home = city_profile.read("cities", city, "city.json")
    wanted = kinds(city)
    stamp.used.clear()   # (a list depends on its own file only)
    for kind in wanted:
        path = os.path.join(folder(city), kind + ".json")
        data = city_profile.read(path)
        check(path, data, home)
        ctx.write(f"places/{kind}.json", data)
    for old in glob.glob(os.path.join(ctx.post, "places", "*")):   # a list that is no longer kept
        if os.path.basename(old)[:-5] not in wanted:
            os.remove(old)
            ctx.forget("places/" + os.path.basename(old))
