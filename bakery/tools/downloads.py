#!/usr/bin/env python3
"""Finds the downloads a map's old bake needs, and pins them as snapshots of the sources.

    downloads.py pin MAP      with what lies in the caches already; a file that is in none of them is an error
    downloads.py fetch MAP    what is in none of them is fetched: the ONE place of the new bake that may use the network

  --cache FOLDER     where downloads lie already, may be given more than once (else tools/cache of the checkout); only read
  --snapshot NAME    the snapshot to add to (else the one in use, else this month, 2026-12)
  --local            with fetch: only what osmium can cut from the map extracts in the caches; the network stays closed
  --keep FOLDER      leaves the files the bake made there, to compare

It runs the step old-bake as the bake would, but with bakery/tools/overlay.mjs, which copies in each file the step asks for. Those
files, by source and map, go into bakery/sources/<name>.json and the store; `accessed` is the date of the newest file in the snapshot.
"""
import datetime, glob, json, os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.realpath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "runner"))
import room, store as stores
from engine import Engine
from recipes import REPO, Recipes, load
from sources import Sources

STEP = "old-bake"


def take(args, name, many=False):
    out = []
    while name in args:
        i = args.index(name)
        if i + 1 >= len(args):
            raise SystemExit(f"{name} needs a value")
        out.append(args[i + 1])
        del args[i:i + 2]
    return out if many else out[-1] if out else None


def rules(work, network):
    """may read everything, may write only into its own folder"""
    return ("(version 1)(allow default)" + ("" if network else "(deny network*)") + "(deny file-write*)"
            f"(allow file-write* (subpath {room.quote(work)}))(allow file-write* (literal \"/dev/null\"))")


def run(engine, step, caches, work, fetch, local):
    """the step, in a folder of its own; returns its tools/cache"""
    code = os.path.join(work, "code")
    engine.store.lay_out(engine.code(step), code)
    engine.packages.lay_out(step.get("packages", []), code)
    cache, out = os.path.join(code, "tools", "cache"), os.path.join(work, "out")
    for d in (cache, out, os.path.join(work, "tmp")):
        os.makedirs(d)
    if fetch:   # the map extracts, which osmium cuts
        os.makedirs(os.path.join(cache, "osm"))
        for p in {os.path.basename(p): p for c in reversed(caches) for p in glob.glob(os.path.join(c, "osm", "*.pbf*"))}.values():
            os.symlink(os.path.realpath(p), os.path.join(cache, "osm", os.path.basename(p)))
    job = os.path.join(work, "job.json")
    with open(job, "w") as f:
        json.dump({"in": {}, "params": engine.recipes.params(step, engine.recipe), "out": out}, f)
    overlay = {"to": cache, "from": caches, "fetch": fetch, "missing": os.path.join(work, "missing.txt")}
    env = {"PATH": os.environ["PATH"] if fetch else "/usr/bin:/bin", "HOME": work, "TMPDIR": os.path.join(work, "tmp"), "TZ": "UTC", "LANG": "C.UTF-8",
           "JOB": job, "OVERLAY": json.dumps(overlay)}
    node, *rest = step["run"]
    command = [room.tool(node)[0], "--import", os.path.join(HERE, "overlay.mjs"), *rest]
    if shutil.which("sandbox-exec"):
        command = ["sandbox-exec", "-p", rules(work, fetch and not local), *command]
    elif local:
        raise SystemExit("--local needs sandbox-exec to close the network")
    elif not fetch:
        print("  (no sandbox-exec: only the step's own guard closes the network)")
    done = subprocess.run(command, cwd=os.path.join(code, os.path.relpath(step["folder"], engine.repo)), env=env, stdin=subprocess.DEVNULL)
    if done.returncode:
        raise SystemExit(f"{STEP} failed ({done.returncode}); nothing was pinned")
    return cache


def by_source(cache, map_name, table, to):
    """moves the files into to/<source>/<map>/, returns {source: date of the newest}"""
    newest = {}
    for d, below, names in os.walk(cache):
        if d == cache:
            below[:] = [b for b in below if b not in ("osm", "bake")]
        for n in names:
            path = os.path.relpath(os.path.join(d, n), cache)
            source = next((s for s, starts in table.items() if any(path.startswith(x) for x in starts)), None)
            if not source:
                raise SystemExit(f"tools/cache/{path} belongs to no source of {STEP}/downloads.json")
            newest[source] = max(newest.get(source, 0), os.path.getmtime(os.path.join(d, n)))
            os.makedirs(os.path.dirname(os.path.join(to, source, map_name, path)), exist_ok=True)
            os.rename(os.path.join(d, n), os.path.join(to, source, map_name, path))
    return {s: datetime.date.fromtimestamp(t).isoformat() for s, t in newest.items()}


def main(args):
    caches, snapshot, keep = take(args, "--cache", True), take(args, "--snapshot"), take(args, "--keep")
    local = "--local" in args
    args = [a for a in args if a != "--local"]
    if len(args) != 2 or args[0] not in ("pin", "fetch"):
        raise SystemExit(__doc__)
    fetch, map_name = args[0] == "fetch", args[1]
    if local and not fetch:
        raise SystemExit("--local goes with fetch")
    caches = [os.path.realpath(c) if os.path.isdir(c) else sys.exit(f"{c} is no folder") for c in caches or [os.path.join(REPO, "tools", "cache")]]
    recipes, store = Recipes(), stores.Store()
    engine, step = Engine(recipes, store, map_name, dry=True), recipes.step(STEP)
    table, sources = load(os.path.join(step["folder"], "downloads.json")), Sources(store, REPO)
    for s in table:
        sources.read(s)   # (all are written down before anything runs)
    work = os.path.realpath(tempfile.mkdtemp(prefix="downloads-", dir=store.path("tmp")))
    try:
        cache = run(engine, step, caches, work, fetch, local)
        if os.path.exists(os.path.join(work, "missing.txt")):
            with open(os.path.join(work, "missing.txt")) as f:
                print("asked for in the checkout and not there (or not in the step's `code`):", *sorted(set(f.read().split())), sep="\n  ")
        newest = by_source(cache, map_name, table, os.path.join(work, "sources"))
        for s, date in newest.items():
            o = sources.read(s)
            shot = snapshot or o.get("use") or date[:7]
            old = o.get("snapshots", {}).get(shot)
            date = max(date, old["accessed"]) if old else date
            now = sources.add(s, shot, [os.path.join(work, "sources", s)], accessed=date, more=bool(old))["snapshots"][shot]
            print(f"{s}@{shot}: {now['files']} files, {now['bytes'] / 1e6:.1f} MB, accessed {now['accessed']}")
        if keep:
            shutil.copytree(os.path.join(work, "out"), keep, copy_function=stores.copy)
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main(sys.argv[1:])
