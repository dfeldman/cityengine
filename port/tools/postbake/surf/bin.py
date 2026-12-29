"""Writes post/surfaces.bin (read by geo/surfaces/file.hpp). Little endian.

  "SRF1", u32 surfaces, u32 tiles, u32 list entries, f32 tile size
  tiles:     i32 tx, i32 tz, u32 first, u32 count        sorted; an entry points into the list
  list:      u32 surface                                 every surface that reaches into the tile
  offsets:   u32 from the file's start, one more than there are surfaces
  surface:   u8 kind, u8 flags (1 ribbon), u16 rings or 1, u16 roads, u16 0, i64 id, f64 x, f64 z, f32 a, b, c, f32 thick, f32 clear
             f32 unit; places are i16 * unit from (x, z)
             each ring: u16 n, n * (i16 x, i16 z)         a ribbon: u16 n, f32 half, n * (i16 x, i16 z, f32 y)
             each road: i16 ax, az, bx, bz, u16 reach in cm, f32 ya, yb
"""
import math, struct

KINDS = {"plaza": 0, "hole": 1, "deck": 2, "tunnel": 3}
REACH = 4.0       # m: a surface counts for the tiles this near to it (its rim)


FINE = 0.02       # m: the finest unit


def record(s):
    line = s.get("line")
    rings, roads = [line] if line else s["rings"], s.get("roads", ())
    a, b, c = s.get("plane", (0, 0, 0))
    far = max(max(abs(p[0]), abs(p[1])) for r in rings for p in r)
    far = max([far] + [abs(v) for q in roads for v in q[:4]])
    unit = max(FINE, far / 32000)
    out = [struct.pack("<BBHHHqddffffff", KINDS[s["kind"]], 1 if line else 0, len(rings), len(roads), 0, s["id"], s["x"], s["z"],
                       a, b, c, s.get("thick", 0), s.get("clear", 0), unit)]
    for r in rings:
        out.append(struct.pack("<Hf", len(r), s["half"]) if line else struct.pack("<H", len(r)))
        for p in r:
            out.append(struct.pack("<hh", round(p[0] / unit), round(p[1] / unit)) + (struct.pack("<f", p[2]) if line else b""))
    out += [struct.pack("<4hH2f", *(round(v / unit) for v in q[:4]), round(q[4] * 100), q[5], q[6]) for q in roads]
    return b"".join(out), rings


def pack(surfaces, T):
    recs, where = [], {}
    for i, s in enumerate(surfaces):
        data, rings = record(s)
        recs.append(data)
        R = REACH + s.get("half", 0)
        xs, zs = [p[0] + s["x"] for r in rings for p in r], [p[1] + s["z"] for r in rings for p in r]
        for tx in range(math.floor((min(xs) - R) / T), math.floor((max(xs) + R) / T) + 1):
            for tz in range(math.floor((min(zs) - R) / T), math.floor((max(zs) + R) / T) + 1):
                where.setdefault((tx, tz), []).append(i)
    keys = sorted(where)
    entries = [i for k in keys for i in where[k]]
    head = struct.pack("<4sIIIf", b"SRF1", len(recs), len(keys), len(entries), T)
    first, dirs = 0, []
    for k in keys:
        dirs.append(struct.pack("<iiII", *k, first, len(where[k])))
        first += len(where[k])
    at = len(head) + 16 * len(keys) + 4 * len(entries) + 4 * (len(recs) + 1)
    offs = []
    for r in recs:
        offs.append(at)
        at += len(r)
    offs.append(at)
    return b"".join([head, *dirs, struct.pack("<%dI" % len(entries), *entries), struct.pack("<%dI" % len(offs), *offs), *recs])
