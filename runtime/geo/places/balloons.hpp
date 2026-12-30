// places/balloons.hpp — balloons.json: tethered balloons that rise and come down again (geo/balloons.hpp).
#pragma once
#include "../balloons.hpp"
#include "places.hpp"

namespace geo::places {
struct Balloons {
  static constexpr const char* KIND = "balloons";
  std::vector<balloons::Spec> balloons;
};
inline void parse(Balloons& s, const Json& j) {
  forEach(j, "balloons", [&](const Json& e) {
    const LatLon p = at(e);
    s.balloons.push_back({e["id"].s, e["name"].s, p.lat, p.lon, e["moored"].n, e["top"].n, e["dwell"].n, e["climb"].n, e["hover"].n,
                          e["descend"].n, e["phase"].n, e["look"].s == "fire bowl", e["home"].s});
  });
}
}  // namespace geo::places
