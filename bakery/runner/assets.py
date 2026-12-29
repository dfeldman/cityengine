"""Made assets: what an AI model, a person or a long render made once. They stand in assetmgr's indexes, indexes/asset-index-*.json
(assetmgr, docs/SCHEMA.md), of this checkout or of a kit beside it (bakery/kits.txt), and their contents are taken into kept/ of the store when a bake first reads them. Nothing is downloaded.
"""
import fnmatch, glob, os

import packages
from recipes import BAKERY, load

WHICH = {"all": lambda f: True, "prod": lambda f: f.get("isProd"), "source": lambda f: f.get("isSource")}


def kits(repo):
    """[(name, folder, [where its tools put a file])] of the repositories beside this one that have indexes too; <NAME>_DIR says where another copy is"""
    out, path = [], os.path.join(BAKERY, "kits.txt")
    if not os.path.exists(path):
        return out
    with open(path, encoding="utf-8") as f:
        lines = f.read().split("\n")
    for line in lines:
        name, *places = line.split("#")[0].split() or [""]
        if name:
            out.append((name, os.environ.get(name.upper() + "_DIR") or os.path.join(os.path.dirname(packages.main(repo)), name), places))
    return out


class Assets:
    def __init__(self, store, repo):
        self.store, self.repo, self._read, self._homes = store, repo, {}, {}

    def path(self, name):
        """the file of an index; notes whose it is"""
        for _, home, places in [("", self.repo, []), *kits(self.repo)]:
            path = os.path.join(home, "indexes", f"asset-index-{name}.json")
            if os.path.exists(path):
                self._homes[name] = home, places
                return path
        raise SystemExit(f"no asset index {name} (indexes/asset-index-{name}.json, here or in a kit of bakery/kits.txt)")

    def index(self, name):
        """{id: asset with the index's defaults under it}"""
        if name not in self._read:
            path = self.path(name)
            o = load(path)
            if o.get("format") != "assetmgr-index/1" or o.get("name") != name:
                raise SystemExit(f"{os.path.relpath(path, self.repo)}: not an assetmgr index with the name {name}")
            self._read[name] = {a["id"]: {**o.get("defaults", {}), **a} for a in o["assets"]}
        return self._read[name]

    def find(self, index, id, which, take):
        """{"<id>/<filename>": hash} of the assets that fit; `take`: see that their contents are in kept/"""
        all, out, lost = self.index(index), {}, []
        if "*" not in id:
            if id not in all:
                raise SystemExit(f"asset index {index} has no {id}")
            if gone := [k for k in ("isDeleted", "isTemp") if all[id].get(k)]:
                raise SystemExit(f"asset {index}/{id} may not be used: {gone[0]}")
        for a in (a for k, a in all.items() if (fnmatch.fnmatchcase(k, id) if "*" in id else k == id)):
            for f in a.get("assetFiles", []):
                if a.get("isDeleted") or a.get("isTemp") or f.get("isDeleted") or not WHICH[which](f):
                    continue
                name = f"{a['id']}/{f['filename']}"
                out[name] = f["hash"]
                if fault := self.fetch(index, a, f, take):
                    lost.append(f"{index}/{name}: {fault}")
        if lost:
            raise SystemExit(f"{len(lost)} asset files are not here:\n  " + "\n  ".join(lost[:5]) + "\nnpx assetmgr download gets them")
        return out

    def places(self, index, asset, f):
        """where assetmgr and the tools before it put a file"""
        home, patterns = self._homes[index]
        out = [f["localPath"]] if f.get("localPath") else []
        for x in (asset.get("extra") or {}).values():
            if isinstance(x, dict) and isinstance(x.get("path"), str):
                out += [x["path"], "data/" + x["path"], "public/" + x["path"]]
        out.append(os.path.join("assets", asset.get("folder", ""), f["filename"]))
        for p in patterns:
            out += glob.glob(p.replace("{id}", glob.escape(asset["id"])).replace("{lod}", str(f.get("lod", ""))), root_dir=home)
        return [os.path.join(home, p) for p in out]

    def fetch(self, index, asset, f, take):
        """what is wrong, or nothing"""
        h, other = f["hash"], []
        if self.store.is_kept(h):
            return ""
        for p in ([self.store.object(h)] if self.store.has(h) else self.places(index, asset, f)):
            if os.path.isfile(p):
                if self.store.hash_file(p) == h:
                    if take:
                        self.store.put(p, kept=True, known=h)
                    return ""
                other.append(os.path.relpath(p, self.repo))
        return f"{', '.join(other)} has other contents" if other else "not in the store, nor at " + os.path.join("assets", asset.get("folder", ""), f["filename"])

    def about(self, index, id):
        """what the credits need, as it is today"""
        return {k: v for k, v in self.index(index)[id].items() if k not in ("assetFiles", "assetKeywords", "extra", "requires")}
