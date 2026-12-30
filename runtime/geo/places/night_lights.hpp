// places/night_lights.hpp — night-lights.json: where fairy lights hang whatever the dice say (geo/night_lights.hpp).
#pragma once
#include "places.hpp"

namespace geo::places {
struct NightLights {
  static constexpr const char* KIND = "night-lights";
  std::vector<profile::Spot> places;       // squares, as circles (m)
  std::vector<std::string> streets;        // a part of the street's name
};
inline void parse(NightLights& n, const Json& j) {
  forEach(j, "places", [&](const Json& e) { n.places.push_back({e["name"].s, at(e), e["radius"].n}); });
  take(j, "streets", n.streets);
}
}  // namespace geo::places
