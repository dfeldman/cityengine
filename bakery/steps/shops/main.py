# The mapped shops with the public registers of shops added, and nobody's private name (port/tools/poi/build.py): what the game reads.
import os
import job, shops

build = shops.script("port/tools/poi/build.py")
shops.prepare(build.pb)
shops.link(os.path.join(job.folder("mapped"), "pois.bin"), os.path.join(shops.folder, "pois.bin"))
build.RAW, build.OUT = job.folder("registers"), os.path.join(shops.HOME, "out")
frame = build.pb.city_frame
build.pb.city_frame = lambda _, city: frame(shops.HOME, city)   # (it looks beside its own code)
build.build(shops.city)
with open(os.path.join(build.OUT, shops.city + ".bin"), "rb") as f:
    job.write(shops.city + ".bin", f.read())
