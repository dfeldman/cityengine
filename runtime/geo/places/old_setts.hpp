// places/old_setts.hpp — old-setts.json: quarters whose streets have the old, bigger setts (geo/setts.hpp).
#pragma once
#include "places.hpp"

namespace geo::places {
struct OldSetts {
  static constexpr const char* KIND = "old-setts";
  struct Oval { LatLon at; double wide = 0, deep = 0; };   // half axes in m, east and north
  std::vector<Oval> ovals;
  double westOf = -1e9;                                    // and everything west of this longitude
};
inline void parse(OldSetts& s, const Json& j) {
  s.westOf = j["westOf"].num(-1e9);
  forEach(j, "ovals", [&](const Json& e) { s.ovals.push_back({at(e), e["wide"].n, e["deep"].n}); });
}
}  // namespace geo::places
