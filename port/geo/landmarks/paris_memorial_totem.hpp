// landmarks/paris/defense-famous/works/memorials.ts — totemCastelbajac (block). `// memorials.ts:N` tags.
#pragma once
#include "paris_memorials_common.hpp"

namespace geo {

namespace memorial_totem_ts {
// memorials.ts:83
constexpr double TOTEM_H = 4.5;
// memorials.ts:84
inline const std::array<Rgb, 4> TOTEM_SEG = {hex("#c0392b"), hex("#e8b830"), hex("#2f6fb3"), hex("#4a3a28")};
// memorials.ts:86 STAND_IN.totem
constexpr bool STAND_IN_totem = true;
}  // namespace memorial_totem_ts

// memorials.ts:85 OSM n2958486146: bronze "Giga la vie". Stack of four coloured blocks, GUESSED.
inline void totemCastelbajac(MeshBuilder& out, const Fit& fit) {
  using namespace memorial_totem_ts;
  memorials_ts::atGround(out, fit, [&]() {
    // memorials.ts:87
    const double y = memorials_ts::plinth(out, 0.8, 0.8, 0.3);
    // memorials.ts:88
    if (!STAND_IN_totem) return;
    // memorials.ts:89-90
    const double seg = TOTEM_H / TOTEM_SEG.size(), w = 0.55;
    for (size_t i = 0; i < TOTEM_SEG.size(); i++) {
      const double fi = static_cast<double>(i);
      block(out, -w + fi * 0.03, w + fi * 0.03, -w, w, y + fi * seg, y + (fi + 1) * seg - 0.04, TOTEM_SEG[i]);
    }
  });
}

}  // namespace geo
