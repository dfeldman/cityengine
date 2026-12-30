// places/boat_routes.hpp — boat-routes.json: lines on which boats go to and fro (geo/river_traffic.hpp routeFleet knows the boats).
#pragma once
#include "places.hpp"

namespace geo::places {
struct BoatRoutes {
  static constexpr const char* KIND = "boat-routes";
  struct Route { std::string name; std::vector<LatLon> line; std::vector<std::string> fleet; };
  std::vector<Route> routes;
};
inline void parse(BoatRoutes& s, const Json& j) {
  forEach(j, "routes", [&](const Json& e) {
    BoatRoutes::Route r{e["name"].s, ring(e, "line"), {}};
    for (const Json& k : e["fleet"].a) r.fleet.push_back(k.s);
    s.routes.push_back(std::move(r));
  });
}
}  // namespace geo::places
