#!/usr/bin/env python3
"""Cuts the two hand-made deck quarters of San Francisco (Embarcadero Center with One Maritime Plaza, Yerba Buena Gardens with Moscone) out of
OpenStreetMap, with their real way ids, into levels.json: once; make.py sets them down. Metres from the anchor, clipped to the box.    cut-levels.py [norcal.osm.pbf] [tmp folder]"""
import json, math, os, subprocess, sys, tempfile
import xml.etree.ElementTree as ET
HERE = os.path.dirname(os.path.realpath(__file__)); PBF = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "../../cache/osm/norcal-latest.osm.pbf"); TMP = sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp()
GROUPS = {"embarcadero": (37.795245788, -122.398358674, (-230, -140, 250, 120)), "yerba": (37.7845, -122.4019, (-240, -141, 240, 144))}
KEEP = ("highway", "building", "building:part", "building:levels", "height", "min_height", "building:min_level", "roof:shape", "name", "layer", "bridge", "tunnel", "level", "oneway", "lanes", "width", "surface", "bicycle", "foot", "footway", "area", "leisure", "landuse", "natural", "man_made", "place", "cycleway", "incline", "covered", "indoor", "location")
FOOT = ("footway", "pedestrian", "steps", "path", "cycleway")
R = math.pi / 180 * 6378137


def clip(pts, b):
    """the pieces of a line within the box, cut at its edges"""
    out, cur = [], []
    ins = lambda p: b[0] <= p[0] <= b[2] and b[1] <= p[1] <= b[3]
    def cut(p, q):      # p in, q out
        t = min([1.0] + [(e - p[i]) / (q[i] - p[i]) for i, e in ((0, b[0]), (0, b[2]), (1, b[1]), (1, b[3])) if q[i] != p[i] and 0 <= (e - p[i]) / (q[i] - p[i]) <= 1 and ((q[i] < e) if e in (b[0], b[1]) and e == (b[0], b[1])[i] else q[i] > e)])
        return [round(p[0] + t * (q[0] - p[0]), 2), round(p[1] + t * (q[1] - p[1]), 2)]
    for i, p in enumerate(pts):
        if ins(p):
            if not cur and i: cur = [cut(p, pts[i - 1])]
            cur.append(p)
        elif cur: out.append(cur + [cut(cur[-1], p)]); cur = []
    if cur: out.append(cur)
    return [c for c in out if len(c) > 1 and c[0] != c[1]]


res = {}
for g, (la, lo, b) in GROUPS.items():
    p = os.path.join(TMP, g + ".osm"); box = f"{lo - .004},{la - .003},{lo + .004},{la + .003}"
    subprocess.run(["osmium", "extract", "-b", box, PBF, "-o", p, "--overwrite", "--no-progress"], check=True)
    root = ET.parse(p).getroot(); k = R * math.cos(math.radians(la)); at = {n.get("id"): [round((float(n.get("lon")) - lo) * k, 2), round((float(n.get("lat")) - la) * R, 2)] for n in root.iter("node")}
    ways = {}
    for w in root.iter("way"):
        t = {e.get("k"): e.get("v") for e in w.iter("tag")}; pts = [at[n.get("ref")] for n in w.iter("nd") if n.get("ref") in at]; hw = t.get("highway")
        if len(pts) < 2 or t.get("location") == "underground": continue
        closed = pts[0] == pts[-1]; keep = {a: v for a, v in t.items() if a in KEEP}; mid = [sum(q[i] for q in pts) / len(pts) for i in (0, 1)]
        if hw and not (closed and t.get("area") == "yes"):
            if hw in ("construction", "proposed", "elevator", "corridor") or t.get("tunnel") == "yes" or t.get("service") in ("parking_aisle", "driveway") or float(t.get("layer", "0").split(";")[0]) < 0: continue
            for i, c in enumerate(clip(pts, b)): ways[f"{w.get('id')}" + (f"#{i}" if i else "")] = {"tags": keep, "pts": c}
        elif closed and ("building" in t or "building:part" in t or hw or t.get("leisure") in ("park", "garden") or t.get("landuse") in ("grass", "flowerbed") or t.get("man_made") == "bridge"):
            if b[0] + 8 < min(q[0] for q in pts) and max(q[0] for q in pts) < b[2] - 8 and b[1] + 8 < min(q[1] for q in pts) and max(q[1] for q in pts) < b[3] - 8 or w.get("id") in ("28842443", "109141774", "109141776"): ways[w.get("id")] = {"tags": keep, "pts": pts}
    res[g] = {"at": [la, lo], "box": b, "ways": ways}
    foot = [w for w in ways.values() if w["tags"].get("highway") in FOOT]
    print(g, len(ways), "ways;", sum("building" in w["tags"] for w in ways.values()), "buildings;", len(foot), "walks,", sum(w["tags"].get("layer", "0") != "0" for w in foot), "off layer 0")
json.dump(res, open(os.path.join(HERE, "levels.json"), "w"), ensure_ascii=False, separators=(",", ":"))
