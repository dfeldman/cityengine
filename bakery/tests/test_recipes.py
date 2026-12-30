#!/usr/bin/env python3
"""What a recipe can say beyond the first tests of the runner: a product taken away, a map that is not called like its downloads; the credits of
an input that takes a part of a product; and the lists of places that both a hand and a step can make;
and the statues that may not be used. python3 bakery/tests/test_recipes.py"""
import json, os, pathlib, shutil, struct, subprocess, sys, tempfile, unittest

HERE = os.path.dirname(os.path.abspath(__file__))
BAKERY, REPO = os.path.dirname(HERE), os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path[:0] = [os.path.join(BAKERY, "runner")]
import bakes, inputs, recipes, store


class Recipe(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.dir)

    def recipe(self, name, **o):
        with open(f"{self.dir}/{name}.json", "w") as f:
            json.dump(o, f)
        return recipes.Recipes(self.dir).recipe(name)

    def test_a_product_taken_away_goes_with_all_that_is_its_own(self):
        self.recipe("all", products={"a": ["one"], "b": ["two"], "c": ["one"]}, tests={"b": ["look"]}, params={"one": {"x": 1}, "two": {"x": 1}, "look": {"x": 1}},
                    game={"a": "g", "b": "g"})
        r = self.recipe("few", extends="all", products={"b": [], "c": []})
        self.assertEqual(r, {"products": {"a": ["one"]}, "tests": {}, "params": {"one": {"x": 1}}, "game": {"a": "g"}})
        self.assertEqual(self.recipe("again", extends="few", products={"b": ["two"]})["products"], {"a": ["one"], "b": ["two"]})


class Parts(unittest.TestCase):
    def test_a_map_of_another_place(self):
        asked, folder = [], tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, folder)
        for kind, given in (("source", None), ("source", "y"), ("map", "y")):
            i = inputs.Inputs(store.Store(folder), folder, "x", "d", place=given)
            i._source = i._place = lambda kind, rest, spec: (asked.append(rest), ("", {"f": "0"}, None))[1]
            i.find({"from": kind + ":s/{map}/{place}/{data}"}, "here")
        self.assertEqual(asked, ["s/x/x/d", "s/y/y/d", "s/x/y/d"])

    def test_behind_a_part_of_a_product(self):
        """a step that takes one file of a product was made with all that the product was made from"""
        record = {"steps": {"a": {"files": {"n": "1", "m": "2"}, "inputs": {}}, "b": {"files": {"o": "3"}, "inputs": {"a": {"n": "1"}}},
                            "c": {"files": {"q": "4"}, "inputs": {}}, "t": {"files": {"o": "3"}, "inputs": {}, "result": {}}}}
        self.assertEqual(bakes.behind(record, ["b"]), ["b", "a"])


class Places(unittest.TestCase):
    def places(self, params, made=("courts",)):
        work = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, work)
        files = {"data/cities/x/city.json": {"lat": 1, "lon": 2}, **{f"data/cities/x/places/{n}.json": {"by": "hand"} for n in ("courts", "low", "stairs")},
                 **{f"made/{n}.json": {"by": "step", "_": "a note"} for n in made}}
        for path, o in files.items():
            os.makedirs(os.path.dirname(f"{work}/{path}"), exist_ok=True)
            pathlib.Path(work, path).write_text(json.dumps(o))
        os.makedirs(work + "/out")
        pathlib.Path(work, "job.json").write_text(json.dumps({"in": {n: f"{work}/{n}" for n in ("data", "made")}, "params": {"from-steps": [], "later": [], **params}, "out": work + "/out"}))
        env = {**os.environ, "JOB": work + "/job.json", "PYTHONPATH": f"{BAKERY}/lib:{REPO}/runtime/tools/postbake", "PYTHONDONTWRITEBYTECODE": "1"}
        done = subprocess.run([sys.executable, "main.py"], cwd=BAKERY + "/steps/places", env=env, capture_output=True, text=True)
        return {p.stem: json.loads(p.read_text())["by"] for p in pathlib.Path(work, "out").iterdir()} if not done.returncode else done.stderr

    def test_the_list_named_in_the_recipe_wins(self):
        self.assertEqual(self.places({"from-steps": ["courts"], "later": ["low"]}), {"courts": "step", "stairs": "hand"})

    def test_from_both_and_nothing_said(self):
        self.assertIn("courts: a step makes it and runtime/data has it", self.places({}))

    def test_named_but_not_made(self):
        self.assertIn('"from-steps" names low', self.places({"from-steps": ["courts", "low"]}))


class Statues(unittest.TestCase):
    def test_what_is_blocked_is_left_out(self):
        """the step statues-webp, on two files that have no picture"""
        dir = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, dir)
        with open(REPO + "/runtime/tools/not-free-models.json") as f:
            blocked = sorted(json.load(f)["blocked"])
        for id in [*blocked, "free"]:
            os.makedirs(f"{dir}/models/{id}")
            with open(f"{dir}/models/{id}/{id}.lod0.glb", "wb") as f:
                f.write(b"glTF" + struct.pack("<4I", 2, 24, 4, 0x4e4f534a) + b"{}  ")
        os.makedirs(dir + "/corrected")
        with open(dir + "/job.json", "w") as f:
            json.dump({"in": {"models": dir + "/models", "corrected": dir + "/corrected"}, "params": {"quality": 86}, "out": dir + "/out"}, f)
        subprocess.run(["node", BAKERY + "/steps/statues-webp/main.mjs"], env={**os.environ, "JOB": dir + "/job.json"}, check=True, stdout=subprocess.DEVNULL)
        self.assertEqual(os.listdir(dir + "/out"), ["free"])


if __name__ == "__main__":
    unittest.main()
