#pragma once
// Roofs on posts: bus stations, petrol stations, market roofs, covered streets. The bake makes each a slab of half a metre with nothing under it
// (bakery/lib/bake/city/buildings.ts, `building=roof`). prepare.hpp once left all of them out, with the parts of no height for which its rule was made.
// Here: which building is one, and where its posts stand. Never in a street, on a path or in a house.
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include "package.hpp"
#include "tile.hpp"
#include "tune.hpp"
namespace geo::roof_posts {
TUNE(double, ON, 0.0);            // 1: such roofs are drawn (0: left out as in the TS, for the goldens)
TUNE(double, LOWEST, 2.0);        // m: the underside; lower than this it is no roof to stand under
TUNE(double, HIGHEST, 9.0);       // m: higher than this it lies on a house, not on posts
TUNE(double, THINNEST, 0.3);      // m: a part of no height is no roof
TUNE(double, THICKEST, 0.55);     // m: thicker ones were always drawn
TUNE(double, STEP, 7.0);          // m from post to post, at most
TUNE(double, INSET, 0.5);         // m from the roof's edge to the middle of a post
TUNE(double, HALF, 0.24);         // m: half a post's width; twice this must be over LEAST_WALL (buildings.hpp), or the post has no walls
TUNE(double, WAY_CLEAR, 0.4);     // m kept free beside a street or path
TUNE(double, MOST_RISE, 1.6);      // m: how high a pitched one rises over its slab
TUNE(double, APART, 1.5);         // m: no two posts nearer than this

inline bool isRoof(const PackedBuilding& b) {
  if (ON <= 0 || b.partOf || !b.height || !b.minHeight) return false;
  const double thick = *b.height - *b.minHeight; return *b.minHeight >= LOWEST && *b.minHeight <= HIGHEST && thick >= THINNEST && thick <= THICKEST;
}
/** the shape over the slab: no storey to live in (mansard), and no higher than MOST_RISE */
template <class S, class H> inline void shape(S& kind, H& height) { if (kind == "mansard") { kind = "flat"; height = 0.0; } else if (height > (double)MOST_RISE) height = (double)MOST_RISE; }
struct At { double x, z; };
inline bool inside(const std::vector<At>& r, double x, double z) {
  bool in = false; for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in;
  return in;
}
/** on a way of `edges` (its carriageway or path; those on another level do not count) */
inline bool onWay(const std::vector<PackedEdge>& edges, double x, double z) {
  for (const PackedEdge& e : edges) {
    if (e.bridge || e.tunnel) continue;
    const auto p = unpackPoints(e.points); const double near = e.width / 2 + WAY_CLEAR + HALF;
    for (size_t i = 1; i < p.size(); i++) {
      const double ex = p[i].x - p[i - 1].x, ez = p[i].z - p[i - 1].z, l2 = ex * ex + ez * ez;
      const double t = l2 > 0 ? std::max(0.0, std::min(1.0, ((x - p[i - 1].x) * ex + (z - p[i - 1].z) * ez) / l2)) : 0;
      if (std::hypot(x - p[i - 1].x - ex * t, z - p[i - 1].z - ez * t) < near) return true;
    }
  }
  return false;
}
/** the posts of a roof with this outline (either way round), along its edge, those that `taken` leaves */
inline std::vector<At> posts(const std::vector<At>& ring, const std::function<bool(double, double)>& taken) {
  std::vector<At> out; const size_t n = ring.size(); if (n < 3) return out;
  double turn = 0; for (size_t i = 0; i < n; i++) { const At &a = ring[i], &b = ring[(i + 1) % n]; turn += a.x * b.z - b.x * a.z; }
  const double in = turn > 0 ? 1 : -1;
  for (size_t i = 0; i < n; i++) {
    const At &a = ring[i], &b = ring[(i + 1) % n]; const double l = std::hypot(b.x - a.x, b.z - a.z); if (l < 2 * INSET + 0.2) continue;
    const double ux = (b.x - a.x) / l, uz = (b.z - a.z) / l, run = l - 2 * INSET; const int gaps = std::max(1, (int)std::ceil(run / STEP));
    for (int k = 0; k <= gaps; k++) {
      const double d = INSET + run * k / gaps, x = a.x + ux * d - uz * in * INSET, z = a.z + uz * d + ux * in * INSET;
      if (!inside(ring, x, z)) continue;
      bool close = false; for (const At& q : out) close |= std::hypot(q.x - x, q.z - z) < APART;
      if (!close && !taken(x, z)) out.push_back({x, z});
    }
  }
  return out;
}
}  // namespace geo::roof_posts
