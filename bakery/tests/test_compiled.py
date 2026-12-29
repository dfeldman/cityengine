#!/usr/bin/env python3
"""Steps in C++, on the small made-up checkout of test_runner.py: python3 bakery/tests/test_compiled.py"""
import os, sys, unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import test_runner
from test_runner import engine

HEAD = """#include <cstdlib>
#include <fstream>
#include <string>
#include "half.hpp"
"""
ALONE = HEAD + """int main() {   // the folder to write to stands in $JOB, after "out"
  std::ifstream f(std::getenv("JOB")); std::string s((std::istreambuf_iterator<char>(f)), {}); const size_t a = s.find('"', s.find("\\"out\\":") + 6) + 1;
  std::ofstream(s.substr(a, s.find('"', a) - a) + "/n.json") << half(20); }
"""
STARTED = HEAD + "int main(int n, char** a) { std::ofstream(a[1]) << half(BY); }\n"
START = "import job, os, subprocess\nout = os.path.join(os.environ['TMPDIR'], 'n')\nsubprocess.run([job._job['programs']['sum'], out], check=True)\njob.write('n.json', int(open(out).read()))\n"


class Compiled(test_runner.Kitchen):
    def setUp(self):
        super().setUp()
        self.file("shared/deep/half.hpp", "#pragma once\n#include \"two.hpp\"\ninline int half(int n) { return n / TWO; }\n")
        self.file("shared/deep/two.hpp", "#define TWO 2\n")
        self.file("shared/deep/other.hpp", "#define THREE 3\n")

    def alone(self, text=ALONE):
        self.step("first", text, file="main.cpp", run=["c++", "main.cpp"], code=["includes:main.cpp"], writes=["n.json"], **{"c++": {"headers": ["repo:shared/deep"]}})

    def started(self, by=8):
        self.file("shared/sum.cpp", STARTED)
        self.step("first", START, code=["main.py", "includes:repo:shared/sum.cpp"], writes=["n.json"],
                  **{"c++": {"headers": ["repo:shared/deep"], "flags": [f"-DBY={by}"], "libraries": ["z"]}})

    def compiled(self):
        actions = [self.store.read("actions", n) for n in os.listdir(self.store.path("actions"))]
        return [a for a in actions if a["step"] == "compile"]

    def test_alone(self):
        self.alone()
        self.assertEqual(self.ran(), ["n/1-first", "m/1-double"])
        self.assertEqual(self.made("m", "m.json"), 20)
        self.assertEqual(self.ran(), [])
        self.assertEqual({"bakery/steps/first/main.cpp", "shared/deep/half.hpp", "shared/deep/two.hpp", "bakery/lib/job.py"}, set(self.engine._code["first"].files))

    def test_started_by_python(self):
        self.started()
        self.ran()
        self.assertEqual(self.made("n", "n.json"), 4)
        self.started(by=10)
        self.assertEqual(self.ran(), ["n/1-first", "m/1-double"])
        self.assertEqual(self.made("n", "n.json"), 5)
        self.assertIn("changed: compiler", self.lines[0])

    def test_compiled_once(self):
        self.started()
        self.ran()
        self.step("first", START + "\n", code=["main.py", "includes:repo:shared/sum.cpp"], writes=["n.json"],
                  **{"c++": {"headers": ["repo:shared/deep"], "flags": ["-DBY=8"], "libraries": ["z"]}})
        self.assertEqual(self.ran(), ["n/1-first"])   # the Python changed, the program did not
        self.assertEqual(len(self.compiled()), 1)

    def test_headers_count(self):
        self.alone()
        self.ran()
        self.file("shared/deep/other.hpp", "#define THREE 4\n")
        self.assertEqual(self.ran(), [])
        self.file("shared/deep/two.hpp", "#define TWO 5\n")
        self.assertEqual(self.ran(), ["n/1-first", "m/1-double"])
        self.assertEqual(self.made("n", "n.json"), 4)
        self.assertIn("changed: code", self.lines[0])

    def test_program_may_be_deleted(self):
        self.alone()
        self.ran()
        os.remove(self.store.object(self.compiled()[0]["files"]["program"]))
        self.assertEqual(self.ran(), [])
        self.assertEqual(self.ran(fresh=True), ["n/1-first", "m/1-double"])

    def test_more_files_of_a_program(self):
        """C++ and C, each compiled by itself; a change in one of them runs the step again"""
        self.file("shared/lib/one.c", "int class_of(int new) { return new + 1; }")   # (no C++: these names are taken there)
        self.file("shared/lib/two.cpp", 'extern "C" int class_of(int); int two() { return class_of(1); }')
        more = {"c++": {"sources": ["repo:shared/lib/*.c", "repo:shared/lib/*.cpp"]}}
        text = '#include <cstdio>\nint two(); int main() { std::printf("%d", two()); }'
        self.step("first", "import job, subprocess\njob.write('n.json', int(subprocess.run([job._job['programs']['x']], capture_output=True).stdout))\n",
                  code=["main.py", "includes:x.cpp"], writes=["n.json"], **more)
        self.file("bakery/steps/first/x.cpp", text)
        self.recipe = {"data": "x", "products": {"n": ["first"]}}
        self.bake()
        self.assertEqual(self.made("n", "n.json"), 2)
        self.file("shared/lib/one.c", "int class_of(int new) { return new + 4; }")
        self.assertEqual(self.ran(), ["n/1-first"])
        self.assertEqual(self.made("n", "n.json"), 5)

    def test_compile_error(self):
        self.alone(ALONE.replace("half(20)", "hlaf(20)"))
        with self.assertRaisesRegex(engine.Failed, r"(?s)first/main.cpp does not compile:.*main.cpp:\d+:\d+: error: .*hlaf"):
            self.bake()

    def test_cpp_mistakes_are_found_first(self):
        self.alone(ALONE.replace("half.hpp", "none.hpp"))
        with self.assertRaisesRegex(SystemExit, "step first: .*none.hpp"):
            self.bake(dry=True)
        self.step("first", ALONE, file="main.cpp", run=["c++", "main.cpp"], code=["main.cpp"], writes=["n.json"])
        with self.assertRaisesRegex(SystemExit, "needs `includes:FILE`"):
            self.bake(dry=True)
        self.step("first", ALONE, file="main.cpp", run=["c++", "main.cpp"], code=["includes:main.cpp"], writes=["n.json"], **{"c++": {"flag": []}})
        with self.assertRaisesRegex(SystemExit, "must be an object of lists"):
            self.bake(dry=True)


for name in dir(test_runner.Kitchen):   # (its own tests run in test_runner.py)
    if name.startswith("test_"):
        setattr(Compiled, name, None)
del test_runner.Kitchen
if __name__ == "__main__":
    unittest.main()
