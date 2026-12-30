// landmarks/paris/defense-famous/works/memorials.ts — gaulleCourbevoie (stele). `// memorials.ts:N` tags.
#pragma once
#include "paris_memorials_common.hpp"

namespace geo {

namespace memorial_gaulle_courbevoie_ts {
// memorials.ts:135
constexpr double GC_H = 2.2;
}  // namespace memorial_gaulle_courbevoie_ts

// memorials.ts:136-141 OSM n1491925145: a stone stele with a cut-in inscription band; size GUESSED.
inline void gaulleCourbevoie(MeshBuilder& out, const Fit& fit) {
  using namespace memorial_gaulle_courbevoie_ts;
  using namespace memorials_ts;
  atGround(out, fit, [&]() {
    // memorials.ts:138
    block(out, -0.8, 0.8, -0.5, 0.5, 0, 0.2, shade(STONE, 0.85));
    // memorials.ts:139
    block(out, -0.55, 0.55, -0.15, 0.15, 0.2, GC_H, STONE);
    // memorials.ts:140 the inscription band
    block(out, -0.4, 0.4, 0.15, 0.17, 1.2, 1.7, DARKSTONE);
  });
}

}  // namespace geo
