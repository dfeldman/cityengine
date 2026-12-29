"""Tests of the old bake cut into steps: the parts of a city survive writing and reading, and a small city gives the tiles it should.
The checks are in split.ts, beside this file. Run: python3 bakery/tests/test_split.py
"""
import json, os, shutil, subprocess, sys, unittest

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
STEPS = os.path.join(os.path.dirname(HERE), "steps")


class Split(unittest.TestCase):
    @unittest.skipUnless(shutil.which("node"), "no node")
    def test_checks(self):
        r = subprocess.run(["node", "--experimental-strip-types", os.path.join(HERE, "split.ts")], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        lines = r.stdout.splitlines()
        self.assertGreater(sum(line.startswith("ok ") for line in lines), 10, r.stdout)
        self.assertNotIn("FAILED", r.stdout)

    def test_the_tail_reads_what_the_city_writes(self):
        """a part that no step reads, or that no step makes, is a mistake in a step.json"""
        def step(name):
            with open(f"{STEPS}/{name}/step.json", encoding="utf-8") as f:
                return json.load(f)
        reads = [{p.removeprefix("product:package/") for p in step(n)["reads"]["package"]} for n in ("tiles", "named-places", "ride-graphs", "river")]
        self.assertEqual(reads[0] | reads[1], set(step("city")["writes"]))
        self.assertLess(reads[2] | reads[3], reads[0])


if __name__ == "__main__":
    unittest.main()
