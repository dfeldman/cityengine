// landmarks/paris/defense-famous/works/memorials.ts — oiseauJaz (two stand-in birds on posts, one entry at their middle). `// memorials.ts:N` tags.
#pragma once
#include "paris_memorials_common.hpp"

namespace geo {

namespace memorial_jaz_ts {
// memorials.ts:14 STAND_IN.jaz
constexpr bool STAND_IN_jaz = true;
// memorials.ts:180 the two OSM nodes (17 m east, 12 m north apart) about the entry's centre
constexpr double JAZ_NODES[2][2] = {{-8.5, -6}, {8.5, 6}};
}  // namespace memorial_jaz_ts

// memorials.ts:182-190 OSM n12946032150 and n12946032151 (installation): a bird on a post at each node; form GUESSED
inline void oiseauJaz(MeshBuilder& out, const Fit& fit) {
  using namespace memorial_jaz_ts;
  using namespace memorials_ts;
  atGround(out, fit, [&]() {
    // memorials.ts:183
    if (!STAND_IN_jaz) return;
    // memorials.ts:184-187
    for (const auto& n : JAZ_NODES) {
      prism(out, n[0], n[1], 0, 1.4, 0.06, 6, DARKSTONE);
      lathe(out, n[0], n[1], 1.4, {{0, 0.22}, {0.2, 0.2}, {0.4, 0.1}, {0.5, 0.01}}, hex("#d9a521"), 8);
    }
  });
}

}  // namespace geo
