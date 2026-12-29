// places/ferris_wheels.hpp — ferris-wheels.json: the big wheels (geo/ferris.hpp).
#pragma once
#include "../ferris.hpp"
#include "places.hpp"

namespace geo::places {
struct FerrisWheels {
  static constexpr const char* KIND = "ferris-wheels";
  std::vector<ferris::WheelSpec> wheels;
};
inline void parse(FerrisWheels& s, const Json& j) {
  forEach(j, "wheels", [&](const Json& e) {
    const LatLon p = at(e);
    s.wheels.push_back({e["id"].s, e["name"].s, p.lat, p.lon, e["heading"].n / 180 * M_PI, e["hub"].n, e["rim"].n, (int)e["count"].n,
                        e["turn"].n, e["cabins"].s == "traditional", e["legs"].b});
  });
}
}  // namespace geo::places
