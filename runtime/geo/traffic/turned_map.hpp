// traffic/turned_map.hpp — TESTS ONLY: a map drawn for the other side of driving, with every one-way street running the other way (so roundabouts too).
// A left-driving city's own map is right as it is: never set this for one. TUNE_turned_map_ON=1, together with TUNE_side_DRIVE_SIDE.
#pragma once
#include <algorithm>
#include <utility>
#include "tune.hpp"

namespace geo {
namespace turned_map {

TUNE(bool, ON, false);

/** for a street of the tiles (they run a to b) and for one of the ride graph (its line stays, the direction is a flag). A kerb stays where it is, so its bits change ends with the line */
template <class E> void turnTile(E& e) {
  if (!ON || !e.oneway) return;
  std::swap(e.a, e.b); if (e.heights) std::reverse(e.heights->begin(), e.heights->end());
  for (size_t i = 0, j = e.points.size() / 2; i + 1 < j; i++) { j--; std::swap(e.points[2 * i], e.points[2 * j]); std::swap(e.points[2 * i + 1], e.points[2 * j + 1]); }
  e.busSide = ((e.busSide & 1) << 1) | ((e.busSide & 2) >> 1);
}
template <class G> void turnRides(G& g) {
  if (!ON) return;
  for (auto& e : g.edgeList) if (e.oneway) { e.onewayBack = !e.onewayBack; for (auto& o : e.over) o.reversed = !o.reversed; }
}

}  // namespace turned_map
}  // namespace geo
