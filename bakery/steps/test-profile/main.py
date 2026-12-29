import os
import job
from testing import check, done, few

NEEDED = ("city", "id", "language", "timeZone", "origin", "traffic", "places")
p = job.read("tested", "profile.json")
missing = [k for k in NEEDED if k not in p]
check("the needed fields are there", not missing, f"missing: {few(missing)}")
there = {n[:-5] for n in os.listdir(job.folder("places"))} if job.has("places") else set()
there |= set(job.params["later"])
odd = sorted(there ^ set(p.get("places", [])))
check("it names every list of places, and no other", not odd, f"{len(there)} lists; at odds: {few(odd)}")
notes = [k for k in p if k.startswith("_")]
check("no notes are left in it", not notes, few(notes))
done()
