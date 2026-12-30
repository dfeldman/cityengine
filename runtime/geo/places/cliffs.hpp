// places/cliffs.hpp — cliffs.json: bare cliffs that no zone of the map gives, as rings (geo/cliffs.hpp).
#pragma once
#include "places.hpp"

namespace geo::places {
struct Cliffs {
  static constexpr const char* KIND = "cliffs";
  struct Cliff { std::string name; std::vector<LatLon> ring; };
  std::vector<Cliff> cliffs;
};
inline void parse(Cliffs& s, const Json& j) {
  forEach(j, "cliffs", [&](const Json& e) { Cliffs::Cliff c{e["name"].s, {}}; take(e, "ring", c.ring); s.cliffs.push_back(std::move(c)); });
}
}  // namespace geo::places
