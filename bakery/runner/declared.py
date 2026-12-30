"""What the declarations of the game's files (runtime/data/files) ask for, for the maps of a recipe (`maps`):

  declared:made/PART, declared:checkout/PART     PART: packs (what goes into zips), web (what a browser may ask for), rules (what
                                                 the rules read to find the names)
                                                 PART/PATTERN: only those that fit, such as web/**/*.png
  declared:maps                                  maps.json: {map: {"data": the folder of its data, "lacks": what it may be without}}

`made`: from the bake of a map that is in use, in the record as bake:ID/path. `checkout`: everything else, as it lies there. So
the record says of every file which it was, and a file moves from one to the other by itself when a step begins to make it.
"""
import glob, json, os, re, shutil, subprocess, sys, tempfile

import store as stores

PROGRAM = "bakery/lib/declared.py"
PARTS = ("packs", "web", "rules")


class Declared:
    def __init__(self, store, repo, maps):
        self.store, self.repo, self.maps, self._found = store, repo, maps, None   # maps: as in maps.json

    def in_use(self, m):
        """(ID, {path: hash}) of the bake of a map that is in use, or nothing. One that was made from other files than lie here now is a mistake."""
        id = self.store.read("current", m)
        if not id:
            return None
        bake = self.store.read("bakes", id + ".json")
        inputs = {p: h for p, h in bake["inputs"].items() if ":" not in p.split("/")[0]}
        here = {p: os.path.join(self.repo, p) for p in inputs}
        now = self.store.hash_files([f for f in here.values() if os.path.isfile(f)])
        for p, full in here.items():   # an entry of a table (`hand:TABLE.json#ENTRY`) is in the record as the file TABLE/ENTRY.json
            table, name = os.path.split(full.removesuffix(".json"))
            if full not in now and os.path.isfile(table + ".json") and (text := stores.entry(table + ".json", name)) is not None:
                now[full] = stores.digest(text)
        if old := [p for p, h in inputs.items() if now.get(here[p]) != h]:
            raise SystemExit(f"{id} was made from other files than lie here now ({len(old)}, such as {old[0]}): bake {m} first")
        if gone := [p for p, h in bake["files"].items() if not self.store.has(h)]:
            raise SystemExit(f"{gone[0]} of {id} is no longer in the store: bake {m} again")
        return id, bake["files"]

    def baked(self, path):
        """as `find`, for `baked:`: one file for each map, from its bake in use, or as it lies in the checkout if none makes it"""
        out, before, lie = {}, {}, {}
        for m in self.maps:
            p = path.replace("{map}", m)
            id, files = self.in_use(m) or (None, {})
            if p in files:
                out[p], before[p] = files[p], f"bake:{id}/"
            elif os.path.isfile(full := os.path.join(self.repo, p)):
                out[p], before[p], lie[p] = self.store.hash_file(full), "", full
            else:
                raise SystemExit(f"{m}: no file {p}, neither from a bake nor in the checkout")
        return before.get, out, lie

    def from_bakes(self):
        """{path: (hash, ID)} of the bakes in use"""
        out = {}
        for m in self.maps:
            made = self.in_use(m)
            if not made:   # not baked here yet: all as it lies in the checkout, if the old post-bake calls it right
                old = os.path.join(self.repo, "runtime/tools/postbake.py")
                if os.path.isfile(old) and (said := subprocess.run([sys.executable, old, "--check", m], capture_output=True, text=True)).returncode:
                    raise SystemExit(f"{m} has no bake, and its old post-bake is not right:\n{(said.stdout + said.stderr).strip()[-1500:]}")
                continue
            id, files = made
            for p, h in files.items():
                if out.setdefault(p, (h, id))[0] != h:
                    raise SystemExit(f"{out[p][1]} and {id} make {p}, and not the same")
        return out

    def look(self):
        if self._found:
            return self._found
        if not self.maps:
            raise SystemExit("the recipe names no \"maps\"")
        made = self.from_bakes()
        work = tempfile.mkdtemp(prefix="declared-", dir=self.store.path("tmp"))
        try:
            ask = {"repo": self.repo, "view": os.path.join(work, "view"), "maps": self.maps, "over": {p: self.store.object(h) for p, (h, _) in made.items()}}
            done = subprocess.run([sys.executable, "-B", os.path.join(self.repo, PROGRAM)], input=json.dumps(ask), capture_output=True, text=True)
        finally:
            shutil.rmtree(work, ignore_errors=True)   # (it holds links; what they lead to stays)
        if done.returncode:
            raise SystemExit("the declared files: " + done.stderr.strip()[-1500:])
        self._found = {**json.loads(done.stdout), "made": made}
        if left := self._found["left"]:
            print(f"  left out: {len(left)} old files that the bakes do not make any more, such as {left[0]}")
        return self._found

    def find(self, rest):
        """(what stands before a name in the record, {name: hash}, {name: where it lies}) as the other kinds of inputs.py"""
        if rest == "maps":
            return "declared:", {"maps.json": stores.hash_json(self.maps)}, {}
        side, _, part = rest.partition("/")
        part, _, pattern = part.partition("/")
        if side not in ("made", "checkout") or part not in PARTS:
            raise SystemExit(f"declared:{rest} must be declared:maps or declared:made/ or checkout/ and one of {', '.join(PARTS)}")
        f = self.look()
        if part != "rules" and f["errors"]:
            raise SystemExit("the declared files:\n  " + "\n  ".join(list(dict.fromkeys(f["errors"]))[:20]))
        fits = re.compile(glob.translate(pattern or "**", recursive=True, include_hidden=True, seps="/")).match
        if side == "made":
            made = {k: f["made"][k] for k in f[part] if k in f["made"] and fits(k)}
            return (lambda k: f"bake:{made[k][1]}/"), {k: h for k, (h, _) in made.items()}, {}
        def place(k):
            kit = next((x for x in f["kits"] if k.startswith(x)), None)
            return os.path.join(f["kits"][kit], k[len(kit):]) if kit else os.path.join(self.repo, k)
        lie = {k: place(k) for k in f[part] if k not in f["made"] and fits(k)}
        if gone := [k for k, p in lie.items() if not os.path.isfile(p)]:
            raise SystemExit(f"declared, but not there: {', '.join(gone[:5])}")
        hashes = self.store.hash_files(list(lie.values()))
        return "", {k: hashes[p] for k, p in lie.items()}, lie
