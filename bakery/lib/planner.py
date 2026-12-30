"""For steps that start one of the game's own C++ programs (`includes:...`), which read a city as the game does.

They want a checkout ($ENGINE_REPO) with public/cities/<map>/v3 and post, runtime/data and so on. The step's own copy of the code is one: what
its `code` names with `repo:` lies there already, and `lay` puts its inputs in their places. The programs go on when a file is missing; a
step must not, so `run` stops for every missing file that the step does not name as one that may be absent.
"""
import os, re, subprocess
import job

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
READ = re.compile(r"^GP_FILE (.*) (\S+) \d+$", re.M)   # datafs.hpp with GP_FILELOG: every path once, and where it came from

ABSENT = [r".*/post/stamp\.json",              # whether the lists are those of this map: the bake knows
          r"runtime/assets/upper/.*"]             # a product that later steps make


def without_lists():
    """the lists of landmarks that the map may have none of: its own, for a test area takes its region's, and its region's, for nobody may
    have written any. A list of another place is none of its inputs"""
    index = job.read("map", "index.json")
    return [f"public/landmarks/{re.escape(name)}\\.json" for name in {index["id"], index.get("region") or index["id"]}]


def lay(**places):
    """input=place: the input's files appear below ROOT/place, beside what is there already"""
    for name, place in places.items():
        if job.has(name):
            for d, _, files in os.walk(job.folder(name)):
                to = os.path.normpath(os.path.join(ROOT, place, os.path.relpath(d, job.folder(name))))
                os.makedirs(to, exist_ok=True)
                for f in files:
                    os.symlink(os.path.join(d, f), os.path.join(to, f))


def run(program, *args, absent=(), stdin=None, **env):
    """what the program says. absent: patterns of files that may be missing"""
    done = subprocess.run([job._job["programs"][program], *map(str, args)], cwd=ROOT, input=stdin, capture_output=True, text=True,
                          env={**os.environ, "ENGINE_REPO": ROOT, "GP_FILELOG": "1", **env})
    may = without_lists()
    missing = sorted({os.path.relpath(p, ROOT) for p, where in READ.findall(done.stderr) if where == "missing"})
    if bad := [p for p in missing if not any(re.fullmatch(a, p) for a in [*ABSENT, *may, *absent])]:
        raise SystemExit(f"{program} looked for files that are no input of this step: {', '.join(bad[:10])}")
    if done.returncode:
        raise SystemExit(f"{program} failed ({done.returncode}):\n{done.stdout[-1500:]}\n{READ.sub('', done.stderr).strip()[-1500:]}")
    return done.stdout
