# The sounds of the ride, cut and packed (runtime/tools/sound-bank.py). The table of who recorded what comes from assetmgr's index, which
# is written from the same list the script reads.
import json, os, subprocess
import job, scripts

SAID = {"CC0-1.0": "CC0 1.0", "CC-BY-3.0": "CC BY 3.0", "CC-BY-4.0": "CC BY 4.0", "LicenseRef-CityEngine": "own work"}   # as the credits of the game write it
INDEX = "indexes/asset-index-cityengine-sounds.json"
folder = os.environ["SRC"] = scripts.make("data/sound")
rows = []
with open(os.path.join(scripts.ROOT, INDEX), encoding="utf-8") as f:
    assets = json.load(f)["assets"]
for a in assets:
    here = os.path.join(job.folder("sounds"), a["id"])
    if os.path.isdir(here):
        path = a["extra"]["cityengine"]["path"].removeprefix("data/sound/")
        os.makedirs(os.path.dirname(os.path.join(folder, path)), exist_ok=True)
        os.symlink(os.path.join(here, a["assetFiles"][0]["filename"]), os.path.join(folder, path))
        rows.append({"file": path, "licence": SAID[a["license"]], "maker": a["artist"], "page": a.get("sourceUrl", "made/made.py"), "bytes": a["assetFiles"][0]["size"]})
with open(os.path.join(folder, "sources.json"), "w", encoding="utf-8") as f:
    json.dump(rows, f)
os.environ["JOBS"] = "3"
scripts.programs()
if "libvorbis" not in subprocess.run(["ffmpeg", "-v", "error", "-encoders"], capture_output=True, text=True).stdout:
    raise SystemExit("this ffmpeg was made without libvorbis (Homebrew's is); the banks need one that has it")
start = subprocess.run


def run(command, **more):
    """without this ffmpeg gives each clip a number drawn by lot, and no two runs are the same"""
    if "libvorbis" in command:
        command = [*command[:-1], "-fflags", "+bitexact", "-flags:a", "+bitexact", command[-1]]
    return start(command, **more)


subprocess.run = run
scripts.run("runtime/tools/sound-bank.py")
scripts.take("runtime/build/live/sound/bank", "*.bank", but=["test.bank"])
