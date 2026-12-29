"""Sources: files somebody else made, downloaded and kept unchanged. Who made them, under which licence and when they were fetched
stands in bakery/sources/<name>.json, written by hand but for its snapshots (README.md, "A source"). The contents, and the list
of each snapshot's files, lie in kept/ of the store. The list lies in bakery/sources/trees/ too, in git, so that another machine
knows what to fetch (fetch.py).
"""
import datetime, glob, os, re

import store as stores
from recipes import load, without_notes

TEXTS = ("name", "what", "maker", "license", "credit", "url")
MUST = ("name", "maker", "license", "url", "redistribute")
SNAPSHOT_KEYS = {"accessed": str, "tree": str, "files": int, "bytes": int, "note": str}
NAME = re.compile(r"[\w.-]+")


def is_date(s):
    try:
        return bool(re.fullmatch(r"\d{4}-\d\d-\d\d", s) and datetime.date.fromisoformat(s))
    except ValueError:
        return False


def faults(o, name):
    """what is wrong with a source as written down"""
    if not isinstance(o, dict):
        return ["it must be an object"]
    out = [f'"{k}" is missing' for k in MUST if o.get(k) in (None, "")]
    out += [f"unknown {k}" for k in o if k not in (*TEXTS, "redistribute", "use", "snapshots")]
    out += [f'"{k}" must be a text' for k in (*TEXTS, "use") if not isinstance(o.get(k, ""), str)]
    if not isinstance(o.get("redistribute", True), bool):
        out.append('"redistribute" must be true or false')
    if o.get("name") and o["name"] != name:
        out.append(f'it says its name is "{o["name"]}"')
    shots = o.get("snapshots", {})
    if not isinstance(shots, dict) or not all(isinstance(s, dict) for s in shots.values()):
        return [*out, '"snapshots" must be {name: {...}}']
    for n, s in shots.items():
        out += [f'snapshot {n}: "{k}" is missing' for k in ("accessed", "tree") if not s.get(k)]
        out += [f"snapshot {n}: unknown {k}" for k in s if k not in SNAPSHOT_KEYS]
        out += [f'snapshot {n}: "{k}" is of the wrong type' for k, t in SNAPSHOT_KEYS.items() if k in s and not isinstance(s[k], t)]
        if isinstance(s.get("accessed"), str) and s["accessed"] and not is_date(s["accessed"]):
            out.append(f'snapshot {n}: "accessed" must be a date, 2026-01-31')
    if o.get("use") and o["use"] not in shots:
        out.append(f'"use" names {o["use"]}, which is no snapshot of it')
    return out


def walk(folder, say, inside=()):
    """(path in the tree, where it lies) of every file; a linked folder is followed, and said"""
    real = os.path.realpath(folder)
    if real in inside:
        raise SystemExit(f"{folder} is a link to a folder it lies in")
    for e in sorted(os.scandir(folder), key=lambda e: e.name):
        if e.is_dir():
            if e.is_symlink():
                say(f"  {e.path} is a link: the files of {os.path.realpath(e.path)} are taken")
            for name, p in walk(e.path, say, (*inside, real)):
                yield f"{e.name}/{name}", p
        elif not e.is_file():
            raise SystemExit(f"{e.path} is a broken link or no plain file")
        elif e.name != ".DS_Store":
            yield e.name, os.path.realpath(e.path)


