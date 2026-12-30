// landmarks/sf/golden-gate.ts — PARTIAL: the shared `beam` (:60) that transamerica.ts and sutro-tower.ts import.
// (It is a different function from kit.ts's beam: a w x h strut with optional end caps.) Named gg::beam here.
#pragma once
#include "kit.hpp"

namespace geo {
namespace gg {
// golden-gate.ts:60
inline void beam(MeshBuilder& out, const V3& a, const V3& b, double w, double h, const Rgb& c, bool caps = true) {
  strut(out, a, b, w, h, c, FIXED, caps);
}
}  // namespace gg
}  // namespace geo
