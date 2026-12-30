"""The lists of landmarks (public/landmarks/<region>.json and the files they include) as the game reads them, for the tests.

An entry names a building of OpenStreetMap (`osm`), or stands at a point (`lat`, `lon`) or on another building (`on`). It has a model of its
own (`procedural`), or dresses the building otherwise (`restyle`). The rules are those of render/landmarks.ts (entryKind, packedIds,
claims), told again here: a test does not share the code it tests."""
import json, math, os

LISTS = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "public/landmarks")


def _load(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def entries(region):
    """every entry in the order of the game, each with the `file` it stands in; the files read; and the includes that lead nowhere"""
    out, files, lost = [], [], []

    def read(name):
        files.append(name)
        for e in _load(os.path.join(LISTS, name)):
            if "include" not in e:
                out.append({**e, "in": name})
            elif not os.path.exists(os.path.join(LISTS, e["include"])):
                lost.append(f"{e['include']} (named in {name})")
            elif e["include"] not in files:
                read(e["include"])
    if os.path.exists(os.path.join(LISTS, region + ".json")):
        read(region + ".json")
    return out, files, lost


def refs(e, key="osm"):
    r = e.get(key) or []
    return [r] if isinstance(r, str) else r


def packed(ref):
    """a building's number in the map: way/N is N, relation/N is 2N + 1"""
    kind, n = ref.split("/")
    return int(n) * 2 + 1 if kind == "relation" else int(n)


def number(ref):
    """the same from the name a tile gives it, b<number>"""
    return int(ref[1:])


def models(all):
    """the entries that draw a model; and those that never do, because an earlier one has their building: [(entry, the earlier one)]"""
    owner, out, late = {}, [], []
    for e in all:
        if e.get("restyle") or not (e.get("procedural") or e.get("file")):
            continue
        ids = [packed(r) for r in refs(e)]
        first = next((owner[i] for i in ids if i in owner), None)
        if first:
            late.append((e, first))
            continue
        owner.update({i: e for i in ids})
        out.append(e)
    return out, late


def missing(all, alive, outlines):
    """[(entry, refs)] that draw nothing on a map with the buildings `alive`. `outlines`: buildings that are there only as their parts,
    which will do for all but an entry that stands `on` one."""
    out = []
    for e in models(all)[0]:
        if not e.get("procedural") or ("lat" in e and "lon" in e):
            continue
        on = refs(e, "on")
        names = on or refs(e)
        if names and not any(packed(r) in alive or (not on and packed(r) in outlines) for r in names):
            out.append((e, names))
    for e in all:
        if e.get("restyle"):
            gone = [r for r in refs(e) if packed(r) not in alive and packed(r) not in outlines]
            if gone:
                out.append((e, gone))
    return out


def told(e):
    return f"\"{e.get('name', '?')}\" ({'model ' + e['procedural'] if e.get('procedural') else 'dress ' + str(e.get('restyle'))}, {e['in']})"


def places(region):
    """ref: (lat, lon), of every building a landmark names, as the last bake of the whole region found them"""
    path = os.path.join(LISTS, region + ".where.json")
    return _load(path)["at"] if os.path.exists(path) else {}


def metres(origin, at):
    """x and z on the map; lib/city-model/geo.ts"""
    k = math.pi / 180 * 6378137
    return (at[1] - origin["lon"]) * k * math.cos(math.radians(origin["lat"])), (at[0] - origin["lat"]) * k


def known(folder, city):
    """The faults of a city that are known and stay for now: port/data/cities/<city>/known/landmarks.json"""
    path = os.path.join(folder, "cities", city, "known", "landmarks.json")
    return _load(path)["list"] if os.path.exists(path) else []
