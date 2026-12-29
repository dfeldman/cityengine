"""For the two steps that find the real shops of a city with port/tools/poi-bake.py and port/tools/poi/build.py: gives those scripts, unchanged,
the folders they expect, filled with the inputs of the job. Whatever would come from the network or from another folder is not there.
"""
import importlib.util, json, os, sys, types
import job, osm

HOME = os.path.join(os.environ["TMPDIR"], "home")   # what the scripts take for the checkout with the maps
ROOT = os.path.abspath("../../..")                   # the job's copy of the code
index = job.read("map", "index.json")
city = index["id"]
folder = os.path.join(HOME, "public/cities", city)


def script(path):
    spec = importlib.util.spec_from_file_location(os.path.basename(path)[:-3].replace("-", "_"), os.path.join(ROOT, path))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def link(target, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    os.symlink(target, path)


def prepare(poi_bake):
    """the map's tiles and the cut of OpenStreetMap where poi-bake.py looks for them"""
    osm.on_path()
    link(job.folder("map"), os.path.join(folder, "v3"))
    link(osm.pbf(), os.path.join(HOME, "tools/cache/osm", "cut.osm.pbf"))
    poi_bake.PBF[city] = "cut.osm.pbf"


def rows_instead_of_duckdb(path):
    """poi-bake.py asks duckdb for eight columns of a .parquet; here they are lines of JSON, the same rows in the same order"""
    class Rows:
        def execute(self, *_):
            return self

        def fetchall(self):
            with open(path, encoding="utf-8") as f:
                return [json.loads(line) for line in f]
    sys.modules["duckdb"] = types.SimpleNamespace(connect=Rows)
