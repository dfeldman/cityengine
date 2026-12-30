"""Which files the game reads: the declarations (runtime/data/files) opened to names by the game's own runtime/tools/files.py.

Used twice. The runner starts this file as a program, to find what a step must be given (runner/declared.py): it looks at the
checkout with the files of the bakes in use laid over it. The steps use it inside the clean room, on their copies. The rules
themselves stand in one place only, files.py and files_rules.py; here is what makes them work on another folder than the checkout.
"""
import json, os, sys

CODE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))   # the checkout, or its copy in the clean room
PACKS, WEB = ("shared", "city"), ("shared", "city", "web")   # `pack` of a declaration: what goes into zips; what a browser may ask for


def rules(folder, maps, homes):
    """files.py at work on `folder`, for these maps and only the declarations with one of these homes. maps: {map: {"lacks": [feature/name
    of a declaration this map may be without]}}"""
    sys.path.insert(0, os.path.join(CODE, "runtime/tools"))
    import files
    every, expand = files.declarations, files.expand
    files.REPO = files.bp.REPO = files.Ctx.repo = folder
    files.bp.KITS = {}   # the kits lie in it under the names they have in a pack
    files.cities = lambda: list(maps)
    files.declarations = lambda: [e for e in every() if e["pack"] in homes]
    files.expand = lambda ctx, e: expand(ctx, {**e, "optional": True} if f"{e['feature']}/{e['name']}" in maps[ctx.city].get("lacks", []) else e)
    return files


def stop_at(errors):
    if errors:
        some = list(dict.fromkeys(errors))
        raise SystemExit("\n".join(some[:20] + ([f"and {len(some) - 20} more"] if len(some) > 20 else [])))


def join(made, rest):
    """Two inputs in one folder (they are our own copies): what the bakes made, and what comes from the checkout as it is."""
    for d, _, names in os.walk(made):
        to = os.path.join(rest, os.path.relpath(d, made))
        os.makedirs(to, exist_ok=True)
        for n in names:
            if os.path.lexists(os.path.join(to, n)):
                raise SystemExit(f"{n} comes both from a bake and from the checkout")
            os.rename(os.path.join(d, n), os.path.join(to, n))
    return rest


def view(folder, repo, over):
    """the checkout as links, with the files `over` ({name: where it lies}) in their places; a value may be a folder"""
    tree = {}
    for name, place in over.items():
        *above, last = name.split("/")
        at = tree
        for a in above:
            at = at.setdefault(a, {})
        at[last] = place

    def lay(to, frm, own):
        os.mkdir(to)
        for n in os.listdir(frm) if os.path.isdir(frm) else []:
            if n not in own:
                os.symlink(os.path.join(frm, n), os.path.join(to, n))
        for n, x in own.items():
            if isinstance(x, dict):
                lay(os.path.join(to, n), os.path.join(frm, n), x)
            else:
                os.symlink(x, os.path.join(to, n))
    lay(folder, repo, tree)


def main():
    """{"repo", "view": a folder to make, "maps", "over"} -> {"packs": [name], "web": [name], "rules": [what the rules opened],
    "kits": {start of a name: folder}, "left": [name], "errors"}. A bake that makes files of a map which are declared by a pattern (its tiles)
    makes all of them: `left` are those in the checkout that it does not make any more. They go nowhere."""
    q, opened, errors = json.load(sys.stdin), set(), []
    root = q["view"]
    sys.addaudithook(lambda what, a: opened.add(a[0]) if what == "open" and isinstance(a[0], str) and a[0].startswith(root + "/") else None)
    sys.path.insert(0, os.path.join(CODE, "runtime/tools"))
    import files
    kits = dict(files.bp.KITS)
    view(root, q["repo"], {**{k.rstrip("/"): d.rstrip("/") for k, d in kits.items()}, **q["over"]})
    files = rules(root, q["maps"], WEB)
    out = {"packs": set(), "web": set()}
    left = set()
    for _, e, keys in files.everything(errors):
        paths = [e["path"]] if isinstance(e.get("path"), str) else e.get("path", [])
        if any("{city}" in p and "*" in p for p in paths) and not q["over"].keys().isdisjoint(keys):
            left |= {k for k in keys if k not in q["over"]}
        for k, (home, _) in keys.items():
            out["web"].add(k)
            if home in PACKS:
                out["packs"].add(k)
    out["rules"] = {p[len(root) + 1:] for p in opened if os.path.isfile(p)}
    json.dump({**{k: sorted(v - left) for k, v in out.items()}, "left": sorted(left), "kits": kits, "errors": errors}, sys.stdout)


if __name__ == "__main__":
    main()
