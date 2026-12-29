import gzip, hashlib, os
from concurrent.futures import ThreadPoolExecutor
import job
from testing import check, done, few, note

files, head, lists = os.path.join(job.folder("tested"), "files"), job.read("tested", "manifest.json"), job.read("lists", "web.json")
there = set(os.listdir(files))


def read(name):
    with open(os.path.join(files, name), "rb") as f:
        return f.read()


def unpacked(name):
    data = read(name)
    return gzip.decompress(data) if head["headers"][name.rsplit(".", 1)[1]][1] == "gzip" else data


wrong = [n for n in sorted(there) if hashlib.sha256(read(n)).hexdigest()[:16] != n.split(".")[0]]
check("each name is the hash of its content", not wrong, f"{len(there)} files; wrong: {few(wrong)}")
strange = [n for n in there if n.rsplit(".", 1)[1] not in head["headers"]]
check("each kind of file has its type", not strange, few(strange))

paths, faults = {}, []
for where, name, want in [("all", head["all"], lists["all"]), *((m, o, lists["maps"][m]["files"]) for m, o in head["maps"].items())]:
    parts = [name] if isinstance(name, str) else [name["paths"], name["tiles"]]
    rows = [l.split(" ", 2) for n in parts for l in unpacked(n).decode().splitlines()]
    faults += [f"{where}: a path twice"] if len({r[2] for r in rows}) != len(rows) else []
    faults += [where] if sorted(r[2] for r in rows) != sorted(want) else []
    paths.update({k: (int(size), n) for size, n, k in rows})
check("the lists of paths hold what the declarations ask for, no more and no less", not faults and head["maps"].keys() == lists["maps"].keys(), few(faults))


def look(item):
    """what is wrong with one path; "cleaned" if the text was"""
    key, (size, name) = item
    if name not in there:
        return key, "no such file"
    data, given = unpacked(name), next(p for p in (os.path.join(job.folder(i), key) for i in ("made", "rest")) if os.path.isfile(p))
    with open(given, "rb") as f:
        same = f.read() == data
    if len(data) != size:
        return key, "another size than its list says"
    if not same:
        return key, "cleaned" if key.rsplit(".", 1)[1] in job.params["cleaned"] and size < os.path.getsize(given) else "differs from what was given"


with ThreadPoolExecutor(8) as pool:
    said = [x for x in pool.map(look, sorted(paths.items())) if x]
bad = [f"{k}: {w}" for k, w in said if w != "cleaned"]
check("behind each path lies the file that was given", not bad, f"{len(paths)} paths; {few(bad)}")
unasked = there - {n for _, n in paths.values()} - {head["all"], *(o[k] for o in head["maps"].values() for k in ("paths", "tiles"))}
check("no file is there that no path leads to", not unasked, few(sorted(unasked)))
start = [f"{m}: {len(o['start'])}" for m, o in head["maps"].items()]
late = [m for m, o in head["maps"].items() if o["start"] != [paths.get(k, (0, ""))[1] for k in lists["maps"][m]["start"]]]
check("what is asked for at the start is what the declarations say, in their order", not late, f"{few(start)}; wrong: {few(late)}")
note("texts without the private paths and addresses in them", few([k for k, w in said if w == "cleaned"]))
done()
