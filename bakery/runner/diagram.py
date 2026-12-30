"""How the files of the game are baked, as one page (diagram.html): `bake diagram`. Three pictures, each a closer look at the one before:
the bakes and which needs which; the steps of one bake; the passes of one step, with what they make and use.

All of it comes from the recipes, the steps' step.json, the declarations of the game (runtime/data/files) and, for the passes, the tables and
the notes on top of the files in bakery/lib/bake. Nothing is run and nothing of a bake is needed. A box is a product with the steps that
make it. Boxes stand in columns: each is to the right of all it reads. An arrow that says nothing new, because a longer way through other
boxes leads there too, is not drawn; the details name every input. Boxes without any arrow stand in rows below. An input that a map may
lack (`?`) is left out if this map has no file of it.
"""
import functools, glob, html, json, os, re

import recipes as recipe_files

WIDE, GAP, BETWEEN = 164, 52, 14    # px: a box, the room between columns, and between the boxes of one
LINE, LETTER = 15, 6.1              # px: a line of small text, and about what a letter of it takes
ROUNDS = 40
ACROSS = 7                          # boxes without arrows in a row
LIB = os.path.join(recipe_files.BAKERY, "lib", "bake")
HERE = os.path.dirname(os.path.abspath(__file__))


def listed(x):
    return x if isinstance(x, list) else [x]


def passes(params):
    """the order of a step's passes after the recipe's changes; what `changed` in bakery/lib/bake/passes.ts does"""
    out = list(params.get("passes", []))
    for changes in [c for _, c in sorted(params.get("pass-changes", {}).items())]:
        for c in changes:
            if "after" in c:
                i = out.index(c["after"]) + 1
                out[i:i] = c["add"]
            elif "replace" in c:
                i = out.index(c["replace"])
                out[i:i + 1] = c["with"]
            else:
                out = [p for p in out if p not in c["drop"]]
    return out


read = functools.cache(recipe_files.load)   # (the lists of the sources are long, and asked for many times)


def there(engine, kind, rest):
    """whether this map has any file of an input from outside; what cannot be looked up here counts as there"""
    if kind == "source":
        name, _, rest = rest.partition("/")
        all = os.path.join(recipe_files.BAKERY, "sources")
        shot = read(os.path.join(all, name + ".json"))["use"]
        fits = re.compile(glob.translate(rest.rstrip("?"), recursive=True, include_hidden=True, seps="/")).match
        return any(map(fits, read(os.path.join(all, "trees", f"{name}@{shot}.json"))))
    if kind == "hand":
        return bool(engine.inputs._hand(kind, rest.rstrip("?"), {})[1])
    if kind == "data":
        return bool(glob.glob(os.path.join(engine.repo, "runtime", "data", rest.rstrip("?")), recursive=True))
    return True


def top(path):
    """the note on top of a file of code, without the lines that the table of the passes has too"""
    with open(path, encoding="utf-8") as f:
        note = re.match(r"\s*/\*\*(.*?)\*/", f.read(), re.S)
    text = re.sub(r"^ *\* ?", "", note[1], flags=re.M).strip() if note else ""
    return " ".join(re.split(r"^(?:Takes|Leaves):", text, flags=re.M)[0].split())


def fields():
    """([lane], {field: [lane, what it is]}): what passes hand on, by the headings in state.ts"""
    lanes, out = [], {}
    with open(os.path.join(LIB, "city", "state.ts"), encoding="utf-8") as f:
        text = f.read().split("export type State = {")[1].split("\n}")[0]
    note = ""
    for heading, said, field in re.findall(r"^  // -+ ([^\n]+)$|^  /\*\*(.*?)\*/|^  (\w+)\??:", text, re.M | re.S):
        if heading:
            lanes.append(heading)
        elif said:
            note = " ".join(re.sub(r"\n\s*\*", " ", said).split())
        else:
            out[field] = [len(lanes) - 1, note]    # (two fields in a row can share a note)
    return lanes, out


def table(step):
    """{pass: {does, takes, leaves, after}} of a step that has passes"""
    folder, out = os.path.join(LIB, step), {}
    with open(os.path.join(folder, "passes.ts"), encoding="utf-8") as f:
        text = f.read()
    names = lambda t: re.findall(r"'([\w-]+)'", t or "")
    for name, file, takes, leaves, after in re.findall(
            r"^  '?([\w-]+)'?: \{\s*load: \(\) => import\('(.+?)'\),\s*takes: \[(.*?)\],\s*leaves: \[(.*?)\],(?:\s*after: \[(.*?)\],)?", text, re.M | re.S):
        out[name] = {"name": name, "does": top(os.path.join(folder, file)), "takes": names(takes), "leaves": names(leaves), "after": names(after)}
    return out


