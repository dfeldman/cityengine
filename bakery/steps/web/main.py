import hashlib, importlib, os, re
from concurrent.futures import ThreadPoolExecutor
import job

FORMAT = 1
LETTERS = 16   # of the hash, in a name
TILE = re.compile(r"/v3/-?\d+_-?\d+\.json$")   # listed apart: a page needs that list only when it rides
web = importlib.import_module("web-pack")
out, lists = job._job["out"], job.read("lists", "web.json")


def place(key):
    made = os.path.join(job.folder("made"), key)
    return made if os.path.isfile(made) else os.path.join(job.folder("rest"), key)


web.files.bp.source = place
folder, work = os.path.join(out, "files"), os.path.join(os.environ["TMPDIR"], "web")
os.makedirs(folder)
os.makedirs(work)


def settle(path, ext):
    """moves a finished file to its name; the same content twice is one file"""
    with open(path, "rb") as f:
        whole = hashlib.file_digest(f, "sha256").hexdigest()
    name = f"{whole[:LETTERS]}.{ext}"
    os.replace(path, os.path.join(folder, name))
    return name, whole


def one(job):
    i, key = job
    ext = web.ext(os.path.basename(key))
    if "." not in os.path.basename(key):
        raise SystemExit(f"{key}: a file without an ending has no type on the web")
    path = os.path.join(work, f"{i}.{ext}")
    _, size, _, private = web.one((key, path))   # (cleaned of addresses and private paths, and packed)
    return key, size, *settle(path, ext), private


keys = sorted({*lists["all"], *(k for m in lists["maps"].values() for k in m["files"])})
with ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
    done = list(pool.map(one, enumerate(keys)))
if bad := [f"{k}: private words: {w}" for k, _, _, _, w in done if w]:
    raise SystemExit("\n".join(bad[:20]))
known, contents = {}, {}
for key, size, name, whole, _ in done:
    known[key] = size, name
    if contents.setdefault(name, whole) != whole:
        raise SystemExit(f"two contents would be {name}: more letters of the hash are needed")


def paths(names):
    """a file of lines "size name path", for datafs: the size is that of the file unpacked"""
    path = os.path.join(work, "paths.txt")
    web.put(path, "".join("%d %s %s\n" % (*known[k], k) for k in names).encode())
    return settle(path, "txt")[0]


job.write("manifest.json", {
    "format": FORMAT,
    "headers": {e: [web.TYPES.get(e, "application/octet-stream"), "gzip" if e in web.PACKED else ""] for e in sorted({n.rsplit(".", 1)[1] for n in contents} | {"txt"})},
    "all": paths(lists["all"]),
    "maps": {m: {"paths": paths([k for k in o["files"] if not TILE.search(k)]), "tiles": paths([k for k in o["files"] if TILE.search(k)]),
                 "start": [known[k][1] for k in o["start"]]} for m, o in lists["maps"].items()}})
