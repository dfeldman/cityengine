# OpenStreetMap gives a footbridge only a `layer`, so the bake lifts all of them by the same metres. The planner weighs what is under each one,
# its banks and the water, and gives the low ones a profile of their own: one line a way, read by geo/ride/foot_low.hpp.
# by-hand: bridges somebody looked up, "id | lat,lon | kind | height | width | rail | ...", of any city; those on a tile of this map count.
import math, os
import job, planner
if job.params["take"] not in ("made", "list"):
    raise SystemExit(f"\"take\" is made or list, not {job.params['take']}")
if job.params["take"] == "list":
    (city,) = os.listdir(os.path.join(job.folder("list"), "cities"))   # (it holds one single city)
    job.write("foot-low.json", {k: v for k, v in job.read("list", f"cities/{city}/places/foot-low.json").items() if not k.startswith("_")})
    raise SystemExit

index, profile = job.read("map", "index.json"), job.read("profile", "profile.json")
map_name, origin, tile = index["id"], index["origin"], index["tile"]
tiles = {(t["tx"], t["ty"]) for t in index["tiles"]}
KZ = math.pi / 180 * 6378137
KX = KZ * math.cos(math.radians(origin["lat"]))


def here(line):
    try:
        lat, lon = map(float, line.split("|")[1].split(","))
    except (IndexError, ValueError):
        return bool(line.strip()) and not line.startswith("#")   # not understood: the planner says so
    return (math.floor((lon - origin["lon"]) * KX / tile), math.floor((lat - origin["lat"]) * KZ / tile)) in tiles


home = f"public/cities/{map_name}"
planner.lay(hand=".", map=home + "/v3", profile=home + "/post", surfaces=home + "/post", places=home + "/post/places", **{"town-heat": home + "/post"})
hand, table = (os.path.join(os.environ["TMPDIR"], n) for n in ("by-hand.txt", "ways.tsv"))
with open(hand, "w", encoding="utf-8") as out:
    for name in sorted(os.listdir(job.folder("by-hand"))):
        with open(os.path.join(job.folder("by-hand"), name), encoding="utf-8") as f:
            out.writelines(line for line in f if here(line))
said = planner.run("foot_low_make", map_name, table, hand, absent=[r".*/post/words\.json"], FOOT_LOW_OFF="1")
print("\n".join(l for l in said.splitlines() if l.startswith(("SUM", "WARNING"))))
with open(table, encoding="utf-8") as f:
    job.write("foot-low.json", {"bakedFor": profile["city"], "ways": [{"way": row} for row in f.read().splitlines()]})
