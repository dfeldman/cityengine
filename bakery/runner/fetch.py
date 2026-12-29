"""`bake source fetch`: the contents of a source that the store lacks, from assetmgr's bucket.

The indexes of the checkout (indexes/asset-index-*.json) say which file of the bucket has which hash. A data set lies there as one
archive (extra.cityengine: source, snapshot, archive); what another project's index holds is named in extra.cityengine.elsewhere.
Every content is checked against its hash before the store takes it. A sealed file is opened with the key ASSETMGR_SEAL_KEY from
the environment, <checkout>/.env or the file ASSETMGR_ENV_FILE; without the key the rest is fetched and the sealed ones are named.
"""
import glob, os, re, shutil, subprocess, tarfile, tempfile, time, urllib.error, urllib.parse, urllib.request

import store as stores
from recipes import load

KEY = "ASSETMGR_SEAL_KEY"
UNSEAL = os.path.join(os.path.dirname(os.path.abspath(__file__)), "unseal.mjs")
TRIES = 4


class Absent(Exception):
    pass


def seal_key(repo):
    """the key, for the environment of unseal.mjs only: never shown"""
    if os.environ.get(KEY):
        return os.environ[KEY]
    for p in (os.path.join(repo, ".env"), os.environ.get("ASSETMGR_ENV_FILE")):
        if p and os.path.isfile(p):
            with open(p, encoding="utf-8") as f:
                if m := re.search(rf"^\s*(?:export\s+)?{KEY}\s*=\s*[\"']?([0-9a-fA-F]+)", f.read(), re.M):
                    return m[1]
    return None


class Fetch:
    def __init__(self, sources, say=print):
        self.sources, self.store, self.say, self.key = sources, sources.store, say, seal_key(sources.repo)
        config = load(os.path.join(sources.repo, "assetmgr.config.json"))
        disk = config["store"]["type"] == "fs"
        self.bucket = os.path.join(sources.repo, config["store"]["path"]) if disk else config["publicUrl"].rstrip("/")
        self.disk, self.at, self.archives = disk, {}, {}
        for p in sorted(glob.glob(os.path.join(sources.repo, "indexes", "asset-index-*.json"))):
            for a in load(p)["assets"]:
                if a.get("isDeleted") or a.get("isTemp"):
                    continue
                mine = a.get("extra", {}).get("cityengine", {})
                live = [f for f in a["assetFiles"] if not f.get("isDeleted")]
                for f in live:
                    if f["hash"] not in self.at or "sealedName" in self.at[f["hash"]]:   # (an open one is better)
                        self.at[f["hash"]] = f
                for h, name in mine.get("elsewhere", {}).items():
                    self.at.setdefault(h, {"filename": name, "hash": h})
                if mine.get("archive"):
                    self.archives.setdefault((mine["source"], mine["snapshot"]), []).extend(live)

    def source(self, name, snapshot=None):
        about = self.sources.read(name)
        snapshot = snapshot or about.get("use")
        if snapshot not in about.get("snapshots", {}):
            raise SystemExit(f"source {name} has no snapshot {snapshot}")
        files = self.sources.files(name, snapshot)
        self.store.put_json(files, kept=True)
        lacking = {h: p for p, h in files.items() if not self.store.has(h)}
        many, wrong = len(lacking), {}   # {file: what is wrong}
        for h, path in lacking.items():
            if h in self.at:
                wrong[path] = self.take(self.at[h], lambda tmp: self.store.put(tmp, kept=True, known=h))
        for f in self.archives.get((name, snapshot), []):
            if any(not self.store.has(h) for h in lacking):
                wrong[f["filename"]] = self.take(f, lambda tmp: self.unpack(tmp, files, lacking))
        left = [p for h, p in lacking.items() if not self.store.has(h)]
        wrong = {p: why for p, why in wrong.items() if why}
        self.say(f"{name}@{snapshot}: {len(files)} files, {many - len(left)} fetched, {len(left)} missing")
        for why in dict.fromkeys(wrong.values()):
            those = [p for p, w in wrong.items() if w == why]
            self.say(f"  {why}: {', '.join(those[:20])}" + (f" and {len(those) - 20} more" if len(those) > 20 else ""))
        if left and not wrong:
            self.say(f"  in no index of this checkout: {', '.join(left[:20])}")
        return int(bool(left))

    def take(self, f, keep):
        """brings one file of the bucket and hands it to `keep`; what is wrong, or None"""
        sealed = "sealedName" in f
        if sealed and not self.key:
            return f"sealed, and {KEY} is not set (in the environment, .env or the file ASSETMGR_ENV_FILE)"
        with tempfile.TemporaryDirectory(dir=self.store.path("tmp")) as d:
            raw = os.path.join(d, "raw")
            try:
                self.bring(f.get("sealedName", f["filename"]), raw)
                if sealed:
                    r = subprocess.run(["node", UNSEAL, raw, raw + ".open"], env={**os.environ, KEY: self.key}, capture_output=True, text=True)
                    if r.returncode:
                        return r.stderr.strip().splitlines()[-1] if r.stderr.strip() else "cannot be opened"
                    raw += ".open"
                if stores.read_hash(raw) != f["hash"]:
                    return "the bucket has another content under this name"
                keep(raw)
            except Absent:
                return "not in the bucket"
            except (OSError, EOFError, tarfile.TarError) as e:
                return f"could not be fetched ({e})"

    def bring(self, name, to):
        if self.disk:
            src = os.path.join(self.bucket, name)
            if not os.path.isfile(src):
                raise Absent
            shutil.copyfile(src, to)
            return
        for i in range(TRIES):
            try:
                ask = urllib.request.Request(f"{self.bucket}/{urllib.parse.quote(name)}", headers={"User-Agent": "bake-fetch"})
                with urllib.request.urlopen(ask, timeout=60) as r, open(to, "wb") as f:
                    shutil.copyfileobj(r, f, 1 << 20)
                return
            except urllib.error.HTTPError as e:
                if e.code in (403, 404):
                    raise Absent
                if i == TRIES - 1:
                    raise
            except OSError:
                if i == TRIES - 1:
                    raise
            time.sleep(2 ** i)

    def unpack(self, box, files, lacking):
        """the members of an archive that the store lacks; each goes by its own hash, never by its name on the disk"""
        with tarfile.open(box, "r:gz") as tar, tempfile.TemporaryDirectory(dir=self.store.path("tmp")) as d:
            for m in tar:
                h = files.get(m.name)
                if m.isfile() and h in lacking and not self.store.has(h):
                    tmp = os.path.join(d, "member")
                    with tar.extractfile(m) as src, open(tmp, "wb") as dst:
                        shutil.copyfileobj(src, dst, 1 << 20)
                    if stores.read_hash(tmp) == h:
                        self.store.put(tmp, kept=True, known=h)
                    os.remove(tmp)
