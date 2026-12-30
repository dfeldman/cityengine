#!/usr/bin/env python3
"""Data packs, web files and `bake publish`, on a small made-up checkout: python3 bakery/tests/test_packs.py"""
import contextlib, gzip, io, json, os, shutil, sys, tempfile, unittest, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
BAKERY, REPO = os.path.dirname(HERE), os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path[:0] = [os.path.join(BAKERY, "runner"), os.path.join(BAKERY, "lib")]
import bakes, credits, engine, publish, recipes, store, zips

TOOLS = ["runtime/tools/" + n for n in ("files.py", "files_rules.py", "files_web.py", "build-packs.py", "web-pack.py", "not-free-models.json")] + ["runtime/engine/tools/tex-pack.py"]
STEPS = ("pack-lists", "packs", "web-lists", "web", "test-packs", "test-web")
POST = "public/cities/x/post/"
DECLARED = [
    {"name": "wall", "path": "public/wall.png", "pack": "shared"},
    {"name": "all-notes", "path": "public/notes/*.json", "pack": "shared", "when": "start"},
    {"name": "post", "path": [POST.replace("/x/", "/{city}/") + n for n in ("profile.json", "words.json")], "pack": "city", "when": "start"},
    {"name": "fine", "path": ["public/fine.png", "public/wall.png"], "pack": "city", "level": "advanced"},
    {"name": "only-web", "path": "runtime/build/shader.json", "pack": "web", "made": True},
    {"name": "page", "path": "runtime/page.html", "pack": "page"},
]