class Sources:
    def __init__(self, store, repo):
        self.store, self.folder, self.repo, self._read = store, os.path.join(repo, "bakery", "sources"), repo, {}

    def names(self):
        return sorted(os.path.basename(p)[:-5] for p in glob.glob(os.path.join(self.folder, "*.json")))

    def path(self, name):
        return os.path.join(self.folder, name + ".json")

    def read(self, name):
        if name not in self._read:
            if not NAME.fullmatch(name) or not os.path.exists(self.path(name)):
                raise SystemExit(f"no source {name} (bakery/sources/{name}.json)")
            o = without_notes(load(self.path(name)))
            if bad := faults(o, name):
                raise SystemExit(f"bakery/sources/{name}.json: " + "; ".join(bad))
            self._read[name] = o
        return self._read[name]

    def tree_path(self, name, snapshot):
        return os.path.join(self.folder, "trees", f"{name}@{snapshot}.json")

    def note_tree(self, name, snapshot):
        """the list of a snapshot's files, the very bytes the store has, into the checkout"""
        p, src = self.tree_path(name, snapshot), self.store.object(self.read(name)["snapshots"][snapshot]["tree"])
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(src, "rb") as f:
            data = f.read()
        with open(p, "wb") as f:
            f.write(data)

    def files(self, name, snapshot):
        h = self.read(name)["snapshots"][snapshot]["tree"]
        try:
            return self.store.tree(h)
        except stores.Damaged:
            if os.path.isfile(p := self.tree_path(name, snapshot)) and stores.read_hash(p) == h:
                return load(p)
            raise SystemExit(f"source {name}: the list of snapshot {snapshot} is not in the store {self.store.root}")

    def find(self, name, pattern):
        """(snapshot in use, {path: hash}) of the files that fit"""
        use = self.read(name).get("use")
        if not use:
            raise SystemExit(f'source {name}: no snapshot is in use ("use" in bakery/sources/{name}.json)')
        fits = re.compile(glob.translate(pattern, recursive=True, include_hidden=True, seps="/")).match
        found = {p: h for p, h in self.files(name, use).items() if fits(p)}
        if lost := [p for p, h in found.items() if not self.store.has(h)]:
            raise SystemExit(f"source {name}@{use}: {len(lost)} files are missing from the store or damaged: {', '.join(lost[:5])}. Add them again (bake source add {name} {use} PATH... --more)")
        return use, found

    def about(self, name, snapshot):
        """what the credits need, as it is today"""
        s = self.read(name)
        return {k: v for k, v in s.items() if k not in ("snapshots", "use")} | {"snapshot": snapshot, **s["snapshots"][snapshot]}

    def add(self, name, snapshot, paths, accessed=None, more=False, say=print):
        self.read(name)   # (is it sound?)
        o = load(self.path(name))
        old = o.setdefault("snapshots", {}).get(snapshot)
        if old and not more:
            raise SystemExit(f"source {name} has a snapshot {snapshot}; --more adds files to it")
        if more and not old:
            raise SystemExit(f"source {name} has no snapshot {snapshot} to add to")
        if not NAME.fullmatch(snapshot):
            raise SystemExit(f"{snapshot}: a snapshot's name has letters, digits, . _ and - only")
        if accessed and not is_date(accessed):
            raise SystemExit(f"--accessed {accessed}: must be a date, 2026-01-31")
        found = []
        for p in paths:
            if not os.path.exists(p):
                raise SystemExit(f"{p} is not there")
            found += walk(p, say) if os.path.isdir(p) else [(os.path.basename(p), os.path.realpath(p))]
        if not found:
            raise SystemExit("no files there")
        files = dict(self.files(name, snapshot)) if old else {}
        with self.store.many():
            hashes = self.store.hash_files(dict.fromkeys(p for _, p in found))
        for path, p in found:
            if files.setdefault(path, hashes[p]) != hashes[p]:
                raise SystemExit(f"{path}: two different files for one place in {name}@{snapshot}. Nothing was changed")
        todo = list(hashes.items())
        for i in range(0, len(todo), 500):   # (in parts, so that a bake beside this one can write too)
            with self.store.many():
                for p, h in todo[i:i + 500]:
                    self.store.put(p, kept=True, known=h)
        tree = self.store.put_json(files, kept=True)
        size = sum(os.path.getsize(self.store.object(h)) for h in files.values())
        o["snapshots"][snapshot] = {**(old or {}), "accessed": accessed or (old or {}).get("accessed") or datetime.date.today().isoformat(),
                                    "tree": tree, "files": len(files), "bytes": size}
        if not o.get("use"):
            o["use"] = snapshot
        stores.save(self.path(name), o)
        self._read.pop(name)
        self.note_tree(name, snapshot)
        return o

    def check(self, name):
        """[(snapshot, path, what is wrong)]; reads every byte, whatever files.db remembers"""
        out = []
        for shot in self.read(name).get("snapshots", {}):
            files = self.files(name, shot)
            whole = dict(zip(dict.fromkeys(files.values()), stores.side_by_side(self._whole, list(dict.fromkeys(files.values())))))
            out += [(shot, p, whole[h]) for p, h in files.items() if whole[h]]
        return out

    def _whole(self, h):
        p = self.store.path("kept", h[:2], h)
        return "missing" if not os.path.isfile(p) else "" if stores.read_hash(p) == h else "damaged"
