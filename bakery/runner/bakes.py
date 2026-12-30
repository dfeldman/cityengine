"""A finished bake: which content stands at which path of the game, what it was made from, and its ID.

The ID is the map, a running number and the start of a hash over the files and the inputs: vienna-43-7f3a9c21. The same files
from the same inputs are the same bake and get no new ID. bakes/<id>.json never changes. How it was made stands in
bakes/<id>.made.jsonl: each step with its code, programs, parameters and input files, all with hashes; a new line when the same
files came out of other code, or when what is known of a source or an asset (maker, licence ...) was written down anew: `origins`
names a content of the store with all of that as it was at the time. Both are kept for good, also when the files themselves are cleaned away.
"""
import datetime, filecmp, json, os, re, shutil, subprocess

import store as stores

ID = re.compile(r"^(.+)-(\d+)-([0-9a-f]{8})$")


def git(repo, *args):
    return subprocess.run(["git", "-C", repo, *args], capture_output=True, text=True).stdout.strip()


def finish(engine):
    s, files = engine.store, {}
    for product, folder in engine.recipe.get("game", {}).items():
        for name, h in engine.done[product].files.items():
            path = os.path.normpath(os.path.join(folder.replace("{map}", engine.map), name))
            if path in files:
                raise SystemExit(f"two products make {path}")
            files[path] = h
    files, inputs = dict(sorted(files.items())), dict(sorted(engine.inputs.used.items()))
    whole = stores.hash_json({"map": engine.map, "files": files, "inputs": inputs})
    known = [i for i in ids(s) if ID.match(i)[1] == engine.map]
    id = next((i for i in known if s.read("bakes", i + ".json")["hash"] == whole), None)
    if not id:
        id = f"{engine.map}-{max([int(ID.match(i)[2]) for i in known], default=0) + 1}-{whole[:8]}"
        s.write({"id": id, "map": engine.map, "hash": whole, "files": files, "inputs": inputs,
                 "intermediates": sorted(set(engine.done) - set(engine.recipe.get("game", {})))}, "bakes", id + ".json")
    origins = s.put_json(engine.inputs.origins)
    steps = {p.slot: p.record() for p in engine.parts}
    log = s.path("bakes", id + ".made.jsonl")
    before = makings(s, id)[-1] if os.path.exists(log) else None
    if not before or (before["steps"], before.get("origins")) != (steps, origins):
        made = {"at": datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds"), "commit": git(engine.repo, "rev-parse", "HEAD"),
                "uncommitted": bool(git(engine.repo, "status", "--porcelain", "--", "bakery", "runtime/data", "runtime/tools/postbake")), "origins": origins, "steps": steps}
        with open(log, "a", encoding="utf-8") as f:
            f.write(json.dumps(made, ensure_ascii=False) + "\n")
    s.write(id, "current", engine.map)
    return id, s.read("bakes", id + ".json")


def ids(store):
    return sorted(n[:-5] for n in os.listdir(store.path("bakes")) if n.endswith(".json") and ID.match(n[:-5]))


def get(store, name):
    """a bake by its ID, or the current one of a map"""
    id = name if ID.match(name) and store.read("bakes", name + ".json") else store.read("current", name)
    if not id:
        raise SystemExit(f"no bake {name} in {store.root}")
    return store.read("bakes", id + ".json")


def compare(store, bake, root):
    """[(path, what is wrong)] against the files that lie in the game's folders now"""
    out = []
    for path, h in bake["files"].items():
        there = os.path.join(root, path)
        if not os.path.isfile(there):
            out.append((path, "not there"))
        elif not filecmp.cmp(there, store.object(h), shallow=False):
            out.append((path, "differs"))
    return out


def makings(store, id):
    with open(store.path("bakes", id + ".made.jsonl"), encoding="utf-8") as f:
        return [json.loads(line) for line in f if line.strip()]


def trace(store, bake):
    """the last making of a bake with every tree opened to {file: hash}"""
    made = makings(store, bake["id"])[-1]
    steps = {slot: {**s, "code": store.tree(s["code"]), "files": store.tree(s["files"]), "inputs": {k: store.tree(h) for k, h in s["inputs"].items()}}
             for slot, s in made["steps"].items()}
    origins = store.tree(made["origins"]) if made.get("origins") else None
    return {"id": bake["id"], "map": bake["map"], **{k: made[k] for k in ("at", "commit", "uncommitted")}, "files": bake["files"], "inputs": bake["inputs"], "origins": origins, "steps": steps}


def makers(record, path):
    """the steps behind one file of the game, the one that wrote it first; then the tests of what they made"""
    h = record["files"].get(path)
    if not h:
        raise SystemExit(f"{record['id']} has no file {path}")
    out = behind(record, [slot for slot, s in record["steps"].items() if h in s["files"].values() and "result" not in s][-1:])
    return out + [o for o, s in record["steps"].items() if "result" in s and any(record["steps"][x]["files"] == s["inputs"].get("tested") for x in out)]


def behind(record, slots):
    """these steps and all that made what they read"""
    todo, out = list(slots), []
    while todo:
        slot = todo.pop(0)
        if slot in out:
            continue
        out.append(slot)
        for tree in record["steps"][slot]["inputs"].values():
            # (a file is enough: an input may take only some of a product's, `product:map/index.json`)
            todo += [o for o, s in record["steps"].items() if "result" not in s and any(s["files"].get(p) == h for p, h in tree.items())]
    return out


def differences(a, b):
    """{"files": [(path, word)], "inputs": ...} from bake a to bake b"""
    def of(x, y):
        return [(p, "new" if p not in x else "gone" if p not in y else "changed") for p in sorted({**x, **y}) if x.get(p) != y.get(p)]
    return {k: of(a[k], b[k]) for k in ("files", "inputs")}


def lay(store, bake, folder):
    store.lay_out(stores.Tree(bake["files"]), folder)


def clean(store, everything=False, do=False):
    """Deletes intermediates: results that no current bake uses (everything: all results), and the files of older bakes.
    The record of every bake stays, with the lists and the code it names. kept/ is not even looked at.
    Returns (files, bytes, what it does not know and left alone)."""
    current = {store.read("current", m) for m in os.listdir(store.path("current"))}
    keys, needed = set(), set()
    for id in ids(store):
        made = makings(store, id)
        needed |= {m["origins"] for m in made if m.get("origins")}
        for s in (s for m in made for s in m["steps"].values()):
            needed |= {s["code"], s["files"], *s["inputs"].values(), *store.tree(s["code"]).values()}
        needed |= {h for p, h in store.read("bakes", id + ".json")["inputs"].items() if p.startswith("runtime/data/")}
        if id in current:
            needed |= set(store.read("bakes", id + ".json")["files"].values())
            keys |= {s["key"] for s in made[-1]["steps"].values()}
    drop, strange = [], []
    for name in os.listdir(store.path("actions")):
        if not everything and name[:-5] in keys:
            needed |= set(store.read("actions", name)["files"].values())
        else:
            drop.append(store.path("actions", name))
    for d, _, names in os.walk(store.path("objects")):
        for n in names:
            if not re.fullmatch(r"[0-9a-f]{64}", n):
                strange.append(os.path.join(d, n))
            elif n not in needed:
                drop.append(os.path.join(d, n))
    size = sum(os.path.getsize(p) for p in drop)
    left = [store.path("tmp", n) for n in os.listdir(store.path("tmp"))]
    if do:
        for p in drop:
            os.remove(p)
        for p in left:
            shutil.rmtree(p, ignore_errors=True) if os.path.isdir(p) else os.remove(p)
    return len(drop), size, strange
