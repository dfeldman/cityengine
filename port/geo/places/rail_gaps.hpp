// places/rail_gaps.hpp — rail-gaps.json: openings in park railings that the map does not show.
#pragma once
#include "../near_test.hpp"
#include "places.hpp"

namespace geo::places {
struct RailGaps {
  static constexpr const char* KIND = "rail-gaps";
  std::vector<NearSpot> gaps;   // r: half-width, m; a railing piece whose middle falls within it is left out
};
inline void parse(RailGaps& g, const Json& j) {
  forEach(j, "gaps", [&](const Json& e) { g.gaps.push_back({at(e), e["radius"].n}); });
}
}  // namespace geo::places
