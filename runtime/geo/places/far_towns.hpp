// places/far_towns.hpp — high buildings and harbour cranes across the water, beyond the baked tiles (geo/far_clusters.hpp).
#pragma once
#include "places.hpp"

namespace geo::places {
struct FarTowns {
  static constexpr const char* KIND = "far-towns";
  Json towns;   // name -> {anchor, groundMsl, buildings: [{name, ring, ...}]}, and "port-cranes"
};
inline void parse(FarTowns& s, const Json& j) { s.towns = j; }
}  // namespace geo::places
