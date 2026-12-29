// places/known_trees.hpp — known-trees.json: trees whose form somebody saw and the map does not tell (geo/veg/trees.hpp).
#pragma once
#include "places.hpp"

namespace geo::places {
struct KnownTrees {
  static constexpr const char* KIND = "known-trees";
  struct Tree { std::string form; LatLon at; };
  std::vector<Tree> trees;
};
inline void parse(KnownTrees& s, const Json& j) {
  forEach(j, "trees", [&](const Json& e) { s.trees.push_back({e["form"].s, at(e)}); });
}
}  // namespace geo::places