class Kitchen(unittest.TestCase):
    """a checkout with one map, x, whose words.json a step makes; the rest of it lies there"""

    def setUp(self):
        self.repo = os.path.realpath(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.repo)
        shutil.copytree(os.path.join(BAKERY, "lib"), self.repo + "/bakery/lib", ignore=shutil.ignore_patterns("__pycache__"))
        for n in STEPS:
            shutil.copytree(os.path.join(BAKERY, "steps", n), f"{self.repo}/bakery/steps/{n}")
        for n in TOOLS:
            os.makedirs(os.path.dirname(f"{self.repo}/{n}"), exist_ok=True)
            shutil.copy(os.path.join(REPO, n), f"{self.repo}/{n}")
        shutil.copy(os.path.join(BAKERY, "recipes/packs-standard.json"), self.folder("bakery/recipes"))
        self.store = store.Store(self.repo + "/store")
        self.addCleanup(self.store.db.close)
        self.file("runtime/data/files/all.json", {"files": DECLARED})
        self.file("runtime/data/cities/x/city.json", {"name": "X", "title": "The X", "shot": "ex"})
        self.file(POST + "profile.json", {"id": "r"})
        self.file(POST + "words.json", {"from": "the checkout"})
        for n, text in (("public/wall.png", "wall"), ("public/fine.png", "fine"), ("public/notes/a.json", '{"a": 1}' * 50), ("public/notes/b.json", "{}"),
                        ("runtime/build/shader.json", "{}"), ("runtime/page.html", "page")):
            self.file(n, text)
        self.file("bakery/steps/words/step.json", {"name": "words", "does": "a test", "reads": {"d": "data:cities/{data}/city.json"}, "writes": ["words.json"],
                                                   "run": ["python3", "main.py"], "code": ["main.py"]})
        self.file("bakery/steps/words/main.py", "import job\njob.write('words.json', {'from': 'a bake', 'name': job.read('d', 'cities/x/city.json')['name']})\n")
        self.file("bakery/recipes/x.json", {"data": "x", "products": {"words": ["words"]}, "game": {"words": "public/cities/{map}/post"}})
        self.file("bakery/recipes/packs.json", {"extends": "packs-standard", "maps": {"x": {}}})

    def folder(self, path):
        os.makedirs(os.path.join(self.repo, path), exist_ok=True)
        return os.path.join(self.repo, path)

    def file(self, path, o):
        self.folder(os.path.dirname(path))
        with open(os.path.join(self.repo, path), "w") as f:
            f.write(o if isinstance(o, str) else json.dumps(o))

    def bake(self, name="packs", **how):
        r = recipes.Recipes(self.repo + "/bakery/recipes", self.repo + "/bakery/steps", self.repo)
        self.engine = engine.Engine(r, self.store, name, say=lambda s: None, **how)
        self.engine.all()
        return bakes.finish(self.engine)[1]

    def test_a_file_of_each_map(self):
        self.file("bakery/steps/all/step.json", {"name": "all", "does": "a test", "reads": {"words": "baked:" + POST.replace("/x/", "/{map}/") + "words.json"}, "writes": ["all.json"],
                                                 "run": ["python3", "main.py"], "code": ["main.py"]})
        self.file("bakery/steps/all/main.py", f"import job\njob.write('all.json', job.read('words', '{POST}words.json')['from'])\n")
        self.file("bakery/recipes/shared.json", {"maps": {"x": {}}, "products": {"all": ["all"]}, "game": {"all": "public"}})
        said = lambda: self.store.tree(self.bake("shared")["files"]["public/all.json"])
        self.assertEqual(said(), "the checkout")
        self.assertIn(POST + "words.json", self.engine.inputs.used)
        self.bake("x")
        self.assertEqual(said(), "a bake")
        self.assertTrue([p for p in self.engine.inputs.used if p.startswith("bake:x-1-") and p.endswith("words.json")])
        self.file("runtime/data/cities/x/city.json", {"name": "Y"})
        with self.assertRaisesRegex(SystemExit, "bake x first"):
            self.bake("shared")

    def index(self, bake):
        with open(self.store.object(bake["files"]["runtime/build/site/packs/index.json"])) as f:
            return {p["id"]: p for p in json.load(f)["packs"]}

    def zip(self, bake, id):
        z = zipfile.ZipFile(self.store.object(bake["files"]["runtime/build/site/packs/" + self.index(bake)[id]["file"]]))
        self.addCleanup(z.close)
        return z

    def head(self, folder):
        with open(folder + "/g/manifest.json") as f:
            return json.load(f)

    # packs

    def test_each_file_in_its_pack(self):
        b = self.bake()
        held = {id: [n for n in self.zip(b, id).namelist() if n != "manifest.json"] for id in self.index(b)}
        self.assertEqual(held, {"shared": ["public/notes/a.json", "public/notes/b.json", "public/wall.png"],
                                "ex-basic": [POST + "profile.json", POST + "words.json"], "ex-advanced": ["public/fine.png"]})
        self.assertEqual([(p["kind"], p["name"], p["requires"]) for p in self.index(b).values()],
                         [("shared", "Shared", []), ("basic", "The X", ["shared"]), ("advanced", "The X", ["ex-basic"])])

    def test_same_files_same_bytes(self):
        a = self.bake()
        os.utime(self.repo + "/public/wall.png", (1e9, 1e9))
        os.chmod(self.repo + "/public/wall.png", 0o600)
        self.assertEqual(self.bake(fresh=True)["files"], a["files"])   # (fresh: fails by itself if a step gives other files)

    def test_a_changed_file_of_the_same_size_gets_new_names(self):
        a = self.bake()
        self.file("public/wall.png", "WALL")
        b = self.bake()
        old, new = self.index(a), self.index(b)
        self.assertEqual([id for id in old if old[id]["file"] != new[id]["file"]], ["shared"])
        self.assertIsNone(next((p for p, h in a["files"].items() if publish.NAMED.search(p) and b["files"].get(p, h) != h), None))

    def test_what_a_bake_makes_comes_from_it(self):
        b = self.bake()
        self.assertIn("the checkout", self.zip(b, "ex-basic").read(POST + "words.json").decode())
        self.assertIn(POST + "words.json", b["inputs"])
        id = self.bake("x")["id"]
        b = self.bake()
        self.assertIn("a bake", self.zip(b, "ex-basic").read(POST + "words.json").decode())
        self.assertIn(f"bake:{id}/{POST}words.json", b["inputs"])
        self.assertNotIn(POST + "words.json", b["inputs"])
        self.assertIn(POST + "profile.json", b["inputs"])
        self.assertTrue(any("no" in g for g in credits.credits(self.store, b)["gaps"]))

    def test_old_tiles_do_not_mix_with_new_ones(self):
        self.file("runtime/data/files/tiles.json", {"files": [{"name": "tiles", "path": "public/cities/{city}/post/*_*.json", "pack": "city"}]})
        self.file(POST + "1_1.json", "old")
        self.file(POST + "9_9.json", "old, and gone from the new bake")
        self.assertIn(POST + "9_9.json", self.zip(self.bake(), "ex-basic").namelist())
        self.file("bakery/steps/words/step.json", {"name": "words", "does": "a test", "writes": ["*.json"], "run": ["python3", "main.py"], "code": ["main.py"]})
        self.file("bakery/steps/words/main.py", "import job\nfor n in ('words', '1_1', '2_2'):\n    job.write(n + '.json', {'n': n})\n")
        self.bake("x")
        with contextlib.redirect_stdout(io.StringIO()) as said:
            b = self.bake()
        self.assertIn("left out: 1 old files", said.getvalue())
        self.assertEqual([n[len(POST):] for n in self.zip(b, "ex-basic").namelist()[:-1]], ["1_1.json", "2_2.json", "profile.json", "words.json"])

    def test_an_old_bake_of_a_map_stops_it(self):
        self.bake("x")
        self.file("runtime/data/cities/x/city.json", {"name": "Y"})
        with self.assertRaisesRegex(SystemExit, "bake x first"):
            self.bake()

    def test_an_entry_of_a_table_is_no_missing_file(self):
        self.file("bakery/steps/words/step.json", {"name": "words", "does": "a test", "reads": {"d": "data:cities/{data}/city.json", "h": "hand:bakery/lib/city-model/regions.json#{region}"},
                                                   "writes": ["words.json"], "run": ["python3", "main.py"], "code": ["main.py"]})
        self.file("runtime/data/cities/x/maps/x.json", {"id": "x", "region": "land"})
        self.file("bakery/lib/city-model/regions.json", {"land": {"b": 1, "a": "é"}, "sea": {}})
        self.bake("x")
        self.bake()
        self.file("bakery/lib/city-model/regions.json", {"land": {"b": 1, "a": "é"}, "sea": {"new": 1}})
        self.bake()
        for table in ({"land": {"b": 2}}, {"sea": {}}):
            self.file("bakery/lib/city-model/regions.json", table)
            with self.assertRaisesRegex(SystemExit, "bake x first"):
                self.bake()

    def test_a_declared_file_that_is_not_there(self):
        os.remove(self.repo + "/public/fine.png")
        with self.assertRaisesRegex(SystemExit, "declared, but not there: public/fine.png"):
            self.bake()
        self.file("bakery/recipes/packs.json", {"extends": "packs-standard", "maps": {"x": {"lacks": ["all/fine"]}}})
        self.assertEqual(self.zip(self.bake(), "ex-advanced").namelist(), ["manifest.json"])

    def test_the_tests_find_a_wrong_pack(self):
        main = self.repo + "/bakery/steps/packs/main.py"
        with open(main) as f:
            text = f.read()
        for was, now, words in (('names = p.pop("files")', 'names = p.pop("files")[1:]', "each file is once where its declaration puts it"),
                                ("{k: h for k, h, _ in rows}", "{k: 'x' for k, h, _ in rows}", "each entry has the hash")):
            self.assertIn(was, text)
            self.file("bakery/steps/packs/main.py", text.replace(was, now))
            with self.assertRaisesRegex(engine.Failed, words):
                self.bake()

    def test_zip(self):
        self.file("a.txt", "ä" * 1000)
        path = self.repo + "/z"
        zips.write(path, [("é.txt", self.repo + "/a.txt", True), ("b", self.repo + "/a.txt", False)], lambda rows: [("last", b"x")])
        with zipfile.ZipFile(path) as z:
            self.assertIsNone(z.testzip())
            self.assertEqual([(i.filename, i.compress_type) for i in z.infolist()], [("é.txt", 8), ("b", 0), ("last", 0)])
            self.assertEqual(z.read("é.txt").decode(), "ä" * 1000)

    # web files

    def test_web_files(self):
        self.file("public/notes/b.json", '{"made in": "/Users/' + 'dfeldman/x"}')
        b, to = self.bake(), self.repo + "/out"
        publish.publish(self.store, b, to)
        head = self.head(to)

        def read(name):
            with gzip.open(f"{to}/g/files/{name}", "rt") as f:
                return f.read()
        rows = {k: (int(size), n) for name in (head["all"], head["maps"]["x"]["paths"], head["maps"]["x"]["tiles"]) for size, n, k in (l.split(" ", 2) for l in read(name).splitlines())}
        self.assertEqual(sorted(rows), sorted(["runtime/build/shader.json", "public/fine.png", "public/notes/a.json", "public/notes/b.json", "public/wall.png", POST + "profile.json", POST + "words.json"]))
        self.assertEqual(read(rows["public/notes/b.json"][1]), '{"made in": "/x"}')
        self.assertEqual(head["maps"]["x"]["start"], [rows[k][1] for k in ("public/notes/a.json", "public/notes/b.json", POST + "profile.json", POST + "words.json")])
        with open(to + ".tsv") as f:
            sent = {l.split("\t")[0]: l.rstrip("\n").split("\t")[1:] for l in f}
        self.assertEqual(sent["g/files/" + rows["public/notes/a.json"][1]], ["application/json", "gzip", publish.FOREVER])
        self.assertEqual(sent["g/manifest.json"], ["application/json", "", publish.ASK])
        self.assertEqual(list(sent)[-2:], ["g/manifest.json", "packs/index.json"])
        self.assertEqual(set(sent), {os.path.relpath(os.path.join(d, f), to) for d, _, fs in os.walk(to) for f in fs})

    # publish

    def test_publish_again_and_never_over(self):
        to = self.repo + "/out"
        first = self.bake()
        self.assertGreater(publish.publish(self.store, first, to)["new"], 0)
        self.assertEqual(publish.publish(self.store, first, to)["new"], 0)
        before = {p: store.read_hash(p) for d, _, fs in os.walk(to) for f in fs for p in [os.path.join(d, f)]}
        self.file("public/wall.png", "WALL")
        publish.publish(self.store, self.bake(), to)
        changed = [os.path.relpath(p, to) for p, h in before.items() if store.read_hash(p) != h]
        self.assertEqual(sorted(changed), ["g/manifest.json", "packs/index.json"])
        publish.publish(self.store, first, to)   # the way back
        self.assertEqual([p for p, h in before.items() if store.read_hash(p) != h], [])

    def test_publish_stops_at_another_content(self):
        b, to = self.bake(), self.repo + "/out"
        name = self.index(b)["shared"]["file"]
        self.file("out/packs/" + name, "something else")
        with self.assertRaisesRegex(SystemExit, "not that content"):
            publish.publish(self.store, b, to)
        self.assertEqual(os.listdir(to), ["packs"])
        self.assertEqual(os.listdir(to + "/packs"), [name])

    def test_publish_cut_off_shows_nothing(self):
        b, to, put, count = self.bake(), self.repo + "/out", publish.put, []

        def cut(*a, **k):
            count.append(1)
            if len(count) > 4:
                raise KeyboardInterrupt
            put(*a, **k)
        publish.put = cut
        try:
            with self.assertRaises(KeyboardInterrupt):
                publish.publish(self.store, b, to)
        finally:
            publish.put = put
        there = [f for _, _, fs in os.walk(to) for f in fs]
        self.assertTrue(len(there) == 4 and all(publish.NAMED.search("/" + f) for f in there))
        publish.publish(self.store, b, to)
        self.assertTrue(os.path.isfile(to + "/g/manifest.json"))

    def test_a_map_has_nothing_to_publish(self):
        with self.assertRaisesRegex(SystemExit, "nothing to publish"):
            publish.publish(self.store, self.bake("x"), self.repo + "/out")


class Rules(unittest.TestCase):
    def test_recipes_are_sound(self):
        r = recipes.Recipes()
        for name in ("packs", "packs-mini"):
            self.assertTrue(set(r.check(name)["maps"]) <= set(r.names()))


if __name__ == "__main__":
    unittest.main()
