// places/wildlife.hpp — wildlife.json: colonies of birds and cats at one place, and ponds with more waterfowl than others.
#pragma once
#include "places.hpp"

namespace geo::places {
struct Wildlife {
  static constexpr const char* KIND = "wildlife";
  /** `least` to `most` flocks or groups within `radius` m */
  struct Colony { std::string kind; LatLon at; double radius = 0; int least = 1, most = 1; };
  struct Pond { std::string name; LatLon at; double radius = 0, times = 1; };
  std::vector<Colony> birds, cats;         // birds: `kind` is a name of geo/birds.hpp
  std::vector<Pond> ponds;
};
inline void parse(Wildlife& w, const Json& j) {
  const auto colony = [](const Json& e) {
    return Wildlife::Colony{e["kind"].s, at(e), e["radius"].n, (int)e["least"].n, (int)e["most"].n};
  };
  forEach(j, "birds", [&](const Json& e) { w.birds.push_back(colony(e)); });
  forEach(j, "cats", [&](const Json& e) { w.cats.push_back(colony(e)); });
  forEach(j, "ponds", [&](const Json& e) { w.ponds.push_back({e["name"].s, at(e), e["radius"].n, e["times"].n}); });
}
}  // namespace geo::places
