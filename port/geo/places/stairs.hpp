// places/stairs.hpp — stairs.json: streets of the ride graph that are stairs on the map. `at` is the edge's middle: an id whose
// middle is elsewhere (after a new bake) is left alone. The list is made by `tests/free_rider_test.cpp stairs <city>`.
#pragma once
#include "places.hpp"

namespace geo::places {
struct Stairs {
  static constexpr const char* KIND = "stairs";
  struct Street { double id = 0; LatLon at; };
  std::vector<Street> streets;
};
inline void parse(Stairs& s, const Json& j) {
  forEach(j, "streets", [&](const Json& e) { s.streets.push_back({e["edge"].n, at(e)}); });
}
}  // namespace geo::places
