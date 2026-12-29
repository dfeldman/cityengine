// paris_far_notre_dame.hpp — Notre-Dame: the nave's long roof, the two west towers, the spire, as a far stand-in on the skyline.
// The near model is another builder (notreDameFull); this one is seen from kilometres away. Port of render/landmarks/paris/notre-dame.ts:6.
#pragma once
#include "models.hpp"

namespace geo {
namespace far_notre_dame {

inline void notreDame(MeshBuilder& out) {
  const Rgb stone{0.8, 0.76, 0.68};
  const Rgb lead{0.35, 0.38, 0.42};
  box(out, 20, 17, 0, 60, 17, 20, stone, FIXED);
  box(out, 20, 38, 0, 58, 4, 9, lead, FIXED);
  for (const double z : {-11.0, 11.0}) box(out, -40, 34, z, 8, 34, 7, stone, FIXED);  // the west towers
  prism(out, 26, 0, 42, 96, 3, 8, lead, FIXED, 0.2);                                  // the spire
}

}  // namespace far_notre_dame
}  // namespace geo
