"""Reads what the step `surfaces` needs of the baked tiles: paved areas, streets, height posts. Metres, x east, z north."""
import glob, json, math, os

FOOT, BRIDGE, TUNNEL, PASSAGE, RAMP, BORE, CUT, TRENCH = 1, 4, 8, 16, 32, 256, 512, 32768
DRY = 0.6         # m over the sea: geo/shore_land.hpp lifts the land to this
PAVED = ("paved", "lot")


class Street:
    __slots__ = ("id", "pts", "hs", "half", "walk", "flags", "name")

    def __init__(self, id, pts, hs, half, walk, flags, name):
        self.id, self.pts, self.hs, self.half, self.walk, self.flags, self.name = id, pts, hs, half, walk, flags, name


class Tiles:
    """areas: {(kind, of): [(ring, holes)]}; streets: every way once; height(x, z): the bare ground"""

    def __init__(self, ctx):
        self.T, self.zf = ctx.index["tile"], ctx.index["zFloor"]
        self.dry = DRY - ctx.index["datumMsl"] if "datumMsl" in ctx.index else -1e9
        self.areas, self.posts, seen = {}, {}, {}
        names = ctx.index["dict"]["names"]
        for f in sorted(glob.glob(os.path.join(ctx.v3, "*_*.json"))):
            t = json.load(open(f, encoding="utf-8"))
            if "nodes" not in t:
                continue
            tx, tz, n = t["tx"], t["ty"], t["nodes"]
            ox, oz = tx * self.T, tz * self.T
            if t.get("terrain"):
                g = t["terrain"]
                self.posts[tx, tz] = (g["step"], g["cols"], [(z + self.zf) / 100 for z in g["z"]])

            def line(w):
                return [(n[3 * i] / 100 + ox, n[3 * i + 1] / 100 + oz) for i in t["ways"][w]["nodes"]]
            for a in t.get("areas", ()):
                if a["kind"] in PAVED and not a.get("top") and "level" not in a:
                    holes = [line(h) for h in a.get("holes") or ()]
                    self.areas.setdefault((a["kind"], a["of"]), []).append((line(a["way"]), [h for h in holes if len(h) > 2]))
            for i, w in enumerate(t["ways"]):
                if w["role"] != "street":
                    continue
                zs = w.get("z") or [n[3 * k + 2] for k in w["nodes"]]
                pts = line(i)
                key = (w["id"], pts[0], len(pts))
                if key in seen:
                    continue
                hs = [(z + self.zf) / 100 for z in zs] if any(zs) else None
                seen[key] = Street(w["id"], pts, hs, w["width"] / 200, w.get("walk", 0) / 100, w.get("flags", 0),
                                   names[w["name"]] if "name" in w else "")
        self.streets = list(seen.values())

    def height(self, x, z):
        T = self.T
        tx, tz = math.floor(x / T), math.floor(z / T)
        p = self.posts.get((tx, tz))
        if not p:
            return None
        step, cols, h = p
        fx, fz = (x - tx * T) / step, (z - tz * T) / step
        i, j = min(cols - 2, int(fx)), min(cols - 2, int(fz))
        u, v, k = fx - i, fz - j, j * cols + i
        return max(self.dry, (h[k] * (1 - u) + h[k + 1] * u) * (1 - v) + (h[k + cols] * (1 - u) + h[k + cols + 1] * u) * v)
