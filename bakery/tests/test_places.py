"""Where the maps lie, runtime/data/cities/<city>/maps/<place>.json: every map has its file, and the old bake's list says the same."""
import glob, json, os, subprocess, sys, unittest

HERE = os.path.dirname(os.path.abspath(__file__))
BAKERY, REPO = os.path.dirname(HERE), os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(BAKERY, "runner"))
import recipes

CITIES = os.path.join(REPO, "runtime/data/cities")


def read(path):
    with open(path) as f:
        return json.load(f)


class Places(unittest.TestCase):
    def test_every_map_has_a_place_in_its_citys_folder(self):
        r = recipes.Recipes()
        for name in r.names():
            recipe = r.recipe(name)
            if recipe.get("data"):
                self.assertTrue(os.path.isfile(f"{CITIES}/{recipe['data']}/maps/{recipe.get('place', name)}.json"), name)

    def test_a_place_is_of_its_citys_region(self):
        """the region stands in both: the bake must not run again because the city's motto changed"""
        for p in glob.glob(f"{CITIES}/*/maps/*.json"):
            self.assertEqual(read(p)["region"], read(os.path.join(os.path.dirname(p), "../city.json"))["region"], p)

    def test_the_old_bake_says_the_same(self):
        """goes with tools/cities.ts"""
        code = "import { CITIES } from './tools/cities.ts'; console.log(JSON.stringify(CITIES))"
        old = {c["id"]: c for c in json.loads(subprocess.run(["node", "--experimental-strip-types", "--no-warnings", "--input-type=module", "-e", code], cwd=REPO, capture_output=True, text=True, check=True).stdout)}
        for p in glob.glob(f"{CITIES}/*/maps/*.json"):
            new = read(p)
            if new["id"] in old:
                self.assertEqual(new, old[new["id"]], p)


if __name__ == "__main__":
    unittest.main()
