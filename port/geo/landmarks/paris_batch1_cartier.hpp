// landmarks/paris/batch1/cartier.ts — the Fondation Cartier's glass and steel, line-by-line. `// batch1/cartier.ts:N` tags on every block.
// File-local names live in geo::batch1_cartier_ts.
#pragma once
#include <algorithm>
#include <array>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"

namespace geo {

namespace batch1_cartier_ts {  // cartier.ts file-local names
// cartier.ts:7
inline const Rgb STEEL = hex("#b6bbbd");
inline const Rgb STEEL_DK = hex("#6b7174");
inline const Rgb GL = hex("#b4ccd6");
inline const Rgb GL_PALE = hex("#d3e2e7");
inline const Rgb INNER = hex("#2a3237");
// cartier.ts:8
inline const std::array<V2, 4> CUV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
}  // namespace batch1_cartier_ts

namespace batch1_cartier {
using namespace batch1_cartier_ts;

// cartier.ts:10 — fondationCartier: eight floors of clear glass and thin steel, the sheets running past the walls
inline void fondationCartier(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), HX = 18.5, HZ = 11, T = y + 30;
  const double glass = surfaceTag("glass");
  // (a sheet of glass has two faces)
  auto pane = [&](double x0, double x1, double z, double y0, double y1, double s, const Rgb& c) {
    out.quad({{{x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}}}, {0, 0, s}, CUV, c, glass);
    out.quad({{{x1, y0, z}, {x0, y0, z}, {x0, y1, z}, {x1, y1, z}}}, {0, 0, -s}, CUV, c, glass);
  };
  auto end = [&](double x, double z0, double z1, double y0, double y1, double s, const Rgb& c) {
    out.quad({{{x, y0, z0}, {x, y0, z1}, {x, y1, z1}, {x, y1, z0}}}, {s, 0, 0}, CUV, c, glass);
  };
  // the floors, dark behind the glass, set back a metre: the slabs read as lines in it
  block(out, -HX + 1, HX - 1, -HZ + 1.2, HZ - 1.2, y, T - 1, INNER);
  const double FLOOR = 3.65;
  for (int k = 1; k <= 8; k++) block(out, -HX + 0.6, HX - 0.6, -HZ + 0.6, HZ - 0.6, y + k * FLOOR - 0.18, y + k * FLOOR + 0.04, shade(STEEL, 0.95));
  block(out, -HX + 0.6, HX - 0.6, -HZ + 0.6, HZ - 0.6, T - 0.2, T, hex("#9c9c96"));
  // the two long glass walls and their mullions, running on past the ends (X) and up past the roof
  const double X = 26, Y2 = T + 3.2;
  for (const auto& zs : std::array<std::array<double, 2>, 2>{{{-HZ, -1}, {HZ, 1}}}) {
    const double z = zs[0], s = zs[1];
    pane(-HX, HX, z, y, T + 0.2, s, GL);
    pane(-X, -HX, z, y, Y2, s, GL_PALE);
    pane(HX, X, z, y, Y2, s, GL_PALE);
    pane(-HX, HX, z, T + 0.2, Y2, s, GL_PALE);
    const int nb = 18;
    for (int i = 0; i <= nb; i++) {
      const double x = -X + ((double)i * 2 * X) / nb;
      block(out, x - 0.06, x + 0.06, z - 0.06, z + 0.06, y, Y2, STEEL);
    }
    for (int k = 0; k <= 8; k++) block(out, -X, X, z - 0.05, z + 0.05, y + k * FLOOR - 0.04, y + k * FLOOR + 0.04, STEEL);
    block(out, -X, X, z - 0.08, z + 0.08, Y2 - 0.08, Y2 + 0.08, STEEL);
    // the sliding lower storey is open to the boulevard in summer: darker, deeper
    if (s < 0) pane(-HX + 2, HX - 2, z - 0.03, y, y + 3.4, s, shade(GL, 0.65));
  }
  // the ends: only the steel that holds the sheets, and a glass end set at the walls
  for (double s : {-1.0, 1.0}) {
    end(s * HX, -HZ, HZ, y, T + 0.2, s, GL);
    for (double yy : {y + 3.65, y + 14.6, y + 25.5, Y2 - 0.1}) {
      for (double z : {-HZ, HZ}) block(out, std::min(s * HX, s * X), std::max(s * HX, s * X), z - 0.1, z + 0.1, yy - 0.1, yy + 0.1, STEEL_DK);
      block(out, s * X - 0.1, s * X + 0.1, -HZ, HZ, yy - 0.08, yy + 0.08, STEEL_DK);
    }
    for (double z : {-HZ, HZ}) block(out, s * X - 0.14, s * X + 0.14, z - 0.14, z + 0.14, y, Y2, STEEL_DK);
  }
  // what's on the roof: the plant's boxes, the stair, set back
  block(out, -8, 6, -5, 3, T, T + 2.6, hex("#8d8f8c"));
  block(out, 9, 13.5, -3, 3, T, T + 3.6, hex("#7f8486"));
  // the free-standing screen along the boulevard, cut for the entrance: 8 m of glass in a thin frame
  const double Z = -HZ - 18, H = y + 8;
  for (const auto& ab : std::array<std::array<double, 2>, 2>{{{-26, -4}, {3.5, 26}}}) {
    const double a = ab[0], b = ab[1];
    pane(a, b, Z, y + 0.4, H, -1, GL_PALE);
    const int n = (int)jsRound((b - a) / 3.7);
    for (int i = 0; i <= n; i++) {
      const double x = a + ((double)i * (b - a)) / n;
      block(out, x - 0.05, x + 0.05, Z - 0.05, Z + 0.05, y, H + 0.1, STEEL);
      if (i % 2 == 0) block(out, x - 0.05, x + 0.05, Z, Z + 1, y, y + 8, STEEL_DK);
    }
    block(out, a, b, Z - 0.06, Z + 0.06, H - 0.04, H + 0.08, STEEL);
    block(out, a, b, Z - 0.1, Z + 0.1, y, y + 0.4, STEEL_DK);
  }
}

}  // namespace batch1_cartier
}  // namespace geo
