"""C++ in a step: `includes:FILE` in its code is a program, FILE and every header of the checkout that it includes.

  "run": ["c++", "main.cpp"], "code": ["includes:main.cpp"]                      the step is that program
  "run": ["python3", "main.py"], "code": ["main.py", "includes:repo:port/x.cpp"] main.py starts it: job.json has its place under "programs", as "x"
  "c++": {"headers": ["repo:port/base"], "flags": ["-DX=1"], "libraries": ["z"]} where headers lie, and what else the compiler is told

The compiler itself says which headers there are (-MM); those of the system are covered by its version, which is part of the step's key like
the flags. A program is compiled in the clean room, once for each (code, compiler, flags), and lies in the store as something that `bake clean`
may delete. A step that is stored already needs no program, so nothing is compiled for it.
"""
import functools, os, shutil, subprocess, tempfile

import room, store as stores

FLAGS = ["-std=c++20", "-O2", "-w", "-ffp-contract=off", "-pthread"]   # no fused sums: the same numbers on every machine
KEYS = {"headers", "flags", "libraries"}
FIRST = 20   # lines of what the compiler says about a mistake


def faults(step):
    how = step.get("c++", {})
    if not isinstance(how, dict) or set(how) - KEYS or not all(isinstance(v, list) and all(isinstance(x, str) for x in v) for v in how.values()):
        return f'"c++" must be an object of lists: {", ".join(sorted(KEYS))}'
    names = [name_of(p) for p in step["code"] if p.startswith("includes:")]
    if len(set(names)) < len(names):
        return "two C++ programs with the same name"
    if how and not names:
        return '"c++" without a program: `includes:FILE` in "code"'
    if step["run"][0] == "c++" and (len(step["run"]) < 2 or name_of(step["run"][1]) not in names):
        return '"run": ["c++", FILE] needs `includes:FILE` in "code"'


def name_of(path):
    return os.path.splitext(os.path.basename(path.split(":")[-1]))[0]


@functools.cache
def tool():
    """(the compiler, its version and that of the system's headers)"""
    path = shutil.which("clang++") or shutil.which("g++")
    if not path:
        raise SystemExit("no C++ compiler is installed (clang++ or g++)")
    said = [l for l in subprocess.run([path, "--version"], capture_output=True, text=True).stdout.split("\n") if l and not l.startswith(("InstalledDir", "Configuration"))]
    if shutil.which("xcrun"):
        said.append("SDK " + subprocess.run(["xcrun", "--show-sdk-build-version"], capture_output=True, text=True).stdout.strip())
    return path, "; ".join(said)


def flags(step, place):
    """what the compiler is told, the same in every checkout. place: a path as step.json writes it -> its path from the top"""
    how = step.get("c++", {})
    return [*FLAGS, *how.get("flags", []), *("-I" + place(h) for h in how.get("headers", []))], ["-l" + l for l in how.get("libraries", [])]


def follow(main, repo, told):
    """[path in the checkout] of a program's file and the headers it includes"""
    done = subprocess.run([tool()[0], *told, "-MM", "-MT", "x", main], cwd=repo, capture_output=True, text=True)
    if done.returncode:
        raise SystemExit("\n".join(done.stderr.strip().split("\n")[:FIRST]))
    names = [os.path.normpath(n) for n in names_in(done.stdout.partition(":")[2])]
    if out := [n for n in names if os.path.isabs(n) or n.startswith("..")]:
        raise SystemExit(f"{main} includes {out[0]}, which is outside the checkout")
    return sorted(set(names))


def names_in(text):
    """the names in a rule of make: blanks inside a name have a backslash"""
    return [n.replace("\0", " ") for n in text.replace("\\\n", " ").replace("\\ ", "\0").split()]


def make(store, repo, main, tree, told, libraries, fresh=False):
    """the hash of the program made from `main` and the files of `tree`; raises ValueError with what the compiler says"""
    key = stores.hash_json({"compiled": 1, "main": main, "code": tree.hash, "compiler": tool()[1], "flags": [told, libraries]})
    made = None if fresh else store.action(key)
    if made:
        return made["files"]["program"]
    work = tempfile.mkdtemp(prefix="compile-", dir=store.path("tmp"))
    try:
        store.lay_out(tree, os.path.join(work, "code"))
        done, _ = room.run([tool()[0], *told, main, "-o", os.path.join(work, "program"), *libraries], work, os.path.join(work, "code"), repo, [])
        if done.returncode:
            said = [line for line in (done.stderr or done.stdout).strip().split("\n") if "xcrun_db" not in line]   # (Apple's wrapper, on a cache the room keeps it from)
            raise ValueError("\n".join(said[:FIRST]))
        files = {"program": store.put(os.path.join(work, "program"))}
    finally:
        shutil.rmtree(work, ignore_errors=True)
    store.write({"step": "compile", "slot": main, "files": files}, "actions", key + ".json")
    return files["program"]
