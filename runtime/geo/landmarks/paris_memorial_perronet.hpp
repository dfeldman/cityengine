// landmarks/paris/defense-famous/works/memorials.ts — perronetStatue (Perronet's statue on a stone arch-and-pier base). `// memorials.ts:N` tags.
#pragma once
#include "paris_memorials_common.hpp"

namespace geo {

namespace memorial_perronet_ts {
// memorials.ts:14 STAND_IN.perronet
constexpr bool STAND_IN_perronet = true;
// memorials.ts:153
constexpr double PE_H = 1.9, PE_FIG = 1.8, PE_PIL_H = 2.3, PE_SPAN = 3.4;
}  // namespace memorial_perronet_ts

// memorials.ts:159-171 the base, two piers, a lintel and the figure (a stand-in until its Modly piece exists)
inline void perronetStatue(MeshBuilder& out, const Fit& fit) {
  using namespace memorial_perronet_ts;
  using namespace memorials_ts;
  atGround(out, fit, [&]() {
    // memorials.ts:160
    const double hs = PE_SPAN / 2;
    // memorials.ts:161
    block(out, -hs - 0.6, hs + 0.6, -1.0, 0.5, 0, 0.12, shade(STONE, 0.85));
    // memorials.ts:162
    for (const double sx : {-1.0, 1.0}) block(out, sx * hs - 0.25, sx * hs + 0.25, -0.25, 0.25, 0.12, PE_PIL_H, STONE);
    // memorials.ts:163
    block(out, -hs, hs, 0.1, 0.35, 0.12, 1.1, shade(STONE, 0.95));
    // memorials.ts:164
    block(out, -0.45, 0.45, -0.3, 0.3, 0.12, PE_H, STONE);
    // memorials.ts:165-166
    const double y = PE_H;
    if (!STAND_IN_perronet) return;
    // memorials.ts:167 stone (Neuilly bought it in 1981; not bronze)
    lathe(out, 0, 0, y, {{0, 0.3}, {0.5 * PE_FIG, 0.32}, {0.82 * PE_FIG, 0.28}, {0.9 * PE_FIG, 0.12}, {PE_FIG, 0.1}}, STONE, 10);
  });
}

}  // namespace geo
