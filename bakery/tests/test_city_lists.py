#!/usr/bin/env python3
"""Programs that a step starts (runner/programs.py), and the steps made of the per-city scripts, on made-up inputs: python3 bakery/tests/test_city_lists.py"""
import glob, json, os, pathlib, shutil, struct, subprocess, sys, tempfile, unittest

HERE = os.path.dirname(os.path.abspath(__file__))
BAKERY, REPO = os.path.dirname(HERE), os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path[:0] = [HERE, os.path.join(BAKERY, "runner")]
import programs, recipes
from test_runner import Kitchen

STEPS = ["shops-mapped", "shops", "building-use", "courts", "setts", "building-labels", "zoo-herds"]
TOWN = """<osm version="0.6"><node id="1" lat="10.0000" lon="20.0000"/><node id="2" lat="10.0000" lon="20.0002"/><node id="3" lat="10.0002" lon="20.0002"/>
<node id="4" lat="10.0002" lon="20.0000"/><node id="5" lat="10.0001" lon="20.0001"><tag k="amenity" v="theatre"/></node>
<way id="7"><nd ref="1"/><nd ref="2"/><nd ref="3"/><nd ref="4"/><nd ref="1"/><tag k="building" v="yes"/></way>
<way id="8"><nd ref="1"/><nd ref="2"/><nd ref="3"/><nd ref="4"/><nd ref="1"/><tag k="sport" v="boules"/></way></osm>"""


class Programs(Kitchen):
    def test_declared_is_found_and_in_the_key(self):
        self.step("first", "import job, subprocess\nout = subprocess.run([job._job['programs']['git'], '--version'], capture_output=True, text=True).stdout\njob.write('n.json', out.split()[0])\n",
                  writes=["n.json"], programs=["git"])
        self.step("double", "import job\njob.write('m.json', 1)\n", writes=["m.json"])
        self.assertIn("n/1-first", self.ran())
        self.assertEqual(self.made("n", "n.json"), "git")
        self.assertEqual(self.ran(), [])
        real, programs.versions = programs.versions, lambda names: {n: "another" for n in names}
        self.addCleanup(setattr, programs, "versions", real)
        self.assertEqual(self.ran(), ["n/1-first"])

    def test_not_installed_stops_the_bake(self):
        self.step("first", "", writes=["n.json"], programs=["no-such-program"])
        with self.assertRaisesRegex(SystemExit, "no-such-program is not installed"):
            self.bake()


class Steps(unittest.TestCase):
    def test_written_down_soundly(self):
        r = recipes.Recipes()
        for name in STEPS:
            step = r.step(name)
            for c in step["code"]:
                kind, _, rest = c.rpartition(":")
                self.assertTrue(glob.glob(os.path.join({"": step["folder"], "lib": BAKERY + "/lib", "repo": REPO}[kind], rest)), f"{name}: {c}")
            with open(os.path.join(step["folder"], "main.py")) as f:
                self.assertLess(len(f.readlines()), 100, name)

    def run_step(self, name, inputs, params):
        """the step's main on given files, outside the clean room"""
        work = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, work)
        for path, text in inputs.items():
            os.makedirs(os.path.dirname(f"{work}/{path}"), exist_ok=True)
            with open(f"{work}/{path}", "w") as f:
                f.write(text)
        os.makedirs(work + "/tmp")
        os.makedirs(work + "/out")
        with open(work + "/job.json", "w") as f:
            json.dump({"in": {p.split("/")[0]: f"{work}/{p.split('/')[0]}" for p in inputs}, "params": params, "out": work + "/out", "programs": {"osmium": shutil.which("osmium")}}, f)
        env = {**os.environ, "JOB": work + "/job.json", "TMPDIR": work + "/tmp", "PYTHONPATH": f"{BAKERY}/lib:{REPO}/runtime/tools/postbake", "PYTHONDONTWRITEBYTECODE": "1"}
        done = subprocess.run([sys.executable, "main.py"], cwd=os.path.join(BAKERY, "steps", name), env=env, capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stderr)
        return {p.name: p.read_bytes() for p in pathlib.Path(work, "out").iterdir()}

    @unittest.skipUnless(shutil.which("osmium"), "osmium is not installed")
    def test_a_theatre_inside_a_building_says_what_it_is(self):
        index = {"id": "town", "origin": {"lat": 10, "lon": 20}, "box": {"x0": -100, "x1": 100, "z0": -100, "z1": 100}}
        out = self.run_step("building-use", {"map/index.json": json.dumps(index), "osm/town.osm": TOWN}, {})
        self.assertEqual(out, {"town-use.bin": b"USE1" + struct.pack("<IQB", 1, 7, 5)})

    @unittest.skipUnless(shutil.which("osmium"), "osmium is not installed")
    def test_courts_only_in_the_box(self):
        for box, n in (([19, 9, 21, 11], 1), ([20.0001, 9, 21, 11], 0)):
            courts = json.loads(self.run_step("courts", {"osm/town.osm": TOWN}, {"box": box})["courts.json"])["courts"]
            self.assertEqual([c["what"] for c in courts], ["boules"] * n)

    def test_labels_without_notes(self):
        out = self.run_step("building-labels", {"looks/x.json": json.dumps({"9": {"wall": "#fff", "note": "no", "bands": False, "inner": True}})}, {"old_town": "inner"})
        self.assertEqual(json.loads(out["building-labels.json"]), {"9": {"wall": "#fff", "old_town": True}})


if __name__ == "__main__":
    unittest.main(argv=[sys.argv[0], "Programs.test_declared_is_found_and_in_the_key", "Programs.test_not_installed_stops_the_bake", "Steps"] if len(sys.argv) == 1 else None)
