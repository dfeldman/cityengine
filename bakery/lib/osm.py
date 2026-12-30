"""For steps that ask osmium (`"programs": ["osmium"]`): a cut of OpenStreetMap, some tags of it, as lines of GeoJSON."""
import json, os, subprocess
import job

OSMIUM = job._job["programs"]["osmium"]


def on_path():
    """for a script that starts "osmium" itself: that program and no other from its folder"""
    folder = os.path.join(os.environ["TMPDIR"], "programs")
    os.makedirs(folder, exist_ok=True)
    if not os.path.exists(os.path.join(folder, "osmium")):
        os.symlink(OSMIUM, os.path.join(folder, "osmium"))
        os.environ["PATH"] = folder + ":" + os.environ["PATH"]


def pbf(name="osm"):
    """the one file of an input"""
    (file,) = os.listdir(job.folder(name))
    return os.path.join(job.folder(name), file)


def features(box, filters, *export, name="osm"):
    """every object with one of these tags (`nwr/building`, `a/place=square`) that touches the box (west, south, east, north)"""
    at = lambda f: os.path.join(os.environ["TMPDIR"], f)
    run = lambda *c: subprocess.run([OSMIUM, *c, "--overwrite"], check=True)
    run("extract", "-b", ",".join(map(str, box)), pbf(name), "-o", at("box.osm.pbf"))
    run("tags-filter", at("box.osm.pbf"), *filters, "-o", at("some.osm.pbf"))
    run("export", at("some.osm.pbf"), "-f", "geojsonseq", "-x", "print_record_separator=false", *export, "-o", at("some.jsonl"))
    with open(at("some.jsonl"), encoding="utf-8") as f:
        for line in f:
            if line.strip():   # (one empty line where nothing fits)
                yield json.loads(line)
