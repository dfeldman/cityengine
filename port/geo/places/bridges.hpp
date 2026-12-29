// places/bridges.hpp — bridges.json: how the city's known bridges are built, by name, and how its other bridges over water are
// ("stone" or "steel"). A style stays JSON here: geo/bridge_structures.hpp, which owns the fields, reads it (styleFromJson).
#pragma once
#include "places.hpp"

namespace geo::places {
struct Bridges {
  static constexpr const char* KIND = "bridges";
  struct Named { std::string name; Json style; };
  std::string overWater = "steel";
  std::vector<Named> bridges;
};
inline void parse(Bridges& b, const Json& j) {
  take(j, "overWater", b.overWater);
  forEach(j, "bridges", [&](const Json& e) { b.bridges.push_back({e["name"].s, e}); });
}
}  // namespace geo::places
