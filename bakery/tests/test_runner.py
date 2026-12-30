#!/usr/bin/env python3
"""The runner's own tests, on a small made-up checkout: python3 bakery/tests/test_runner.py"""
import contextlib, hashlib, io, json, os, re, shutil, subprocess, sys, tempfile, time, unittest

HERE = os.path.dirname(os.path.abspath(__file__))
BAKERY, REPO = os.path.dirname(HERE), os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(BAKERY, "runner"))
import bakes, credits, engine, imports, packages, recipes, room, sources, store, use, wheels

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
        self.file("runtime/data/cities/x/n.json", {"n": 1})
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

    def test_reuses_what_it_made_before(self):
        """a file for each piece of the input: only new pieces are worked on, and --fresh works on all"""
        self.step("each", """import hashlib, os, job
known, new = job._job["known"], 0
for n in "abc":
    text = open(os.path.join(job.folder("data"), "cities/x/pieces", n), "rb").read()
    name = "p/" + hashlib.sha256(text).hexdigest()
    old = os.path.join(known, name)
    new += not os.path.isfile(old)
    job.write(name, open(old, "rb").read() if os.path.isfile(old) else text * 2)
if new != job.params["new"]:
    raise SystemExit(f"{new} new")
""", reads={"data": "data:cities/{data}/pieces/*"}, writes=["p/*"], reuses=["p/*"], params={"new": {"type": "number", "default": 3}})
        self.recipe = {"data": "x", "products": {"e": ["each"]}}
        for n in "abc":
            self.file(f"runtime/data/cities/x/pieces/{n}", n)
        self.assertEqual(self.ran(), ["e/1-each"])
        self.file("runtime/data/cities/x/pieces/b", "B")
        with self.assertRaisesRegex(engine.Failed, "1 new"):
            self.bake()   # (it wants 3 new ones)
        self.file("runtime/data/cities/x/pieces/b", "b")
        self.assertEqual(self.ran(fresh=True), ["e/1-each"])

    def test_runs_once(self):
        self.assertEqual(self.ran(), ["n/1-first", "m/1-double"])
        self.assertEqual(self.made("m", "m.json"), 2)
        self.assertEqual(self.ran(), [])

    def test_changed_input(self):
        self.bake()
        self.file("runtime/data/cities/x/n.json", {"n": 5})
        self.assertEqual(self.ran(), ["n/1-first", "m/1-double"])
        self.assertEqual(self.made("m", "m.json"), 10)
        self.assertIn("changed: data", self.lines[0])

    def test_same_output_stops_there(self):
        self.bake()
        self.file("runtime/data/cities/x/n.json", {"n": 1, "remark": "no matter"})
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
        self.fails(f"import job\njob.write('n.json', open('{self.repo}/runtime/data/cities/x/n.json').read().encode())\n", "Error")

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
        self.file("runtime/data/cities/x/n.json", {"n": 8})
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
        self.file("runtime/data/cities/x/n.json", {"n": 4})
        self.assertRegex(self.finish()[0], r"^x-2-")

    def test_trace(self):
        id, b = self.finish()
        self.assertEqual(list(b["files"]), ["game/x/m.json"])
        r = bakes.trace(self.store, b)
        first = r["steps"]["n/1-first"]
        self.assertEqual(first["inputs"]["data"], {"cities/x/n.json": self.store.hash_file(self.repo + "/runtime/data/cities/x/n.json")})
        self.assertIn("bakery/steps/first/main.py", first["code"])
        self.assertTrue(first["program"].startswith("Python "))
        self.assertEqual(bakes.makers(r, "game/x/m.json"), ["m/1-double", "n/1-first"])

    def test_clean_keeps_the_current_bake_and_every_record(self):
        old = self.finish()[0]
        self.file("runtime/data/cities/x/n.json", {"n": 4})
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

    # sources and made assets

    def source(self, name="trees", **more):
        self.file(f"bakery/sources/{name}.json", {"name": name, "what": "Trees.", "maker": "A city", "license": "CC-BY-4.0", "credit": "(c) A city", "url": "https://a.example", "redistribute": True, **more})
        return sources.Sources(self.store, self.repo)

    def with_source(self):
        """step first reads all of trees/x"""
        self.file("load/x/a.json", 1)
        self.file("load/x/deep/b.json", 2)
        self.file("load/other.json", 3)
        s = self.source()
        s.add("trees", "2026-01", [self.repo + "/load"], "2026-01-31")
        self.step("first", "import job, os\njob.write('n.json', sorted(os.path.relpath(os.path.join(d, f), job.folder('t')) for d, _, fs in os.walk(job.folder('t')) for f in fs))\n",
                  reads={"t": "source:trees/{map}/**"}, writes=["n.json"])
        return s

    def written(self, name="trees"):
        with open(f"{self.repo}/bakery/sources/{name}.json") as f:
            return json.load(f)

    def test_hand_written_data_of_the_place(self):
        """only the files of its own region and place are in the room, and of a table only its own entry, in the order it has there"""
        self.file("runtime/data/cities/x/maps/x.json", {"id": "x", "region": "land"})
        for name in ("land", "land-more", "sea", "x"):
            self.file(f"data/zones/{name}.json", {"zones": name})
        self.file("bakery/lib/city-model/regions.json", {"default": {"b": 1, "a": 2}, "sea": {}})
        self.step("first", "import job, os\nat = job.folder('hand')\njob.write('n.json', [sorted(os.path.relpath(os.path.join(d, f), at) for d, _, fs in os.walk(at) for f in fs), list(job.read('hand', 'bakery/lib/city-model/regions/default.json'))])\n",
                  writes=["n.json"], reads={"hand": ["hand:data/zones/{region}.json?", "hand:data/zones/{place}.json?", "hand:data/water/{region}.json?", "hand:bakery/lib/city-model/regions.json#default", "hand:bakery/lib/city-model/regions.json#{region}?"]})
        self.recipe = {"data": "x", "products": {"n": ["first"]}}
        self.bake()
        self.assertEqual(self.made("n", "n.json"), [["bakery/lib/city-model/regions/default.json", "data/zones/land.json", "data/zones/x.json"], ["b", "a"]])
        self.file("data/zones/sea.json", {"zones": "other"})
        self.file("bakery/lib/city-model/regions.json", {"default": {"b": 1, "a": 2}, "sea": {"new": 1}})
        self.assertEqual(self.ran(), [])
        self.file("bakery/lib/city-model/regions.json", {"default": {"b": 1, "a": 2}, "land": {"new": 1}})
        self.assertEqual(self.ran(), ["n/1-first"])
        for wrong in ("hand:data/zones/*.json", "hand:data/zones/land.json", "hand:data/other/{region}.json", "hand:bakery/lib/city-model/regions.json"):
            self.step("first", "", writes=["n.json"], reads={"hand": wrong})
            with self.assertRaisesRegex(SystemExit, "of which place it is"):
                self.bake()

    def test_source_is_kept_and_read(self):
        s = self.with_source()
        o = self.written()
        self.assertEqual(list(o)[:7], ["name", "what", "maker", "license", "credit", "url", "redistribute"])
        self.assertEqual((o["use"], o["snapshots"]["2026-01"]["files"], o["snapshots"]["2026-01"]["bytes"]), ("2026-01", 3, 3))
        shutil.rmtree(self.repo + "/load")
        b = self.finish()[1]
        self.assertEqual(self.made("n", "n.json"), ["x/a.json", "x/deep/b.json"])
        self.assertEqual(list(b["inputs"]), ["source:trees@2026-01/x/a.json", "source:trees@2026-01/x/deep/b.json"])
        bakes.clean(self.store, everything=True, do=True)
        self.assertEqual(s.check("trees"), [])
        self.assertEqual(len(self.ran()), 2)

    def test_source_add_again(self):
        s = self.with_source()
        tree = self.written()["snapshots"]["2026-01"]["tree"]
        with self.assertRaisesRegex(SystemExit, "--more"):
            s.add("trees", "2026-01", [self.repo + "/load"])
        self.file("more/new.json", 4)
        s.add("trees", "2026-01", [self.repo + "/more/new.json"], more=True)
        shot = self.written()["snapshots"]["2026-01"]
        self.assertEqual((shot["files"], shot["accessed"]), (4, "2026-01-31"))
        self.assertNotEqual(shot["tree"], tree)
        self.file("more/other.json", 99)
        with self.assertRaisesRegex(SystemExit, "other.json: two different files"):
            s.add("trees", "2026-01", [self.repo + "/more"], more=True)
        self.assertEqual(self.written()["snapshots"]["2026-01"], shot)
        s.add("trees", "2026-02", [self.repo + "/more"])
        self.assertEqual(self.written()["use"], "2026-01")

    def test_source_links(self):
        s = self.source()
        self.file("far/f.json", 1)
        os.makedirs(self.repo + "/load")
        os.symlink(self.repo + "/far", self.repo + "/load/near")
        said = []
        s.add("trees", "a", [self.repo + "/load"], say=said.append)
        self.assertEqual(list(s.files("trees", "a")), ["near/f.json"])
        self.assertIn("is a link", said[0])
        os.symlink(self.repo + "/load", self.repo + "/load/round")
        with self.assertRaisesRegex(SystemExit, "a folder it lies in"):
            s.add("trees", "b", [self.repo + "/load"], say=said.append)

    def test_a_content_is_stored_once(self):
        self.file("a.json", 1)
        h = self.store.put(self.repo + "/a.json")
        self.source().add("trees", "a", [self.repo + "/a.json"])
        self.assertEqual(self.store.put(self.repo + "/a.json"), h)
        self.assertFalse(os.path.exists(self.store.path("objects", h[:2], h)))
        self.assertTrue(self.store.is_kept(h))

    def test_damage_in_kept(self):
        s = self.with_source()
        h = s.files("trees", "2026-01")["x/a.json"]
        st = os.stat(p := self.store.object(h))
        os.chmod(p, 0o644)
        with open(p, "w") as f:
            f.write("7")
        os.utime(p, ns=(st.st_atime_ns, st.st_mtime_ns))   # nothing to see from outside
        self.assertEqual(s.check("trees"), [("2026-01", "x/a.json", "damaged")])
        os.utime(p)
        with self.assertRaisesRegex(SystemExit, "missing from the store or damaged: x/a.json"):
            self.bake()
        s.add("trees", "2026-01", [self.repo + "/load"], more=True)
        self.assertEqual(s.check("trees"), [])
        self.assertEqual(len(self.ran()), 2)

    def test_source_mistakes(self):
        self.with_source()
        good = self.written()
        shot = good["snapshots"]["2026-01"]
        for change, words in (({"maker": ""}, '"maker" is missing'), ({"license": None}, '"license" is missing'), ({"url": ""}, '"url" is missing'), ({"colour": 1}, "unknown colour"), ({"use": "b"}, "no snapshot"),
                              ({"redistribute": "yes"}, "true or false"), ({"snapshots": {"2026-01": {**shot, "accessed": ""}}}, '"accessed" is missing'),
                              ({"snapshots": {"2026-01": {**shot, "accessed": "2026-13-01"}}}, "must be a date")):
            self.file("bakery/sources/trees.json", {**good, **change})
            with self.assertRaisesRegex(SystemExit, words):
                self.bake()
        self.assertEqual(os.listdir(self.store.path("actions")), [])

    def test_a_step_reads_some_files_of_a_product(self):
        self.step("two", "import job\njob.write('a.json', 1)\njob.write('b.bin', job.params['v'])\n", writes=["*"], params={"v": {"type": "number", "default": 1}})
        self.step("some", "import job, os\njob.write('m.json', sorted(os.listdir(job.folder('t'))))\n", reads={"t": ["product:two/*.json", "product:n/n.json"]}, writes=["m.json"])
        self.recipe["products"] = {"n": ["first"], "two": ["two"], "some": ["some"]}
        self.recipe["game"] = {"some": "game/{map}"}
        self.bake()
        self.assertEqual(self.made("some", "m.json"), ["a.json", "n.json"])
        self.recipe["params"] = {"two": {"v": 2}}
        self.assertEqual(self.ran(), ["two/1-two"])   # b.bin changed, which `some` does not read
        for reads, words in ((["product:two", "data:x"], "inputs of their own"), ("product:two/none*", "has no file none"), ("product:nobody/*", "no step of this recipe makes")):
            self.step("some", "", reads={"t": reads}, writes=["m.json"])
            with self.assertRaisesRegex((SystemExit, engine.Failed), words):
                self.bake()

    def test_a_recipe_names_what_a_step_reads(self):
        self.file("runtime/data/other.json", 5)
        which = {"type": "string", "default": "cities/x/n.json"}
        self.step("double", "import job\njob.write('m.json', list(job.params.values()))\n", reads={"n": "data:{param:which}"}, writes=["m.json"], params={"which": which})
        self.bake()
        self.recipe["params"] = {"double": {"which": "other.json"}}
        self.assertEqual(self.ran(), ["m/1-double"])
        self.assertEqual(list(self.engine.parts[-1].origins), ["n"])
        self.assertIn("runtime/data/other.json", self.engine.inputs.used)
        self.step("double", "", reads={"n": "data:{param:what}"}, writes=["m.json"], params={"which": which})
        with self.assertRaisesRegex(SystemExit, "n: no parameter what"):
            self.bake()

    def test_reads_are_checked_before_the_start(self):
        self.with_source()
        for reads, words in (("source:trees/{map}/none*", "no file source:trees"), ("source:nobody/*", "no source nobody"), ("source:trees", "must be source:NAME/PATTERN"), ("web:x", "do not know where"),
                             ("asset:none/*", "no asset index none"), ({"from": "data:x", "files": "prod"}, "is for assets"), ({"form": "data:x"}, "unknown form")):
            self.step("double", "", reads={"n": "product:n", "s": reads}, writes=["m.json"], params={})
            with self.assertRaisesRegex(SystemExit, words):
                self.bake()
        self.assertEqual(os.listdir(self.store.path("actions")), [])
        self.step("double", "import job, os\njob.write('m.json', os.listdir(job.folder('s')))\n", reads={"n": "product:n", "s": "source:trees/none/**?"}, writes=["m.json"])
        self.bake()
        self.assertEqual(self.made("m", "m.json"), [])

    def index(self, **more):
        def f(name, text, **facts):
            return {"filename": name, "hash": hashlib.sha256(text.encode()).hexdigest(), **facts}
        self.file("assets/props/asset-1-cat.glb", "cat")
        self.file("data/raw/cat.blend", "raw")
        self.file("public/dog.glb", "dog")
        self.file("indexes/asset-index-pets.json", {"format": "assetmgr-index/1", "name": "pets", "defaults": {"license": "CC0-1.0", "folder": "props"}, "assets": [
            {"id": "cat", "artist": "Ann", "downloadDate": "2026-01-02", "sourceUrl": "https://cat.example", "extra": {"game": {"path": "raw/cat.blend"}},
             "assetFiles": [f("asset-1-cat.glb", "cat", isProd=True), f("asset-2-cat.blend", "raw", isSource=True)]},
            {"id": "dog", "creationDate": "2026-01-03", "aiTool": "Clay 3", "aiSourceUrls": ["https://photo.example"], **more, "assetFiles": [f("asset-3-dog.glb", "dog", localPath="public/dog.glb", isProd=True)]},
            {"id": "old", "isDeleted": True, "assetFiles": [f("asset-4-old.glb", "old")]}, {"id": "new", "isTemp": True, "assetFiles": [f("asset-5-new.glb", "new")]}]})
        self.step("first", "import job, os\njob.write('n.json', sorted(os.path.relpath(os.path.join(d, f), job.folder('a')) for d, _, fs in os.walk(job.folder('a')) for f in fs))\n",
                  reads={"a": {"from": "asset:pets/*"}}, writes=["n.json"])

    def test_assets(self):
        self.index()
        b = self.finish()[1]
        self.assertEqual(self.made("n", "n.json"), ["cat/asset-1-cat.glb", "cat/asset-2-cat.blend", "dog/asset-3-dog.glb"])
        self.assertEqual(list(b["inputs"])[0], "asset:pets/cat/asset-1-cat.glb")
        self.assertTrue(all(map(self.store.is_kept, b["inputs"].values())))
        for d in ("assets", "data", "public"):
            shutil.rmtree(f"{self.repo}/{d}")
        bakes.clean(self.store, everything=True, do=True)
        self.assertEqual(len(self.ran()), 2)
        self.step("double", "import job, os\njob.write('m.json', os.listdir(job.folder('a') + '/cat'))\n", reads={"n": "product:n", "a": {"from": "asset:pets/cat", "files": "source"}}, writes=["m.json"])
        self.bake()
        self.assertEqual(self.made("m", "m.json"), ["asset-2-cat.blend"])

    def test_asset_that_is_not_here(self):
        self.index()
        self.file("public/dog.glb", "wolf")
        with self.assertRaisesRegex(SystemExit, r"(?s)pets/dog/asset-3-dog.glb: public/dog.glb has other contents.*npx assetmgr download"):
            self.bake()
        self.step("first", "", reads={"a": "asset:pets/old"}, writes=["n.json"])
        with self.assertRaisesRegex(SystemExit, "may not be used: isDeleted"):
            self.bake()

    # credits

    def test_credits(self):
        self.index()
        self.source("unread").add("unread", "a", [self.repo + "/public/dog.glb"])
        self.step("look", "from testing import check, done\ncheck('fine', True)\ndone()\n", tests=True, reads={"s": "source:unread/*"})
        self.recipe["tests"] = {"n": ["look"]}
        c = credits.credits(self.store, self.finish()[1])
        self.assertEqual(list(c["credits"]), ["asset:pets/cat", "asset:pets/dog"])   # not what only a test read
        self.assertEqual({k: c["credits"]["asset:pets/cat"][k] for k in ("maker", "license", "date", "url", "files")},
                         {"maker": "Ann", "license": "CC0-1.0", "date": "2026-01-02", "url": "https://cat.example", "files": 2})
        self.assertEqual(c["credits"]["asset:pets/dog"]["aiSourceUrls"], ["https://photo.example"])
        self.assertEqual(c["gaps"], ["asset:pets/dog: no maker"])   # the tool stands for the address
        self.index(artist="Bob")
        id, b = self.finish()
        self.assertRegex(id, "^x-1-")   # the same files; what is known of them is new
        self.assertEqual(credits.credits(self.store, b)["gaps"], [])
        bakes.clean(self.store, everything=True, do=True)
        self.assertEqual(credits.credits(self.store, b)["gaps"], [])

    def test_credits_of_a_source_and_the_old_bake(self):
        self.with_source()
        self.file("public/cities/x/v3/t.bin", "tile")
        self.step("double", "import job\njob.write('m.json', 1)\n", reads={"n": "product:n", "t": "map:*.bin", "d": "data:cities/{data}/n.json"}, writes=["m.json"])
        c = credits.credits(self.store, self.finish()[1])
        self.assertEqual((c["credits"]["source:trees@2026-01"]["maker"], c["credits"]["source:trees@2026-01"]["date"], c["ours"]), ("A city", "2026-01-31", 1))
        self.assertEqual(c["gaps"], ["public/cities/x/v3/: 1 files of the old bake, whose sources nobody noted"])

    # use

    def here(self):
        """{path: text} of the game's folder"""
        root = self.repo + "/game"
        out = {}
        for d, _, fs in os.walk(root):
            for f in fs:
                with open(os.path.join(d, f)) as h:
                    out[os.path.relpath(os.path.join(d, f), root)] = h.read()
        return out

    def two_files(self, names):
        self.step("double", f"import job\nfor n in {names}:\n    job.write(n, n + str(job.read('n', 'n.json')))\n", reads={"n": "product:n"}, writes=names)
        return self.finish()[1]

    def test_use_and_back(self):
        self.file("game/x/m.json", "by hand")
        self.file("game/x/mine", "stays")
        before = self.here()
        first = use.use(self.store, self.two_files(["m.json", "k.json"]), self.repo)
        self.assertEqual((first["written"], bool(first["saved"])), (2, True))
        self.assertEqual(self.here(), {"x/m.json": '"m.json1"', "x/k.json": '"k.json1"', "x/mine": "stays"})
        self.file("runtime/data/cities/x/n.json", {"n": 2})
        second = use.use(self.store, self.two_files(["m.json", "l.json"]), self.repo)
        self.assertEqual((second["written"], second["deleted"], second["saved"]), (2, 1, None))
        self.assertEqual(self.here(), {"x/m.json": '"m.json2"', "x/l.json": '"l.json2"', "x/mine": "stays"})
        inode = os.stat(self.repo + "/game/x/m.json").st_ino
        self.assertEqual(use.use(self.store, self.finish()[1], self.repo)["written"], 0)
        self.assertEqual(os.stat(self.repo + "/game/x/m.json").st_ino, inode)
        bakes.clean(self.store, everything=True, do=True)
        use.back(self.store, "x", self.repo)
        self.assertEqual(self.here(), before)
        with self.assertRaisesRegex(SystemExit, "nothing to put back"):
            use.back(self.store, "x", self.repo)

    def test_use_over_what_somebody_changed(self):
        use.use(self.store, self.two_files(["m.json", "k.json", "j.json"]), self.repo)
        for n in ("m", "k"):
            self.file(f"game/x/{n}.json", "changed")
        r = use.use(self.store, self.two_files(["m.json"]), self.repo)
        self.assertTrue(r["saved"])
        self.assertEqual(self.here(), {"x/m.json": '"m.json1"', "x/k.json": "changed"})   # k is his now
        use.back(self.store, "x", self.repo)
        self.assertEqual(self.here(), {"x/m.json": "changed", "x/k.json": "changed", "x/j.json": '"j.json1"'})
        use.back(self.store, "x", self.repo)
        self.assertEqual(self.here(), {"x/m.json": "changed", "x/k.json": "changed"})   # nothing was there; what he wrote is not deleted

    def test_use_with_things_in_the_way(self):
        self.file("game/x", "a file")
        self.recipe["game"]["n"] = "game/y"
        self.file("game/y/n.json/deep/er", "a folder")
        before = self.here()
        b = self.finish()[1]
        use.use(self.store, b, self.repo)
        self.assertEqual(self.here(), {"x/m.json": "2", "y/n.json": "1"})
        use.back(self.store, "x", self.repo)
        self.assertEqual(self.here(), before)

    def test_use_that_was_cut_off(self):
        self.file("game/x/m.json", "by hand")
        b = self.two_files(["k.json", "m.json"])
        real, count = use.write, []
        def write(*a):
            count.append(1)
            if len(count) == 2:
                raise KeyboardInterrupt
            real(*a)
        use.write = write
        self.addCleanup(setattr, use, "write", real)
        with self.assertRaises(KeyboardInterrupt):
            use.use(self.store, b, self.repo)
        use.use(self.store, b, self.repo)
        self.assertEqual(self.here(), {"x/m.json": '"m.json1"', "x/k.json": '"k.json1"'})
        while True:
            try:
                use.back(self.store, "x", self.repo)
            except SystemExit:
                break
        self.assertEqual(self.here(), {"x/m.json": "by hand"})

    def test_use_stays_in_the_checkout(self):
        away = os.path.realpath(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, away)
        os.symlink(away, self.repo + "/game")
        b = self.finish()[1]
        with self.assertRaisesRegex(SystemExit, "leads out of this checkout"):
            use.use(self.store, b, self.repo)
        self.assertEqual(os.listdir(away), [])
        use.use(self.store, b, self.repo, links=True)
        self.assertEqual(os.listdir(away), ["x"])

    def test_use_in_a_kit(self):
        """kits/NAME is the repository beside this one, not a folder of the checkout, and is written to only if one says so"""
        kit = os.path.realpath(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, kit)
        before = os.environ.get("ASSETKIT_DIR")
        os.environ["ASSETKIT_DIR"] = kit
        self.addCleanup(lambda: os.environ.pop("ASSETKIT_DIR") if before is None else os.environ.update(ASSETKIT_DIR=before))
        self.recipe["game"] = {"m": "kits/assetkit/public/a", "n": "game"}
        os.makedirs(kit + "/public/a/m.json")
        with open(kit + "/public/a/m.json/old", "w") as f:
            f.write("old")
        b = self.finish()[1]
        with self.assertRaisesRegex(SystemExit, "leads out of this checkout"):
            use.use(self.store, b, self.repo)
        self.assertEqual((os.listdir(kit + "/public/a/m.json"), os.path.exists(self.repo + "/game")), (["old"], False))
        use.use(self.store, b, self.repo, links=True)
        self.assertTrue(os.path.isfile(kit + "/public/a/m.json"))
        self.assertFalse(os.path.exists(self.repo + "/kits"))
        use.back(self.store, "x", self.repo, links=True)
        self.assertEqual((os.listdir(kit + "/public/a/m.json"), os.path.exists(self.repo + "/game")), (["old"], False))

    def test_reads_what_a_list_names(self):
        """{param:NAME} of a list or an object: one place for each name; none if it is empty"""
        for n in "abc":
            self.file(f"runtime/data/{n}.json", n)
        self.step("first", "import job, os\njob.write('n.json', sorted(os.listdir(job.folder('data'))))\n", reads={"data": "data:{param:which}.json"}, writes=["n.json"],
                  params={"which": {"type": "object", "default": {}}})
        self.recipe["products"] = {"n": ["first"]}
        self.recipe["game"] = {}
        self.bake()
        self.assertEqual(self.made("n", "n.json"), [])
        self.recipe["params"] = {"first": {"which": {"a": "why", "c": "why"}}}
        self.bake()
        self.assertEqual(self.made("n", "n.json"), ["a.json", "c.json"])

    # code by its imports, and packages

    def test_imports_are_found(self):
        self.file("a.ts", """import { b } from './b.ts'  // import x from './no1.ts'
/* import './no2.ts' */
import type { T } from './no3.ts'
import {
  c,
} from "./c"
import data from './d.json' with { type: 'json' }
export * from './e.ts'
export type { U } from './no4.ts'
import 'node:fs'; import './f.js'
const s = "import './no5.ts'", r = /['"`]/, g = '**/*.ts', t = `import('./no6.ts') ${ `${{ a: 1 }}` + (await import('./g.ts')).g } './*`
const h = () => import(/* later */ './sub')
const n = import(s)
""")
        with open(self.repo + "/a.ts") as f:
            self.assertEqual(imports.named(f.read()), ["./b.ts", "./c", "./d.json", "./e.ts", "./f.js", "./g.ts", "./sub"])
        for n, text in (("b.ts", "import './a.ts'"), ("c.ts", ""), ("d.json", 1), ("e.ts", ""), ("f.ts", ""), ("g.ts", ""), ("sub/index.ts", "import '../sub/deep.ts'")):
            self.file(n, text)
        with self.assertRaisesRegex(SystemExit, "no code file sub/deep.ts, which sub/index.ts imports"):
            imports.follow(self.repo + "/a.ts", self.repo, self.store)
        self.file("sub/deep.ts", "")
        self.assertEqual(imports.follow(self.repo + "/a.ts", self.repo, self.store), ["a.ts", "b.ts", "c.ts", "d.json", "e.ts", "f.ts", "g.ts", "sub/deep.ts", "sub/index.ts"])

    def package(self, place, version, **more):
        self.file(f"node_modules/{place}/package.json", {"name": place.split("node_modules/")[-1], "version": version, "main": "i.js", **more})
        self.file(f"node_modules/{place}/i.js", more.pop("text", "exports.v = " + json.dumps(version)))

    def node_step(self, text, **more):
        self.file("tools/part.ts", "export const by = 3\n")
        self.step("double", "import fs from 'node:fs'\nimport { by } from '../../../tools/part.ts'\nconst j = JSON.parse(fs.readFileSync(process.env.JOB!, 'utf8'))\n"
                  f"{text}\nfs.writeFileSync(j.out + '/m.json', JSON.stringify(out))\n", file="main.ts", run=["node", "main.ts"], code=["imports:main.ts"], reads={"n": "product:n"}, writes=["m.json"], **more)

    @unittest.skipUnless(shutil.which("node"), "no node")
    def test_packages(self):
        self.package("top", "1.0.0", dependencies={"low": "*"}, optionalDependencies={"absent": "*"}, text="exports.v = require('low').v")
        self.package("low", "9.0.0")
        self.package("top/node_modules/low", "2.0.0")
        self.package("other", "1.0.0")
        self.node_step("import top from 'top'\nlet other = 'found'\ntry { await import('other') } catch { other = 'not found' }\nconst out = [by, top.v, other]", packages=["top"])
        self.bake()
        self.assertEqual(self.made("m", "m.json"), [3, "2.0.0", "not found"])
        self.assertEqual(self.engine.parts[-1].facts["packages"], {"top": "1.0.0", "top/node_modules/low": "2.0.0"})
        self.assertEqual(self.ran(), [])
        self.package("top/node_modules/low", "2.0.1")
        self.assertEqual(self.ran(), ["m/1-double"])
        self.assertIn("changed: packages", self.lines[-1])
        self.file("tools/part.ts", "export const by = 4\n")
        self.assertEqual(self.ran(), ["m/1-double"])
        self.assertEqual(self.made("m", "m.json"), [4, "2.0.1", "not found"])
        self.package("top", "1.0.0", dependencies={"gone": "*"})
        with self.assertRaisesRegex(SystemExit, "package gone is not in .* top needs it"):
            self.bake()

    @unittest.skipUnless(shutil.which("uv"), "no uv")
    def test_python_packages(self):
        self.file("bakery/python.txt", "# python {}.{}.{}\ntop==1.0\nLow==2.0\nother==1.0\n".format(*sys.version_info[:3]))
        home = os.path.relpath(wheels.Wheels(self.store, self.repo).home(), self.repo)

        def wheel(name, top, version, needs=""):
            info = f"{home}/{name}-{version}.dist-info"
            self.file(info + "/METADATA", f"Metadata-Version: 2.4\nName: {name}\nVersion: {version}\n{needs}\nRequires-Dist: gone; extra == 'x'\n\nRequires-Dist: words\n")
            self.file(info + "/WHEEL", "Tag: py3-none-any\n")
            self.file(info + "/RECORD", f"../bin/x,,\n{top},,\n{info.split('/')[-1]}/METADATA,,\n")
        self.step("double", "import job, TOP\ntry:\n    import other\n    found = 1\nexcept ImportError:\n    found = 0\njob.write('m.json', [TOP.v, found])\n",
                  reads={"n": "product:n"}, writes=["m.json"], python=["TOP"])
        with self.assertRaisesRegex(SystemExit, "bake python"):
            self.bake()
        wheel("top", "TOP/__init__.py", "1.0", "Requires-Dist: Low (>=1)")
        wheel("Low", "low.py", "2.0")
        wheel("other", "other.py", "1.0")
        self.file(home + "/TOP/__init__.py", "import low\nv = low.v\n")
        self.file(home + "/low.py", "v = 2\n")
        self.file(home + "/other.py", "")
        self.bake()
        self.assertEqual(self.made("m", "m.json"), [2, 0])
        self.assertEqual(self.engine.parts[-1].facts["python"], {"low": "2.0 py3-none-any", "top": "1.0 py3-none-any"})
        self.assertEqual(self.ran(), [])
        self.step("double", "", python=["nowhere"], writes=["m.json"])
        with self.assertRaisesRegex(SystemExit, "nowhere is not in"):
            self.bake()
        self.step("double", "", python=["TOP"], run=["node", "main.py"], writes=["m.json"])
        with self.assertRaisesRegex(SystemExit, "runs with python3"):
            self.bake()

    def test_packages_of_the_main_checkout(self):
        self.package("top", "1.0.0")
        git = lambda *a: subprocess.run(["git", "-C", self.repo, "-c", "user.name=x", "-c", "user.email=x@x", *a], check=True, capture_output=True)
        git("init", "-q")
        git("commit", "-q", "--allow-empty", "-m", "x")
        git("worktree", "add", "-q", self.repo + "/tree")
        self.assertEqual(packages.Packages(self.store, self.repo + "/tree").find(["top"]), {"top": "1.0.0"})


