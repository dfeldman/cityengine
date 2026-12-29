import os, subprocess
import job, fonts, osm, scripts

KINDS = "restaurant,cafe,fast_food,bar,pharmacy,ice_cream,pub"   # of `places` in the script
scripts.lay("fonts", "port/build/live/fonts")
scripts.make("port/assets/signs")
os.symlink(os.path.join(job.folder("shops"), "port/assets/poi"), os.path.join(scripts.ROOT, "port/assets/poi"))
maps = []
for m in (job.params["first"], job.params["second"]):   # in the order the script takes them
    cut, out = (os.path.join(os.environ["TMPDIR"], m + end) for end in (".osm.pbf", ".geojsonl"))
    subprocess.run([osm.OSMIUM, "tags-filter", os.path.join(job.folder("osm"), m + ".osm.pbf"), "nwr/shop", "nwr/amenity=" + KINDS, "-o", cut], check=True)
    subprocess.run([osm.OSMIUM, "export", cut, "-f", "geojsonseq", "-x", "print_record_separator=false", "-o", out], check=True)
    maps.append(out)
scripts.run("port/tools/sign-scripts.py", *maps)
scripts.take("port/assets/signs", "scripts.png", "scripts.json")
