// places/hill_houses.hpp — hill-houses.json: where houses are built by the slope they stand on (geo/marin_houses.hpp, marin_trees.hpp).
#pragma once
#include "places.hpp"

namespace geo::places {
struct HillHouses {
  static constexpr const char* KIND = "hill-houses";
  std::vector<LatLon> corners;                 // north-west of one of these
  std::vector<std::vector<LatLon>> shopStreets, openViews;   // lines; two corners each: no tree is added there
  bool holds(const LatLon& p) const {
    for (const LatLon& c : corners) if (p.lat > c.lat && p.lon < c.lon) return true;
    return false;
  }
  bool openView(const LatLon& p) const {
    for (const auto& b : openViews) if (p.lat > b[0].lat && p.lat < b[1].lat && p.lon > b[0].lon && p.lon < b[1].lon) return true;
    return false;
  }
};
inline void parse(HillHouses& s, const Json& j) {
  forEach(j, "corner", [&](const Json& e) { s.corners.push_back(at(e)); });
  forEach(j, "shopStreet", [&](const Json& e) { s.shopStreets.push_back(ring(e, "line")); });
  forEach(j, "openView", [&](const Json& e) { if (auto r = ring(e, "ring"); r.size() == 2) s.openViews.push_back(std::move(r)); });
}
}  // namespace geo::places
