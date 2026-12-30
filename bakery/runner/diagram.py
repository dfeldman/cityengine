"""The steps of a recipe and what each takes from which, as one page (diagram.html): `bake diagram MAP`.

All of it comes from the recipe and the steps' step.json; nothing is run and nothing of a bake is needed. A box is a product with the
steps that make it. Boxes stand in columns: each is to the right of all it reads. An arrow that says nothing new, because a longer way
through other boxes leads there too, is not drawn; the list under the picture names every input. An input that a map may lack (`?`) is left
out if this map has no file of it.
"""
import glob, html, json, os, re

import recipes as recipe_files

WIDE, GAP, BETWEEN = 164, 52, 14    # px: a box, the room between columns, and between the boxes of one
LINE, LETTER = 15, 6.1              # px: a line of small text, and about what a letter of it takes
ROUNDS = 40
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


def there(engine, kind, rest):
    """whether this map has any file of an input from outside; what cannot be looked up here counts as there"""
    if kind == "source":
        name, _, rest = rest.partition("/")
        all = os.path.join(recipe_files.BAKERY, "sources")
        shot = recipe_files.load(os.path.join(all, name + ".json"))["use"]
        fits = re.compile(glob.translate(rest.rstrip("?"), recursive=True, include_hidden=True, seps="/")).match
        return any(map(fits, recipe_files.load(os.path.join(all, "trees", f"{name}@{shot}.json"))))
    if kind == "data":
        return bool(glob.glob(os.path.join(engine.repo, "port", "data", rest.rstrip("?")), recursive=True))
    return True


def boxes(engine):
    """{product: what the page says of it}"""
    recipe, steps, out = engine.recipe, engine.recipes.step, {}
    for product, chain in recipe["products"].items():
        box = out[product] = {"product": product, "steps": [], "takes": {}, "outside": {}, "tests": [], "game": recipe.get("game", {}).get(product, "").replace("{map}", engine.map)}
        for name in chain:
            step = steps(name)
            params = engine.recipes.params(step, recipe)
            own = {k: v for k, v in recipe.get("params", {}).get(name, {}).items() if k not in ("passes", "pass-changes")}
            box["steps"].append({"name": name, "does": step["does"], "makes": step["writes"], "params": own, "passes": passes(params), "language": language(step)})
            for spec in engine.reads(step).values():
                if wanted := recipe_files.of_products(spec):
                    for p, pattern in wanted:
                        if p in recipe["products"] and p != product:
                            box["takes"].setdefault(p, []).append(pattern or "all files")
                else:
                    for p in listed(spec["from"]):
                        kind, _, rest = p.replace("{map}", engine.map).replace("{data}", recipe.get("data", "")).partition(":")
                        rest = rest.replace("{place}", engine.recipe.get("place") or engine.map)
                        if not rest.endswith("?") or there(engine, kind, rest):
                            box["outside"].setdefault(kind, []).append(rest.rstrip("?"))
        box["outside"] = {k: list(dict.fromkeys(v)) for k, v in box["outside"].items()}
        for name in recipe.get("tests", {}).get(product, []):
            box["tests"].append({"name": name, "does": steps(name)["does"]})
    return out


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
    """the small print in a box: the product if it is not called like its step, its sources, its tests"""
    out, names = [], [s["name"] for s in box["steps"]]
    if names != [box["product"]]:
        out.append(("made", "makes " + box["product"]))
    if sources := list(dict.fromkeys(p.split("/")[0].removesuffix("-" + place) for p in box["outside"].get("source", []))):
        out.append(("from", fit("from " + ", ".join(sources))))
    if box["tests"]:
        out.append(("test", f"{len(box['tests'])} test{'s' * (len(box['tests']) > 1)}"))
    return out


def draw(all, place):
    high = {n: 20 + 17 * len(b["steps"]) + LINE * len(lines(b, place)) for n, b in all.items()}
    where, ways, wide, down = lay({n: list(b["takes"]) for n, b in all.items()}, high)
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
        out.append(f'<g class="box {kind}" data-n="{e(n)}" tabindex="0" role="button" aria-label="{e(n)}" transform="translate({x:.0f} {y:.1f})"><rect width="{WIDE}" height="{high[n]}" rx="5"/>')
        at = 21
        for s in b["steps"]:
            out.append(f'<text class="name" x="10" y="{at}">{e(s["name"])}</text>')
            at += 17
        for kind, text in lines(b, place):
            out.append(f'<text class="{kind}" x="10" y="{at - 1}">{e(text)}</text>')
            at += LINE
        out.append("</g>")
    return (f'<svg viewBox="0 0 {wide} {down:.0f}" width="{wide}" height="{down:.0f}" role="group" aria-label="The steps and what each takes from which">'
            '<defs><marker id="tip" viewBox="0 0 8 8" refX="3" refY="4" markerWidth="7" markerHeight="7" orient="auto"><path d="M0 0L8 4L0 8z"/></marker></defs>' + "".join(out) + "</svg>")


def page(engine):
    all = boxes(engine)
    sources = {p.split("/")[0] for b in all.values() for p in b["outside"].get("source", [])}
    words = {
        "MAP": engine.map, "STEPS": sum(len(b["steps"]) for b in all.values()), "TESTS": sum(len(b["tests"]) for b in all.values()),
        "SOURCES": len(sources), "GAME": sum(bool(b["game"]) for b in all.values()), "BETWEEN": sum(not b["game"] for b in all.values()),
    }
    with open(os.path.join(HERE, "diagram.html"), encoding="utf-8") as f:
        text = f.read()
    for k, v in words.items():
        text = text.replace(f"[[{k}]]", html.escape(str(v)))
    return text.replace("[[SVG]]", draw(all, engine.recipe.get("place") or engine.recipe.get("data") or engine.map)).replace("[[DATA]]", json.dumps(all, ensure_ascii=False).replace("<", "\\u003c"))
