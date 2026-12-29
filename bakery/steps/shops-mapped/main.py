# The shops people mapped: the named places of the tiles with their tags from OpenStreetMap, then those of Overture Maps that it lacks.
import os
import job, shops

pb = shops.script("port/tools/poi-bake.py")
shops.prepare(pb)
(places,) = os.listdir(job.folder("overture"))
shops.rows_instead_of_duckdb(os.path.join(job.folder("overture"), places))
os.makedirs(pb.SRC)
pb.bake(shops.HOME, shops.city, {})
for name in ("pois.bin", "pois.LICENSE.txt"):
    with open(os.path.join(shops.folder, name), "rb") as f:
        job.write(name, f.read())
