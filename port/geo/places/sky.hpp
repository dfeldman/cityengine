// places/sky.hpp — sky.json: heliports, the round of the float planes, and where big birds circle (geo/aircraft.hpp).
#pragma once
#include "places.hpp"

namespace geo::places {
struct Sky {
  static constexpr const char* KIND = "sky";
  struct Leg { LatLon at; double height = 0; };   // m over the ground; 0: on the water
  std::vector<profile::Spot> heliports, soaring;
  std::vector<Leg> seaRoute;                      // a closed round: from the water up and back
  int seaPlanes = 0;
};
inline void parse(Sky& s, const Json& j) {
  forEach(j, "heliports", [&](const Json& e) { s.heliports.push_back({e["name"].s, at(e), 0}); });
  forEach(j, "soaring", [&](const Json& e) { s.soaring.push_back({e["name"].s, at(e), e["radius"].n}); });
  forEach(j, "seaRoute", [&](const Json& e) { s.seaRoute.push_back({at(e), e["height"].n}); });
  if (const Json* n = j.find("seaPlanes")) s.seaPlanes = (int)n->n;
}
}  // namespace geo::places
