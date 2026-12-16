// landmarks/paris/monuments/churches.ts — the churches' palette and the capped turret. Only `pal` :15 is ported here (the church builders
// themselves are not); cappedTurret is gothic.ts:495 (it needs common.ts domeOf/quarter, which gothic.hpp does not include).
// Line-by-line; `// churches.ts:N` / `// gothic.ts:N`. Names live in geo::monuments.
#pragma once
#include "gothic.hpp"
#include "paris_monuments_common.hpp"

namespace geo {
namespace monuments {

// churches.ts:15
inline palaces::Pal pal(const std::string& stone, const std::string& slate = "#4b5357") {
  const Rgb s = hex(stone);
  return {s, shade(s, 1.05), shade(s, 0.82), {0.2, 0.21, 0.24}, hex(slate), {0.33, 0.36, 0.37}, {0.8, 0.65, 0.3}, {0.15, 0.15, 0.15}, {0.3, 0.33, 0.29}};
}

// gothic.ts:495 A ROUND TURRET on a point with a little domed cap and a finial: a drum, a course at its head, the dome, the ball.
inline void cappedTurret(MeshBuilder& out, double x, double z, double y0, double y1, double r, const Rgb& stone, const Rgb& cap, int sides = 8) {
  prism(out, x, z, y0 - r * 1.1, y0, r * 0.45, sides, stone, FIXED, r, false);
  prism(out, x, z, y0, y1, r, sides, stone, FIXED, r, false);
  prism(out, x, z, y0 + (y1 - y0) * 0.5, y0 + (y1 - y0) * 0.5 + 0.25, r + 0.1, sides, shade(stone, 1.05), FIXED, r + 0.1, false);
  prism(out, x, z, y1, y1 + 0.35, r + 0.16, sides, shade(stone, 1.05), FIXED, r + 0.16, false);
  DomeOpts dopt;
  dopt.sides = sides;
  dopt.steps = 3;
  domeOf(out, x, z, y1 + 0.35, r + 0.02, r * 1.5, cap, quarter, dopt);
  prism(out, x, z, y1 + 0.35 + r * 1.45, y1 + 0.35 + r * 1.45 + 1.0, r * 0.14, 4, shade(cap, 0.9), FIXED, 0.02, false);
}

}  // namespace monuments
}  // namespace geo
