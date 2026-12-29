import os
import job, postbake
from city_profile import profile

kinds = sorted(n[:-5] for n in os.listdir(job.folder("places"))) if job.has("places") else []
job.write("profile.json", {**profile(postbake.city()), "origin": postbake.index()["origin"], "places": kinds})
