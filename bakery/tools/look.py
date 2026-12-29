#!/usr/bin/env python3
"""A first look at a new map without the game: its numbers, and a small plan of water, green, houses, streets and rails.

    look.py BAKE PICTURE.png [PIXELS]      BAKE: a map (its last bake) or the id of one
"""
import collections, json, os, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "runner"))
import bakes, store as stores
from PIL import Image, ImageDraw

GROUND, AREAS = "#ecebe6", {"water": "#8fb6d6", "park": "#bcd6a0", "grass": "#cfe0b4", "wood": "#9cc089", "pitch": "#a9cf9b", "sand": "#ead9a6", "paved": "#dcd6cc", "lot": "#d3d0ca", "dirt": "#cdbb9c"}
WIDTHS = ((3, "under 3"), (6, "3-6"), (9, "6-9"), (12, "9-12"), (99, "12 and more"))


def length(e):
    p = e["points"]
    return sum(((p[i] - p[i - 2]) ** 2 + (p[i + 1] - p[i - 1]) ** 2) ** 0.5 for i in range(2, len(p), 2))


def counts(title, rows, unit=""):
    print(f"{title}: " + ", ".join(f"{k} {v:.0f}{unit}" for k, v in collections.Counter(rows).most_common(16)))


def main(name, picture, pixels=760):
    store = stores.Store()
    steps = bakes.trace(store, bakes.get(store, name))["steps"]
    found = {f: h for slot, s in steps.items() if slot.split("/")[1].split("-", 1)[1] in ("city", "plants", "furniture", "name-plates") for f, h in s["files"].items()}

    def part(file):
        with open(store.object(found[file]), encoding="utf-8") as f:
            return json.load(f)
    city, houses, edges, areas, rails = (part(f + ".json") for f in ("city", "buildings", "edges", "areas", "rails"))
    print(f"{city['name']}: region {city['region']}, {city['attribution']}")
    print(f"{len(houses)} houses, {len(part('fringe.json'))} on the fringe, {len(part('trees.json'))} trees, {len(edges)} edges, {len(rails or [])} rails")
    counts("styles", [b["style"] for b in houses])
    counts("storeys", [b.get("levels") or 0 for b in houses])
    counts("roofs", [b.get("roof") for b in houses])
    by_kind, wide, stuff, walks = collections.Counter(), collections.Counter(), collections.Counter(), collections.defaultdict(list)
    for e in edges:
        m = length(e)
        by_kind[e.get("kind")] += m; stuff[e["surface"]] += m
        if not e["foot"]:
            wide[next(w for top, w in WIDTHS if e["width"] < top)] += m; walks[e.get("kind")].append((m, e["width"], e["walk"]))
    counts("metres by class", by_kind); counts("metres by surface", stuff); counts("carriageways, metres by width", wide)
    print("mean carriageway + pavement: " + ", ".join(f"{k} {sum(m * w for m, w, _ in v) / sum(m for m, _, _ in v):.1f}+{sum(m * p for m, _, p in v) / sum(m for m, _, _ in v):.1f}" for k, v in walks.items()))
    counts("names of streets", {e["name"]: e.get("kind") for e in edges if e.get("name")}.keys())
    counts("areas", [a["kind"] for a in areas]); counts("furniture", [f["kind"] for f in part("furniture.json")])
    print("landmarks: " + ", ".join(x["name"] for x in part("landmarks.json")[:20]))

    xs = [v for b in houses for v in b["ring"][::2]] + [-300, 300]
    ys = [v for b in houses for v in b["ring"][1::2]] + [-300, 300]
    west, north, scale = min(xs), max(ys), 2 * pixels / max(max(xs) - min(xs), max(ys) - min(ys))
    image = Image.new("RGB", (2 * pixels, 2 * pixels), GROUND)
    draw = ImageDraw.Draw(image)

    def at(p):
        return [((p[i] - west) * scale, (north - p[i + 1]) * scale) for i in range(0, len(p), 2)]
    for a in sorted(areas, key=lambda a: a["kind"] == "water"):
        if len(a["ring"]) > 5:
            draw.polygon(at(a["ring"]), fill=AREAS.get(a["kind"], "#ddd"))
    for e in sorted(edges, key=lambda e: not e["foot"]):
        draw.line(at(e["points"]), fill="#c98f5b" if e["foot"] else "#6d7078", width=max(1, round((1.5 if e["foot"] else e["width"]) * scale)))
    for r in rails or []:
        if isinstance(r.get("points"), list):
            draw.line(at(r["points"]), fill="#7a3fa0", width=3)
    for b in houses:
        n = b.get("levels") or 1
        draw.polygon(at(b["ring"]), fill="#e0b7a0" if n < 3 else "#c97f62" if n < 5 else "#8e3b2c")
    image.resize((pixels, pixels), Image.LANCZOS).save(picture)
    print(picture)


if __name__ == "__main__":
    if len(sys.argv) not in (3, 4):
        sys.exit(__doc__)
    main(*sys.argv[1:3], *map(int, sys.argv[3:]))
