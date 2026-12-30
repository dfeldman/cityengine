# The planner builds every tile as the game does and notes its places for ads (`places`), then deals out the posters of the city's list (`make`).
# The places are made in parts, a few at a time: one process that held a whole city would need too much memory. The plan is of all of them, in order.
# File, read by geo/ad_plan.hpp: runtime/assets/ad-plan-<map>.bin.
from concurrent.futures import ThreadPoolExecutor
import os
import job, planner

PARTS = 48
AT_ONCE = min(3, os.cpu_count())   # each takes up to 1 GB in a large city
ABSENT = [r".*/runtime/assets/greens/.*"]   # leaves of plants: no ad hangs on them

name = job.read("map", "index.json")["id"]
home = f"public/cities/{name}"
planner.lay(hand=".", map=home + "/v3", profile=home + "/post", words=home + "/post", surfaces=home + "/post", places=home + "/post/places",
            **{"town-heat": home + "/post", "foot-low": home + "/post/places"})
with ThreadPoolExecutor(AT_ONCE) as pool:
    places = "".join(pool.map(lambda part: planner.run("ad_plan_city", "places", name, part, PARTS, absent=ABSENT), range(PARTS)))
made = os.path.join(os.environ["TMPDIR"], "plan.bin")
print(planner.run("ad_plan_city", "make", name, made, stdin=places, absent=ABSENT))
with open(made, "rb") as f:
    job.write(f"ad-plan-{name}.bin", f.read())
