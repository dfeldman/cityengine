// places/calm_beaches.hpp — calm-beaches.json: small beaches without surf that people go to (geo/beach_life.hpp), as boxes.
#pragma once
#include "places.hpp"

namespace geo::places {
struct CalmBeaches {
  static constexpr const char* KIND = "calm-beaches";
  struct Beach { std::string name; double south = 0, west = 0, north = 0, east = 0; };
  std::vector<Beach> beaches;
};
inline void parse(CalmBeaches& c, const Json& j) {
  forEach(j, "beaches", [&](const Json& e) { c.beaches.push_back({e["name"].s, e["south"].n, e["west"].n, e["north"].n, e["east"].n}); });
}
}  // namespace geo::places
