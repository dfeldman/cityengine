#!/usr/bin/env python3
"""Post-bake: small steps that add to a baked city what the bake does not give.

  python3 port/tools/postbake.py CITY|all [STEP ...]
  python3 port/tools/postbake.py MAP --as CITY     the map dressed as another city, for a look (tools/postbake/dress.py)

A step is a file in tools/postbake/ with run(ctx), named in STEPS below. It reads the bake and port/data, and writes
only to public/cities/CITY/post/. The bake's own files are never changed.
"""
import importlib, json, os, sys

PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CITIES = os.path.join(os.path.dirname(PORT), "public/cities")
STEPS = ["places", "city_profile", "language", "surfaces"]   # in the order they run


class Context:
    def __init__(self, city):
        self.city, self.dir = city, os.path.join(CITIES, city)
        self.v3, self.post = os.path.join(self.dir, "v3"), os.path.join(self.dir, "post")
        self.index = json.load(open(os.path.join(self.v3, "index.json"), encoding="utf-8"))

    def write(self, name, obj):
        path = os.path.join(self.post, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        data = obj if isinstance(obj, bytes) else json.dumps(obj, ensure_ascii=False, separators=(",", ":")).encode()
        if os.path.exists(path) and open(path, "rb").read() == data:
            return
        with open(path + ".new", "wb") as f:
            f.write(data)
        os.replace(path + ".new", path)
        print(f"{self.city}/post/{name}: {len(data)} bytes")


def main(args):
    if not args:
        return print(__doc__)
    sys.path.insert(0, os.path.join(PORT, "tools/postbake"))
    if args[1:2] == ["--as"]:
        return importlib.import_module("dress").run(Context(args[0]), args[2])
    baked = sorted(c for c in os.listdir(CITIES) if os.path.exists(os.path.join(CITIES, c, "v3/index.json")))
    wanted = [s for s in STEPS if not args[1:] or s in args[1:]]
    for city in baked if args[0] == "all" else [args[0]]:
        ctx = Context(city)
        for step in wanted:
            importlib.import_module(step).run(ctx)


main(sys.argv[1:])
