"""Programs of this machine that a step starts besides the one that runs it: `"programs": ["osmium"]` in its step.json.

Their versions are part of the step's key. The step finds where they are in job.json, under "programs"; its PATH does not show them,
so a program that was not declared is not found.
"""
import functools, re, shutil, subprocess

NAME = re.compile(r"[\w.+-]+")


def faults(names):
    if not isinstance(names, list) or not all(isinstance(n, str) and NAME.fullmatch(n) for n in names):
        return '"programs" must be a list of names of programs'


@functools.cache
def find(name):
    """(where it is, all it says of its version: also of the libraries it is made with)"""
    path = shutil.which(name)
    if not path:
        raise SystemExit(f"{name} is not installed")
    said = subprocess.run([path, "--version"], capture_output=True, text=True)
    return path, (said.stdout or said.stderr).strip()


def versions(names):
    return {n: find(n)[1] for n in names}


def places(names):
    return {n: find(n)[0] for n in names}
