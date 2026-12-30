// places/mural_quarters.hpp — mural-quarters.json: the parts of the city with many wall paintings (circles, m).
#pragma once
#include "places.hpp"

namespace geo::places {
struct MuralQuarters {
  static constexpr const char* KIND = "mural-quarters";
  std::vector<profile::Spot> quarters;
};
inline void parse(MuralQuarters& m, const Json& j) {
  forEach(j, "quarters", [&](const Json& e) { m.quarters.push_back({e["name"].s, at(e), e["radius"].n}); });
}
}  // namespace geo::places
