// places/bridge_walks.hpp — bridge-walks.json: long bridges whose walks lie beside a deck that is a model (geo/game/free_glue.hpp attachDeck).
#pragma once
#include "places.hpp"

namespace geo::places {
struct BridgeWalks {
  static constexpr const char* KIND = "bridge-walks";
  struct Walk { LatLon at; double heading = 0, middle = 0, half = 0; };   // degrees; m from the bridge's axis to a walk's middle; half the length
  std::vector<Walk> walks;
};
inline void parse(BridgeWalks& s, const Json& j) {
  forEach(j, "walks", [&](const Json& e) { s.walks.push_back({at(e), e["heading"].n, e["middle"].n, e["half"].n}); });
}
}  // namespace geo::places
