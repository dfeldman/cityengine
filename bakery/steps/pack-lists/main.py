import job
from declared import PACKS, join, rules, stop_at

maps, errors = job.read("maps", "maps.json"), []
files = rules(join(job.folder("made"), job.folder("rest")), maps, PACKS)
lists = files.pack_lists(errors)
stop_at(errors)


def pack(id, kind, city, name, list_name, requires):
    return {"id": id, "kind": kind, "city": city, "name": name, "bbox": files.bp.city_bbox(city), "requires": requires, "files": sorted(lists[list_name])}


out = [pack("shared", "shared", "", "Shared", "shared", [])]
for m, about in maps.items():
    data = about["data"]
    c = job.read("cities", f"cities/{data}/city.json")
    id, title = (c.get("shot", m), c.get("title", c["name"])) if data == m else (m, m)   # a test area goes by its own name
    out.append(pack(id + "-basic", "basic", m, title, m + "-basic", ["shared"]))
    out.append(pack(id + "-advanced", "advanced", m, title, m + "-advanced", [id + "-basic"]))
if len({p["id"] for p in out}) < len(out):
    raise SystemExit("two packs with one id: " + ", ".join(p["id"] for p in out))
job.write("packs.json", out)
