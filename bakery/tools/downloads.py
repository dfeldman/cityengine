#!/usr/bin/env python3
"""Finds the downloads a map needs, and pins them as snapshots of the sources.

    downloads.py pin MAP      with what lies in the caches already; a file that is in none of them is an error
    downloads.py fetch MAP    what is in none of them is fetched: the ONE place of the new bake that may use the network

  --cache FOLDER     where downloads lie already, may be given more than once (else tools/cache of the checkout); only read
  --snapshot NAME    the snapshot to add to (else the one in use, else this month, 2026-12)
  --local            with fetch: only what osmium can cut from the map extracts in the caches; the network stays closed
  --keep FOLDER      leaves the files the steps made there, FOLDER/<step>, to compare

MAP has a recipe. Every step of it that reads a source with a folder for each map (bakery/lib/bake/downloads.json) is run as the bake
would, those it needs first, but with bakery/tools/overlay.mjs, which copies in each file the step asks for. Those files, by source
and map, go into bakery/sources/<name>.json and the store; `accessed` is the date of the newest file in the snapshot.
"""
import datetime, glob, json, os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.realpath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "runner"))
import room, store as stores
from engine import Engine
from recipes import BAKERY, REPO, Recipes, load, of_products
from sources import Sources

TABLE = os.path.join(BAKERY, "lib", "bake", "downloads.json")   # {source: how the names of its files start}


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


def asking(engine, table):
    """[(step, {input: [(step that makes it, pattern)]})] of the steps that read downloads and those whose files they need, in their order"""
    out, recipe = {}, engine.recipe
    reads = {s: engine.reads(engine.recipes.step(s)) for chain in recipe["products"].values() for s in chain}

    def add(name):
        if name in out:
            return
        needs = {}
        for given, spec in reads[name].items():
            for product, pattern in of_products(spec):
                if chain := recipe["products"].get(product):
                    needs.setdefault(given, []).append((chain[-1], pattern))
        for makers in needs.values():
            for maker, _ in makers:
                add(maker)
        out[name] = needs

    for name, inputs in reads.items():
        given = [f for spec in inputs.values() for f in (spec["from"] if isinstance(spec["from"], list) else [spec["from"]])]
        if any(f.startswith(f"source:{s}/{{map}}/") for s in table for f in given):
            add(name)
    return [(engine.recipes.step(name), needs) for name, needs in out.items()]


def lay_inputs(engine, step, needs, made, work):
    """{input: folder}: what steps before it made, and our own files. A source is left out: its files come one by one, as they are asked for"""
    out = {}
    for name, spec in engine.reads(step).items():
        to = os.path.join(work, "in", name)
        if name in needs:
            for maker, pattern in needs[name]:
                for p in glob.glob(pattern or "**", root_dir=made[maker], recursive=True):
                    if os.path.isfile(os.path.join(made[maker], p)):
                        os.makedirs(os.path.dirname(os.path.join(to, p)), exist_ok=True)
                        stores.copy(os.path.join(made[maker], p), os.path.join(to, p))
        elif not of_products(spec) and not str(spec["from"]).startswith("source:"):
            engine.store.lay_out(engine.inputs.find(spec, step["name"])[0], to)
        else:
            continue
        out[name] = to
    return out


def run(engine, step, needs, made, gathered, caches, work, fetch, local):
    """the step, in a folder of its own; what it asked for goes to `gathered`, returns the folder of what it made"""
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
        json.dump({"in": lay_inputs(engine, step, needs, made, work), "params": engine.recipes.params(step, engine.recipe), "out": out}, f)
    overlay = {"to": cache, "from": [gathered, *caches], "fetch": fetch, "missing": os.path.join(os.path.dirname(gathered), "missing.txt")}
    env = {"PATH": os.environ["PATH"] if fetch else "/usr/bin:/bin", "HOME": work, "TMPDIR": os.path.join(work, "tmp"), "TZ": "UTC", "LANG": "C.UTF-8",
           "JOB": job, "OVERLAY": json.dumps(overlay)}
    node, *rest = step["run"]
    command = [room.tool(node)[0], "--import", os.path.join(HERE, "overlay.mjs"), *rest]
    if shutil.which("sandbox-exec"):
        command = ["sandbox-exec", "-p", rules(os.path.dirname(gathered), fetch and not local), *command]
    elif local:
        raise SystemExit("--local needs sandbox-exec to close the network")
    elif not fetch:
        print("  (no sandbox-exec: only the step's own guard closes the network)")
    print(step["name"], flush=True)
    done = subprocess.run(command, cwd=os.path.join(code, os.path.relpath(step["folder"], engine.repo)), env=env, stdin=subprocess.DEVNULL)
    if done.returncode:
        raise SystemExit(f"{step['name']} failed ({done.returncode}); nothing was pinned")
    for d, below, names in os.walk(cache):
        if d == cache:
            below[:] = [b for b in below if b not in ("osm", "bake")]   # (the extracts, and a bake's own work)
        to = os.path.join(gathered, os.path.relpath(d, cache))
        os.makedirs(to, exist_ok=True)
        for n in names:
            os.replace(os.path.join(d, n), os.path.join(to, n))
    return out


def by_source(cache, map_name, table, to):
    """moves the files into to/<source>/<map>/, returns {source: date of the newest}"""
    newest = {}
    for d, _, names in os.walk(cache):
        for n in names:
            path = os.path.relpath(os.path.join(d, n), cache)
            source = next((s for s, starts in table.items() if any(path.startswith(x) for x in starts)), None)
            if not source:
                raise SystemExit(f"tools/cache/{path} belongs to no source of {os.path.relpath(TABLE, REPO)}")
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
    engine = Engine(recipes, store, map_name, dry=True)
    engine.inputs.take = True   # (its steps do run here: a file the store has not seen yet is taken in, not only counted)
    table, sources = load(TABLE), Sources(store, REPO)
    for s in table:
        sources.read(s)   # (all are written down before anything runs)
    work = os.path.realpath(tempfile.mkdtemp(prefix="downloads-", dir=store.path("tmp")))
    try:
        gathered, made = os.path.join(work, "gathered"), {}
        os.makedirs(gathered)
        for step, needs in asking(engine, table):
            made[step["name"]] = run(engine, step, needs, made, gathered, caches, os.path.join(work, step["name"]), fetch, local)
        if os.path.exists(os.path.join(work, "missing.txt")):
            with open(os.path.join(work, "missing.txt")) as f:
                print("asked for in the checkout and not there (or not in a step's `code`):", *sorted(set(f.read().split())), sep="\n  ")
        newest = by_source(gathered, engine.inputs.place, table, os.path.join(work, "sources"))
        for s, date in newest.items():
            o = sources.read(s)
            shot = snapshot or o.get("use") or date[:7]
            old = o.get("snapshots", {}).get(shot)
            date = max(date, old["accessed"]) if old else date
            now = sources.add(s, shot, [os.path.join(work, "sources", s)], accessed=date, more=bool(old))["snapshots"][shot]
            print(f"{s}@{shot}: {now['files']} files, {now['bytes'] / 1e6:.1f} MB, accessed {now['accessed']}")
        if keep:
            for name, out in made.items():
                shutil.copytree(out, os.path.join(keep, name), copy_function=stores.copy)
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main(sys.argv[1:])
