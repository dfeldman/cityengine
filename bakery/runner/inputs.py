"""Finds the files a step reads from outside the bake, by what `reads` in its step.json says:

  data:PATTERN         hand-written data, port/data
  map:PATTERN          the map as the old bake left it
  source:NAME/PATTERN  the snapshot in use of a source (sources.py)
  asset:INDEX/ID       a made asset, or many with * (assets.py)
  index:INDEX          assetmgr's index itself, INDEX.json: for a table made of what it says
  baked:PATH           {map} in it: this file of the game for each map in `maps`, from the bake in use or the checkout (declared.py)
  declared:...         what the declarations of the game's files ask for (declared.py)

{data} and {map} are replaced (in a source {map} is the recipe's `place`, if it has one, and {place} is that everywhere); a ? at the end: may be absent. Every file is noted under the name it has in the record of the bake.
"""
import glob, json, os

import store as stores
from assets import Assets
from declared import Declared
from sources import Sources


class Inputs:
    def __init__(self, store, repo, map_name, data, take=True, maps=None, place=None):
        self.store, self.repo, self.map, self.data, self.take = store, repo, map_name, data, take
        self.place = place or map_name   # where the map lies: {place} in data, and its folder in sources that keep one for each
        self.sources, self.assets = Sources(store, repo), Assets(store, repo)
        self.declared = Declared(store, repo, maps or {})
        self.used = {}      # name in the record: hash
        self.origins = {}   # source:NAME@SNAPSHOT or asset:INDEX/ID: who made it, licence and so on
        self._found = {}

    def roots(self):
        return {"data": os.path.join(self.repo, "port/data"), "map": os.path.join(self.repo, "public/cities", self.map, "v3")}

    def find(self, spec, where):
        """(tree, [what stands before a path of the tree in the record])"""
        known = json.dumps(spec, sort_keys=True)
        if known not in self._found:
            files, origin, before = {}, {}, []
            for pattern in spec["from"] if isinstance(spec["from"], list) else [spec["from"]]:
                kind, _, rest = pattern.partition(":")
                optional = rest.endswith("?")
                rest = rest.rstrip("?").replace("{data}", self.data).replace("{place}", self.place).replace("{map}", self.place if kind == "source" else "{map}" if kind == "baked" else self.map)
                try:
                    prefix, found, lie = getattr(self, "_" + kind, self._place)(kind, rest, spec)
                except SystemExit as e:
                    raise SystemExit(f"{where}: {e}")
                if not found and not optional:
                    raise SystemExit(f"{where}: no file {os.path.join(prefix, rest) if kind in self.roots() else pattern}")
                for name, h in found.items():
                    if files.setdefault(name, h) != h:
                        raise SystemExit(f"{where}: two different files would be {name} in one input ({', '.join(before)}, {pattern})")
                    self.used[(prefix(name) if callable(prefix) else prefix) + name] = h
                origin.update(lie or {})
                before += sorted({prefix(n) for n in found}) if callable(prefix) else [prefix]
            self._found[known] = stores.Tree(files, origin), before
        return self._found[known]

    def _place(self, kind, rest, spec):
        root = self.roots()[kind]
        found = [p for p in sorted(glob.glob(os.path.join(root, rest), recursive=True)) if os.path.isfile(p)]
        hashes, name = self.store.hash_files(found), lambda p: os.path.relpath(p, root)
        return os.path.relpath(root, self.repo) + "/", {name(p): hashes[p] for p in found}, {name(p): p for p in found}

    def _source(self, kind, rest, spec):
        name, _, pattern = rest.partition("/")
        shot, found = self.sources.find(name, pattern)
        self.origins[f"source:{name}@{shot}"] = self.sources.about(name, shot)
        return f"source:{name}@{shot}/", found, None

    def _asset(self, kind, rest, spec):
        index, _, id = rest.partition("/")
        found = self.assets.find(index, id, spec.get("files", "all"), self.take)
        for id in {n.split("/")[0] for n in found}:
            self.origins[f"asset:{index}/{id}"] = self.assets.about(index, id)
        return f"asset:{index}/", found, None

    def _index(self, kind, rest, spec):
        path = self.assets.path(rest)
        return "index:", {rest + ".json": self.store.hash_file(path)}, {rest + ".json": path}

    def _baked(self, kind, rest, spec):
        return self.declared.baked(rest)

    def _declared(self, kind, rest, spec):
        if rest == "maps" and self.take:
            self.store.put_json(self.declared.maps)
        return self.declared.find(rest)
