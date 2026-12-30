// landmarks/paris/defense-famous/works/memorials.ts — martyrsResistance (plinth and lathe sculpture). `// memorials.ts:N` tags.
#pragma once
#include "paris_memorials_common.hpp"

namespace geo {

namespace memorial_martyrs_ts {
// memorials.ts:126
constexpr double MR_H = 1.2;
// memorials.ts:14 STAND_IN.martyrs
constexpr bool STAND_IN_martyrs = true;
}  // namespace memorial_martyrs_ts

// memorials.ts:127-133 OSM n2155909506: a sculpture on a low stone base; GUESSED, no photo found.
inline void martyrsResistance(MeshBuilder& out, const Fit& fit) {
  using namespace memorial_martyrs_ts;
  using namespace memorials_ts;
  atGround(out, fit, [&]() {
    // memorials.ts:129
    const double y = plinth(out, 1.2, 0.8, MR_H, DARKSTONE);
    // memorials.ts:130
    if (!STAND_IN_martyrs) return;
    // memorials.ts:131
    lathe(out, 0, 0, y, {{0, 0.6}, {0.8, 0.45}, {1.6, 0.35}, {2.0, 0.01}}, BRONZE, 8);
  });
}

}  // namespace geo
