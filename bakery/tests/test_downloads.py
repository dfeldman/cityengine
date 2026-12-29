"""Tests of the downloads of a map: one that is not there stops the step, and every step that reads them is known to tools/downloads.py.
Run: python3 bakery/tests/test_downloads.py
"""
import glob, json, os, re, shutil, subprocess, sys, tempfile, unittest

sys.dont_write_bytecode = True
BAKERY = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(BAKERY)
LIB = os.path.join(BAKERY, "lib/bake")
sys.path[:0] = [BAKERY + "/runner", BAKERY + "/tools"]
import downloads, recipes

# as the fetchers of tools/ do it: look for the file, then ask the network; and as bake.ts catches what comes of it
ASK = """
import { existsSync } from 'node:fs'
import { resolve } from 'node:path'
import { layDownloads, less } from './downloads.ts'
layDownloads({ osm: process.argv[2] }, 'x', JSON.parse(process.argv[3]))
const cache = resolve(import.meta.dirname, '../../../tools/cache')
async function get(name) { if (existsSync(resolve(cache, name))) return 'there'; return (await fetch('https://asked.example', { method: 'POST', body: 'way(1)' })).text() }
const quiet = await get(process.argv[4]).catch(() => 'swallowed')
console.log(quiet === 'swallowed' ? less('osm', new Error('gone'), 'none') : quiet)
"""


@unittest.skipUnless(shutil.which("node"), "no node")
class Downloads(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.dir)
        self.step = self.dir + "/bakery/lib/bake"
        os.makedirs(self.step)
        for f in ("downloads.ts", "downloads.json"):
            shutil.copy(f"{LIB}/{f}", self.step)
        with open(self.step + "/ask.ts", "w") as f:
            f.write(ASK)
        os.makedirs(self.dir + "/osm/x")
        with open(self.dir + "/osm/x/overpass-1.json", "w") as f:
            f.write("{}")
        self.empty = self.dir + "/empty"
        os.makedirs(self.empty)

    def ask(self, name, without=(), source=None):
        r = subprocess.run(["node", "--experimental-strip-types", self.step + "/ask.ts", source or self.dir + "/osm", json.dumps(without), name], capture_output=True, text=True)
        return r.returncode, r.stdout.strip(), r.stderr

    def test_pinned(self):
        self.assertEqual(self.ask("overpass-1.json")[:2], (0, "there"))

    def test_missing_is_an_error_though_the_code_catches_it(self):
        code, out, err = self.ask("overpass-2.json")
        self.assertEqual((code, out), (1, ""))
        for words in ("overpass-2.json (osm)", "https://asked.example", "way(1)"):
            self.assertIn(words, err)

    def test_without(self):
        self.assertEqual(self.ask("overpass-2.json", ["osm"], self.empty)[:2], (0, "none"))

    def test_without_what_is_there_or_unknown(self):
        self.assertIn("there are files of it", self.ask("overpass-1.json", ["osm"])[2])
        self.assertIn("is none of", self.ask("overpass-1.json", ["osn"])[2])


class HandData(unittest.TestCase):
    def test_every_landmark_list_is_read(self):
        """the steps read public/landmarks/*[!e].json, which must leave out only the results of landmark-places"""
        names = lambda p: {os.path.basename(f) for f in glob.glob(f"{REPO}/public/landmarks/{p}")}
        self.assertEqual({n for n in names("*.json") - names("*[!e].json") if not n.endswith(".where.json")}, set())



class Asking(unittest.TestCase):
    """which steps downloads.py runs"""
    def test_every_step_that_reads_downloads_after_those_it_needs(self):
        with open(LIB + "/downloads.json") as f:
            table = json.load(f)
        r = recipes.Recipes()
        for name in r.names():
            recipe = r.check(name)
            engine = type("Dry", (), {"recipe": recipe, "recipes": r, "reads": staticmethod(lambda step: step["reads"])})
            order = [step["name"] for step, _ in downloads.asking(engine, table)]
            used = {s for chain in recipe["products"].values() for s in chain}
            self.assertEqual({s for s in used if "/{map}/" in json.dumps(r.step(s)["reads"])} - set(order), set(), name)
            self.assertLess(order.index("ground-measured"), order.index("city"), name)
            self.assertLess(order.index("city"), order.index("plants"), name)

    def test_every_source_of_the_table_is_read_and_no_other(self):
        with open(LIB + "/downloads.json") as f:
            table = set(json.load(f))
        r, read = recipes.Recipes(), set()
        for name in os.listdir(os.path.join(BAKERY, "steps")):
            read |= set(re.findall(r"source:([\w-]+)/\{map\}/", json.dumps(r.step(name)["reads"])))
        self.assertEqual(read, table)


if __name__ == "__main__":
    unittest.main()
