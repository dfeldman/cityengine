"""bake: makes the files of a city that the game reads (bakery/README.md)

  bake MAP                  what is needed, and no more      bake maps             the maps that have a recipe
  bake MAP --to PRODUCT     only that and what it needs      bake inputs BAKE      every file it was made from, with its hash
  bake MAP --fresh          everything, and the same again   bake diff A B         what changed from one bake to another
  bake plan MAP             what would run, and why          bake compare BAKE     against the files the game has now
  bake lay BAKE FOLDER      its files into a folder          bake clean [--all] [--yes]   delete intermediates
  bake tests BAKE           what was tested, and what was found
  bake trace BAKE           each step, its version, settings and input files
  bake trace BAKE FILE      the same for one file of the game       --json: the whole record, every file with its hash
  bake credits BAKE [--json]          who made what it was made from; fails if anything lacks a maker, licence, date or address

  bake use BAKE             puts its files where the game reads them; what was there before is kept
  bake use --back MAP       puts back what was there           --through-links: also where a linked folder leads out of the checkout, and into the kits beside it

  bake publish BAKE --to FOLDER       lays packs and web files out, named by content, the lists of names last; FOLDER.tsv says how to send each

  bake diagram [--to FILE]  how all files of the game are baked, as a page to look at: bakes, steps, passes      bake diagram MAP    of a test map

  bake python               lays out the Python packages of bakery/python.txt for the steps that use them

  bake source               the sources, and which snapshot is in use
  bake source add NAME SNAPSHOT PATH... [--accessed DATE] [--more]    takes files or folders into the store, for good
  bake source check [NAME]  reads all of it again: is everything there, and whole?
  bake source fetch NAME [SNAPSHOT]    brings the contents the store lacks from assetmgr's bucket

MAP is a recipe or `all`. BAKE is an ID, or a map for its current bake. Only `use` writes into the game's folders, and `lay` and
`publish` into the folder you name. The store is ~/city-store (or CITY_STORE).
"""
import json, os, sys, time

import bakes, credits, diagram, engine as engines, fetch, publish, recipes as recipe_files, sources, store as stores, use, wheels


FEW = 12   # files of a list that `trace` prints


def take(args, flag, value=False):
    if flag not in args:
        return None
    i = args.index(flag)
    if value and i + 1 >= len(args):
        raise SystemExit(f"{flag} needs a value")
    args.pop(i)
    return args.pop(i) if value else True


def maps(recipes, name):
    return recipes.names() if name == "all" else [name]


def bake(recipes, store, name, to, fresh):
    begun, bad = time.time(), 0
    for m in maps(recipes, name):
        try:
            e = engines.Engine(recipes, store, m, fresh=fresh)
            print(m)
            e.all([to] if to else None)
        except engines.Failed as x:
            print(f"{m} FAILED; the current bake stays as it was\n{x}", file=sys.stderr)
            bad += 1
            continue
        ran, checks = sum(p.state == "ran" for p in e.parts), sum(len(p.result["checks"]) for p in e.parts if p.result)
        said = f"{ran} of {len(e.parts)} steps ran, {checks} checks passed"
        if to:
            print(f"  {to} is ready; {said}")
        else:
            id, b = bakes.finish(e)
            print(f"  {id}: {len(b['files'])} files; {said}")
    print(f"{time.time() - begun:.1f} s")
    return 1 if bad else 0


def listed(rows, empty):
    for path, word in rows[:20]:
        print(f"  {word:8} {path}")
    if len(rows) > 20:
        print(f"  and {len(rows) - 20} more")
    if not rows:
        print("  " + empty)


def show_trace(store, name, path=None):
    r = bakes.trace(store, bakes.get(store, name))
    print(f"{r['id']}, made {r['at']}, commit {r['commit'][:10]}{' and changes not committed' if r['uncommitted'] else ''}")
    for slot in bakes.makers(r, path) if path else r["steps"]:
        s = r["steps"][slot]
        print(f"\n{slot}\n  key         {s['key']}\n  program     {s['program']}\n  parameters  {json.dumps(s['parameters'], ensure_ascii=False)}")
        for title, files in [("code", s["code"])] + [(f"reads {k}", v) for k, v in s["inputs"].items()] + [("made", s["files"])]:
            print(f"  {title}: {len(files)} files, {stores.hash_json(files)[:16]}")
            for f, h in list(files.items())[:FEW]:
                print(f"    {h[:16]}  {f}")
            if len(files) > FEW:
                print(f"    and {len(files) - FEW} more (--json)")


def source(all, args):
    word, *rest = args or ["list"]
    if word == "add":
        accessed, more = take(rest, "--accessed", True), bool(take(rest, "--more"))
        if len(rest) < 3 or any(r.startswith("--") for r in rest):
            raise SystemExit("bake source add NAME SNAPSHOT PATH... [--accessed DATE] [--more]")
        name, shot, *paths = rest
        o = all.add(name, shot, paths, accessed, more)
        s = o["snapshots"][shot]
        print(f"{name}@{shot}: {s['files']} files, {s['bytes'] / 1e6:.1f} MB, accessed {s['accessed']}")
        if o["use"] != shot:
            print(f"  {o['use']} is still the one in use: change \"use\" in {all.path(name)}")
        return 0
    if word == "fetch" and len(rest) in (1, 2):
        return fetch.Fetch(all).source(*rest)
    if word not in ("list", "check") or len(rest) > (word == "check"):
        raise SystemExit(f"bake source: do not understand {' '.join(args)}")
    bad = 0
    for name in rest or all.names():
        o = all.read(name)
        if word == "list":
            print(f"{name:32} {o.get('use') or 'nothing in use':14} {o['license']:16} {o['maker']}")
        else:
            faults = all.check(name)
            print(f"{name}: {', '.join(o.get('snapshots', {})) or 'no snapshots'}")
            listed([(f"{shot}/{path}", what) for shot, path, what in faults], "all there and whole")
            bad += bool(faults)
    return 1 if bad else 0


