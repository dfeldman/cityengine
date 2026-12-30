import os
import job, postbake
import places
from city_profile import read

city = postbake.city()
home = read("cities", city, "city.json")
made = {n[:-5] for n in os.listdir(job.folder("made"))} if job.has("made") else set()
by_hand, wins, later = set(places.kinds(city)), set(job.params["from-steps"]), set(job.params["later"])
if wins - made:
    raise SystemExit(f"\"from-steps\" names {', '.join(sorted(wins - made))}, which no step of this recipe makes")
if both := (made & by_hand) - wins:
    raise SystemExit(f"{', '.join(sorted(both))}: a step makes it and runtime/data has it; name it in \"from-steps\", or take the step out of the recipe")
for kind in sorted((made | by_hand) - later):
    data = read(os.path.join(job.folder("made"), kind + ".json")) if kind in made else read("cities", city, "places", kind + ".json")
    places.check(kind + ".json", data, home)
    job.write(kind + ".json", data)
