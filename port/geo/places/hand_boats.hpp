// places/hand_boats.hpp — boats moored where no map has them, drawn by hand off aerial photographs (tools/boat-trace.ts).
#pragma once
#include "places.hpp"

namespace geo::places {
struct HandBoats {
  static constexpr const char* KIND = "hand-boats";
  Json sheets;   // one a photograph: its boats {a, b: bow and stern, w: metres wide, kind}
};
inline void parse(HandBoats& s, const Json& j) { s.sheets = j; }
}  // namespace geo::places
