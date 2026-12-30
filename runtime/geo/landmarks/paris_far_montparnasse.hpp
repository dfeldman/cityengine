// paris_far_montparnasse.hpp — the Tour Montparnasse, one dark slab, as a far stand-in on the skyline.
// The near model is another builder (montparnasseFull); this one is seen from kilometres away. Port of render/landmarks/paris/montparnasse.ts:7.
#pragma once
#include "models.hpp"

namespace geo {
namespace far_montparnasse {

inline void montparnasse(MeshBuilder& out) {
  const Rgb dark{0.16, 0.17, 0.19};
  box(out, 0, 105, 0, 25, 105, 16, dark, FIXED);
  box(out, 0, 211, 0, 22, 1.5, 13, Rgb{0.3, 0.3, 0.32}, FIXED);
}

}  // namespace far_montparnasse
}  // namespace geo
