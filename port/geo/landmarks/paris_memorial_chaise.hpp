// landmarks/paris/defense-famous/works/memorials.ts — chaiseRouge (blocks). `// memorials.ts:N` tags.
#pragma once
#include "paris_memorials_common.hpp"

namespace geo {

namespace memorial_chaise_ts {
// memorials.ts:93-94
constexpr double CHAISE_SEAT = 1.6, CHAISE_BACK = 3.2, CHAISE_W = 1.4, CHAISE_LEG = 0.12;
// memorials.ts:95
inline const Rgb RED = hex("#c4252a");
}  // namespace memorial_chaise_ts

// memorials.ts:96 OSM n13115292324: a giant red chair. Size GUESSED (seat 1.6 m high, back 3.2 m).
inline void chaiseRouge(MeshBuilder& out, const Fit& fit) {
  using namespace memorial_chaise_ts;
  memorials_ts::atGround(out, fit, [&]() {
    // memorials.ts:98
    const double h = CHAISE_W / 2, d = h * 0.9;
    // memorials.ts:99 the four legs
    for (double sx : {-1.0, 1.0})
      for (double sz : {-1.0, 1.0})
        block(out, sx * (h - CHAISE_LEG) - CHAISE_LEG, sx * (h - CHAISE_LEG) + CHAISE_LEG, sz * (d - CHAISE_LEG) - CHAISE_LEG,
              sz * (d - CHAISE_LEG) + CHAISE_LEG, 0, CHAISE_SEAT, RED);
    // memorials.ts:100 seat
    block(out, -h, h, -d, d, CHAISE_SEAT, CHAISE_SEAT + 0.12, RED);
    // memorials.ts:101 back
    block(out, -h, h, d - 0.1, d, CHAISE_SEAT + 0.12, CHAISE_BACK, RED);
  });
}

}  // namespace geo
