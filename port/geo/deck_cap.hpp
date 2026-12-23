// deck_cap.hpp — src/render/deck-cap.ts: a raised deck through a generic building's footprint caps the building under it.
// `// deck-cap.ts:<line>` marks where each piece starts in the TS.
#pragma once
#include "tune.hpp"
#include <cmath>
#include <limits>
#include <vector>
#include "jsnum.hpp"
#include "tile.hpp"

namespace geo {

// deck-cap.ts:11 a deck's slab, under its surface (m): the building stops this far under the lowest deck vertex in its ring
TUNE(double, DECK_CAP_THICKNESS, 1.5);
// deck-cap.ts:13 at least this many deck vertices must fall in the ring (a deck clipping a corner is left)
TUNE(double, DECK_CAP_MIN_VERTS, 2);
// deck-cap.ts:15 a building this tall or taller is never capped
TUNE(double, DECK_CAP_MAX_HEIGHT, 40);
// deck-cap.ts:17 …and never capped below this (m above its foot)
TUNE(double, DECK_CAP_MIN_ROOM, 3);
// deck-cap.ts:19
TUNE(bool, DECK_CAP_ON, true);

// deck-cap.ts:21 The height a generic building may have under the decks that cross it, or `height` itself when none does.
inline double capUnderDecks(const std::vector<double>& ring, double height, double minHeight, double foot, const std::vector<PackedEdge>& edges) {
  const double INF = std::numeric_limits<double>::infinity();
  // deck-cap.ts:21 inRing
  auto inRing = [](const std::vector<double>& r, double x, double z) -> bool {
    bool o = false;
    for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) {
      if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
    }
    return o;
  };
  // deck-cap.ts:30
  if (!DECK_CAP_ON || height >= DECK_CAP_MAX_HEIGHT) return height;
  double x0 = INF, x1 = -INF, z0 = INF, z1 = -INF;
  for (size_t i = 0; i < ring.size(); i += 2) { x0 = jsMin(x0, ring[i]); x1 = jsMax(x1, ring[i]); z0 = jsMin(z0, ring[i + 1]); z1 = jsMax(z1, ring[i + 1]); }
  double n = 0, low = INF;
  for (const PackedEdge& e : edges) {
    if (!e.bridge || e.tunnel || !e.heights) continue;
    const auto& p = e.points;
    const size_t last = p.size() - 2;
    // (only a deck that passes THROUGH: both ends outside the ring)
    if (inRing(ring, p[0], p[1]) || inRing(ring, p[last], p[last + 1])) continue;
    for (size_t i = 0; i < p.size(); i += 2) {
      if (p[i] < x0 || p[i] > x1 || p[i + 1] < z0 || p[i + 1] > z1 || !inRing(ring, p[i], p[i + 1])) continue;
      n++;
      // (heights[i / 2] past the end is undefined: Math.min gives NaN)
      low = jsMin(low, i / 2 < e.heights->size() ? (*e.heights)[i / 2] : std::numeric_limits<double>::quiet_NaN());
    }
  }
  if (n < DECK_CAP_MIN_VERTS) return height;
  const double room = low - DECK_CAP_THICKNESS - foot;
  if (room >= height || room < minHeight + DECK_CAP_MIN_ROOM) return height;
  return jsRound(room * 10) / 10;
}

}  // namespace geo
