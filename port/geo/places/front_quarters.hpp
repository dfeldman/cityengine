// places/front_quarters.hpp — front-quarters.json: where the houses along the streets get which mix of fronts (geo/front_styles.hpp), and the point the city grew from.
#pragma once
#include "places.hpp"

namespace geo::places {
struct FrontQuarters {
  static constexpr const char* KIND = "front-quarters";
  /** a box; a side that is not given is open. The first box that holds a place counts, else it is a faubourg */
  struct Box { bool old = false; double south = -90, north = 90, west = -180, east = 180; };
  std::vector<Box> boxes;
  LatLon centre;
};
inline void parse(FrontQuarters& list, const Json& j) {
  list.centre = at(j, "centre");
  forEach(j, "quarters", [&](const Json& e) {
    FrontQuarters::Box b;
    b.old = e["kind"].s == "old";
    take(e, "south", b.south); take(e, "north", b.north); take(e, "west", b.west); take(e, "east", b.east);
    list.boxes.push_back(b);
  });
}
}  // namespace geo::places