def put_to_use(store, repo, rest):
    links, to_back = bool(take(rest, "--through-links")), bool(take(rest, "--back"))
    (name,) = rest
    b = None if to_back else bakes.get(store, name)
    r = use.back(store, name, repo, links) if to_back else use.use(store, b, repo, links)
    print(f"{name + ' as it was before' if to_back else b['id']}: {r['written']} files written, {r['deleted']} deleted, {r['same']} were right already")
    if r["saved"]:
        print(f"  what was there is kept; the list: {r['saved']}")


def main(args):
    if not args or args[0] in ("-h", "--help", "help"):
        print(__doc__.strip())
        return 0
    recipes, store = recipe_files.Recipes(), stores.Store()
    word, *rest = args
    try:
        if word == "clean":
            with store.lock(alone=True):
                do = bool(take(rest, "--yes"))
                n, size, strange = bakes.clean(store, bool(take(rest, "--all")), do)
            print(f"{'deleted' if do else 'would delete (--yes does it)'}: {n} files, {size / 1e6:.1f} MB")
            for p in strange:
                print(f"  left alone, not ours: {p}")
            return 0
        if word == "diagram":
            to = take(rest, "--to", True)
            for m in maps(recipes, *(rest or ["packs"])):
                path = to or ("bake.html" if not rest else f"bake-{m}.html")
                with open(path, "w", encoding="utf-8") as f:
                    f.write(diagram.page(engines.Engine(recipes, store, m, dry=True)))
                print(os.path.abspath(path))
            return 0
        with store.lock():
            if word == "maps":
                for m in recipes.names():
                    print(f"{m:20} data of {recipes.recipe(m)['data']:18} current bake: {store.read('current', m) or 'none'}")
            elif word == "plan":
                for m in maps(recipes, *rest):
                    print(m)
                    engines.Engine(recipes, store, m, dry=True).all()
            elif word == "inputs":
                for path, h in bakes.get(store, *rest)["inputs"].items():
                    print(h, path)
            elif word == "tests":
                r = bakes.trace(store, bakes.get(store, *rest))
                for slot, s in r["steps"].items():
                    for c in s.get("result", {}).get("checks", []):
                        print(f"  {'note' if c.get('note') else 'ok' if c['ok'] else 'FAILED':6} {slot}: {c['name']}: {c['found']}")
            elif word == "trace":
                if take(rest, "--json"):
                    print(json.dumps(bakes.trace(store, bakes.get(store, *rest)), ensure_ascii=False, indent=1))
                else:
                    show_trace(store, *rest)
            elif word == "diff":
                a, b = (bakes.get(store, x) for x in rest)
                for kind, rows in bakes.differences(a, b).items():
                    print(f"{kind}, {a['id']} to {b['id']}")
                    listed(rows, "the same")
            elif word == "compare":
                bad = 0
                for m in maps(recipes, *rest):
                    b = bakes.get(store, m)
                    print(f"{b['id']}, {len(b['files'])} files against the game's folders")
                    rows = bakes.compare(store, b, recipes.repo)
                    listed(rows, "all the same")
                    bad += bool(rows)
                return 1 if bad else 0
            elif word == "credits":
                as_json = take(rest, "--json")
                c = credits.credits(store, bakes.get(store, *rest))
                print(json.dumps(c, ensure_ascii=False, indent=1)) if as_json else credits.show(c)
                return 1 if c["gaps"] else 0
            elif word == "source":
                return source(sources.Sources(store, recipes.repo), rest)
            elif word == "python":
                print(wheels.Wheels(store, recipes.repo).install())
            elif word == "use":
                put_to_use(store, recipes.repo, rest)
            elif word == "publish":
                folder = take(rest, "--to", True)
                if not folder:
                    raise SystemExit("bake publish BAKE --to FOLDER")
                b = bakes.get(store, *rest)
                r = publish.publish(store, b, folder)
                print(f"{b['id']}: {r['new']} files are new in {os.path.abspath(folder)}, {r['same']} were there; then {', '.join(r['heads'])}")
            elif word == "lay":
                name, folder = rest
                b = bakes.get(store, name)
                bakes.lay(store, b, folder)
                print(f"{b['id']}: {len(b['files'])} files in {os.path.abspath(folder)}")
            else:
                to, fresh = take(rest, "--to", True), bool(take(rest, "--fresh"))
                if rest:
                    raise SystemExit(f"do not understand: {' '.join(rest)}")
                return bake(recipes, store, word, to, fresh)
    except stores.Damaged as e:
        raise SystemExit(str(e))
    except (TypeError, ValueError) as e:
        if "argument" in str(e) or "unpack" in str(e):
            raise SystemExit(f"bake {word}: wrong number of names\n\n{__doc__.strip()}")
        raise
    return 0
