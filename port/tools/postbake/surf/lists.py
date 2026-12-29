"""Holes, decks and tunnels: from the hand lists in port/data/cities/CITY/places/ (holes.json, decks.json, tunnels.json) and the bake's bore flag.

  holes.json    [{"id", "name", "ring": [[lat, lon], ...], "floor": m under the rim, "source"}]
  decks.json    [{"id", "name", "ring": [[lat, lon], ...], "y": m in the city's frame, "thick": m, "clear": m}]
  tunnels.json  [{"id", "name", "line": [[lat, lon, y], ...], "half": m, "clear": m}]
"""
import json, math, os, zlib
from surf import tiles

BORE_CLEAR = 5.0          # m over the road: as TUNNEL_HIGH in ride/free_world.hpp
DECK_THICK = 0.9
R = 6378137.0


def places(ctx, name):
    port = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
    p = os.path.join(port, "data/cities", ctx.city, "places", name)
    return json.load(open(p, encoding="utf-8")) if os.path.exists(p) else []


def local(ctx, ll):
    """projection.hpp: east and north of the city's origin"""
    o = ctx.index["origin"]
    k = math.pi / 180 * R
    return (ll[1] - o["lon"]) * k * math.cos(o["lat"] * math.pi / 180), (ll[0] - o["lat"]) * k


def authored(ctx):
    """the boxes of the profile's terrainTweaks: ground written by hand, which the baked posts do not show"""
    out, p = [], os.path.join(ctx.post, "profile.json")
    for t in (json.load(open(p, encoding="utf-8")).get("terrainTweaks") or []) if os.path.exists(p) else []:
        ring, f = [local(ctx, q) for q in t["ring"]], t.get("fade", 8)
        out.append((min(q[0] for q in ring) - f, min(q[1] for q in ring) - f, max(q[0] for q in ring) + f, max(q[1] for q in ring) + f))
    return out


def number(name):
    return zlib.crc32(name.encode())


def ringed(ctx, kind, e, plane, **more):
    ring = [local(ctx, p) for p in e["ring"]]
    x, z = sum(p[0] for p in ring) / len(ring), sum(p[1] for p in ring) / len(ring)
    return dict(kind=kind, id=number(e["id"]), x=x, z=z, plane=plane, rings=[[(p[0] - x, p[1] - z) for p in ring]], **more)


def holes(ctx, tl):
    out = []
    for e in places(ctx, "holes.json"):
        s = ringed(ctx, "hole", e, (0, 0, 0))
        rim = [y for y in (tl.height(p[0] + s["x"], p[1] + s["z"]) for p in s["rings"][0]) if y is not None]
        if rim:
            s["plane"] = (sorted(rim)[len(rim) // 2] - e["floor"], 0, 0)
            out.append(s)
    return out


def decks(ctx):
    return [ringed(ctx, "deck", e, (e["y"], 0, 0), thick=e.get("thick", DECK_THICK), clear=e.get("clear", 0)) for e in places(ctx, "decks.json")]


def ribbon(id, pts, half, clear):
    x, z = pts[0][0], pts[0][1]
    return dict(kind="tunnel", id=id, x=x, z=z, line=[(p[0] - x, p[1] - z, p[2]) for p in pts], half=half, clear=clear)


def tunnels(ctx, tl):
    out = [ribbon(s.id, [(p[0], p[1], h) for p, h in zip(s.pts, s.hs)], s.half + min(1.8, s.walk), BORE_CLEAR)
           for s in tl.streets if s.flags & tiles.BORE and s.hs]
    for e in places(ctx, "tunnels.json"):
        out.append(ribbon(number(e["id"]), [local(ctx, p) + (p[2],) for p in e["line"]], e["half"], e.get("clear", BORE_CLEAR)))
    return out
