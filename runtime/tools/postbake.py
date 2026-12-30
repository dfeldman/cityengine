#!/usr/bin/env python3
"""Post-bake: small steps that add to a baked city what the bake does not give.

  python3 runtime/tools/postbake.py CITY|all [STEP ...]
  python3 runtime/tools/postbake.py --check CITY|all  says which files are missing or outdated (post/stamp.json); exit 1 if any
  python3 runtime/tools/postbake.py MAP --as CITY     the map dressed as another city, for a look (tools/postbake/dress.py)

A step is a file in tools/postbake/ with run(ctx), named in STEPS below. It reads the bake and runtime/data, and writes
only to public/cities/CITY/post/. The bake's own files are never changed.
"""
import glob, importlib, json, os, sys

PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CITIES = os.path.join(os.path.dirname(PORT), "public/cities")
sys.path.insert(0, os.path.join(PORT, "tools/postbake"))
import stamp
STEPS = ["places", "city_profile", "language", "surfaces"]   # in the order they run


class Context:
    def __init__(self, city):
        self.city, self.dir = city, os.path.join(CITIES, city)
        self.v3, self.post = os.path.join(self.dir, "v3"), os.path.join(self.dir, "post")
        self.stamps, self.scripts = stamp.read(self.post) or {}, []
        self.index = json.load(open(os.path.join(self.v3, "index.json"), encoding="utf-8"))

    def write(self, name, obj):
        path = os.path.join(self.post, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        data = obj if isinstance(obj, bytes) else json.dumps(obj, ensure_ascii=False, separators=(",", ":")).encode()
        if self.scripts:   # (a map in another dress has no stamp)
            self.stamps[name] = stamp.entry(data, self.scripts)
        self.put(name, path, data)

    def put(self, name, path, data):
        if os.path.exists(path) and open(path, "rb").read() == data:
            return
        with open(path + ".new", "wb") as f:
            f.write(data)
        os.replace(path + ".new", path)
        print(f"{self.city}/post/{name}: {len(data)} bytes")

    def begin(self, step):
        """what every file of this step depends on beside what it reads"""
        here = os.path.join(PORT, "tools/postbake")
        self.scripts = [os.path.join(here, step + ".py"), os.path.join(here, "city_profile.py")]
        if step == "surfaces":
            self.scripts += sorted(glob.glob(os.path.join(here, "surf/*.py"))) + [os.path.join(self.v3, "index.json")] + sorted(glob.glob(os.path.join(PORT, "data/cities", self.city, "profile/*.json")))
        stamp.used.clear()

    def forget(self, name):
        self.stamps.pop(name, None)

    def save_stamp(self):
        text = json.dumps({"files": dict(sorted(self.stamps.items()))}, separators=(",", ":"))
        self.put("stamp.json", os.path.join(self.post, "stamp.json"), text.encode())


def baked():
    return sorted(c for c in os.listdir(CITIES) if os.path.exists(os.path.join(CITIES, c, "v3/index.json")))


def check(cities):
    bad = 0
    for city in cities:
        lines = stamp.faults(os.path.join(CITIES, city, "post"))
        for line in lines[:8]:
            print(f"{city}/post/{line}")
        if lines:
            bad += 1
            print(f"{city}: {len(lines)} file(s) of the post-bake to make again: {stamp.REMEDY} {city}")
    sys.exit(1 if bad else 0)


def main(args):
    if not args:
        return print(__doc__)
    if args[0] == "--check":
        return check(baked() if args[1:] in ([], ["all"]) else args[1:])
    if args[1:2] == ["--as"]:
        return importlib.import_module("dress").run(Context(args[0]), args[2])
    wanted = [s for s in STEPS if not args[1:] or s in args[1:]]
    for city in baked() if args[0] == "all" else [args[0]]:
        ctx = Context(city)
        for step in wanted:
            ctx.begin(step)
            importlib.import_module(step).run(ctx)
        ctx.save_stamp()


main(sys.argv[1:])
