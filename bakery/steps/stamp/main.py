"""post/stamp.json, in the format of runtime/tools/postbake/stamp.py. `from` is empty: what a file was made from, and whether that has changed
since, the bake's own record knows. So a bake in use never counts as outdated, only as missing files or as mixed with another bake's."""
import os, zlib
import job

files = {}
for name, under in (("places", "places/"), ("post", "")):
    for at, _, found in os.walk(job.folder(name)):
        for f in found:
            path = os.path.join(at, f)
            with open(path, "rb") as h:
                data = h.read()
            files[under + os.path.relpath(path, job.folder(name))] = {"size": len(data), "crc": zlib.crc32(data), "from": {}}
job.write("stamp.json", {"files": dict(sorted(files.items()))})
