"""Holes, decks and tunnels: from the hand lists in runtime/data/cities/CITY/places/ (holes.json, decks.json, tunnels.json) and the bake's bore flag.

  holes.json    [{"id", "name", "ring": [[lat, lon], ...], "y": the floor, or "floor": m under the rim, "source"}]
  decks.json    [{"id", "name", "ring": [[lat, lon], ...], "y": m in the city's frame, "thick": m, "clear": m}]
  tunnels.json  [{"id", "name", "line": [[lat, lon, y], ...], "half": m, "clear": m}], or "ways": [ids of baked streets]
                in place of the line, for a tunnel the bake has only as a cut street
"""
import json, math, os, zlib
import stamp
from surf import tiles

BORE_CLEAR = 5.0          # m over the road: as TUNNEL_HIGH in ride/free_world.hpp
DECK_THICK = 0.9
R = 6378137.0


def places(ctx, name):
    port = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
    p = os.path.join(port, "data/cities", ctx.city, "places", name)
    stamp.names(os.path.dirname(p))   # (a new list counts)
    return json.load(open(stamp.source(p), encoding="utf-8")) if os.path.exists(p) else []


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
            s["plane"] = (e["y"] if "y" in e else sorted(rim)[len(rim) // 2] - e["floor"], 0, 0)
            out.append(s)
    return out


def decks(ctx, tl):
    """the hand list, and every street on a bridge as the bake has it"""
    bridges = [ribbon(s.id, along(s), s.half + s.walk, 0, "deck", DECK_THICK) for s in tl.streets if s.flags & tiles.BRIDGE and s.hs]
    return bridges + [ringed(ctx, "deck", e, (e["y"], 0, 0), thick=e.get("thick", DECK_THICK), clear=e.get("clear", 0)) for e in places(ctx, "decks.json")]


def along(s):
    return [(p[0], p[1], h) for p, h in zip(s.pts, s.hs)]


def ribbon(id, pts, half, clear, kind="tunnel", thick=0):
    x, z = pts[0][0], pts[0][1]
    return dict(kind=kind, id=id, x=x, z=z, line=[(p[0] - x, p[1] - z, p[2]) for p in pts], half=half, clear=clear, thick=thick)


def tunnels(ctx, tl):
    out = [ribbon(s.id, along(s), s.half + min(1.8, s.walk), BORE_CLEAR)
           for s in tl.streets if s.flags & tiles.BORE and s.hs]
    for e in places(ctx, "tunnels.json"):
        if "ways" in e:
            out += [ribbon(s.id, along(s), s.half + min(1.8, s.walk), e.get("clear", BORE_CLEAR))
                    for s in tl.streets if s.id in e["ways"] and s.hs and not s.flags & tiles.BORE]
            continue
        out.append(ribbon(number(e["id"]), [local(ctx, p) + (p[2],) for p in e["line"]], e["half"], e.get("clear", BORE_CLEAR)))
    return out
