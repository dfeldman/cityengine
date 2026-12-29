// places/box.hpp — rectangles on the map, for the lists that say roughly where something is.
#pragma once
#include "places.hpp"

namespace geo::places {
/** a rectangle in metres from the map's origin, its edges outside; an edge left out: no end on that side */
struct Box {
  double west = -1e9, south = -1e9, east = 1e9, north = 1e9;
  bool has(double x, double z) const { return x > west && x < east && z > south && z < north; }
};
inline Box box(const Json& e) { return {e["west"].num(-1e9), e["south"].num(-1e9), e["east"].num(1e9), e["north"].num(1e9)}; }
inline bool inside(const std::vector<Box>& boxes, double x, double z) {
  for (const Box& b : boxes) if (b.has(x, z)) return true;
  return false;
}
}  // namespace geo::places
