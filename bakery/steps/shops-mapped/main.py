# The shops people mapped: the named places of the tiles with their tags from OpenStreetMap, then those of Overture Maps that it lacks.
import os
import job, shops

pb = shops.script("runtime/tools/poi-bake.py")
shops.prepare(pb)
places = os.listdir(job.folder("overture")) if job.has("overture") else []
if bool(places) == ("overture-places" in job.params["without"]):
    raise SystemExit(f"{shops.city}: overture-places is {'there, and the recipe says it is not' if places else 'not there; fetch it, or say so in `without`'}")
shops.rows_instead_of_duckdb(os.path.join(job.folder("overture"), places[0]) if places else os.devnull)
os.makedirs(pb.SRC)
pb.bake(shops.HOME, shops.city, {})
for name in ("pois.bin", "pois.LICENSE.txt"):
    with open(os.path.join(shops.folder, name), "rb") as f:
        job.write(name, f.read())
