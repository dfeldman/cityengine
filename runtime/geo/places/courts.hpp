// places/courts.hpp — courts.json: sports courts the bake does not carry: boules grounds, table tennis, skate parks, baseball.
#pragma once
#include "places.hpp"

namespace geo::places {
struct Courts {
  static constexpr const char* KIND = "courts";
  enum What { Boules = 0, TableTennis = 1, SkatePark = 2, Baseball = 3 };
  struct Court { double lat, lon; float len, wid, heading; int what; };   // m, rad; of a baseball field, wid is its base path
  std::vector<Court> courts;
};
inline void parse(Courts& c, const Json& j) {
  forEach(j, "courts", [&](const Json& e) {
    const std::string& w = e["what"].s;
    const int what = w == "boules" ? Courts::Boules : w == "table-tennis" ? Courts::TableTennis : w == "skatepark" ? Courts::SkatePark : Courts::Baseball;
    const LatLon p = at(e);
    c.courts.push_back({p.lat, p.lon, (float)e["size"][0].n, (float)e["size"][1].n, (float)e["heading"].n, what});
  });
}
}  // namespace geo::places
