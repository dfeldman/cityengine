// places/square_benches.hpp — the benches of paved squares: the kind and pattern each square has, and the ones that were mapped (tools/square-benches.py).
#pragma once
#include "places.hpp"

namespace geo::places {
struct SquareBenches {
  static constexpr const char* KIND = "square-benches";
  Json lists;   // {squares: [{at, type, pattern}], benches: [[lat, lon, type, facing]]} (geo/square_benches.hpp)
};
inline void parse(SquareBenches& s, const Json& j) { s.lists = j; }
}  // namespace geo::places
