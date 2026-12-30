// paris_far_sacre_coeur.hpp — the Sacré-Cœur: a white block, the great dome, four small ones, the campanile, as a far stand-in on the skyline.
// The near model is another builder (sacreCoeurFull); this one is seen from kilometres away. Port of render/landmarks/paris/sacre-coeur.ts:6.
#pragma once
#include "models.hpp"

namespace geo {
namespace far_sacre_coeur {

inline void sacreCoeur(MeshBuilder& out) {
  const Rgb white{0.94, 0.93, 0.9};
  box(out, 0, 20, 0, 40, 20, 26, white, FIXED);
  prism(out, 0, -6, 40, 58, 12, 16, white);
  prism(out, 0, -6, 58, 80, 13, 16, white, FIXED, 3);
  prism(out, 0, -6, 80, 86, 2, 8, white, FIXED, 0.5);
  const double corners[4][2] = {{-26, 12}, {26, 12}, {-26, -20}, {26, -20}};
  for (const auto& c : corners) {
    prism(out, c[0], c[1], 40, 50, 4, 12, white);
    prism(out, c[0], c[1], 50, 58, 4.5, 12, white, FIXED, 0.8);
  }
  box(out, 0, 50, -34, 6, 50, 6, white, FIXED);  // the campanile
  prism(out, 0, -34, 100, 112, 5, 8, white, FIXED, 0.5);
}

}  // namespace far_sacre_coeur
}  // namespace geo
