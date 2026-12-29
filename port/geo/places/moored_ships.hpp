// places/moored_ships.hpp — moored-ships.json: single ships that lie in a harbour for good (geo/boat_fleet3.hpp builds them).
#pragma once
#include "places.hpp"

namespace geo::places {
struct MooredShips {
  static constexpr const char* KIND = "moored-ships";
  struct Ship { std::string model, stands; LatLon at; double bearing = 0; };   // stands: the landmark of that name is then not built; bearing: of the bow, degrees
  std::vector<Ship> ships;
  std::vector<LatLon> narrowHomes;   // north-west of here a narrow outline too is a houseboat
};
inline void parse(MooredShips& s, const Json& j) {
  forEach(j, "ships", [&](const Json& e) { s.ships.push_back({e["model"].s, e["stands"].s, at(e), e["bearing"].n}); });
  forEach(j, "narrowHomes", [&](const Json& e) { s.narrowHomes.push_back(at(e)); });
}
}  // namespace geo::places
