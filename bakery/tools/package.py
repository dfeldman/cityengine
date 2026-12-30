#!/usr/bin/env python3
"""The files that the old bake kept for itself, from the parts of a bake in the store: for the inspection tools in tools/, which read a city
as one package (tools/bake-files.ts). Runs nothing of the bake; seconds for a small map.

    package.py MAP|BAKE OUT [--replace] [--through-links]        MAP: its current bake

OUT gets package.json (the whole city), index.json, tiles/ and terrain.bin (map format v2), archetypes.csv (every building with the rule
that gave its style; not from bakes older than that step), and bake.json with the number that stands in
the index of the game's files. The tools read tools/cache/bake/MAP, and refuse it if that number is not the one in public/cities/MAP/v3: so
for them it is `package.py MAP tools/cache/bake/MAP` after `bake use MAP`. decks-undo.json is not made: only bake.ts --decks read it back.

OUT must be new, empty, or made by this tool before. --replace: it may be the old bake's, which nothing can make again. --through-links: it
may lie behind a link that leads out of the checkout, as tools/cache of a worktree does, to the files of the main one.
"""
import json, os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.realpath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "runner"))
import bakes, store as stores

OURS = {"package.json", "index.json", "terrain.bin", "bake.json", "tiles", "archetypes.csv", "decks-undo.json"}


def parts(record, store, bake):
    """{file: hash} of all that the tiles of this bake were cut from"""
    cut = [s for slot, s in record["steps"].items() if slot.startswith("map/") and "package" in s["inputs"]]
    if not cut:
        raise SystemExit(f"the tiles of {bake['id']} were not cut from a package (a map of `map-today`?)")
    out = {}
    for files in cut[0]["inputs"].values():
        for name, h in files.items():
            if out.setdefault(name, h) != h:
                raise SystemExit(f"two inputs of the tiles have a file {name}")
    if gone := [n for n, h in out.items() if not store.has(h)]:
        raise SystemExit(f"{bake['id']}: the store has no longer {', '.join(gone[:5])} (`bake clean`): bake {bake['map']} again")
    return out


def main(args):
    replace, through = (f in args and not args.remove(f) for f in ("--replace", "--through-links"))
    if len(args) != 2 or args[0].startswith("-"):
        raise SystemExit(__doc__)
    name, out, repo = args[0], os.path.abspath(args[1]), os.path.dirname(os.path.dirname(HERE))
    real = os.path.realpath(out)
    if not through and out.startswith(repo + "/") and not real.startswith(repo + "/"):
        raise SystemExit(f"{args[1]} leads out of this checkout, to {real}: --through-links if that is meant")
    out = real
    if os.path.isdir(out) and (there := set(os.listdir(out)) - {".DS_Store"}):
        if strange := there - OURS:
            raise SystemExit(f"{out} has other files too ({', '.join(sorted(strange)[:3])}): name another folder")
        if not replace and "from" not in (json.load(open(os.path.join(out, "bake.json"))) if "bake.json" in there else {}):
            raise SystemExit(f"{out} is not from this tool, but of an old bake that nothing can make again: --replace if it may go")
    store = stores.Store()
    bake = bakes.get(store, name)
    made = bakes.makings(store, bake["id"])[-1]["at"]
    index = next((h for p, h in bake["files"].items() if p.endswith("/v3/index.json")), None)
    if not index or not store.has(index):
        raise SystemExit(f"{bake['id']} has no index of tiles in the store: bake {bake['map']} again")
    with open(store.object(index), encoding="utf-8") as f:
        number = json.load(f)["bake"]
    record = bakes.trace(store, bake)
    table = {n: h for slot, s in record["steps"].items() if slot.startswith("archetypes/") for n, h in s["files"].items() if store.has(h)}
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with tempfile.TemporaryDirectory(dir=os.path.dirname(out), prefix=".package-") as work:   # (beside it: then moving is one step)
        given, new = os.path.join(work, "in"), os.path.join(work, "out")
        os.makedirs(os.path.join(new, "tiles"))
        store.lay_out(stores.Tree(parts(record, store, bake)), given)
        run = subprocess.run(["node", "--max-old-space-size=16384", "--experimental-strip-types", "--no-warnings", os.path.join(HERE, "package.ts"), given, new])
        if run.returncode:
            raise SystemExit("package.ts failed; nothing was written")
        store.lay_out(stores.Tree(table), new)
        with open(os.path.join(new, "bake.json"), "w", encoding="utf-8") as f:
            f.write(json.dumps({"bake": number, "at": made, "from": bake["id"]}, separators=(",", ":")) + "\n")
        if os.path.isdir(out):
            shutil.rmtree(out)
        os.replace(new, out)
    print(f"{out}: {bake['id']}, number {number}")


main(sys.argv[1:])
