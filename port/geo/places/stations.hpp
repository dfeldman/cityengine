// places/stations.hpp — stations.json: the metro stations and ferry piers one can travel between (geo/game/transit.hpp).
#pragma once
#include "places.hpp"

namespace geo::places {
struct Station {
  std::string name;
  bool ferry = false;
  double lat = 0, lon = 0;
  std::vector<std::string> to;   // the names of the stations it goes to; none: all of its kind
  bool island = false;
};
struct Stations {
  static constexpr const char* KIND = "stations";
  std::string metro = "Metro";   // what the city calls it
  std::vector<Station> stations;
};
inline void parse(Stations& s, const Json& j) {
  take(j, "metro", s.metro);
  forEach(j, "stations", [&](const Json& e) {
    Station t;
    const LatLon p = at(e);
    t.lat = p.lat; t.lon = p.lon;
    take(e, "name", t.name); take(e, "ferry", t.ferry); take(e, "to", t.to); take(e, "island", t.island);
    s.stations.push_back(std::move(t));
  });
}
}  // namespace geo::places
