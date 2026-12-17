// lmT3 shared helper: batch2/tag.ts `block` (kit block with a surface tag), under geo::lmt3 so it cannot collide with the per-file copies.
#pragma once
#include "kit.hpp"
#include "models.hpp"

namespace geo {
namespace lmt3 {
// tag.ts:5
inline void tblock(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tag = 0) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}
}  // namespace lmt3
}  // namespace geo
