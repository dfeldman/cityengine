#!/usr/bin/env python3
"""A map depends on the hand-written data of its own place and on no other's: python3 bakery/tests/test_own_data.py

On a copy of the checkout, in which a city that does not exist gets a file in every folder that has one for each place."""
import json, os, shutil, sys, tempfile, unittest

BAKERY = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(BAKERY)
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(BAKERY, "runner"))
import engine, recipes, store

COPIED = ("runtime/data", "public/landmarks", "public/patches", "data/zones", "data/islands", "data/water", "data/trees", "runtime/data/posters", "bakery/lib/city-model/regions.json")
NEW = ("public/landmarks/atlantis.json", "public/landmarks/atlantis-statues.json", "public/landmarks/atlantis.where.json", "public/landmarks/atlantis/more.json",
       "public/patches/atlantis.json", "data/zones/atlantis.json", "data/islands/atlantis.json", "data/water/atlantis.json", "data/trees/atlantis.json",
       "runtime/data/posters/atlantis.json", "runtime/data/bridges-atlantis.txt", "runtime/data/cities/atlantis/city.json", "runtime/data/cities/atlantis/maps/atlantis.json",
       "runtime/data/cities/atlantis/fixes/quays.json", "runtime/data/cities/atlantis/fixes/gardens/plans.json", "runtime/data/cities/atlantis/places/kiosks.json",
       "runtime/data/cities/atlantis/profile/streets.json", "runtime/data/cities/atlantis/words/names.json", "runtime/data/cities/atlantis/known/landmarks.json")
# What belongs to no place, and the steps that read all of it. They take seconds, and what they make of it stays the same, so nothing after them runs.
OF_ALL = {"runtime/data/regions/atlantis.json": {"profile", "words"}, "runtime/data/languages/xx/words.json": {"words"}, "runtime/data/landmarks/atlantis.json": {"landmark-builders"}}


class OwnData(unittest.TestCase):
    def setUp(self):
        self.repo = os.path.realpath(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.repo)
        self.lay("")
        self.store = store.Store(self.repo + "/store")
        self.addCleanup(self.store.db.close)

    def lay(self, folder):
        """links to the checkout, and copies of what the tests change"""
        for n in os.listdir(os.path.join(REPO, folder)):
            path = os.path.join(folder, n)
            at, to = os.path.join(REPO, path), os.path.join(self.repo, path)
            if path in COPIED:
                (shutil.copytree if os.path.isdir(at) else shutil.copy)(at, to)
            elif any(c.startswith(path + "/") for c in COPIED):
                os.mkdir(to)
                self.lay(path)
            elif n not in (".git", "store"):
                os.symlink(at, to)

    def write(self, path, text="[]"):
        os.makedirs(os.path.dirname(os.path.join(self.repo, path)), exist_ok=True)
        with open(os.path.join(self.repo, path), "w") as f:
            f.write(text)

    def table(self, change):
        path = os.path.join(self.repo, "bakery/lib/city-model/regions.json")
        with open(path, encoding="utf-8") as f:
            o = json.load(f)
        change(o)
        self.write("bakery/lib/city-model/regions.json", json.dumps(o))

    def keys(self):
        """{(map, step): its code and what it reads of data written by hand}; {map: region}"""
        r = recipes.Recipes(self.repo + "/bakery/recipes", self.repo + "/bakery/steps", self.repo)
        out, regions = {}, {}
        for name in r.names():
            e = engine.Engine(r, self.store, name, dry=True)
            regions[name] = e.inputs.region(name)
            for step in {s for part in ("products", "tests") for chain in e.recipe.get(part, {}).values() for s in chain}:
                s = r.step(step)
                out[name, step] = e.code(s).hash, {k: e.inputs.find(spec, step)[0].hash for k, spec in e.reads(s).items() if any(p.startswith(("data:", "hand:")) for p in ([spec["from"]] if isinstance(spec["from"], str) else spec["from"]))}
        return out, regions

    def changed(self, before):
        now = self.keys()[0]
        self.assertEqual(before.keys(), now.keys())
        return {k for k in now if now[k] != before[k]}

    def test_a_new_city_changes_nothing_of_the_others(self):
        before, _ = self.keys()
        for path in NEW:
            self.write(path)
        self.table(lambda o: o.update(atlantis={}))
        self.assertEqual(self.changed(before), set())
        for path, steps in OF_ALL.items():
            self.write(path)
            self.assertEqual({s for _, s in self.changed(before)}, steps, path)
            os.remove(os.path.join(self.repo, path))

    def test_a_change_is_felt_in_its_own_region_only(self):
        before, regions = self.keys()
        self.assertGreater(len(set(regions.values())), 1)
        for region in sorted(set(regions.values())):
            own = [f"public/landmarks/{region}.json", f"data/zones/{region}.json"]
            for path in own:
                self.write(path, '{"changed": true}')
            self.table(lambda o: o.setdefault(region, {}).update(changed=True))
            changed = self.changed(before)
            self.assertEqual({m for m, _ in changed}, {m for m, r in regions.items() if r == region}, region)
            self.assertTrue(all((m, "city") in changed for m, r in regions.items() if r == region), region)
            before = self.keys()[0]


if __name__ == "__main__":
    unittest.main()
