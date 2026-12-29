// paris_far_pantheon.hpp — the Panthéon: a block, the drum and its dome, as a far stand-in on the skyline.
// The near model is another builder (pantheonFull); this one is seen from kilometres away. Port of render/landmarks/paris/pantheon.ts:6.
#pragma once
#include "models.hpp"

namespace geo {
namespace far_pantheon {

inline void pantheon(MeshBuilder& out) {
  const Rgb stone{0.86, 0.83, 0.76};
  box(out, 0, 14, 0, 55, 14, 42, stone, FIXED);
  prism(out, 0, 0, 28, 50, 16, 24, stone);
  prism(out, 0, 0, 50, 54, 17, 24, stone);
  prism(out, 0, 0, 54, 76, 15, 24, Rgb{0.55, 0.6, 0.62}, FIXED, 3);
  prism(out, 0, 0, 76, 83, 2.5, 8, stone, FIXED, 0.5);
}

}  // namespace far_pantheon
}  // namespace geo
