// places/ad_quarters.hpp — ad-quarters.json: which subjects the street ads of a part of the city prefer (circles; the first that holds a place counts).
#pragma once
#include "places.hpp"

namespace geo::places {
struct AdQuarters {
  static constexpr const char* KIND = "ad-quarters";
  struct Quarter { LatLon at; double radius = 0; std::string topics; };   // m; words of the ads' topics
  std::vector<Quarter> quarters;
};
inline void parse(AdQuarters& list, const Json& j) {
  forEach(j, "quarters", [&](const Json& e) { list.quarters.push_back({at(e), e["radius"].n, e["topics"].s}); });
}
}  // namespace geo::places
