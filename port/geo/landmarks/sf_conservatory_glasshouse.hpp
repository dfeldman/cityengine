// sf/ggp-buildings.ts — conservatoryGlasshouse only (line-by-line). `// ggp-buildings.ts:N` tags on every block.
// The other ggp builders (pioneerLogCabin, anglersLodge, countyFairBuilding, kahveKiosk) are separate rows.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "../js_trig.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {
namespace ggp {  // ggp-buildings.ts module scope

// ggp-buildings.ts:32
const std::array<std::array<double, 2>, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// ggp-buildings.ts:34 a quad drawn both ways round, so it reads from either side
inline void both(MeshBuilder& out, const std::array<V3, 4>& q, const Rgb& c, double tag = 0) {
  const V3 e1 = {q[1][0] - q[0][0], q[1][1] - q[0][1], q[1][2] - q[0][2]};
  const V3 e2 = {q[3][0] - q[0][0], q[3][1] - q[0][1], q[3][2] - q[0][2]};
  const V3 n = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
  out.quad(q, n, UV, c, tag);
  out.quad({q[3], q[2], q[1], q[0]}, V3{-n[0], -n[1], -n[2]}, UV, c, tag);
}

// ggp-buildings.ts:42-43
constexpr Rgb WHITE{0.92, 0.92, 0.9};
constexpr Rgb MILK{0.74, 0.79, 0.8};

// ggp-buildings.ts:104 a ribbed dome: rings of glass narrowing up, white ribs over them
inline void domeOf(MeshBuilder& out, double cx, double cz, double y0, double r, double rise, int sides) {
  const double glass = surfaceTag("glass"), wood = surfaceTag("clapboard");
  const int N = 5;
  for (int k = 0; k < N; k++) {
    const double a0 = ((double)k / N) * M_PI / 2, a1 = ((double)(k + 1) / N) * M_PI / 2;
    prism(out, cx, cz, y0 + jsSin(a0) * rise, y0 + jsSin(a1) * rise, jsCos(a0) * r, sides, MILK, glass, std::max(0.2, jsCos(a1) * r));
  }
  for (int s = 0; s < sides; s++) {
    const double t = ((double)s / sides) * M_PI * 2;
    for (int k = 0; k < N; k++) {
      const double a0 = ((double)k / N) * M_PI / 2, a1 = ((double)(k + 1) / N) * M_PI / 2;
      auto p = [&](double a) -> V3 {
        return {cx + jsCos(t) * jsCos(a) * (r + 0.05), y0 + jsSin(a) * rise + 0.05, cz + jsSin(t) * jsCos(a) * (r + 0.05)};
      };
      strut(out, p(a0), p(a1), 0.09, 0.09, WHITE, wood);
    }
  }
}

}  // namespace ggp

