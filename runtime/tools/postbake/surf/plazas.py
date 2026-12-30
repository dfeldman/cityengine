"""Plazas: every paved area of the bake becomes planes that meet the roads round it at their kerbs."""
import math
from surf import plane, tiles

NEAR = 8.0        # m from a kerb in which the area yields to the road; as TUNE plaza ROAD_FAR
WHOLE = 0.85      # a plaza is planes all through: with less of it on planes the area is a bank, a garden, terraces: the height field stays
SHIFT = 0.6       # m: a kerb further than this from the bare ground says nothing about the square
LEAST = 12        # m2: smaller areas are left alone
CELL = 16
NOT_KERB = tiles.FOOT | tiles.BRIDGE | tiles.TUNNEL | tiles.RAMP | tiles.BORE | tiles.CUT | tiles.TRENCH


def area_of(ring):
    return abs(sum(ring[i - 1][0] * p[1] - p[0] * ring[i - 1][1] for i, p in enumerate(ring))) / 2


def inside(ring, x, z):
    q = False
    for i, (ax, az) in enumerate(ring):
        bx, bz = ring[i - 1]
        if (az > z) != (bz > z) and x < (bx - ax) * (z - az) / (bz - az) + ax:
            q = not q
    return q


class Roads:
    """the carriageways that lie on the ground, by place"""

    def __init__(self, streets):
        self.cells, self.segs = {}, []
        for s in streets:
            if s.flags & NOT_KERB or not s.hs:
                continue
            reach = s.half + s.walk
            for i in range(1, len(s.pts)):
                a, b = s.pts[i - 1], s.pts[i]
                k, R = len(self.segs), reach + NEAR
                self.segs.append((a[0], a[1], b[0], b[1], s.hs[i - 1], s.hs[i], reach))
                for cx in range(int(math.floor((min(a[0], b[0]) - R) / CELL)), int(math.floor((max(a[0], b[0]) + R) / CELL)) + 1):
                    for cz in range(int(math.floor((min(a[1], b[1]) - R) / CELL)), int(math.floor((max(a[1], b[1]) + R) / CELL)) + 1):
                        self.cells.setdefault((cx, cz), []).append(k)

    def near(self, x, z):
        """-> (metres beyond the kerb line, the road's height, which) of the nearest road, or None"""
        best = None
        for k in self.cells.get((math.floor(x / CELL), math.floor(z / CELL)), ()):
            ax, az, bx, bz, ya, yb, reach = self.segs[k]
            dx, dz = bx - ax, bz - az
            l = dx * dx + dz * dz
            t = min(1, max(0, ((x - ax) * dx + (z - az) * dz) / l)) if l > 1e-9 else 0
            d = math.hypot(ax + dx * t - x, az + dz * t - z) - reach
            if d < NEAR and (best is None or d < best[0]):
                best = (d, ya + (yb - ya) * t, k)
        return best


def samples(tiles_, roads, pieces, step):
    out, used, lifts = [], set(), []
    for ring, holes in pieces:
        xs, zs = [p[0] for p in ring], [p[1] for p in ring]
        for j in range(math.ceil(min(zs) / step), math.floor(max(zs) / step) + 1):
            for i in range(math.ceil(min(xs) / step), math.floor(max(xs) / step) + 1):
                x, z = i * step, j * step
                if not inside(ring, x, z) or any(inside(h, x, z) for h in holes):
                    continue
                y = tiles_.height(x, z)
                if y is None:
                    continue
                r = roads.near(x, z)
                if r:
                    used.add(r[2])
                    if r[0] <= 0:
                        continue                          # on the road itself: the road's own business
                    if r[0] < 3 and abs(r[1] - y) < SHIFT:
                        lifts.append(r[1] - y)
                out.append((x, z, y, 1))
    lift = sorted(lifts)[len(lifts) // 2] if len(lifts) > 4 else 0
    return [(x, z, y + lift, w) for x, z, y, w in out], used      # as high as its kerbs lie over the bare ground, in the middle


def build(tl, authored):
    """authored: boxes (x0, z0, x1, z1) whose ground is written by hand -> (surfaces, report)"""
    roads, out = Roads(tl.streets), []
    rep = dict(areas=0, planes=0, level=0, split=0, authored=0, rough=0, steps=0, m2=0, rough_m2=0, worst=[])
    for (kind, of), pieces in sorted(tl.areas.items()):
        area = sum(area_of(r) - sum(map(area_of, h)) for r, h in pieces)
        if area < LEAST:
            continue
        step = 1 if area < 200 else 2 if area < 6000 else 3 if area < 30000 else 5
        pts, used = samples(tl, roads, pieces, step)
        if not pts:
            continue
        x0, z0 = sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)
        parts = plane.fit([(x - x0, z - z0, y, w) for x, z, y, w in pts], area)
        rep["areas"] += 1
        rep["split"] += len(parts) > 1
        if sum(p[3] for p in parts if p[2] is not None) < WHOLE * len(pts):
            rep["rough"] += 1
            rep["rough_m2"] += area
            rep["worst"].append((round(area), round(x0), round(z0)))
            continue
        for cuts, (a, b, c), off, n in parts:
            rep["m2"] += area * n / len(pts)
            rings = []
            for ring, holes in pieces:
                part = [[(p[0] - x0, p[1] - z0) for p in r] for r in [ring] + holes]
                for cut in cuts:
                    part = plane.clip(part, cut)
                rings += [r for r in part if len(r) > 2]
            if not rings:
                continue
            xs, zs = [p[0] + x0 for r in rings for p in r], [p[1] + z0 for r in rings for p in r]
            if any(max(xs) > q[0] and min(xs) < q[2] and max(zs) > q[1] and min(zs) < q[3] for q in authored):
                rep["authored"] += 1
                continue
            if off is None:                                           # a step within a square: the field stays
                rep["steps"] += 1
                continue
            rep["planes"] += 1
            rep["level"] += b == c == 0
            mx, mz = (min(xs) + max(xs)) / 2, (min(zs) + max(zs)) / 2          # the record is told from its own middle
            rings = [[(p[0] + x0 - mx, p[1] + z0 - mz) for p in r] for r in rings]
            near = []
            for k in sorted(used):
                ax, az, bx, bz, ya, yb, reach = roads.segs[k]
                R = reach + NEAR
                if max(ax, bx) + R > min(xs) and min(ax, bx) - R < max(xs) and max(az, bz) + R > min(zs) and min(az, bz) - R < max(zs):
                    near.append((ax - mx, az - mz, bx - mx, bz - mz, reach, ya, yb))
            out.append(dict(kind="plaza", id=int(of), x=mx, z=mz, plane=(a + b * (mx - x0) + c * (mz - z0), b, c), rings=rings, roads=near))
    rep["worst"] = sorted(rep["worst"], key=lambda w: -w[0])[:12]
    return out, rep
