// landmarks/paris/defense-famous/works/memorials.ts — the helpers shared by the memorial builders (groundAtSpot, lifted, plinth,
// atGround) and the module colours. `// memorials.ts:N` tags. File-local names live in geo::memorials_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

#include "kit.hpp"
#include "models.hpp"

namespace geo {

namespace memorials_ts {
// memorials.ts:17-21
inline const Rgb STONE = hex("#b6b1a4");
inline const Rgb DARKSTONE = hex("#7d7a74");
inline const Rgb BRONZE = hex("#4a3a28");
inline const Rgb WHITE = hex("#e6e8e4");
inline const Rgb GLASSGREEN = hex("#8fb8a4");

// memorials.ts:23
inline double groundAtSpot(const Fit& fit, double x, double z) {
  if (!fit.groundAt) return fit.grade.value_or(0);
  const double v = fit.groundAt(x, z);
  return std::isfinite(v) ? v : fit.grade.value_or(0);
}

// memorials.ts:30 run a drawing, then lift what it drew by dy (the ground under it)
template <class Draw>
inline void lifted(MeshBuilder& out, double dy, Draw draw) {
  const size_t from = out.positions.size();
  draw();
  for (size_t i = from; i < out.positions.size(); i += 3) out.positions[i + 1] += dy;
}

// memorials.ts:36 a body of revolution (profile of [height, radius])
inline void lathe(MeshBuilder& out, double cx, double cz, double y0, const std::vector<std::array<double, 2>>& prof, const Rgb& c, int sides = 12) {
  for (size_t i = 0; i + 1 < prof.size(); i++) {
    const double h0 = prof[i][0], r0 = prof[i][1], h1 = prof[i + 1][0], r1 = prof[i + 1][1];
    prism(out, cx, cz, y0 + h0, y0 + h1, std::max(0.01, r0), sides, c, FIXED, std::max(0.01, r1), i == 0 || i + 2 == prof.size());
  }
}

// memorials.ts:43 a two-step plinth (half-sizes, height): returns its top
inline double plinth(MeshBuilder& out, double hx, double hz, double h, const Rgb& c = STONE) {
  block(out, -hx, hx, -hz, hz, 0, h * 0.35, shade(c, 0.88));
  block(out, -hx * 0.82, hx * 0.82, -hz * 0.82, hz * 0.82, h * 0.35, h, c);
  return h;
}

// memorials.ts:49 atGround(d): the drawing lifted to the ground sampled at the spot (0, 0)
template <class Draw>
inline void atGround(MeshBuilder& out, const Fit& fit, Draw draw) {
  lifted(out, groundAtSpot(fit, 0, 0), [&]() { draw(); });
}

}  // namespace memorials_ts
}  // namespace geo