// ggp-buildings.ts:45 the Conservatory of Flowers: two glass wings, two end pavilions, a central dome, the porch
inline void conservatoryGlasshouse(MeshBuilder& out, const Fit& fit) {
  using namespace ggp;
  const double glass = surfaceTag("glass"), wood = surfaceTag("clapboard");  // ggp-buildings.ts:46
  const double L = std::min(fit.hx, 38.0), D = std::min(fit.hz, 20.0);       // ggp-buildings.ts:47
  const double WD = std::min(5.0, D * 0.3);                                  // ggp-buildings.ts:48 the wings' half-depth
  const double WALL = 1.1, EAVE = 4.2, VAULT = 2.6;                          // ggp-buildings.ts:49
  // ggp-buildings.ts:50-51 the wings: a white base, a glass wall with white glazing bars, an arched glass roof on white ribs
  for (double s : {-1.0, 1.0}) {
    const double x0 = s * 9, x1 = s * (L - 6);
    const double cx = (x0 + x1) / 2, hx = std::fabs(x1 - x0) / 2;
    box(out, cx, WALL / 2, 0, hx, WALL / 2, WD, WHITE, wood);
    box(out, cx, (WALL + EAVE) / 2, 0, hx - 0.05, (EAVE - WALL) / 2, WD - 0.05, MILK, glass);
    for (double x = std::min(x0, x1); x <= std::max(x0, x1) + 0.01; x += 1.3) {
      for (double z : {-WD - 0.02, WD + 0.02}) box(out, x, (WALL + EAVE) / 2, z, 0.05, (EAVE - WALL) / 2, 0.03, WHITE, wood);
    }
    box(out, cx, EAVE, 0, hx + 0.1, 0.12, WD + 0.15, WHITE, wood);
    // ggp-buildings.ts:60-66 the arch: six facets each side of the crown
    const int N = 6;
    auto at = [&](int k) -> std::array<double, 2> {
      const double a = ((double)k / N) * M_PI;
      return {jsCos(a) * WD, EAVE + jsSin(a) * VAULT};
    };
    for (int k = 0; k < N; k++) {
      const std::array<double, 2> p0 = at(k), p1 = at(k + 1);
      const double z0 = p0[0], y0 = p0[1], z1 = p1[0], y1 = p1[1];
      both(out, {V3{x0, y0, z0}, V3{x1, y0, z0}, V3{x1, y1, z1}, V3{x0, y1, z1}}, MILK, glass);
    }
    for (double x = std::min(x0, x1); x <= std::max(x0, x1) + 0.01; x += 2.6) {
      for (int k = 0; k < N; k++) {
        const std::array<double, 2> p0 = at(k), p1 = at(k + 1);
        const double z0 = p0[0], y0 = p0[1], z1 = p1[0], y1 = p1[1];
        strut(out, V3{x, y0 + 0.03, z0}, V3{x, y1 + 0.03, z1}, 0.08, 0.08, WHITE, wood);
      }
    }
    // ggp-buildings.ts:73-79 the end pavilion: a low octagon of glass under a small ribbed dome and a finial
    const double ex = s * (L - 5);
    prism(out, ex, 0, 0, WALL, 5.2, 8, WHITE, wood);
    prism(out, ex, 0, WALL, EAVE + 0.6, 5, 8, MILK, glass);
    prism(out, ex, 0, EAVE + 0.6, EAVE + 0.85, 5.3, 8, WHITE, wood);
    domeOf(out, ex, 0, EAVE + 0.85, 5, 3.2, 8);
    strut(out, V3{ex, EAVE + 4, 0}, V3{ex, EAVE + 5.4, 0}, 0.12, 0.12, WHITE, wood);
  }
  // ggp-buildings.ts:81-93 the central pavilion: a tall octagon of glass, a ribbed dome, a glazed cupola and a finial
  const double R = std::min(9.0, D * 0.48);  // ggp-buildings.ts:82
  prism(out, 0, 0, 0, WALL, R + 0.2, 8, WHITE, wood);
  prism(out, 0, 0, WALL, 10, R, 8, MILK, glass);
  for (int k = 0; k < 8; k++) {
    const double a = ((double)k + 0.5) / 8 * M_PI * 2;
    strut(out, V3{jsCos(a) * R, WALL, jsSin(a) * R}, V3{jsCos(a) * R, 10, jsSin(a) * R}, 0.14, 0.14, WHITE, wood);
  }
  prism(out, 0, 0, 10, 10.4, R + 0.4, 8, WHITE, wood);
  domeOf(out, 0, 0, 10.4, R, 6.4, 8);  // ggp-buildings.ts:90
  prism(out, 0, 0, 16.6, 18.4, 1.8, 8, MILK, glass);
  prism(out, 0, 0, 18.4, 19.4, 2, 8, WHITE, wood, 0.4);
  strut(out, V3{0, 19.4, 0}, V3{0, 21.6, 0}, 0.1, 0.1, WHITE, wood);
  // ggp-buildings.ts:94-100 the glass entrance porch out in front, and the broad steps up to it
  box(out, 0, WALL / 2, -R - 2, 3.2, WALL / 2, 2.4, WHITE, wood);
  box(out, 0, (WALL + 5) / 2, -R - 2, 3.1, (5 - WALL) / 2, 2.3, MILK, glass);
  for (double zz : {-R - 4.35, -R + 0.3}) {
    for (double x = -3; x <= 3.01; x += 1.5) box(out, x, (WALL + 5) / 2, zz, 0.06, (5 - WALL) / 2, 0.06, WHITE, wood);
  }
  box(out, 0, 5.1, -R - 2, 3.4, 0.15, 2.6, WHITE, wood);
  both(out, {V3{-3.4, 5.25, -R - 4.6}, V3{3.4, 5.25, -R - 4.6}, V3{0, 7.2, -R - 4.6}, V3{0, 7.2, -R - 4.6}}, WHITE, wood);
  for (int i = 0; i < 6; i++) {
    box(out, 0, 0.1 + i * 0.18, -R - 5 - (5 - i) * 0.4, 5.5, 0.1 + i * 0.09, 0.2 + (5 - i) * 0.2, Rgb{0.75, 0.74, 0.7}, surfaceTag("concrete"));
  }
}

}  // namespace geo