# what still knows a city: the modules copied from the browser game when it was retired (rules on the houses of two cities, bridges, ways by
# hand; most of the rest are comments), and drawings that are of one city. New code has no place here.
# What was copied from the browser game with its cities' names in the code (RETIRE.md). The list may only get shorter: such a rule belongs in a recipe or in runtime/data.
MODEL = "lib/city-model/"   # (here comments may name a city)
KNOW_A_CITY = ("steps/flags/flags.ts", "steps/litter/amounts.ts", "steps/litter/tags.ts",
               "steps/posters/layout.ts", "steps/sign-letters/shopnames.ts", "steps/sign-letters/stations.ts",
               "steps/street-mosaics/designs.ts",
               *(MODEL + f for f in ("buildings/btype-paris.ts", "buildings/btype-sf.ts", "buildings/building-types.ts",
                                     "buildings/facade.ts", "buildings/hand-looks.ts", "buildings/house-paris.ts",
                                     "plants/plantings.ts", "plants/trees-sf.ts", "region.ts",
                                     "streets/overrides.ts", "streets/ridefile.ts",
                                     "regions.json", "buildings/paris-looks.json")))   # (the last two are data: tables of cities and of one city)


def without_comments(text):
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m[0].count("\n"), text, flags=re.S)
    return re.sub(r"(?<![:'\"])//.*", "", text)