def closer(step, order, usual):
    """what the page says of each pass, in the order of the recipe"""
    known, stages = table(step), os.path.join(LIB, step, "stages.json")
    heads = recipe_files.without_notes(recipe_files.load(stages)) if os.path.exists(stages) else {}
    return [{**known[p], "head": heads.get(p, ""), "added": p not in usual} for p in order]


def boxes_of(engine):
    """{product: what the page says of it}"""
    recipe, steps, out = engine.recipe, engine.recipes.step, {}
    for product, chain in recipe["products"].items():
        box = out[product] = {"product": product, "steps": [], "takes": {}, "outside": {}, "tests": [], "game": recipe.get("game", {}).get(product, "").replace("{map}", engine.map)}
        for name in chain:
            step = steps(name)
            params = engine.recipes.params(step, recipe)
            own = {k: v for k, v in recipe.get("params", {}).get(name, {}).items() if k not in ("passes", "pass-changes")}
            box["steps"].append({"name": name, "does": step["does"], "makes": step["writes"], "params": own, "passes": closer(name, passes(params), step.get("params", {}).get("passes", {}).get("default", [])) if params.get("passes") else [], "language": language(step)})
            for spec in engine.reads(step).values():
                if wanted := recipe_files.of_products(spec):
                    for p, pattern in wanted:
                        if p in recipe["products"] and p != product:
                            box["takes"].setdefault(p, []).append(pattern or "all files")
                else:
                    for p in listed(spec["from"]):
                        kind, _, rest = p.replace("{map}", engine.map).replace("{data}", recipe.get("data", "")).partition(":")
                        rest = rest.replace("{place}", engine.recipe.get("place") or engine.map)
                        rest = rest.replace("{region}", engine.inputs.region(name)) if "{region}" in rest else rest
                        if not rest.endswith("?") or there(engine, kind, rest):
                            box["outside"].setdefault(kind, []).append(rest.rstrip("?"))
        box["outside"] = {k: list(dict.fromkeys(v)) for k, v in box["outside"].items()}
        for name in recipe.get("tests", {}).get(product, []):
            box["tests"].append({"name": name, "does": steps(name)["does"]})
    return out


def declared(repo):
    """[(path, pack)] of all files the game declares"""
    for f in glob.glob(os.path.join(repo, "runtime", "data", "files", "*.json")):
        for d in recipe_files.load(f).get("files", []):
            for k in ("path", "first"):
                yield from ((p, d.get("pack")) for p in listed(d.get(k, [])) if isinstance(p, str))


def feeds(recipes, name, asks, paths):
    """whether steps that ask for these `declared:` files get any that this recipe makes"""
    ends = {os.path.splitext(a)[1] for a in asks if a.partition("/")[0] in ("checkout", "made")}
    ends = None if "" in ends else ends
    recipe, out = recipes.recipe(name), {"program", "page"} | ({"web"} if all(a.split("/")[1:2] != ["web"] for a in asks) else set())
    for product, folder in recipe.get("game", {}).items():
        made = {os.path.splitext(w)[1] for w in recipes.step(recipe["products"][product][-1])["writes"]}
        if (not ends or made & (ends | {"", ".*"})) and any(p.startswith(folder.split("{")[0].rstrip("/") + "/") for p, pack in paths if pack not in out):
            return True
    return False


def before(engine_of, name, own):
    """{recipe: box} for the recipes whose files this one puts together, and those before them; the boxes `own` learn what they take"""
    recipes, out = engine_of(name).recipes, {}
    every = [os.path.basename(p)[:-5] for p in sorted(glob.glob(os.path.join(recipes.folder, "*.json")))]
    base = {recipe_files.load(os.path.join(recipes.folder, n + ".json")).get("extends") for n in every}
    shared = [n for n in every if n not in base and not recipes.recipe(n).get("data")]
    paths = list(declared(recipes.repo))

    def link(boxes, recipe, me):
        for box in boxes:
            if asks := box["outside"].get("declared"):
                for n in [*recipe.get("maps", {}), *(n for n in shared if n != me and feeds(recipes, n, asks, paths))]:
                    if n not in out:
                        inside = boxes_of(engine_of(n))
                        out[n] = whole(n, recipes.recipe(n), inside)
                        link(inside.values(), recipes.recipe(n), n)
                        for b in inside.values():
                            out[n]["takes"].update({p: f for p, f in b["takes"].items() if p in out})
                    box["takes"][n] = ["what the game declares"]
    link(own.values(), engine_of(name).recipe, name)
    return out


