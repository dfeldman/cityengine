#!/usr/bin/env python3
"""The tests of the landmarks, tried on a made-up region: what they must find, and what they must leave alone (seconds)."""
import json, os, shutil, subprocess, sys, tempfile

BAKERY = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
top = tempfile.mkdtemp()
failed = 0


def put(path, o):
    path = os.path.join(top, path)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write(o if isinstance(o, str) else json.dumps(o))


def ran(step, **inputs):
    """the checks of a step by name: (ok, found)"""
    out = os.path.join(top, "out")
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    put("job.json", {"in": {k: os.path.join(top, v) for k, v in {"hand": "hand", **inputs}.items()}, "out": out, "params": {"tall": 35}})
    r = subprocess.run([sys.executable, os.path.join(top, "bakery/steps", step, "main.py")], capture_output=True, text=True,
                       env={**os.environ, "JOB": os.path.join(top, "job.json"), "PYTHONPATH": os.path.join(top, "bakery/lib")})
    if r.returncode:
        raise SystemExit(r.stderr)
    with open(os.path.join(out, "result.json"), encoding="utf-8") as f:
        return {c["name"]: (c["ok"], c["found"]) for c in json.load(f)["checks"]}


def expect(what, found, ok, *words, without=()):
    global failed
    good = found[0] == ok and all(w in found[1] for w in words) and not any(w in found[1] for w in without)
    failed += not good
    print(("ok " if good else "FAILED ") + what + ("" if good else f": {found}"))


def buildings(name, rows):
    put(f"{name}/buildings.json", "[" + ",".join("\n" + json.dumps(b) for b in rows) + "\n]\n")


try:
    for d in ("lib/landmarks.py", "lib/job.py", "lib/testing.py", "steps/test-landmarks", "steps/test-landmark-lists"):
        to = os.path.join(top, "bakery", d)
        os.makedirs(os.path.dirname(to), exist_ok=True)
        (shutil.copytree if os.path.isdir(os.path.join(BAKERY, d)) else shutil.copy)(os.path.join(BAKERY, d), to)
    put("maps/cities/town/maps/town.json", {"id": "town", "region": "land", "skyline": [{"name": "Far Tower", "procedural": "farTower"}]})
    put("maps/cities/town/maps/small.json", {"id": "small", "region": "land"})
    put("hand/public/landmarks/land.json", [
        {"include": "land/more.json"},
        {"name": "Whole", "osm": "way/1", "procedural": "hall"}, {"name": "Parts", "osm": ["way/2"], "procedural": "hall"},
        {"name": "On parts", "on": "way/2", "procedural": "clock"}, {"name": "Point", "lat": 0, "lon": 0, "procedural": "hall"},
        {"name": "Gone", "osm": ["relation/5"], "procedural": "hall"}, {"name": "Far", "osm": ["way/12"], "procedural": "hall"},
        {"name": "Nobody knows", "osm": ["way/13"], "procedural": "hall"}, {"name": "Dressed", "osm": ["way/1", "way/14"], "restyle": "brick"},
        {"name": "Second", "osm": ["way/1"], "procedural": "hall"}, {"include": "land/lost.json"}])
    put("hand/public/landmarks/land/more.json", [{"name": "Misspelt", "lat": 0, "lon": 0, "procedural": "hal"}])
    put("hand/public/landmarks/land/alone.json", [])
    put("hand/public/landmarks/land.where.json", {"at": {"way/2": [0, 0], "relation/5": [0.001, 0.001], "way/12": [1, 1], "way/14": [0.001, 0]}})
    head = {"region": "land", "origin": {"lat": 0, "lon": 0}, "box": {"x0": -500, "x1": 500, "z0": -500, "z1": 500}}
    here = [{"id": 1, "h": None, "parts": [{"h": None}]}, {"id": 21, "partOf": 2}]   # (a height can be null)
    for name in ("town", "small"):
        put(f"{name}/city.json", {"id": name, **head})
        buildings(name, here)
        put(f"{name}/fringe.json", "null\n")
    CITY = "every landmark of this map has its building in the city"
    small = ran("test-landmarks", tested="small", maps="maps")
    expect("a small map misses what stands inside its box, and only that", small[CITY], False, '"Gone"', "relation/5", '"On parts"', '"Dressed"', "way/14",
           without=('"Whole"', '"Parts"', '"Point"', '"Far"', '"Nobody knows"'))
    expect("of what nobody knows the place it says so", small["landmarks that are not on this map, and nobody knows where they stand"], True, '"Nobody knows"', without=('"Far"',))
    expect("the whole city misses all", ran("test-landmarks", tested="town", maps="maps")[CITY], False, '"Gone"', '"Far"', '"Nobody knows"')
    buildings("small", [*here, {"id": 11}, {"id": 14}, {"id": 2}])
    expect("nothing is missing once the buildings are there", ran("test-landmarks", tested="small", maps="maps")[CITY], True)
    buildings("small", [*here, {"id": 2}])
    put("known/cities/town/known/landmarks.json", {"list": [
        {"fault": "not on the map", "name": "Gone", "osm": ["relation/5"], "why": "x"}, {"fault": "not on the map", "name": "Dressed", "osm": ["way/14"], "why": "x"},
        {"fault": "not on the map", "name": "Whole", "osm": ["way/1"], "why": "x"}, {"fault": "taken", "name": "Second", "why": "x"}, {"fault": "no model", "name": "Point", "why": "x"}]})
    noted = ran("test-landmarks", tested="small", maps="maps", known="known")
    expect("known faults do not fail", noted[CITY], True)
    expect("a known fault that is mended is named", noted["known faults that are gone: take them out of the list"], True, "way/1")
    put("tiles/index.json", {"id": "small", **head, "tiles": [{"tx": 0, "ty": 0}], "legacy": {"landmarks": [{"id": 9, "name": "High House"}]}})
    put("tiles/0_0.json", {"buildings": [{"ref": "b1", "way": 0, "h": 4000}, {"ref": "b2", "parts": [{"ref": "b21", "way": 1}]}, {"ref": "b9", "way": 2, "h": 5000}]})
    tiles = ran("test-landmarks", tested="tiles", maps="maps")
    expect("the tiles say the same", tiles[CITY.replace("city", "tiles")], False, '"Gone"', '"On parts"', without=('"Whole"', '"Parts"'))
    expect("high buildings without a model are counted", tiles["buildings of 35 m and more without a model of their own"], True, "1 of 2: High House 50 m")

    put("names/names.json", ["hall", "clock"])
    lists = ran("test-landmark-lists", tested="names", maps="maps")
    expect("a model that does not exist", lists["the game can make every model the lists name"], False, '"Misspelt" (model hal, land/more.json)')
    expect("two entries for one building", lists["no landmark names a building that an earlier one has"], False, '"Second"', 'belongs to "Whole"')
    expect("an include that leads nowhere", lists["every file that a list includes is there"], False, "land/lost.json")
    expect("a file that nothing includes", lists["every file of landmarks is included somewhere"], False, "land/alone.json")
    expect("the skyline", lists["the game can make every model on the skyline"], False, "Far Tower")
    lists = ran("test-landmark-lists", tested="names", maps="maps", known="known")
    expect("a known one does not fail", lists["no landmark names a building that an earlier one has"], True)
    expect("a known one that is mended is named", lists["known faults that are gone: take them out of the list"], True, "Point", without=("Second",))
finally:
    shutil.rmtree(top)
sys.exit(f"{failed} failed" if failed else 0)
