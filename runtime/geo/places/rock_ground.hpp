// places/rock_ground.hpp — rock-ground.json: where the ground is of red chert or green serpentine, for the colour of loose stones (geo/props.hpp stones).
#pragma once
#include "box.hpp"

namespace geo::places {
struct RockGround {
  static constexpr const char* KIND = "rock-ground";
  std::vector<Box> chert, serpentine;   // where both: chert
};
inline void parse(RockGround& s, const Json& j) {
  forEach(j, "chert", [&](const Json& e) { s.chert.push_back(box(e)); });
  forEach(j, "serpentine", [&](const Json& e) { s.serpentine.push_back(box(e)); });
}
}  // namespace geo::places
