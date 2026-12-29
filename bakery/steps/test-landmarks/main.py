import glob, json, os
import job, landmarks as L
from testing import check, done, few, note

alive, outlines, height, part_of, names = set(), set(), {}, {}, {}
if tiles := os.path.exists(os.path.join(job.folder("tested"), "index.json")):
    head = job.read("tested", "index.json")
    names = {l["id"]: l["name"] for l in head.get("legacy", {}).get("landmarks", [])}
    for t in head["tiles"]:
        for b in job.read("tested", f"{t['tx']}_{t['ty']}.json").get("buildings", []):
            own = L.number(b["ref"])
            (alive if "way" in b else outlines).add(own)
            for p in b.get("parts", []):
                alive.add(L.number(p["ref"]))
                part_of[L.number(p["ref"])] = own
            outlines.update(L.number(r) for r in [b.get("originalRef"), *b.get("covers", [])] if r and r[0] == "b")
            height[own] = max([height.get(own, 0), b.get("h") or 0, *(p.get("h") or 0 for p in b.get("parts") or [])])   # (a height can be null)
else:
    head = job.read("tested", "city.json")
    for file in ("buildings.json", "fringe.json"):
        with open(os.path.join(job.folder("tested"), file), encoding="utf-8") as f:
            for line in f:   # one building a line, lib/bake/exact.ts
                if line[0] == "{":
                    b = json.loads(line.rstrip().rstrip(","))
                    alive.add(b["id"])
                    if "partOf" in b:
                        outlines.add(b["partOf"])

city = os.path.basename(os.path.dirname(os.path.dirname(glob.glob(os.path.join(job.folder("maps"), "cities/*/maps/*.json"))[0])))
whole, box = head["id"] == city, head["box"]
region = head.get("region") or head["id"]
all, _, _ = L.entries(region)
where = L.places(region)
known = {r: k for k in (L.known(job.folder("known"), city) if job.has("known") else []) if k["fault"] == "not on the map" for r in k["osm"]}


def here(ref, e):
    """True, False, or None: nobody knows"""
    at = where.get(ref) or ([e["lat"], e["lon"]] if "lat" in e and "lon" in e else None)
    if not at:
        return True if whole else None
    x, z = L.metres(head["origin"], at)
    return whole or box["x0"] <= x <= box["x1"] and box["z0"] <= z <= box["z1"]


bad, unknown, old = [], [], set()
for e, gone in L.missing(all, alive, outlines):
    old.update(r for r in gone if r in known)
    gone = [r for r in gone if r not in known]
    if any(here(r, e) for r in gone):
        bad.append(f"{L.told(e)}: no building {few([r for r in gone if here(r, e)], 3)}")
    elif any(here(r, e) is None for r in gone):
        unknown.append(f"{L.told(e)}: {few(gone, 3)}")
found = sum(1 for e in all if any(L.packed(r) in alive or L.packed(r) in outlines for r in L.refs(e)))
check(f"every landmark of this map has its building {'in the tiles' if tiles else 'in the city'}", not bad,
      f"{found} of the {len(all)} entries of {region} have a building here; without: {few(bad)}")
if unknown:
    note("landmarks that are not on this map, and nobody knows where they stand", few(unknown, 3))
if old and whole:
    note("known to be missing", few(sorted(old)))
if back := sorted(r for r in known if L.packed(r) in alive or L.packed(r) in outlines):
    note("known faults that are gone: take them out of the list", few(back))
if tiles:
    mine = {part_of.get(i, i) for e in L.models(all)[0] for i in map(L.packed, L.refs(e))}
    tall = sorted((-h, i) for i, h in height.items() if h >= job.params["tall"] * 100)
    plain = [f"{names.get(i) or f'b{i}'} {-h / 100:.0f} m" for h, i in tall if i not in mine]
    note(f"buildings of {job.params['tall']:g} m and more without a model of their own", f"{len(plain)} of {len(tall)}: {few(plain)}")
done()
