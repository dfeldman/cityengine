// places/delivery_crossings.hpp — delivery-crossings.json: orders that go over a long bridge (geo/game/deliveries.hpp): from a circle, now and then, to one of the places.
#pragma once
#include "places.hpp"

namespace geo::places {
struct DeliveryCrossings {
  static constexpr const char* KIND = "delivery-crossings";
  struct Goal { std::string name; LatLon at; };
  struct Crossing { std::string name; double chance = 0; LatLon at; double radius = 0; std::vector<Goal> goals; };
  std::vector<Crossing> crossings;
};
inline void parse(DeliveryCrossings& s, const Json& j) {
  forEach(j, "crossings", [&](const Json& e) {
    DeliveryCrossings::Crossing c{e["name"].s, e["chance"].n, at(e), e["radius"].n, {}};
    forEach(e, "places", [&](const Json& g) { c.goals.push_back({g["name"].s, at(g)}); });
    s.crossings.push_back(std::move(c));
  });
}
}  // namespace geo::places
