// places/shore_gardens.hpp — shore-gardens.json: ponds whose shore is planted by the rules of geo/garden_kit.hpp.
#pragma once
#include "places.hpp"

namespace geo::places {
struct ShoreGardens {
  static constexpr const char* KIND = "shore-gardens";
  /** at: by the water's edge or in the middle; the nearest outline within 60 m is taken. seen: looked at, on */
  struct Garden { std::string name, style; LatLon at; bool seen = false; };   // style: japanese, english, woodland, alpine
  std::vector<Garden> gardens;
};
inline void parse(ShoreGardens& list, const Json& j) {
  forEach(j, "gardens", [&](const Json& e) {
    ShoreGardens::Garden g{e["name"].s, e["style"].s, at(e)};
    take(e, "seen", g.seen);
    list.gardens.push_back(std::move(g));
  });
}
}  // namespace geo::places
