import json, os
import job, zips

FORMAT = 1
AS_THEY_ARE = {".png", ".jpg", ".jpeg", ".webp", ".glb", ".ktx", ".ktx2", ".astc", ".gz", ".zip", ".ogg", ".mp3"}   # small already, or read in place
LETTERS = 16   # of the hash, in a name
out = job._job["out"]


def place(key):
    made = os.path.join(job.folder("made"), key)
    return made if os.path.isfile(made) else os.path.join(job.folder("rest"), key)


index = []
for p in job.read("lists", "packs.json"):
    names = p.pop("files")
    about = {"format": FORMAT, **p, "files": len(names), "bytes": sum(os.path.getsize(place(k)) for k in names)}

    def manifest(rows):
        """The version: a hash of all that the zip will hold, also of how it was deflated. So one name never stands for two zips,
        not even when another zlib packs the same files a little differently."""
        about["version"] = zips.digest(json.dumps([about, rows], sort_keys=True, ensure_ascii=False).encode())[:LETTERS]
        return [("manifest.json", json.dumps(about, indent=1, ensure_ascii=False).encode())]

    part = os.path.join(out, p["id"])
    rows = zips.write(part, [(k, place(k), os.path.splitext(k)[1].lower() not in AS_THEY_ARE) for k in names], manifest)
    name = f"{p['id']}-{about['version']}"
    os.rename(part, os.path.join(out, name + ".zip"))
    job.write(name + ".files.json", {k: h for k, h, _ in rows})
    with open(os.path.join(out, name + ".zip"), "rb") as f:
        whole = zips.hashlib.file_digest(f, "sha256").hexdigest()
    index.append({**p, "version": about["version"], "file": name + ".zip", "url": name + ".zip", "bytes": os.path.getsize(f.name), "sha256": whole})
job.write("index.json", {"format": FORMAT, "packs": index})   # `url`: the name the game reads today; `file` is the same
