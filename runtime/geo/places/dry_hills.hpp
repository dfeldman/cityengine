// places/dry_hills.hpp — dry-hills.json: hills whose grass is dry all summer (geo/dry_ground.hpp), circles in m.
#pragma once
#include "places.hpp"

namespace geo::places {
struct DryHills {
  static constexpr const char* KIND = "dry-hills";
  std::vector<profile::Spot> hills;
};
inline void parse(DryHills& s, const Json& j) {
  forEach(j, "hills", [&](const Json& e) { s.hills.push_back({e["name"].s, at(e), e["radius"].n}); });
}
}  // namespace geo::places
