"""Tests of what is new round the old bake: a download that is not there stops the step, and its lists of hand-made data are whole.
Run: python3 bakery/tests/test_old_bake.py
"""
import glob, json, os, shutil, subprocess, sys, tempfile, unittest

sys.dont_write_bytecode = True
BAKERY = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(BAKERY)
STEP = os.path.join(BAKERY, "steps/old-bake")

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
        self.step = self.dir + "/bakery/steps/old-bake"
        os.makedirs(self.step)
        for f in ("downloads.ts", "downloads.json"):
            shutil.copy(f"{STEP}/{f}", self.step)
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

    def test_every_source_is_read(self):
        with open(STEP + "/downloads.json") as f, open(STEP + "/step.json") as g:
            self.assertEqual(set(json.load(f)), {k for k, v in json.load(g)["reads"].items() if str(v).startswith("source:") or "source:" in json.dumps(v)})


if __name__ == "__main__":
    unittest.main()
