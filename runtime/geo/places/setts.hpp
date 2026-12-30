// places/setts.hpp — setts.json: squares and courts laid in setts (geo/setts.hpp); made by tools/setts-data.py from OpenStreetMap.
#pragma once
#include "../package.hpp"
#include "places.hpp"
#include <algorithm>
#include <cmath>
namespace geo::places {
struct Setts {
  static constexpr const char* KIND = "setts";
  /** the ring in 1e-6 degrees: x the longitude, z the latitude; and its box */
  struct Square { int kind = 0; std::vector<XZ> ring; double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; };
  std::vector<Square> squares;
};
inline void parse(Setts& list, const Json& j) {
  forEach(j, "squares", [&](const Json& e) {
    Setts::Square s;
    s.kind = (int)e["kind"].n;
    for (const Json& p : e["ring"].a) {
      const double x = std::round(p[1].n * 1e6), z = std::round(p[0].n * 1e6);
      s.ring.push_back({x, z});
      s.x0 = std::min(s.x0, x); s.x1 = std::max(s.x1, x); s.z0 = std::min(s.z0, z); s.z1 = std::max(s.z1, z);
    }
    list.squares.push_back(std::move(s));
  });
}
}  // namespace geo::places
