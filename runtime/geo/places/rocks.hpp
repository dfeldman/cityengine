// places/rocks.hpp — rocks.json: hill tops of bare rock, and stretches of shore with a stone bank.
#pragma once
#include "places.hpp"

namespace geo::places {
struct Rocks {
  static constexpr const char* KIND = "rocks";
  struct Hill { double lat, lon, r; };   // m
  /** half: how far to either side the water's edge is looked for; line: the drawn water's edge against the sea there; high: up to which height over the sea (m) */
  struct Bank { double lat0, lon0, lat1, lon1, half, line = 0, high = 2.6; };
  std::vector<Hill> hills;
  std::vector<Bank> banks;
};
inline void parse(Rocks& list, const Json& j) {
  forEach(j, "hills", [&](const Json& e) { const LatLon p = at(e); list.hills.push_back({p.lat, p.lon, e["radius"].n}); });
  forEach(j, "banks", [&](const Json& e) {
    const Json& l = e["line"];
    Rocks::Bank b{l[0][0].n, l[0][1].n, l[1][0].n, l[1][1].n, e["half"].n};
    take(e, "shore", b.line); take(e, "high", b.high);
    list.banks.push_back(b);
  });
}
}  // namespace geo::places
