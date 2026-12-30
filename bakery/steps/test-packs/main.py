import glob, hashlib, json, os, zipfile
from concurrent.futures import ThreadPoolExecutor
import job
from declared import PACKS, join, rules
from testing import check, done, few, note

DAY = (1980, 1, 1, 0, 0, 0)
folder, maps = job.folder("tested"), job.read("maps", "maps.json")
made = sorted(os.path.relpath(os.path.join(d, f), job.folder("made")) for d, _, fs in os.walk(job.folder("made")) for f in fs)
root = join(job.folder("made"), job.folder("rest"))
index = job.read("tested", "index.json")["packs"]


def digest(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


# the index and the zips
wrong = [p["id"] for p in index if not os.path.isfile(os.path.join(folder, p["file"])) or os.path.getsize(os.path.join(folder, p["file"])) != p["bytes"]
         or digest(os.path.join(folder, p["file"])) != p["sha256"] or p["file"] != f"{p['id']}-{p['version']}.zip" or p["url"] != p["file"]]
check("each pack of the index is there under the name of its version, with the size and hash the index says", not wrong, f"{len(index)} packs; wrong: {few(wrong)}")
extra = {os.path.basename(p) for p in glob.glob(folder + "/*.zip")} - {p["file"] for p in index}
check("no zip is there that the index does not know", not extra, few(sorted(extra)))

held, damaged, other, clock, strange = {}, [], [], [], []
for p in index:
    with zipfile.ZipFile(os.path.join(folder, p["file"])) as z:
        infos, says = z.infolist(), job.read("tested", f"{p['id']}-{p['version']}.files.json")
        about = json.loads(z.read("manifest.json"))
        names = [i.filename for i in infos if i.filename != "manifest.json"]
        held[p["id"]] = set(names)
        strange += [p["id"]] if (about["id"], about["version"], about["requires"], about["files"]) != (p["id"], p["version"], p["requires"], len(names)) else []
        clock += [f"{p['id']}: {i.filename}" for i in infos if i.date_time != DAY or i.external_attr >> 16 != 0o100644]
        if names != sorted(set(names)) or set(names) != set(says):
            strange.append(p["id"] + ": names out of order, twice, or not those of its list")

        def look(name):
            try:
                h = hashlib.sha256(z.read(name)).hexdigest()   # (reads with the zip's own checksum)
            except Exception as e:
                return name, str(e), None
            return name, h, digest(os.path.join(root, name)) if os.path.isfile(os.path.join(root, name)) else None
        with ThreadPoolExecutor(8) as pool:
            for name, h, source in pool.map(look, names):
                damaged += [f"{p['id']}: {name}"] if h != says.get(name) else []
                other += [f"{p['id']}: {name}"] if h != source else []
check("each entry has the hash the list of its pack says", not damaged, f"{sum(map(len, held.values()))} entries; wrong: {few(damaged)}")
check("each entry is the file that was given, byte for byte", not other, few(other))
check("each manifest agrees with the index and with what is in the zip", not strange, few(strange))
check("no entry has a date or rights of its own", not clock, few(clock))

# which file is where: the declarations opened again, pack by pack and not through files.py's own lists
errors, want = [], {p["id"]: set() for p in index}
ids = {(p["city"], p["kind"]): p["id"] for p in index}
files = rules(root, maps, PACKS)
for m, _, keys in files.everything(errors):
    for k, (home, level) in keys.items():
        want[ids["", "shared"] if home == "shared" else ids[m, level]].add(k)
check("every declared file is there", not errors, few(errors))
by_id = {p["id"]: p for p in index}


def below(id):
    """what a pack may count on: the packs it requires, and those they require"""
    return [x for r in by_id[id]["requires"] for x in (r, *below(r))]


lost = [f"{id}: {k}" for id, keys in want.items() for k in sorted(keys) if sum(k in held[x] for x in (id, *below(id))) != 1]
check("each file is once where its declaration puts it: in that pack, or in one that comes before it", not lost, few(lost))
more = [f"{id}: {k}" for id in held for k in sorted(held[id] - want[id])]
check("no pack holds a file that no declaration puts there", not more, few(more))

plain, gone = 0, []   # the simplest declarations, read here without any of the game's own code
for path in glob.glob(root + "/runtime/data/files/*.json"):
    with open(path, encoding="utf-8") as f:
        for e in json.load(f).get("files", []):
            for k in [e["path"]] if isinstance(e.get("path"), str) else e.get("path", []):
                if e["pack"] in PACKS and not {"if", "optional", "made"} & set(e) and "*" not in k and "{" not in k.replace("{city}", ""):
                    for m in (m for m, o in maps.items() if f"{os.path.basename(path)[:-5]}/{e['name']}" not in o.get("lacks", [])):
                        id = ids["", "shared"] if e["pack"] == "shared" else ids[m, e.get("level", "basic")]
                        plain += 1
                        gone += [f"{id}: {k}"] if not any(k.replace("{city}", m) in held[x] for x in (id, *below(id))) else []
check("files declared by their plain names are there", plain and not gone, f"{plain} looked up; missing: {few(gone)}")

of_a_map = [k for id, keys in held.items() if by_id[id]["city"] for k in keys if k.startswith("public/cities/")]
for m, o in maps.items():
    if o.get("lacks"):
        note(f"{m} may be without", few(o["lacks"], 20))
note("made by a bake", f"{len(made)} files: {few(made)}")
note("files of the maps that no bake makes yet", few(sorted(set(of_a_map) - set(made)), 12))
done()
