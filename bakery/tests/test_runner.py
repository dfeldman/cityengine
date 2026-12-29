#!/usr/bin/env python3
"""The runner's own tests, on a small made-up checkout: python3 bakery/tests/test_runner.py"""
import contextlib, io, json, os, re, shutil, sys, tempfile, time, unittest

HERE = os.path.dirname(os.path.abspath(__file__))
BAKERY, REPO = os.path.dirname(HERE), os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(BAKERY, "runner"))
import bakes, engine, recipes, room, store

PY = {"run": ["python3", "main.py"], "code": ["main.py"], "does": "a test"}
COUNT = "import job\njob.write('n.json', job.read('data', 'cities/x/n.json')['n'] {})\n"


class Kitchen(unittest.TestCase):
    """every test gets a checkout with one map, x, and an empty store"""

    def setUp(self):
        self.repo = os.path.realpath(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.repo)
        shutil.copytree(os.path.join(BAKERY, "lib"), self.repo + "/bakery/lib")
        self.store = store.Store(self.repo + "/store")
        self.addCleanup(self.store.db.close)
        self.file("port/data/cities/x/n.json", {"n": 1})
        self.step("first", COUNT.format(""), reads={"data": "data:cities/{data}/n.json"}, writes=["n.json"])
        self.step("double", "import job\njob.write('m.json', job.read('n', 'n.json') * job.params['by'])\n", reads={"n": "product:n"}, writes=["m.json"],
                  params={"by": {"type": "number", "default": 2}})
        self.recipe = {"data": "x", "products": {"n": ["first"], "m": ["double"]}, "game": {"m": "game/{map}"}}

    def file(self, path, o):
        full = os.path.join(self.repo, path)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "w") as f:
            f.write(o if isinstance(o, str) else json.dumps(o))

    def step(self, name, text, file="main.py", **more):
        self.file(f"bakery/steps/{name}/step.json", {"name": name, **PY, **more})
        self.file(f"bakery/steps/{name}/{file}", text)

    def bake(self, **how):
        self.file("bakery/recipes/x.json", self.recipe)
        r = recipes.Recipes(self.repo + "/bakery/recipes", self.repo + "/bakery/steps", self.repo)
        self.lines = []
        self.engine = engine.Engine(r, self.store, "x", say=self.lines.append, **how)
        self.engine.all()
        return {p.slot: p.state for p in self.engine.parts}

    def ran(self, **how):
        return [s for s, state in self.bake(**how).items() if state == "ran"]

    def made(self, product, name):
        with open(self.store.object(self.engine.done[product].files[name])) as f:
            return json.load(f)

    # what runs, and when

    def test_runs_once(self):
        self.assertEqual(self.ran(), ["n/1-first", "m/1-double"])
        self.assertEqual(self.made("m", "m.json"), 2)
        self.assertEqual(self.ran(), [])

    def test_changed_input(self):
        self.bake()
        self.file("port/data/cities/x/n.json", {"n": 5})
        self.assertEqual(self.ran(), ["n/1-first", "m/1-double"])
        self.assertEqual(self.made("m", "m.json"), 10)
        self.assertIn("changed: data", self.lines[0])

    def test_same_output_stops_there(self):
        self.bake()
        self.file("port/data/cities/x/n.json", {"n": 1, "remark": "no matter"})
        self.assertEqual(self.ran(), ["n/1-first"])

    def test_changed_code(self):
        self.bake()
        self.step("first", COUNT.format("+ 1"), reads={"data": "data:cities/{data}/n.json"}, writes=["n.json"])
        self.assertEqual(self.ran(), ["n/1-first", "m/1-double"])

    def test_changed_parameter(self):
        self.bake()
        self.recipe["params"] = {"double": {"by": 7}}
        self.assertEqual(self.ran(), ["m/1-double"])
        self.assertEqual(self.made("m", "m.json"), 7)

    def test_a_step_in_the_middle(self):
        self.bake()
        self.step("more", "import job\njob.write('n.json', job.read('before', 'n.json') + 10)\n", refines=True, writes=["n.json"])
        self.recipe["products"]["n"] = ["first", "more"]
        self.assertEqual(self.ran(), ["n/2-more", "m/1-double"])
        self.assertEqual(self.made("m", "m.json"), 22)

    def test_plan_runs_nothing(self):
        self.assertEqual(self.bake(dry=True), {"n/1-first": "runs", "m/1-double": "perhaps"})
        self.assertEqual(os.listdir(self.store.path("actions")), [])

    def test_damaged_result_is_made_again(self):
        self.bake()
        p = self.store.object(self.engine.done["n"].files["n.json"])
        os.chmod(p, 0o644)
        with open(p, "w") as f:
            f.write("9")
        self.assertEqual(self.ran(), ["n/1-first"])

    def test_fresh_finds_what_is_not_repeatable(self):
        self.bake()
        self.assertEqual(len(self.ran(fresh=True)), 2)
        self.step("first", "import job, time\njob.write('n.json', time.time())\n", writes=["n.json"])
        self.bake()
        with self.assertRaisesRegex(engine.Failed, "not repeatable"):
            self.bake(fresh=True)

    @unittest.skipUnless(shutil.which("node"), "no node")
    def test_other_languages(self):
        js = "import fs from 'node:fs'\nconst j = JSON.parse(fs.readFileSync(process.env.JOB, 'utf8'))\nconst n: number = JSON.parse(fs.readFileSync(j.in.n + '/n.json', 'utf8'))\nfs.writeFileSync(j.out + '/m.json', String(n * 3))\n"
        self.step("double", js, file="main.ts", run=["node", "main.ts"], code=["main.ts"], reads={"n": "product:n"}, writes=["m.json"])
        self.bake()
        self.assertEqual(self.made("m", "m.json"), 3)

    # what a step may not do

    def fails(self, code, words, **more):
        self.step("first", code, **{"writes": ["n.json"], **more})
        with self.assertRaisesRegex(engine.Failed, words):
            self.bake()

    def test_failure_stops_what_follows(self):
        self.fails("raise SystemExit('no good')", "no good")
        self.assertEqual([p.slot for p in self.engine.parts], [])

    def test_unannounced_output(self):
        self.fails("import job\njob.write('n.json', 1)\njob.write('else.json', 1)\n", "did not announce: else.json")

    def test_forgotten_output(self):
        self.fails("pass", "did not write n.json")

    @unittest.skipUnless(room.wrap([], "/", "/")[1], "no sandbox here")
    def test_undeclared_read(self):
        self.fails(f"import job\njob.write('n.json', open('{self.repo}/port/data/cities/x/n.json').read().encode())\n", "Error")

    @unittest.skipUnless(room.wrap([], "/", "/")[1], "no sandbox here")
    def test_no_network(self):
        import socket
        s = socket.create_server(("127.0.0.1", 0))
        self.addCleanup(s.close)
        self.fails(f"import socket\nsocket.create_connection(('127.0.0.1', {s.getsockname()[1]}), 2)\n", "Error")

    def test_environment_is_empty(self):
        os.environ["SOME_FLAG"] = "1"
        self.addCleanup(os.environ.pop, "SOME_FLAG")
        self.step("first", "import os, job\njob.write('n.json', int('SOME_FLAG' in os.environ))\n", writes=["n.json"])
        self.bake()
        self.assertEqual(self.made("n", "n.json"), 0)

    # mistakes in the files

    def test_mistakes_are_found_first(self):
        for change, words in (({"products": {"n": ["nobody"]}}, "no step nobody"), ({"params": {"double": {"bye": 1}}}, "no parameter bye"),
                              ({"params": {"double": {"by": "2"}}}, "must be a number"), ({"colour": 1}, "unknown colour"),
                              ({"products": {"n": ["first", "first"]}}, "refines"), ({"products": {"m": ["double"]}}, "no step of this recipe makes")):
            good, self.recipe = self.recipe, {**self.recipe, **change}
            with self.assertRaisesRegex(SystemExit, words):
                self.bake()
            self.recipe = good

    def test_recipes_extend(self):
        self.recipe["tests"] = {}
        self.bake()
        self.file("bakery/recipes/y.json", {"extends": "x", "products": {"n": ["+", "more"]}, "params": {"double": {"by": 3}}})
        y = self.engine.recipes.recipe("y")
        self.assertEqual((y["products"]["n"], y["products"]["m"], y["data"]), (["first", "more"], ["double"], "x"))

    # tests as steps

    def with_test(self, limit):
        self.step("small", f"import job\nfrom testing import check, done\nn = job.read('tested', 'n.json')\ncheck('small', n < {limit}, n)\ndone()\n", tests=True)
        self.recipe["tests"] = {"n": ["small"]}

    def test_test_passes_and_is_stored(self):
        self.with_test(5)
        self.assertEqual(self.ran(), ["n/1-first", "n/small", "m/1-double"])
        self.assertEqual(self.ran(), [])
        id, _ = bakes.finish(self.engine)
        r = bakes.trace(self.store, bakes.get(self.store, id))
        self.assertEqual(r["steps"]["n/small"]["result"]["checks"], [{"name": "small", "ok": True, "found": "1"}])

    def test_failed_test_blocks(self):
        self.with_test(5)
        self.bake()
        good = bakes.finish(self.engine)[0]
        self.file("port/data/cities/x/n.json", {"n": 8})
        with self.assertRaisesRegex(engine.Failed, "small: 8"):
            self.bake()
        self.assertNotIn("m/1-double", [p.slot for p in self.engine.parts])
        self.assertEqual(self.store.read("current", "x"), good)
        with self.assertRaisesRegex(engine.Failed, "small: 8"):   # stored, and still a failure
            self.bake()

    # bakes

    def finish(self):
        self.bake()
        with contextlib.redirect_stdout(io.StringIO()):
            return bakes.finish(self.engine)

    def test_ids(self):
        a = self.finish()[0]
        self.assertRegex(a, r"^x-1-[0-9a-f]{8}$")
        self.assertEqual(self.finish()[0], a)
        self.file("port/data/cities/x/n.json", {"n": 4})
        self.assertRegex(self.finish()[0], r"^x-2-")

    def test_trace(self):
        id, b = self.finish()
        self.assertEqual(list(b["files"]), ["game/x/m.json"])
        r = bakes.trace(self.store, b)
        first = r["steps"]["n/1-first"]
        self.assertEqual(first["inputs"]["data"], {"cities/x/n.json": self.store.hash_file(self.repo + "/port/data/cities/x/n.json")})
        self.assertIn("bakery/steps/first/main.py", first["code"])
        self.assertTrue(first["program"].startswith("Python "))
        self.assertEqual(bakes.makers(r, "game/x/m.json"), ["m/1-double", "n/1-first"])

    def test_clean_keeps_the_current_bake_and_every_record(self):
        old = self.finish()[0]
        self.file("port/data/cities/x/n.json", {"n": 4})
        new, b = self.finish()
        self.file("store/objects/ab/a note", "mine")
        n, size, strange = bakes.clean(self.store)
        self.assertGreater(n, 0)
        self.assertEqual(len(os.listdir(self.store.path("actions"))), 4)   # (that was only the count)
        bakes.clean(self.store, do=True)
        self.assertEqual([os.path.basename(p) for p in strange], ["a note"])
        self.assertTrue(os.path.exists(self.store.path("objects/ab/a note")))
        self.assertEqual(self.ran(), [])
        self.assertEqual(len(bakes.trace(self.store, bakes.get(self.store, old))["steps"]), 2)
        bakes.clean(self.store, everything=True, do=True)
        self.assertTrue(all(self.store.has(h) for h in b["files"].values()))
        self.assertEqual(len(self.ran()), 2)
        self.assertEqual(self.finish()[0], new)

    def test_two_products_at_one_place(self):
        self.recipe["products"]["k"] = ["double"]
        self.recipe["game"]["k"] = "game/{map}"
        with self.assertRaisesRegex(SystemExit, "two products make"):
            self.finish()


class Rules(unittest.TestCase):
    def test_no_step_knows_a_city(self):
        """a city's name may stand in recipes and data, not in the runner, the library or a step"""
        ids = [os.path.basename(p) for d in ("cities", "regions") for p in os.listdir(os.path.join(REPO, "port/data", d))]
        words = {w for i in ids for w in [i.removesuffix(".json").split("-")[0]]} - {"default", "north", "san", "new", "united"}
        names = re.compile(r"(?i)" + "|".join(sorted(words | {"francisco", "new.?york", "seine"})))
        hits = []
        for part in ("runner", "lib", "steps"):
            for d, _, files in os.walk(os.path.join(BAKERY, part)):
                for f in (f for f in files if not f.endswith(".pyc")):
                    with open(os.path.join(d, f), encoding="utf-8") as h:
                        hits += [f"{f}:{n}: {line.strip()[:80]}" for n, line in enumerate(h, 1) if names.search(line)]
        self.assertEqual(hits, [])

    def test_every_recipe_is_sound(self):
        r = recipes.Recipes()
        for name in r.names():
            r.check(name)


if __name__ == "__main__":
    unittest.main()