def whole(name, recipe, inside):
    """a recipe as one box"""
    steps, tests = [s for b in inside.values() for s in b["steps"]], [t for b in inside.values() for t in b["tests"]]
    outside = {"source": sorted({p.split("/")[0] for b in inside.values() for p in b["outside"].get("source", [])})}
    folders = sorted({b["game"] for b in inside.values() if b["game"]})
    return {"product": name, "recipe": True, "inside": inside, "takes": {}, "outside": outside, "tests": tests, "game": ", ".join(folders),
            "steps": [{"name": name, "does": "", "makes": [], "params": {}, "passes": [], "language": ""}]}


def language(step):
    if step.get("c++"):
        return "C++ and Python" if step["run"][0] == "python3" else "C++"
    return {"python3": "Python", "node": "TypeScript"}.get(step["run"][0], step["run"][0])


def fewest(takes):
    """the arrows that are drawn: without those that a longer way says already"""
    known = {}

    def above(n):
        if n not in known:
            known[n] = set().union(*({p} | above(p) for p in takes[n]))
        return known[n]
    return [(p, n) for n in takes for p in takes[n] if not any(p in above(q) for q in takes[n] if q != p)]


def columns(takes):
    at = {}

    def depth(n):
        if n not in at:
            at[n] = max((depth(p) + 1 for p in takes[n]), default=0)
        return at[n]
    for n in takes:
        depth(n)
    for n in sorted(takes, key=lambda n: -at[n]):   # one that reads no other stands right before the first that reads it
        if not takes[n] and (readers := [at[r] for r in takes if n in takes[r]]):
            at[n] = min(readers) - 1
    return at


def spread(wish, high):
    """the places nearest to those wished for at which boxes of these heights, in this order, do not touch"""
    groups, before = [], 0
    for w, h in zip(wish, high):
        groups.append([w - before, 1])
        before += h + BETWEEN
        while len(groups) > 1 and groups[-2][0] > groups[-1][0]:
            (a, n), (b, m) = groups[-2:]
            groups[-2:] = [[(a * n + b * m) / (n + m), n + m]]
    out, before = [], 0
    for h, base in zip(high, [g for g, n in groups for _ in range(n)]):
        out.append(base + before)
        before += h + BETWEEN
    return out


def lay(takes, high):
    """({box: (x, y)}, [(from, to, [points on the way])], width, height)"""
    col, edges = columns(takes), fewest(takes)
    size, links, ways = dict(high), [], []
    rows = [[] for _ in range(max(col.values(), default=0) + 1)]
    for n in takes:
        rows[col[n]].append(n)
    for a, b in edges:                              # an arrow over several columns gets a free place in each
        way = [a, *((a, b, c) for c in range(col[a] + 1, col[b])), b]
        for c, w in enumerate(way[1:-1], col[a] + 1):
            rows[c].append(w)
            size[w] = 2
        links += zip(way, way[1:])
        ways.append(way)
    near = {n: [] for r in rows for n in r}
    for a, b in links:
        near[a].append(b), near[b].append(a)
    mid = {n: i * 60.0 for r in rows for i, n in enumerate(r)}
    for k in range(ROUNDS):
        for r in rows if k % 2 == 0 else rows[::-1]:
            wish = {n: sum(mid[m] for m in near[n]) / len(near[n]) if near[n] else mid[n] for n in r}
            r.sort(key=lambda n: wish[n])
            for n, y in zip(r, spread([wish[n] - size[n] / 2 for n in r], [size[n] for n in r])):
                mid[n] = y + size[n] / 2
    top = min(mid[n] - size[n] / 2 for n in mid) - 12
    where = {n: (12 + c * (WIDE + GAP), mid[n] - top) for c, r in enumerate(rows) for n in r}
    down = max(where[n][1] + size[n] / 2 for n in where) + 12
    return where, [(w[0], w[-1], [where[x] for x in w]) for w in ways], 24 + len(rows) * (WIDE + GAP) - GAP, down


def fit(text, wide=WIDE - 20):
    most = int(wide / LETTER)
    return text if len(text) <= most else text[:most - 1].rstrip(", ") + "…"


def lines(box, place):
    if box.get("recipe"):
        n, t = sum(len(b["steps"]) for b in box["inside"].values()), len(box["tests"])
        return [("made", f"{n} step{'s' * (n > 1)}" + (f", {t} test{'s' * (t > 1)}" if t else ""))]
    """the small print in a box: the product if it is not called like its step, its sources, its tests"""
    out, names = [], [s["name"] for s in box["steps"]]
    if names != [box["product"]]:
        out.append(("made", "makes " + box["product"]))
    if sources := list(dict.fromkeys(p.split("/")[0].removesuffix("-" + place) for k in ("source", "asset") for p in box["outside"].get(k, []))):
        out.append(("from", fit("from " + ", ".join(sources))))
    if inner := max(len(s["passes"]) for s in box["steps"]):
        out.append(("made", f"{inner} passes" if inner > 1 else "1 pass"))
    if box["tests"]:
        out.append(("test", f"{len(box['tests'])} test{'s' * (len(box['tests']) > 1)}"))
    return out


