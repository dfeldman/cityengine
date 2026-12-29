// places/markets.hpp — markets.json: street markets the map lacks (geo/street_extras.hpp).
#pragma once
#include <optional>
#include "places.hpp"

namespace geo::places {
struct Markets {
  static constexpr const char* KIND = "markets";
  struct Market {
    std::string name;
    LatLon at;
    std::optional<double> bearing;         // radians (degrees in the file); none: along the street
    double stalls = 0;
  };
  std::vector<Market> markets;
};
inline void parse(Markets& s, const Json& j) {
  forEach(j, "markets", [&](const Json& e) {
    Markets::Market m{e["name"].s, at(e), {}, e["stalls"].n};
    if (const Json* b = e.find("bearing")) m.bearing = b->n * 3.14159265358979323846 / 180;
    s.markets.push_back(std::move(m));
  });
}
}  // namespace geo::places
