// places/entertainers.hpp — entertainers.json: where street entertainers stand, and which acts are seen there.
#pragma once
#include "places.hpp"

namespace geo::places {
struct Entertainers {
  static constexpr const char* KIND = "entertainers";
  struct Hotspot { std::string name; LatLon at; std::vector<std::string> acts; double radius = 0; std::string way; };   // m, 0: the usual; way: only on this street
  std::vector<Hotspot> hotspots;
};
inline void parse(Entertainers& list, const Json& j) {
  forEach(j, "hotspots", [&](const Json& e) {
    Entertainers::Hotspot h{e["name"].s, at(e)};
    take(e, "acts", h.acts); take(e, "radius", h.radius); take(e, "way", h.way);
    list.hotspots.push_back(std::move(h));
  });
}
}  // namespace geo::places
