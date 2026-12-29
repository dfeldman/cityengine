// places/flower_gardens.hpp — flower-gardens.json: gardens whose beds in the map take roses, dahlias, tulips or irises; extra lawns between them.
#pragma once
#include "places.hpp"

namespace geo::places {
struct FlowerGardens {
  static constexpr const char* KIND = "flower-gardens";
  struct Garden { std::string name, flower; std::vector<LatLon> ring; std::vector<std::vector<LatLon>> lawns; bool edgeLawns = false; };
  std::vector<Garden> gardens;
};
inline void parse(FlowerGardens& list, const Json& j) {
  forEach(j, "gardens", [&](const Json& e) {
    FlowerGardens::Garden g;
    take(e, "name", g.name); take(e, "flower", g.flower); take(e, "ring", g.ring); take(e, "edgeLawns", g.edgeLawns);
    forEach(e, "lawns", [&](const Json& l) { g.lawns.emplace_back(); take(l, "ring", g.lawns.back()); });
    list.gardens.push_back(std::move(g));
  });
}
}  // namespace geo::places
