"""Runs a script of the checkout as it is: it gets the folders where it looks for them in the job's own copy of the code, filled with the
inputs, and what it writes there is taken out.
"""
import glob, os, runpy, sys
import job

ROOT = os.path.abspath("../../..")   # the job's copy of the checkout; a step starts in its own folder


def lay(name, place):
    """puts the files of an input where the script looks for them, a folder of the checkout, in which it may write too"""
    path = make(place)
    for n in os.listdir(job.folder(name)):
        os.symlink(os.path.join(job.folder(name), n), os.path.join(path, n))


def make(place):
    """a folder the script expects to be there"""
    path = os.path.join(ROOT, place)
    os.makedirs(path, exist_ok=True)
    return path


def programs():
    """for a script that starts programs by their name: those the step declares are on its PATH"""
    folder = os.path.join(os.environ["TMPDIR"], "programs")
    os.makedirs(folder, exist_ok=True)
    for name, path in job._job["programs"].items():
        os.symlink(path, os.path.join(folder, name))
    os.environ["PATH"] = folder + os.pathsep + os.environ["PATH"]


def run(script, *args, cwd=None):
    """cwd: the folder of the checkout one starts it in, if it matters"""
    path, before, here = os.path.join(ROOT, script), (sys.argv, list(sys.path)), os.getcwd()
    sys.argv = [path, *args]
    sys.path.insert(0, os.path.dirname(path))
    os.chdir(os.path.join(ROOT, cwd) if cwd else here)
    try:
        return runpy.run_path(path, run_name="__main__")
    except SystemExit as e:
        if e.code:
            raise
    finally:
        sys.argv, sys.path[:] = before
        os.chdir(here)


def take(place, *patterns, but=()):
    """what fits a pattern in a folder of the checkout, `but` for some files; at the same path below it"""
    folder = os.path.join(ROOT, place)
    for pattern in patterns:
        found = [p for p in sorted(glob.glob(pattern, root_dir=folder, recursive=True)) if os.path.isfile(os.path.join(folder, p)) and p not in but]
        if not found:
            raise SystemExit(f"nothing was written to {place}/{pattern}")
        for p in found:
            with open(os.path.join(folder, p), "rb") as f:
                job.write(p, f.read())
