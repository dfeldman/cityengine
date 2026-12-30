// beside_level.hpp: how high something stands that has only a place on the map (a row of parked motorcycles, a delivery's door): at the level of the street beside it. On a bridge that is the
// deck's height, else none (NAN: the ground's own). Whoever draws it asks CityFreeWorld::standAt with this height, and gets the surface underfoot.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "tile.hpp"
#include "tune.hpp"
namespace geo {
namespace beside {
TUNE(double, REACH, 8); TUNE(double, UNDER_WINS, 1); TUNE(double, SAME, 0.25); TUNE(double, STACK, 3.5);   // m from a street's edge; a street on the ground wins against a deck that is not so much nearer: under a viaduct things stand under it
struct Best { double off = 1e9, y = NAN; };
/** `edges`: any list of packed edges round the place; call it once a tile, with the same two Best */
template <class Edges> void look(const Edges& edges, double x, double z, Best& deck, Best& ground) {
  for (const PackedEdge& e : edges) {
    if (e.foot || e.tunnel || e.bore) continue; const auto& p = e.points; const bool up = e.bridge && e.heights && e.heights->size() * 2 == p.size(); Best& b = up ? deck : ground;
    for (size_t k = 3; k < p.size(); k += 2) {
      const double ax = p[k - 3], az = p[k - 2], dx = p[k - 1] - ax, dz = p[k] - az, l2 = dx * dx + dz * dz, u = l2 > 0 ? std::clamp(((x - ax) * dx + (z - az) * dz) / l2, 0., 1.) : 0;
      const double off = std::max(0., std::hypot(ax + dx * u - x, az + dz * u - z) - e.width / 2), y = up ? (*e.heights)[k / 2 - 1] + ((*e.heights)[k / 2] - (*e.heights)[k / 2 - 1]) * u : NAN;
      if (up && std::fabs(off - b.off) < SAME) { if (std::fabs(y - b.y) < STACK ? y > b.y : y < b.y) b.y = y; b.off = std::min(b.off, off); } else if (off < b.off) b = {off, y};   // (where two decks overlap, the upper; of two storeys, the lower)
    }
  }
}
inline double level(const Best& deck, const Best& ground) { return deck.off <= REACH && deck.off + UNDER_WINS < ground.off + 1e-9 ? deck.y : NAN; }
/** in a city's loaded tiles, the nine round the place: list(i, j) gives a tile's edges or null */
template <class List> double at(List list, int tx, int tz, double x, double z) {
  Best deck, ground; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const std::vector<PackedEdge>* e = list(tx + i, tz + j)) look(*e, x, z, deck, ground);
  return level(deck, ground);
}
}  // namespace beside
}  // namespace geo
