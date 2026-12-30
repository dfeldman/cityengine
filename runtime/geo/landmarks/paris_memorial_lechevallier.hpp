// landmarks/paris/defense-famous/works/memorials.ts — lechevallierBust (small bronze bust on a plinth). `// memorials.ts:N` tags.
#pragma once
#include "paris_memorials_common.hpp"

namespace geo {

namespace memorial_lechevallier_ts {
// memorials.ts:171 (LE_H, the bust's pedestal height)
constexpr double LE_H = 1.3;
// memorials.ts:14 STAND_IN.lechevallier
constexpr bool STAND_IN_lechevallier = true;
}  // namespace memorial_lechevallier_ts

// memorials.ts:172-177 OSM n12163125514: a small bust on a low pedestal in a park; GUESSED.
inline void lechevallierBust(MeshBuilder& out, const Fit& fit) {
  using namespace memorial_lechevallier_ts;
  using namespace memorials_ts;
  atGround(out, fit, [&]() {
    // memorials.ts:175
    const double y = plinth(out, 0.4, 0.4, LE_H);
    // memorials.ts:176
    if (!STAND_IN_lechevallier) return;
    // memorials.ts:177
    lathe(out, 0, 0, y, {{0, 0.2}, {0.2, 0.23}, {0.42, 0.17}, {0.55, 0.1}, {0.62, 0.01}}, BRONZE, 10);
  });
}

}  // namespace geo
