// places/kiosks.hpp — kiosks.json: the city's own list of its kiosks, where OpenStreetMap has too few.
#pragma once
#include "places.hpp"

namespace geo::places {
struct Kiosks {
  static constexpr const char* KIND = "kiosks";
  struct Spot { double lat, lon, bearing; bool news, mapped; };   // bearing of its street, rad from north; news: it holds a newsstand; mapped: the tiles bring it
  std::vector<Spot> spots;
};
inline void parse(Kiosks& k, const Json& j) {
  forEach(j, "spots", [&](const Json& e) {
    const LatLon p = at(e);
    k.spots.push_back({p.lat, p.lon, e["bearing"].n, e["news"].b, e["mapped"].b});
  });
}
}  // namespace geo::places
