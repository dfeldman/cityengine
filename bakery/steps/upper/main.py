# Where a road runs under a square, the map's ground beside the lid slides down to the road below, and the street has a hole along the rim.
# The planner builds the tiles round a place as the game does and writes down their ground, half a metre a cell; level.py finds the cells that
# hang too low against the lidar and gives them their true level. The places are a parameter: each was looked at before it went into the game.
# File, read by geo/upper_ground.hpp: runtime/assets/upper/<map>.bin.
import os
import job, level, planner

CELL = 0.5   # m; geo/upper_ground.hpp has the same

index = job.read("map", "index.json")
name, home = index["id"], f"public/cities/{index['id']}"
planner.lay(hand=".", map=home + "/v3", profile=home + "/post", words=home + "/post", surfaces=home + "/post", places=home + "/post/places",
            **{"town-heat": home + "/post", "foot-low": home + "/post/places"})
lidar, out = level.Lidar(job.folder("lidar"), index["datumMsl"]), {}


def ground(place):
    """{(x, z): (lat, lon, height, raw height, [(height, name) of each surface], lid's level)}"""
    file, cells = os.path.join(os.environ["TMPDIR"], "ground.txt"), {}
    open(file, "w").close()   # (the planner adds to it; the table it would read, this one, is not here, so nothing is raised yet)
    planner.run("ground", name, ",".join(map(str, place)), absent=[r".*/runtime/assets/greens/.*"], MAP=str(CELL), DUMP=file)
    with open(file, encoding="utf-8") as f:
        for line in f:
            x, z, lat, lon, height, raw, lid, *surfaces = line.split()
            cells[int(x), int(z)] = float(lat), float(lon), float(height), float(raw), [(float(y), n) for y, _, n in (s.partition(":") for s in surfaces) if n], float(lid)
    return cells


for place in job.params["at"]:
    cells = level.raised(ground(place), lidar)
    print(place, len(cells), "cells")
    out.update({k: max(out.get(k, -99), h) for k, h in cells.items()})
job.write(name + ".bin", level.packed(out))
