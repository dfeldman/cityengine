"""foot-low-pack.py DIR: the tables of foot_low_make as data/cities/<city>/places/foot-low.json (tools/foot-low.sh runs it). One line a way; what is in it: geo/places/foot_low.hpp."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, "postbake")]
import places
for city in ("san-francisco", "paris-centre"):
    rows = open(f"{sys.argv[1]}/{city}.tsv").read().splitlines()
    assert rows, city
    places.write_source(city, "foot-low", {"bakedFor": city, "ways": [{"way": r} for r in rows]})
    print(city, len(rows), "ways")