def draw(all, place):
    takes = {n: list(b["takes"]) for n, b in all.items()}
    joined = {x for n in takes for p in takes[n] for x in (p, n)}
    lines_of = {n: lines(b, place) + ([("made", fit("to " + b["game"]))] if b["game"] and n not in joined else []) for n, b in all.items()}
    high = {n: 20 + 17 * len(b["steps"]) + LINE * len(lines_of[n]) for n, b in all.items()}
    where, ways, wide, down = lay({n: t for n, t in takes.items() if n in joined}, high) if joined else ({}, [], 0, 12)
    alone = sorted((n for n in all if n not in joined), key=lambda n: (all[n]["game"], n))
    for i in range(0, len(alone), ACROSS):
        row = alone[i:i + ACROSS]
        tall = max(high[n] for n in row)
        for k, n in enumerate(row):
            high[n] = tall
            where[n] = (12 + k * (WIDE + BETWEEN * 2), down + tall / 2)
        down += tall + BETWEEN * 2
        wide = max(wide, 24 + len(row) * (WIDE + BETWEEN * 2) - BETWEEN * 2)
    e, out = html.escape, []
    for a, b, points in ways:
        (x, y), d = points[0], []
        x += WIDE
        d.append(f"M{x:.0f} {y:.1f}")
        for i, (nx, ny) in enumerate(points[1:], 1):
            last = i == len(points) - 1
            half = (nx - x) / 2
            d.append(f"C{x + half:.0f} {y:.1f} {nx - half:.0f} {ny:.1f} {nx - 5 * last:.0f} {ny:.1f}")
            x, y = nx, ny
            if not last:
                x += WIDE
                d.append(f"H{x:.0f}")
        out.append(f'<path class="way" data-a="{e(a)}" data-b="{e(b)}" d="{" ".join(d)}" marker-end="url(#tip)"/>')
    for n, b in all.items():
        x, y = where[n]
        y -= high[n] / 2
        kind = "game" if b["game"] else "between"
        out.append(f'<g class="box {kind}{' bake' * bool(b.get('recipe'))}" data-n="{e(n)}" tabindex="0" role="button" aria-label="{e(n)}" transform="translate({x:.0f} {y:.1f})"><rect width="{WIDE}" height="{high[n]}" rx="5"/>')
        at = 21
        for s in b["steps"]:
            out.append(f'<text class="name" x="10" y="{at}">{e(s["name"])}</text>')
            at += 17
        for kind, text in lines_of[n]:
            out.append(f'<text class="{kind}" x="10" y="{at - 1}">{e(text)}</text>')
            at += LINE
        out.append("</g>")
    return (f'<svg viewBox="0 0 {wide} {down:.0f}" width="{wide}" height="{down:.0f}" role="group" aria-label="The steps and what each takes from which">'
            '<defs><marker id="tip" viewBox="0 0 8 8" refX="3" refY="4" markerWidth="7" markerHeight="7" orient="auto"><path d="M0 0L8 4L0 8z"/></marker></defs>' + "".join(out) + "</svg>")


def page(engine):
    recipes, own = engine.recipes, boxes_of(engine)
    others = before(lambda n: engine if n == engine.map else type(engine)(recipes, engine.store, n, dry=True), engine.map, own) if not engine.recipe.get("data") else {}
    lanes, known = fields()
    bakes = {}
    for name, boxes in [*((n, b.pop("inside")) for n, b in others.items()), (engine.map, own)]:
        r = recipes.recipe(name)
        inside = {n: {**b, "takes": {p: f for p, f in b["takes"].items() if p in boxes}} for n, b in boxes.items()}
        bakes[name] = {"boxes": boxes, "svg": draw(inside, r.get("place") or r.get("data") or name), "data": bool(r.get("data"))}
    for b in others.values():
        b["inside"] = {}
    whole = draw({**{n: {**b, "inside": bakes[n]["boxes"]} for n, b in others.items()}, **own}, "") if others else ""
    data = {"last": engine.map, "bakes": bakes, "others": others, "whole": whole, "lanes": lanes, "fields": known}
    with open(os.path.join(HERE, "diagram.html"), encoding="utf-8") as f:
        text = f.read()
    return text.replace("[[DATA]]", json.dumps(data, ensure_ascii=False).replace("<", "\\u003c"))
