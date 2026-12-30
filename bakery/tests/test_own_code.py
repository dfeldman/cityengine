#!/usr/bin/env python3
"""The bake stands on its own: nothing of it comes from src/, the browser game, which is retired soon. python3 bakery/tests/test_own_code.py"""
import glob, os, re, sys, tempfile, unittest

BAKERY = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(BAKERY)
sys.path.insert(0, os.path.join(BAKERY, "runner"))
import imports, recipes, store

# Tables that stay in src/ for now: the C++ game or port/tools reads or writes them there too, and two copies would drift apart. Who does, and
# where they go: plans/bake-refactor/RETIRE.md, "When the browser game goes". A line leaves this list when its table has moved.
TABLES = ("src/city/styles.json", "src/city/park-roads.json", "src/city/affiches/", "src/city/regions.json", "src/city/sf/districts.json",
          "src/city/paris-looks.json")
# src/... at the start of a path, also after ../ or in "/src/..."; the src of another folder (port/godot/src, a kit's) is not meant
NAMED = re.compile(r"(?<![\w./-])(?:(?:\.\.?)?/)*(src/[\w*][\w./*-]*)")


class OwnCode(unittest.TestCase):
    def test_nothing_names_src(self):
        hits, seen = [], set()
        for d, folders, files in os.walk(BAKERY):
            folders[:] = [f for f in folders if f not in ("__pycache__", "trees")]   # (sources/trees: lists of files, by hash)
            for f in files:
                path = os.path.join(d, f)
                if path == os.path.abspath(__file__):
                    continue
                try:
                    with open(path, encoding="utf-8") as h:
                        lines = h.read().split("\n")
                except UnicodeDecodeError:
                    continue
                for n, line in enumerate(lines, 1):
                    for m in NAMED.finditer(line):
                        if m[1].startswith(TABLES):
                            seen.add(next(t for t in TABLES if m[1].startswith(t)))
                        else:
                            hits.append(f"{os.path.relpath(path, REPO)}:{n}: {m[1]}")
        self.assertEqual(hits, [])
        self.assertEqual(set(TABLES) - seen, set(), "nothing names these any more: take them off the list")

    def test_no_step_takes_code_from_src(self):
        """also not through a script of tools/ or port/tools that it runs"""
        r = recipes.Recipes()
        hits = set()
        with tempfile.TemporaryDirectory() as folder:
            shelf = store.Store(folder)
            for name in sorted(os.listdir(r.steps_folder)):
                if not os.path.exists(os.path.join(r.steps_folder, name, "step.json")):
                    continue
                step = r.step(name)
                for written in step["code"]:
                    *kinds, rest = written.split(":")
                    base = REPO if "repo" in kinds else os.path.join(BAKERY, "lib") if "lib" in kinds else step["folder"]
                    path = os.path.normpath(os.path.join(base, rest))
                    if "includes" in kinds:   # C++: the headers of port/
                        continue
                    files = imports.follow(path, REPO, shelf) if "imports" in kinds else [os.path.relpath(p, REPO) for p in glob.glob(path)]
                    self.assertTrue(files, f"{name}: {written}")
                    hits |= {f"{name}: {f}" for f in files if f.startswith("src/") and not f.startswith(TABLES)}
        self.assertEqual(sorted(hits), [])

    def test_what_counts_as_named(self):
        yes = ["from '../../src/city/geo.ts'", "readFileSync('src/render/flags.ts')", 'root + "/src/city/x.json"', '"repo:src/city/a.json"', "(src/city/geo.ts)"]
        no = ["port/godot/src/ride_port.cpp", "kits/avatarkit/src/body/x.json", "cityengine-src-props", "the folder `src/`", "../assetkit/signkit/src/index.ts"]
        self.assertEqual([bool(NAMED.search(t)) for t in yes + no], [True] * len(yes) + [False] * len(no))


if __name__ == "__main__":
    unittest.main()
