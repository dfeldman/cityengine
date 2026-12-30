#!/usr/bin/env python3
"""Everything OpenStreetMap has round a small map, asked of Overpass in one question: an extract, as Geofabrik has them for whole countries.

    area.py MAP FOLDER [--margin METRES]

Writes FOLDER/osm/<place>.osm.pbf and the source osm-area-<city>, pinned: for the steps that ask osmium (shops, use of buildings, courts).
Then `downloads.py fetch MAP --cache FOLDER` cuts its answers from the same file and asks the network only for the ground.
The margin (1000 m) must hold what the bake looks at round the box: the massing of the fringe, 700 m. For a map wider than some
5 km take an extract of Geofabrik instead, `osmium extract` the box out of it and add it with `bake source add`.
"""
import datetime, json, math, os, subprocess, sys, urllib.parse, urllib.request

HERE = os.path.dirname(os.path.realpath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "runner"))
import store as stores
from recipes import BAKERY, REPO, Recipes, load
from sources import Sources

SERVER = "https://overpass-api.de/api/interpreter"
WIDEST = 8000   # m; more is too much to ask of a public server


def box(place, margin):
    """south, west, north, east"""
    m, c = 111_320, place["centre"]
    reach = {side: place.get("box", {}).get(side, place["radius"]) + margin for side in ("west", "east", "south", "north")}
    if max(reach["west"] + reach["east"], reach["south"] + reach["north"]) > WIDEST:
        raise SystemExit(f"more than {WIDEST} m wide: take an extract of Geofabrik")
    k = m * math.cos(math.radians(c["lat"]))
    return [round(v, 5) for v in (c["lat"] - reach["south"] / m, c["lon"] - reach["west"] / k, c["lat"] + reach["north"] / m, c["lon"] + reach["east"] / k)]


def main(args):
    margin = float(args.pop(args.index("--margin") + 1)) if "--margin" in args else 1000
    args = [a for a in args if a != "--margin"]
    if len(args) != 2:
        raise SystemExit(__doc__)
    name, folder = args
    recipe = Recipes().recipe(name)
    place, city = recipe.get("place", name), recipe["data"]
    b = box(load(os.path.join(REPO, "runtime/data/cities", city, "maps", f"{place}.json")), margin)
    to = os.path.join(folder, "osm", f"{place}.osm.pbf")
    os.makedirs(os.path.dirname(to), exist_ok=True)
    # (ways and areas whole, also where they leave the box; of borders and routes only that they are there)
    query = f'[out:xml][timeout:300][bbox:{",".join(map(str, b))}];(node;way;rel;)->.a;(rel.a[type~"^(multipolygon|building)$"];way.a;)->.whole;(.a;.whole;way(r.whole)->.w;.w;node(w.w);node(w.whole););out meta;'
    ask = urllib.request.Request(SERVER, urllib.parse.urlencode({"data": query}).encode(), {"User-Agent": "map-bake/1.0"})
    xml = to[:-4] + ".xml"
    with urllib.request.urlopen(ask, timeout=330) as r, open(xml, "wb") as f:
        while part := r.read(1 << 20):
            f.write(part)
    with open(xml, "rb") as f:
        head = f.read(2000).decode(errors="replace")
        f.seek(max(0, os.path.getsize(xml) - 2000))
        if "<osm" not in head or "<remark>" in (end := f.read().decode(errors="replace")) or not end.rstrip().endswith("</osm>"):
            raise SystemExit(f"Overpass did not answer in full: see {xml}")
    day = head.partition('osm_base="')[2].partition('"')[0]
    subprocess.run(["osmium", "sort", xml, "-o", to, "--overwrite", "--no-progress", "-f", "pbf", "--output-header", f"osmosis_replication_timestamp={day}"], check=True)
    os.remove(xml)
    source, path = f"osm-area-{city}", os.path.join(BAKERY, "sources", f"osm-area-{city}.json")
    if not os.path.exists(path):
        west, south, east, north = b[1], b[0], b[3], b[2]
        about = {"name": source, "what": f"Everything OpenStreetMap has in {west},{south},{east},{north}, for the steps that ask osmium: one answer of Overpass (bakery/tools/area.py).",
                 "maker": "OpenStreetMap contributors", "license": "ODbL-1.0", "credit": "© OpenStreetMap contributors", "url": "https://www.openstreetmap.org/copyright", "redistribute": True}
        with open(path, "w") as f:
            json.dump(about, f, indent=2, ensure_ascii=False)
            f.write("\n")
    today = datetime.date.today().isoformat()
    now = Sources(stores.Store(), REPO).add(source, today[:7], [to], accessed=today)["snapshots"][today[:7]]
    print(f"{source}@{today[:7]}: {now['bytes'] / 1e6:.1f} MB, OpenStreetMap of {day}")


if __name__ == "__main__":
    main(sys.argv[1:])
