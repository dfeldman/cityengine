import glob, json, os
import job, landmarks as L
from testing import check, done, few, note

maps = []
for p in sorted(glob.glob(os.path.join(job.folder("maps"), "cities/*/maps/*.json"))):
    with open(p, encoding="utf-8") as f:
        maps.append(json.load(f))
city = os.path.basename(os.path.dirname(os.path.dirname(glob.glob(os.path.join(job.folder("maps"), "cities/*/maps/*.json"))[0])))
can = set(job.read("tested", "names.json"))
known = {(k["fault"], k["name"]): k for k in L.known(job.folder("known"), city)} if job.has("known") else {}
seen = set()


def new(fault, rows):
    """(name, sentence) of the faults nobody noted yet"""
    seen.update((fault, n) for n, _ in rows if (fault, n) in known)
    return few([s for n, s in rows if (fault, n) not in known])


NONE = few([])
for region in sorted({m.get("region") or m["id"] for m in maps}):
    all, files, lost = L.entries(region)
    if not all:
        note(f"landmarks of {region}", f"nobody has listed any (public/landmarks/{region}.json)")
        continue
    drawn, late = L.models(all)
    r = new("no model", [(e["name"], f"{L.told(e)}: the game has no such model") for e in all if e.get("procedural") and e["procedural"] not in can])
    check("the game can make every model the lists name", r == NONE, f"{len(all)} entries in {len(files)} files of {region}; without a model: {r}")
    r = new("taken", [(e["name"], f"{L.told(e)}: its building belongs to \"{o['name']}\" ({o['in']})") for e, o in late if e.get("procedural")])
    check("no landmark names a building that an earlier one has", r == NONE, r)
    check("every file that a list includes is there", not lost, few(lost))
    folder = os.path.join(L.LISTS, region)
    apart = [f"{region}/{f}" for f in sorted(os.listdir(folder)) if f"{region}/{f}" not in files] if os.path.isdir(folder) else []
    check("every file of landmarks is included somewhere", not apart, few(apart))

far = [(s["name"], f"\"{s['name']}\" (model {s['procedural']}, map {m['id']})") for m in maps for s in m.get("skyline", []) if s["procedural"] not in can]
r = new("no model", far)
check("the game can make every model on the skyline", r == NONE, r)
if gone := [n for f, n in known if f != "not on the map" and (f, n) not in seen]:
    note("known faults that are gone: take them out of the list", few(gone))
done()
