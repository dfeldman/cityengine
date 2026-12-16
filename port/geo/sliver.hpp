// sliver.hpp — src/render/sliver.ts: OSM slivers drawn as low sheds (minRect, sliverTamed) and floating stacked parts (snappedMinHeight).
// `// sliver.ts:<line>` marks where each piece starts in the TS.
#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "tile.hpp"

namespace geo {

// sliver.ts:10
/** a footprint narrower than this (metres, its minimum-area rectangle's short side) is a sliver */
constexpr double SLIVER_width = 8;
/** and a long one: its long side over its short one at least this */
constexpr double SLIVER_aspect = 3;
/** a sliver's wall height, at most */
constexpr double SLIVER_height = 3.2;
/** a TINY footprint (its rectangle's area under this, m²) of a guessed height is a stair tower, a lift shaft or an annex */
constexpr double SLIVER_tinyArea = 30;
/** a tiny footprint's height, at most this many times its short side */
constexpr double SLIVER_tinyRatio = 1.6;

struct MinRect { double w = std::numeric_limits<double>::infinity(), l = std::numeric_limits<double>::infinity(); };

// sliver.ts:28 The short and long side of the minimum-area rectangle round `ring`.
inline MinRect minRect(const Ring& ring) {
  const double INF = std::numeric_limits<double>::infinity();
  MinRect best;
  double bestA = INF;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2& a = ring[i];
    const P2& c = ring[(i + 1) % ring.size()];
    const double len = jsHypot({c.x - a.x, c.z - a.z});
    if (len < 1e-6) continue;
    const double ux = (c.x - a.x) / len, uz = (c.z - a.z) / len;
    double u0 = INF, u1 = -INF, v0 = INF, v1 = -INF;
    for (const P2& q : ring) {
      const double u = (q.x - a.x) * ux + (q.z - a.z) * uz, v = -(q.x - a.x) * uz + (q.z - a.z) * ux;
      if (u < u0) u0 = u;
      if (u > u1) u1 = u;
      if (v < v0) v0 = v;
      if (v > v1) v1 = v;
    }
    const double A = (u1 - u0) * (v1 - v0);
    if (A < bestA) { bestA = A; best = {jsMin(u1 - u0, v1 - v0), jsMax(u1 - u0, v1 - v0)}; }
  }
  return best;
}

// sliver.ts:49 `b`, or a low flat shed when it is a sliver of a guessed height.
inline PackedBuilding sliverTamed(const PackedBuilding& b, const Ring& ring) {
  if (!b.levelsInferred || b.holes.size() > 0 || b.height.value_or(0) <= SLIVER_height) return b;
  const MinRect r = minRect(ring);
  // (only a footprint standing on the ground: a part with a min_height capped below it inverted, and its tile's whole mesh went)
  if (r.w * r.l < SLIVER_tinyArea && b.minHeight.value_or(0) < 0.5) {
    const double h = jsMax(SLIVER_height, r.w * SLIVER_tinyRatio);
    if (b.height.value_or(0) <= h) return b;
    PackedBuilding o = b;
    o.height = h; o.levels = jsMax(1, jsRound(h / 3.1));
    return o;
  }
  if (r.w >= SLIVER_width || r.l < r.w * SLIVER_aspect) return b;
  PackedBuilding o = b;
  o.height = SLIVER_height; o.levels = 1; o.roof = "flat"; o.roofHeight = 0;
  return o;
}

// sliver.ts:73
constexpr double STACK_SNAP = 8;

namespace sliver_detail {
// sliver.ts:90
inline bool pointIn(const std::vector<double>& ring, double x, double z) {
  bool c = false;
  for (size_t i = 0, j = ring.size() - 2; i < ring.size(); j = i, i += 2) {
    if ((ring[i + 1] > z) != (ring[j + 1] > z) && x < ((ring[j] - ring[i]) * (z - ring[i + 1])) / (ring[j + 1] - ring[i + 1]) + ring[i]) c = !c;
  }
  return c;
}
}  // namespace sliver_detail

// sliver.ts:75 A stacked part's bottom comes down to the lower part under it. `tiles`: the city's buildings by tile key; `b` is an element of one of them.
inline std::optional<double> snappedMinHeight(const PackedBuilding& b, const std::string& key, const std::map<std::string, std::vector<PackedBuilding>>& tiles) {
  const double m = b.minHeight.value_or(0);
  if (m <= 0.5) return b.minHeight;
  const size_t comma = key.find(',');  // key.split(',').map(Number)
  const double tx = std::strtod(key.substr(0, comma).c_str(), nullptr), tz = std::strtod(key.substr(comma + 1).c_str(), nullptr);
  const auto& r = b.ring;
  double cx = 0, cz = 0;
  for (size_t i = 0; i < r.size(); i += 2) { cx += r[i]; cz += r[i + 1]; }
  cx /= (double)r.size() / 2; cz /= (double)r.size() / 2;
  double top = -std::numeric_limits<double>::infinity();
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    auto it = tiles.find(jsNumberToString(tx + dx) + "," + jsNumberToString(tz + dz));
    if (it == tiles.end()) continue;
    for (const PackedBuilding& o : it->second) {
      if (&o == &b || !o.height || *o.height > m || m - *o.height > STACK_SNAP) continue;
      if (!sliver_detail::pointIn(o.ring, cx, cz)) continue;
      top = jsMax(top, *o.height);
    }
  }
  return top > 0 ? std::optional<double>(top) : b.minHeight;
}

}  // namespace geo
