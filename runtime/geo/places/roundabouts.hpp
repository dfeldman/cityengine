// places/roundabouts.hpp — roundabouts.json: big roundabouts measured by hand, whose islands the map does not give (radii in m).
#pragma once
#include "places.hpp"

namespace geo::places {
struct Roundabouts {
  static constexpr const char* KIND = "roundabouts";
  struct Roundabout { std::string name; LatLon at; double island = 0, outer = 0; };
  std::vector<Roundabout> roundabouts;
};
inline void parse(Roundabouts& r, const Json& j) {
  forEach(j, "roundabouts", [&](const Json& e) { r.roundabouts.push_back({e["name"].s, at(e), e["island"].n, e["outer"].n}); });
}
}  // namespace geo::places
