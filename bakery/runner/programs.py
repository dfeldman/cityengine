"""Programs of this machine that a step starts besides the one that runs it: `"programs": ["osmium"]` in its step.json.

Their versions are part of the step's key. The step finds where they are in job.json, under "programs"; its PATH does not show them,
so a program that was not declared is not found. bakery/programs.txt says where those lie that are on nobody's PATH.
"""
import functools, os, re, shutil, subprocess

import room
from store import read_hash

BAKERY = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NAME = re.compile(r"[\w.+-]+")


def faults(names):
    if not isinstance(names, list) or not all(isinstance(n, str) and NAME.fullmatch(n) for n in names):
        return '"programs" must be a list of names of programs'


@functools.cache
def find(name):
    """(where it is, all it says of its version: also of the libraries it is made with)"""
    path = shutil.which(name) or next((p for p in (os.path.join(d, name) for d in elsewhere(name)) if os.access(p, os.X_OK)), None)
    if not path:
        raise SystemExit(f"{name} is not installed" + "".join(f", nor in {d}" for d in elsewhere(name)))
    said = subprocess.run([path, "--version"], capture_output=True, text=True)
    text = (said.stdout or said.stderr).strip()
    return path, text if re.search(r"\d", text) else "content " + read_hash(path)


def elsewhere(name):
    """the folders bakery/programs.txt has for it"""
    path = os.path.join(BAKERY, "programs.txt")
    if not os.path.exists(path):
        return []
    with open(path, encoding="utf-8") as f:
        rows = [line.split() for line in f if line.strip() and not line.startswith("#")]
    return [os.path.expanduser(d) for n, *folders in rows if n == name for d in folders]


def versions(names):
    return {n: find(n)[1] for n in names}


def places(names):
    return {n: find(n)[0] for n in names}


def lay_out(names, folder, repo):
    """as `places`; one that lies where the clean room is closed, such as the home folder, is copied into `folder`"""
    out = places(names)
    for n, path in out.items():
        if any(os.path.realpath(path).startswith(p + os.sep) for p in room.closed_places(repo)):
            os.makedirs(folder, exist_ok=True)
            out[n] = os.path.join(folder, n)
            shutil.copy(path, out[n])
    return out