class Rules(unittest.TestCase):
    def test_no_step_knows_a_city(self):
        """a city's name may stand in recipes and data, not in the runner, the library or a step"""
        ids = [os.path.basename(p) for d in ("cities", "regions") for p in os.listdir(os.path.join(REPO, "runtime/data", d))]
        words = {w for i in ids for w in [i.removesuffix(".json").split("-")[0]]} - {"default", "north", "san", "new", "united"}
        names = re.compile(r"(?i)" + "|".join(sorted(words | {"francisco", "new.?york", "seine"})))
        hits = []
        for part in ("runner", "lib", "steps"):
            for d, _, files in os.walk(os.path.join(BAKERY, part)):
                for f in (f for f in files if not f.endswith(".pyc")):
                    if os.path.relpath(os.path.join(d, f), BAKERY).startswith(KNOW_A_CITY):
                        continue
                    with open(os.path.join(d, f), encoding="utf-8") as h:
                        text = h.read()
                    if os.path.relpath(d, BAKERY).startswith(MODEL.rstrip("/")):
                        text = "" if f == "README.md" else without_comments(text)
                    hits += [f"{f}:{n}: {line.strip()[:80]}" for n, line in enumerate(text.split("\n"), 1) if names.search(line)]
        self.assertEqual(hits, [])

    def test_every_recipe_is_sound(self):
        r = recipes.Recipes()
        for name in r.names():
            r.check(name)


if __name__ == "__main__":
    unittest.main()
