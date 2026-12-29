// places/locked_bikes.hpp — locked-bikes.json: quarters where more bicycles stand locked in the street (geo/kerb_life.hpp).
#pragma once
#include "places.hpp"

namespace geo::places {
struct LockedBikes {
  static constexpr const char* KIND = "locked-bikes";
  std::vector<std::vector<LatLon>> quarters;   // two corners each
};
inline void parse(LockedBikes& s, const Json& j) {
  forEach(j, "quarters", [&](const Json& e) { if (auto r = ring(e, "ring"); r.size() == 2) s.quarters.push_back(std::move(r)); });
}
}  // namespace geo::places
