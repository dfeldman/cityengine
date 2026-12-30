"""The layout is that of runtime/tools/postbake/surf/bin.py, read here on its own account: a test that shares the writer's code finds nothing."""
import math, os, struct
import job
from testing import check, done, few

KINDS = ("plaza", "hole", "deck", "tunnel")
with open(os.path.join(job.folder("tested"), "surfaces.bin"), "rb") as f:
    d = f.read()
report, lowest, highest = job.read("tested", "surfaces-report.json"), job.params["lowest"], job.params["highest"]
index = job.read("map", "index.json")
sea = index.get("datumMsl", 0)   # m the city's zero lies over the sea
magic, n, tiles, entries, size = struct.unpack_from("<4sIIIf", d)
check("it is a surfaces file", magic == b"SRF1", magic)
check("its squares are those of the map", size == index["tile"], f"{size} m")
rows = [struct.unpack_from("<iiII", d, 20 + 16 * i) for i in range(tiles)]
at = 20 + 16 * tiles
listed = struct.unpack_from(f"<{entries}I", d, at)
offsets = struct.unpack_from(f"<{n + 1}I", d, at + 4 * entries)
check("the squares are in order, each once", all(a[:2] < b[:2] for a, b in zip(rows, rows[1:])), f"{tiles} squares")
check("the squares share out the whole list", sum(r[3] for r in rows) == entries and all(r[2] + r[3] <= entries for r in rows), f"{entries} entries")
check("every surface stands in a square", set(listed) == set(range(n)), f"{n} surfaces")
check("the records fill the file", offsets[-1] == len(d) and all(a < b for a, b in zip(offsets, offsets[1:])), f"{len(d)} bytes")
count, broken, wild = dict.fromkeys(KINDS, 0), [], []
for i in range(n):
    p = offsets[i]
    kind, flags, rings, roads, _, id, x, z, a, b, c, thick, clear, unit = struct.unpack_from("<BBHHHqddffffff", d, p)
    p += struct.calcsize("<BBHHHqddffffff")
    count[KINDS[kind]] += 1
    heights = [] if flags & 1 else [a]
    for _ in range(rings):
        (m,) = struct.unpack_from("<H", d, p)
        p += 2
        if flags & 1:
            p += 4
            heights += [struct.unpack_from("<hhf", d, p + 8 * k)[2] for k in range(m)]
            p += 8 * m
        else:
            p += 4 * m
        if m < (2 if flags & 1 else 3):
            broken.append(f"{KINDS[kind]} {id}")
    p += struct.calcsize("<4hH2f") * roads
    if p != offsets[i + 1]:
        broken.append(f"{KINDS[kind]} {id}")
    if not all(math.isfinite(h) and lowest < h + sea < highest for h in heights):
        wild.append(f"{KINDS[kind]} {id}")
check("every record is whole", not broken, few(broken))
check(f"heights lie between {lowest} and {highest} m over the sea", not wild, few(wild))
said = {k: report[k] for k in ("hole", "deck", "tunnel")}
check("the report counts what is in the file", said == {k: count[k] for k in said}, count)
done()
