// places/rowing_lakes.hpp — rowing-lakes.json: lakes with boats for hire (godot/src/boats_port.cpp).
#pragma once
#include "places.hpp"

namespace geo::places {
struct RowingLakes {
  static constexpr const char* KIND = "rowing-lakes";
  struct Lake { std::string name; LatLon at; double radius = 0; int boats = 0; };
  std::vector<Lake> lakes;
};
inline void parse(RowingLakes& s, const Json& j) {
  forEach(j, "lakes", [&](const Json& e) { s.lakes.push_back({e["name"].s, at(e), e["radius"].n, (int)e["boats"].n}); });
}
}  // namespace geo::places
