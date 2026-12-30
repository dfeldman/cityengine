# The planner draws the city at 2 m a pixel as the game does and puts containers where a pixel is railway ground and no track runs over it.
# `bake` reads only the tiles. The planner's other half, `measure`, compares them with a cut of OpenStreetMap and infrared pictures from the
# air; it makes no file, so neither is an input here, and the folder it would look for them in is empty.
# File, read by geo/land.hpp: runtime/assets/land/<map>.txt, one thing a line.
import os
import job, planner

name = job.read("map", "index.json")["id"]
home = f"public/cities/{name}"
planner.lay(hand=".", map=home + "/v3", profile=home + "/post", words=home + "/post", surfaces=home + "/post", places=home + "/post/places",
            **{"town-heat": home + "/post", "foot-low": home + "/post/places"})
nothing, made = os.path.join(os.environ["TMPDIR"], "nothing"), os.path.join(os.environ["TMPDIR"], "land.txt")
os.makedirs(nothing)
print(planner.run("land-bake", "bake", name, nothing, made))
with open(made, "rb") as f:
    job.write(name + ".txt", f.read())
