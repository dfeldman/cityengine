#!/usr/bin/env python3
"""Ranks all landmarks of Paris and San Francisco by triangles, each built on its real outline (round 8).    rank-marks.py OUT_FOLDER
Writes OUT/marks.tsv (what rank-marks.cpp builds) and OUT/rings.json (outlines by OSM id, metres round their middle; make.py's heavy.json is cut from it). Build line in rank-marks.cpp."""
import json, math, os, subprocess, sys
import xml.etree.ElementTree as ET
HERE = os.path.dirname(os.path.realpath(__file__)); REPO = os.path.dirname(os.path.dirname(HERE)); OUT = sys.argv[1]; LM = os.path.join(REPO, "public", "landmarks"); R = math.pi / 180 * 6378137


def flat(n):
    for e in json.load(open(os.path.join(LM, n))):
        if "include" in e: yield from flat(e["include"])
        else: yield e


rings, rows = {}, []
for city, pbf in (("paris", "ile-de-france"), ("san-francisco", "norcal")):
    marks = [e for e in flat(city + ".json") if e.get("procedural")]; ids = sorted({i for e in marks for i in e.get("osm", [])})
    lst = os.path.join(OUT, city + ".ids"); osm = os.path.join(OUT, city + ".osm")
    with open(lst, "w") as f: f.write("\n".join(i[0] + i.split("/")[1] for i in ids))
    subprocess.run(["osmium", "getid", "-r", "-i", lst, os.path.join(REPO, "tools/cache/osm", pbf + "-latest.osm.pbf"), "-o", osm, "--overwrite", "--no-progress"])
    root = ET.parse(osm).getroot(); at = {n.get("id"): (float(n.get("lat")), float(n.get("lon"))) for n in root.iter("node")}
    ways = {w.get("id"): [n.get("ref") for n in w.iter("nd")] for w in root.iter("way")}; tag = lambda e: {t.get("k"): t.get("v") for t in e.iter("tag")}
    def put(key, outer, inner, tags):
        la, lo = (sum(at[n][i] for n in outer[0]) / len(outer[0]) for i in (0, 1)); k = R * math.cos(math.radians(la)); xy = lambda r: [[round((at[n][1] - lo) * k, 2), round((at[n][0] - la) * R, 2)] for n in r]
        rings[key] = {"at": [la, lo], "outer": [xy(r) for r in outer], "inner": [xy(r) for r in inner], "tags": tags}
    for w in root.iter("way"):
        r = ways[w.get("id")]
        if len(r) > 3 and r[0] == r[-1] and all(n in at for n in r): put("way/" + w.get("id"), [r], [], tag(w))
    for m in root.iter("relation"):
        got = {"outer": [], "inner": []}
        for role in got:
            left = [list(ways[x.get("ref")]) for x in m.iter("member") if x.get("type") == "way" and x.get("role") == role and x.get("ref") in ways]
            while left:
                r = left.pop()
                while r[0] != r[-1]:
                    j = next((i for i, q in enumerate(left) if r[-1] in (q[0], q[-1])), None)
                    if j is None: break
                    q = left.pop(j); r += q[1:] if q[0] == r[-1] else q[-2::-1]
                if r[0] == r[-1] and len(r) > 3: got[role].append(r)
        if got["outer"]: got["outer"].sort(key=len, reverse=True); put("relation/" + m.get("id"), got["outer"], got["inner"], tag(m))
    area = lambda r: abs(sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(r, r[1:]))) / 2
    for e in marks:
        point = "lat" in e and "size" in e; own = [rings[i] for i in e.get("osm", []) if i in rings]; best = max(own, key=lambda g: area(g["outer"][0]), default=None)
        if not point and not best and "lat" not in e: continue
        num = lambda v: v if isinstance(v, (int, float)) else "-"
        h = str((best or {"tags": {}})["tags"].get("height", "30")).split()[0]; h = h if h.replace(".", "", 1).isdigit() else "30"
        ring = " ".join(f"{x} {y}" for x, y in best["outer"][0][:-1]) if best and not point else ""
        rows.append("\t".join(map(str, (city, e["name"].replace("\t", " "), e["procedural"], num(e.get("front")), num(e.get("rotateDeg")), *(e.get("size") or ["-", "-"]), num(e.get("height")), num(e.get("scale")), h, int(bool(e.get("drape"))), ",".join(e.get("osm", [])) or "-", ring))))
json.dump(rings, open(os.path.join(OUT, "rings.json"), "w"), ensure_ascii=False)
open(os.path.join(OUT, "marks.tsv"), "w").write("\n".join(rows) + "\n"); print(len(rows), "landmarks,", len(rings), "outlines")
