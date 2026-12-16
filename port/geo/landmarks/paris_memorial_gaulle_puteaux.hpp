// landmarks/paris/defense-famous/works/memorials.ts — gaullePuteaux (wall, cross, relief bust). `// memorials.ts:N` tags.
#pragma once
#include "paris_memorials_common.hpp"

namespace geo {

namespace memorial_gaulle_puteaux_ts {
// memorials.ts:105
constexpr double GP_W = 6, GP_D = 0.7, GP_H = 4;
// memorials.ts:106
constexpr double GP_CROSS_H = 8, GP_CROSS_W = 0.3;
// memorials.ts:14 STAND_IN.gaullePuteaux
constexpr bool STAND_IN_gaullePuteaux = true;
}  // namespace memorial_gaulle_puteaux_ts

// memorials.ts:107-116 OSM n2155909509. Pale stone wall, bronze relief bust, 8 m Cross of Lorraine. Faces south (a guess).
inline void gaullePuteaux(MeshBuilder& out, const Fit& fit) {
  using namespace memorial_gaulle_puteaux_ts;
  using namespace memorials_ts;
  atGround(out, fit, [&]() {
    // memorials.ts:108
    const double w = GP_W, d = GP_D, h = GP_H, hw = w / 2, hd = d / 2;
    // memorials.ts:109-111 two steps and the wall
    block(out, -hw - 0.6, hw + 0.6, -hd - 1.6, hd, 0, 0.15, shade(STONE, 0.85));
    block(out, -hw - 0.3, hw + 0.3, -hd - 0.8, hd, 0.15, 0.3, shade(STONE, 0.9));
    block(out, -hw, hw, -hd, hd, 0.3, h, shade(STONE, 1.06));
    // memorials.ts:112 the engraved text panel
    block(out, -hw * 0.2, hw * 0.62, -hd - 0.02, -hd, 1.2, h - 0.8, DARKSTONE);
    // memorials.ts:113-115 the cross and its two arms
    const double c = GP_CROSS_W / 2, y0 = h - 0.2;
    block(out, -c, c, -c, c, y0, GP_CROSS_H, DARKSTONE);
    const double arms[2][2] = {{GP_CROSS_H - 1.0, 0.7}, {GP_CROSS_H - 2.3, 1.15}};
    for (const auto& arm : arms) block(out, -arm[1], arm[1], -c, c, arm[0], arm[0] + 0.22, DARKSTONE);
    // memorials.ts:116 the relief bust, behind the STAND_IN gate
    if (!STAND_IN_gaullePuteaux) return;
    block(out, -hw * 0.8, -hw * 0.45, -hd - 0.14, -hd, 0.8, 2.3, BRONZE);
  });
}

}  // namespace geo
