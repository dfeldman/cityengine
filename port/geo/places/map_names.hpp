// places/map_names.hpp — map-names.json: quarters, parks and waters the big map names, and parks' outlines it shows until the tiles are in.
#pragma once
#include "places.hpp"

namespace geo::places {
struct MapNames {
  static constexpr const char* KIND = "map-names";
  struct Name { std::string name, kind; LatLon at; int rank = 0; };   // kind: "district", "park", "water"
  std::vector<Name> names;
  std::vector<std::vector<LatLon>> parks;
};
inline void parse(MapNames& s, const Json& j) {
  forEach(j, "names", [&](const Json& e) { s.names.push_back({e["name"].s, e["kind"].s, at(e), (int)e["rank"].n}); });
  forEach(j, "parks", [&](const Json& e) { s.parks.push_back(ring(e, "ring")); });
}
}  // namespace geo::places
