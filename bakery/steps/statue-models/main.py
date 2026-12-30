import json, os, re
import job, scripts

# The script takes for each statue the first place in the kit that has a file. It is shown a kit with only the files of the inputs.
KIT = os.path.join(scripts.ROOT, "kit")


def show(path, file):
    path = os.path.join(KIT, path)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    os.symlink(file, path)


os.makedirs(os.path.join(KIT, "indexes"))
for name in os.listdir(job.folder("indexes")):
    index = job.read("indexes", name)
    show(f"indexes/asset-index-{name}", os.path.join(job.folder("indexes"), name))
    region = os.path.basename(index["defaults"]["folder"])
    for a in index["assets"]:
        id, folder = a["id"], os.path.join(job.folder("models"), a["id"])
        batch = a.get("extra", {}).get("img2glb", {}).get("batch", region)
        for f in os.listdir(folder) if os.path.isdir(folder) else []:
            show(f"public/img2glb/{batch}/{id}/{id}.lod{re.search(r'lod(\d+)', f)[1]}.glb", os.path.join(folder, f))
webp = job.folder("webp")
for id in os.listdir(webp):
    for f in os.listdir(os.path.join(webp, id)):
        show(f"public/img2glb/webp/{id}/{f}", os.path.join(webp, id, f))

scripts.make("runtime/assets")
scripts.run("runtime/tools/statue-index.py", "assetkit=" + KIT)
scripts.take("runtime/assets", "statue-models-*.json")
