// landmarks/paris/defense-famous/works/memorials.ts — jauresPuteaux (plinth and lathe figure). `// memorials.ts:N` tags.
#pragma once
#include "paris_memorials_common.hpp"

namespace geo {

namespace memorial_jaures_ts {
// memorials.ts:144
constexpr double JP_H = 1.6, JP_FIG = 1.9;
// memorials.ts:14 STAND_IN.jauresPuteaux
constexpr bool STAND_IN_jauresPuteaux = true;
}  // namespace memorial_jaures_ts

// memorials.ts:145-149 OSM n13022876349: Jaures on a stone pedestal; sizes GUESSED. Figure is a stand-in.
inline void jauresPuteaux(MeshBuilder& out, const Fit& fit) {
  using namespace memorial_jaures_ts;
  using namespace memorials_ts;
  atGround(out, fit, [&]() {
    // memorials.ts:147
    const double y = plinth(out, 0.7, 0.7, JP_H);
    // memorials.ts:148
    if (!STAND_IN_jauresPuteaux) return;
    // memorials.ts:149
    lathe(out, 0, 0, y, {{0, 0.28}, {0.5 * JP_FIG, 0.3}, {0.82 * JP_FIG, 0.28}, {0.9 * JP_FIG, 0.12}, {JP_FIG, 0.1}}, DARKSTONE, 10);
  });
}

}  // namespace geo
