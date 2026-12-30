#!/usr/bin/env python3
"""The diagram of a bake: every step is on it, no box over another, every arrow to the right."""
import os, sys, unittest

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "runner"))
import diagram, engine, recipes, store


class Diagram(unittest.TestCase):
    def test_arrows(self):
        self.assertEqual(diagram.fewest({"a": [], "b": ["a"], "c": ["a", "b"]}), [("a", "b"), ("b", "c")])

    def test_columns(self):
        self.assertEqual(diagram.columns({"a": [], "b": ["a"], "c": ["b", "late"], "late": []}), {"a": 0, "b": 1, "c": 2, "late": 1})

    def test_passes(self):
        given = {"passes": ["a", "b", "c"], "pass-changes": {"2-map": [{"after": "x", "add": ["y"]}], "1-city": [{"after": "a", "add": ["x"]}, {"drop": ["b"]}, {"replace": "c", "with": ["d"]}]}}
        self.assertEqual(diagram.passes(given), ["a", "x", "y", "d"])

    def test_every_map(self):
        all = recipes.Recipes()
        shelf = store.Store()
        for name in all.names():
            e = engine.Engine(all, shelf, name, dry=True)
            boxes = diagram.boxes_of(e)
            takes, high = {n: list(b["takes"]) for n, b in boxes.items()}, {n: 60 for n in boxes}
            where, ways, _, _ = diagram.lay(takes, high)
            for a, b, _ in ways:
                self.assertLess(where[a][0], where[b][0], (name, a, b))
            for x in {where[n][0] for n in boxes}:
                ys = sorted(where[n][1] for n in boxes if where[n][0] == x)
                self.assertTrue(all_apart(ys, 60), (name, ys))
            text = diagram.draw(boxes, name)
            for chain in e.recipe["products"].values():
                for s in chain:
                    self.assertIn(f">{s}</text>", text)

    def test_packs(self):
        """the packs come after every map they name and after the shared files, which come after nothing"""
        all, shelf = recipes.Recipes(), store.Store()
        own = diagram.boxes_of(engine.Engine(all, shelf, "packs", dry=True))
        first = diagram.before(lambda n: engine.Engine(all, shelf, n, dry=True), "packs", own)
        self.assertLessEqual({*all.recipe("packs")["maps"], "shared"}, set(own["pack-lists"]["takes"]))
        self.assertNotIn("shared-textures", own["pack-lists"]["takes"])   # (only the web version reads them)
        self.assertIn("shared-textures", own["web-lists"]["takes"])
        self.assertEqual({n for n in first if first[n]["takes"]} & {*all.recipe("packs")["maps"], "shared"}, set())
        self.assertFalse({"packs", "packs-mini", "standard"} & set(first))

    def test_passes_are_told(self):
        """every pass of every map is in the tables as they are read here, with its note; every heading and field is known"""
        all, (lanes, fields) = recipes.Recipes(), diagram.fields()
        self.assertGreater(len(lanes), 5)
        for name in all.names():
            r = all.recipe(name)
            for chain in r["products"].values():
                for s in chain:
                    if order := diagram.passes(all.params(all.step(s), r)):
                        for p in diagram.closer(s, order, []):
                            self.assertTrue(p["does"], (s, p["name"]))
                            self.assertLessEqual({*p["takes"], *p["leaves"]}, set(fields), (s, p["name"]))
        heads = recipes.without_notes(recipes.load(os.path.join(diagram.LIB, "city", "stages.json")))
        self.assertLessEqual(set(heads), set(all.step("city")["params"]["passes"]["default"]))

    def test_page(self):
        text = diagram.page(engine.Engine(recipes.Recipes(), store.Store(), "packs", dry=True))
        self.assertNotIn("[[DATA", text)
        for word in ("paris-centre", "short-underpasses", "statue-models", "pack-lists"):
            self.assertIn(word, text)


def all_apart(ys, high):
    return all(b - a >= high for a, b in zip(ys, ys[1:]))


unittest.main()
