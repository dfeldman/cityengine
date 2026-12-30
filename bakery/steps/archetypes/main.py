# The rows are made in bakery/lib/bake/city/buildings.ts, in this order. The tools read them by position: a new column goes to the end.
# tools/sf-rules.ts, tools/review-page.ts and tools/footprint.ts read the table where bakery/tools/package.py puts it.
import job

COLUMNS = ["osm", "lat", "lon", "height", "area", "district", "archetype", "rule", "style", "note", "form"]

rows = job.read("city", "archetypes.json")
job.write("archetypes.csv", "".join(",".join(map(str, row)) + "\n" for row in [COLUMNS, *rows]).encode())
