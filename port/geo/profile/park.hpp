// profile/park.hpp — how open country is drawn (park-area.ts): no pavements, narrow roads, little furniture.
#pragma once
#include "read.hpp"

namespace geo {

struct ParkStyle {
  double minPieceM2 = 10000, maxRoadWidth = 6.5, maxTrailWidth = 3;
  bool pavements = false;
  std::set<std::string> keepFurniture{"lamp", "fountain", "stop"};
};

namespace profile {

inline void parse(ParkStyle& p, const Json& j) {
  const Json& o = j["park"];
  take(o, "minPieceM2", p.minPieceM2); take(o, "maxRoadWidth", p.maxRoadWidth); take(o, "maxTrailWidth", p.maxTrailWidth);
  take(o, "pavements", p.pavements); take(o, "keepFurniture", p.keepFurniture);
}

}  // namespace profile
}  // namespace geo
