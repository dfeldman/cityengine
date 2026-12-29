# The street's level beside a covered road, from the lidar ground: which cells of the game's ground hang too low, and where they belong.
# Copied from build/live/upper/gen.py and view.py, which lie in an ignored folder; the same numbers come out.
import collections, math, os, struct

NEAR = 28        # cells from the lid's rim that are looked at
DRAG = .10       # m below what the lidar says: dragged down
STEEP = .9       # m: beside an opening, where the lidar itself falls, nothing is raised
ROUNDS = 250     # of smoothing between the raised cells and what lies round them
SQUARE = 20      # cells: over such squares the ground's usual height above the lidar is taken
UNDER_LID = .1   # m the ground stays under the lid
NEIGHBOURS = ((1, 0), (-1, 0), (0, 1), (0, -1))
ROAD = ("road/road:asphalt", "flatroad")


class Lidar:
    """squares of 0.01 degrees as GeoTIFF: one strip of floats, not packed; the finest there is. zero: the height that is 0 in the game"""
    def __init__(self, folder, zero):
        self.folder, self.zero, self.squares = folder, zero, {}

    def square(self, name):
        if name not in self.squares:
            path = next((p for p in (os.path.join(self.folder, name + s + ".tif") for s in ("@1024", "@512", "")) if os.path.exists(p)), None)
            if not path:
                raise SystemExit(f"no lidar for {name}")
            with open(path, "rb") as f:
                data = f.read()
            at, = struct.unpack_from("<I", data, 4)
            tags = {t: (v if kind == 4 else v & 0xffff) for t, kind, n, v in struct.iter_unpack("<HHII", data[at + 2:at + 2 + 12 * struct.unpack_from("<H", data, at)[0]])}
            size = tags[256]
            if data[:2] != b"II" or tags[258] != 32 or tags[259] != 1 or tags[257] != size or tags[279] != size * size * 4:
                raise SystemExit(f"{path} is packed in another way than this reads")
            self.squares[name] = size, struct.unpack_from(f"<{size * size}f", data, tags[273])
        return self.squares[name]

    def at(self, lat, lon):
        a, b = (math.floor(v * 100 + 1e-9) / 100 for v in (lat, lon))
        size, h = self.square("%.2f_%.2f" % (a, b))
        a, b = float("%.2f" % a), float("%.2f" % b)
        u, v = (lon - b) * 100 * size - .5, (a + .01 - lat) * 100 * size - .5
        i, j = min(max(int(u), 0), size - 2), min(max(int(v), 0), size - 2)
        u, v, q = min(max(u - i, 0), 1), min(max(v - j, 0), 1), j * size + i
        return (h[q] * (1 - u) + h[q + 1] * u) * (1 - v) + (h[q + size] * (1 - u) + h[q + size + 1] * u) * v - self.zero


def raised(cells, lidar):
    """cells: {(x, z): (lat, lon, height, raw height, [(height, name) of each surface], lid's level or -99)} -> {(x, z): level}"""
    true = {k: lidar.at(v[0], v[1]) for k, v in cells.items()}
    ring = {k for k, v in cells.items() if v[5] > -50}
    far = {k: 0 for k in ring}
    todo = collections.deque(ring)
    while todo:
        k = todo.popleft()
        if far[k] < NEAR:
            for n in beside(k):
                if n in cells and n not in far:
                    far[n] = far[k] + 1
                    todo.append(n)
    band = [k for k in far if far[k] > 0]
    flat = {k: min(true.get((k[0] + a, k[1] + b), true[k]) for a in (-3, 0, 3) for b in (-3, 0, 3)) > true[k] - STEEP for k in band}
    over = collections.defaultdict(list)
    for k, v in cells.items():
        if k not in ring and abs(v[3] - true[k]) < .8:
            over[k[0] // SQUARE, k[1] // SQUARE].append(v[3] - true[k])
    usual = {k: sorted(v)[int(len(v) * .6)] for k, v in over.items() if len(v) > 40}

    def ref(k):
        v = sorted(usual[q] for i in (-1, 0, 1) for j in (-1, 0, 1) if (q := (k[0] // SQUARE + i, k[1] // SQUARE + j)) in usual)
        return v[len(v) // 2] if v else .1

    low = {k for k, v in cells.items() if any(name.startswith(ROAD) and y < true[k] - 2 for y, name in v[4])}
    hangs = {k for k in band if flat[k] and k not in low and cells[k][3] < true[k] + ref(k) - DRAG}
    todo = collections.deque(k for k in hangs if far[k] <= 3)
    up = set(todo)   # only what hangs together with the lid
    while todo:
        for n in beside(todo.popleft()):
            if n in hangs and n not in up:
                up.add(n)
                todo.append(n)

    def fixed(n):
        if n in ring:
            return cells[n][5] - UNDER_LID - true[n]
        if n in cells and n not in low and flat.get(n, True):
            return cells[n][3] - true[n]

    order = list(up)   # as the set has them, which is the same for the same numbers and the same Python: each cell takes what its neighbours have by now, and today's file came out of this order
    value = {k: ref(k) for k in order}
    still = {n: fixed(n) for k in order for n in beside(k) if n not in up}
    for _ in range(ROUNDS):
        for k in order:
            v = [x for n in beside(k) if (x := value[n] if n in up else still[n]) is not None and abs(x) < 1.6]
            if v:
                value[k] = sum(v) / len(v)
    out = {k: true[k] + value[k] for k in order}
    out.update({k: cells[k][5] - UNDER_LID for k in ring if k not in low and any((k[0] + a, k[1] + b) in up for a in (-1, 0, 1) for b in (-1, 0, 1))})
    return out


def beside(k):
    return [(k[0] + a, k[1] + b) for a, b in NEIGHBOURS]


def packed(cells):
    """"UPG1", u32 rows; each: i32 x, i32 z, u32 n, n times i16 cm. Cells of half a metre."""
    rows = []
    for k in sorted(cells, key=lambda k: (k[1], k[0])):
        if rows and rows[-1][1] == k[1] and rows[-1][0] + len(rows[-1][2]) == k[0]:
            rows[-1][2].append(cells[k])
        else:
            rows.append([k[0], k[1], [cells[k]]])
    return b"UPG1" + struct.pack("<I", len(rows)) + b"".join(struct.pack("<iiI", x, z, len(v)) + struct.pack(f"<{len(v)}h", *[round(h * 100) for h in v]) for x, z, v in rows)
