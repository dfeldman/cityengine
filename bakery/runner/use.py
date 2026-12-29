"""`bake use`: puts the files of a bake at their places in the checkout, and takes them back.

used/<checkout>-<map>.json    what the last `use` put there, and the list to go back to
replaced/<map>-<time>.json    what was there before, as {path: hash, {"link": ...} or null}; contents in kept/

What this did not put there itself is saved before it is touched, and never just deleted. The record is written before the first
file changes, with the old one beside it (`old`), so a run that was cut off can be run again.
"""
import datetime, os

import assets, store as stores


def record(repo, map_name):
    return "used", f"{stores.digest(os.path.realpath(repo).encode())[:8]}-{map_name}.json"


def place(repo, path):
    """(folder, path in it) of a file of the game: `kits/NAME/...` lies in that repository of bakery/kits.txt, where the game looks for it"""
    parts = path.split("/", 2)
    if parts[0] == "kits" and len(parts) == 3:
        for name, home, _ in assets.kits(repo):
            if name == parts[1]:
                return home, parts[2]
    return repo, path


def at(repo, path):
    return os.path.join(*place(repo, path))


def state(store, repo, paths):
    """{path: hash, {"link": where to} or None}"""
    full = {p: at(repo, p) for p in paths}
    hashes = store.hash_files([f for f in full.values() if os.path.isfile(f) and not os.path.islink(f)])
    return {p: {"link": os.readlink(f)} if os.path.islink(f) else hashes.get(f) for p, f in full.items()}


def in_the_way(repo, path):
    """files where a folder must be, or all files in a folder where a file must be"""
    root, inside = place(repo, path)
    before, parts = path[:len(path) - len(inside)], inside.split("/")
    for n in range(1, len(parts)):
        above = os.path.join(root, *parts[:n])
        if os.path.lexists(above) and not os.path.isdir(above):
            return [before + "/".join(parts[:n])]
    full = os.path.join(root, inside)
    if not os.path.isdir(full) or os.path.islink(full):
        return []
    links = [os.path.join(d, b) for d, below, _ in os.walk(full) for b in below if os.path.islink(os.path.join(d, b))]
    return [before + os.path.relpath(f, root) for f in links + [os.path.join(d, n) for d, _, names in os.walk(full) for n in names]]


def check_places(repo, paths, links):
    """no file may land outside the checkout: never by `..`; in a kit beside it, or through a linked folder, only with `links`"""
    real = os.path.realpath(repo)
    for folder in sorted({os.path.dirname(p) for p in paths}):
        to = os.path.realpath(os.path.dirname(at(repo, folder + "/x")))
        if os.path.normpath(folder).split("/")[0] == ".." or os.path.isabs(folder):
            raise SystemExit(f"{folder} is outside the checkout")
        if to != real and not to.startswith(real + os.sep) and not links:
            raise SystemExit(f"{folder} leads out of this checkout, to {to}. Nothing was changed; --through-links writes there")


def remove(repo, path):
    """a file, and the folders that are empty without it"""
    root, inside = place(repo, path)
    full = os.path.join(root, inside)
    if os.path.lexists(full):
        os.remove(full)
    up = os.path.dirname(full)
    while up != root and os.path.isdir(up) and not os.path.islink(up) and not os.listdir(up):
        os.rmdir(up)
        up = os.path.dirname(up)


def write(store, repo, path, what):
    """beside its place first, then moved there: whole or not at all"""
    full = at(repo, path)
    for d, _, _ in list(os.walk(full, topdown=False)) if os.path.isdir(full) and not os.path.islink(full) else []:
        os.rmdir(d)   # (empty by now)
    os.makedirs(os.path.dirname(full), exist_ok=True)
    tmp = full + ".bake-tmp"
    if os.path.lexists(tmp):
        os.remove(tmp)
    if isinstance(what, dict):
        os.symlink(what["link"], tmp)
    else:
        stores.copy(store.object(what), tmp)
        os.chmod(tmp, 0o644)
        os.utime(tmp)   # new here, whatever the date in the store
    os.replace(tmp, full)


def change(store, repo, map_name, want, bake, links, after=None):
    """Makes the checkout as `want` says ({path: content or None}). `after`: the record to leave, for the way back"""
    where = record(repo, map_name)
    used = store.read(*where)
    check_places(repo, want, links)
    lost = [p for p, x in want.items() if isinstance(x, str) and not store.has(x)]
    if lost:
        raise SystemExit(f"{len(lost)} files are no longer in the store: {', '.join(lost[:3])}. Bake it again")
    ours = [used["files"], used.get("old", {})] if used else []
    mine = lambda p, x: any(f.get(p) == x for f in ours)
    want = dict(want)
    for p in [p for p, x in want.items() if x is not None]:
        want.update({w: None for w in in_the_way(repo, p) if want.get(w) is None})
    blocking = {w for p, x in want.items() if x is not None for w in in_the_way(repo, p)}
    now = state(store, repo, want)
    foreign = [p for p, x in now.items() if x is not None and not mine(p, x)]
    if used:   # a file the last `use` put there, and somebody changed: his, and it stays, unless it is in the way
        want = {p: x for p, x in want.items() if x is not None or p not in foreign or p in blocking}
        now = {p: now[p] for p in want}
    saved = used["replaced"] if used else None
    if not used or any(p in want and want[p] != now[p] for p in foreign):
        with store.many():
            for p, x in now.items():
                if isinstance(x, str):
                    store.put(store.object(x) if store.has(x) else at(repo, p), kept=True, known=x)
        saved = f"{map_name}-{datetime.datetime.now():%Y%m%d-%H%M%S-%f}.json"
        store.write({"map": map_name, "repo": repo, "before": bake, "used": used, "files": now}, "replaced", saved)
    todo = {p: x for p, x in want.items() if now[p] != x}
    files = {p: x for p, x in want.items() if x is not None}
    new = {"map": map_name, "repo": repo, "bake": bake, "replaced": used["replaced"] if after is not None else saved, "files": files}
    old = {p: x for f in reversed(ours) for p, x in f.items()}
    store.write({**new, "old": old}, *where)
    for p in sorted(p for p, x in todo.items() if x is None):
        remove(repo, p)
    for p, x in todo.items():
        if x is not None:
            write(store, repo, p, x)
    if after is None:
        store.write(new, *where)
    elif after:
        store.write(after, *where)
    else:
        os.remove(store.path(*where))
    return {"written": sum(x is not None for x in todo.values()), "deleted": sum(x is None for x in todo.values()), "same": len(want) - len(todo),
            "saved": store.path("replaced", saved) if saved and saved != (used or {}).get("replaced") else None}


def use(store, bake, repo, links=False):
    used = store.read(*record(repo, bake["map"])) or {"files": {}}
    gone = {**used["files"], **used.get("old", {})}
    return change(store, repo, bake["map"], {**{p: None for p in gone}, **bake["files"]}, bake["id"], links)


def back(store, map_name, repo, links=False):
    used = store.read(*record(repo, map_name))
    if not used:
        raise SystemExit(f"no bake of {map_name} is in use in {repo}: there is nothing to put back")
    was = store.read("replaced", used["replaced"])
    if not was:
        raise SystemExit(f"the list {used['replaced']} is gone from {store.path('replaced')}")
    gone = {**used["files"], **used.get("old", {})}
    return change(store, repo, map_name, {**{p: None for p in gone}, **was["files"]}, f"back from {used['bake']}", links, after=was["used"] or {})
