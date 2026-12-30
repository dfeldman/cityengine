// places/park_grounds.hpp — park-grounds.json: parks whose paths the map does not mark as such; their footbridges are of timber and stone.
#pragma once
#include "box.hpp"

namespace geo::places {
struct ParkGrounds {
  static constexpr const char* KIND = "park-grounds";
  std::vector<Box> boxes;
};
inline void parse(ParkGrounds& s, const Json& j) {
  forEach(j, "boxes", [&](const Json& e) { s.boxes.push_back(box(e)); });
}
}  // namespace geo::places
