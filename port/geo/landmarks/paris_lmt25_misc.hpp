// lmT25: paris/venues/{enclos-saint-lazare,acclimatation}.ts, paris/monuments/tour-jean-sans-peur.ts. Line-by-line; `// file.ts:N` tags.
// Names in geo::lmt25::misc_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_churches_builders.hpp"
#include "paris_venues_gardens.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt25 {
namespace misc_ts {
constexpr double PI = 3.141592653589793;

// ---------------------------------------------------------------------------------- enclos-saint-lazare.ts
// :42
inline void palm(MeshBuilder& out, double x, double z, double height, double spin) {
  const Rgb trunk = {0.24, 0.17, 0.11}, skirt = {0.42, 0.31, 0.17}, leaf = {0.09, 0.22, 0.09}, pale = {0.12, 0.27, 0.11};
  prism(out, x, z, 0.4, height, 0.2, 7, trunk, FIXED, 0.15);
  prism(out, x, z, height - 0.9, height, 0.34, 7, skirt, FIXED, 0.2);
  const int n = 17;
  for (int i = 0; i < n; i++) {
    const double a = spin + ((double)i / n) * PI * 2, up = i % 3 == 0 ? 0.5 : i % 3 == 1 ? 0.1 : -0.35, L = 1.7;
    const double dx = jsCos(a), dz = jsSin(a), px = -dz, pz = dx;
    const double ex = x + dx * L * 0.5, ey = height + up * 0.5 + 0.15, ez = z + dz * L * 0.5;
    auto tip = [&](double w, double t) -> V3 { return {ex + dx * L * t + px * w, ey + up * t * 0.9 - t * t * 0.45, ez + dz * L * t + pz * w}; };
    const Rgb c = i % 2 ? leaf : pale;
    const std::array<V3, 4> stem = {{{x - px * 0.03, height, z - pz * 0.03}, {x + px * 0.03, height, z + pz * 0.03}, {ex + px * 0.03, ey, ez + pz * 0.03}, {ex - px * 0.03, ey, ez - pz * 0.03}}};
    out.quad(stem, {0, 1, 0}, UVQ, c, FIXED);
    for (double n1 : {1.0, -1.0}) out.quad({V3{ex, ey, ez}, tip(-0.4, 0.85), tip(0, 1), tip(0.4, 0.85)}, {0, n1, 0}, UVQ, c, FIXED);
  }
}
// :9
inline void enclosSaintLazare(MeshBuilder& out, const Fit&) {
  const Rgb kerb = {0.72, 0.7, 0.65}, cover = {0.09, 0.2, 0.09}, shrub = {0.1, 0.22, 0.11};
  const double beds[8][4] = {
    {-17, -8, -12, -2.5}, {-8, 1, -12, -3.8}, {1, 9, -12, -2.2}, {9, 17, -12, -3.4},
    {-17, -9, 3, 12}, {-9, -1, 1.8, 12}, {-1, 8, 3.4, 12}, {8, 17, 2, 12},
  };
  for (const auto& b : beds) {
    const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
    const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, hx = (x1 - x0) / 2, hz = (z1 - z0) / 2;
    box(out, cx, 0.22, cz, hx, 0.22, hz, kerb, FIXED);
    box(out, cx, 0.47, cz, hx - 0.25, 0.04, hz - 0.25, cover, FIXED);
  }
  double h = 12345;
  auto r = [&]() -> double { h = (double)toUint32((double)imul((double)(toInt32(h) ^ (int32_t)(toUint32(h) >> 13)), 0x5bd1e995) + 0x9e3779b9); return h / 4294967296.0; };
  for (const auto& b : beds) {
    const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
    for (int k = 0; k < 4; k++) {
      const double x = x0 + 1 + r() * (x1 - x0 - 2);
      const double z = z0 + 1 + r() * (z1 - z0 - 2);
      const double s = 0.5 + r() * 0.6;
      prism(out, x, z, 0.5, 0.5 + s * 1.3, s, 8, shrub, FIXED, s * 0.55);
    }
  }
  const double spots[12][3] = {{-14, -8, 5.2}, {-9.5, 7, 6.4}, {-4, -8.5, 4.2}, {-3, 8.5, 6.8}, {3, -7, 7.2}, {5, 7.5, 4.6}, {11, -8, 5.6}, {13.5, 8, 6.2}, {-12.5, 9.5, 3.8}, {7.5, 9.5, 3.4}, {14.5, -5.5, 3.2}, {-15, -5, 3.4}};
  for (const auto& s : spots) palm(out, s[0], s[1], s[2], r() * PI * 2);
}

// ---------------------------------------------------------------------------------- acclimatation.ts
// :23
inline void acclimatationEntrance(MeshBuilder& out, const Fit& fit) {
  using venues_gardens_ts::quadN;
  const Rgb WHITE = {0.9, 0.89, 0.86}, SLATE = {0.4, 0.43, 0.47}, GREEN = {0.13, 0.26, 0.2}, GLASSC = {0.22, 0.27, 0.28};
  const double met = surfaceTag("metal");
  auto G = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.5; };
  for (double s : {-1.0, 1.0}) {
    const double x = s * 17.9;
    const double g = G(x, 0);
    box(out, x, g + 1.6, 0, 2.8, 2.1, 2.4, WHITE, surfaceTag("stucco"));
    roof(out, x - 3.2, x + 3.2, -2.8, 2.8, g + 3.7, 2.4, 3.2, 0, SLATE);
    for (double z : {-2.8, 2.8}) {
      quadN(out, {{{x - 3.0, g + 3.7, z}, {x + 3.0, g + 3.7, z}, {x, g + 6.0, z}, {x, g + 6.0, z}}}, {0, 0, jsSign(z)}, WHITE, surfaceTag("stucco"));
      prism(out, x, z + jsSign(z) * 0.02, g + 4.6, g + 4.6 + 0.001, 0.45, 12, GLASSC, 0);
    }
    quadN(out, {{{x - 0.4, g + 4.15, -2.83}, {x + 0.4, g + 4.15, -2.83}, {x + 0.4, g + 4.95, -2.83}, {x - 0.4, g + 4.95, -2.83}}}, {0, 0, -1}, GLASSC);
    box(out, x - s * 0.8, g + 1.1, -2.42, 0.55, 1.1, 0.03, GREEN, 0);
    box(out, x + s * 1.3, g + 1.8, -2.42, 0.6, 0.8, 0.03, GLASSC, 0);
  }
  for (double x : {-4.45, 4.45}) {
    const double g = G(x, 0);
    box(out, x, g + 1.25, 0, 1.3, 1.25, 1.3, GLASSC, surfaceTag("glass"));
    const double cn[4][2] = {{-1.3, -1.3}, {1.3, -1.3}, {-1.3, 1.3}, {1.3, 1.3}};
    for (const auto& c : cn) prism(out, x + c[0], c[1], g, g + 2.9, 0.07, 6, GREEN, met);
    box(out, x, g + 2.75, 0, 2.3, 0.18, 2.3, {0.84, 0.84, 0.8}, met);
    roof(out, x - 2.6, x + 2.6, -2.6, 2.6, g + 2.95, 0.9, 2.2, 2.2, {0.86, 0.86, 0.84});
    prism(out, x, 0, g + 3.85, g + 4.3, 0.12, 6, GREEN, met);
  }
  const double rails[3][2] = {{-15.0, -7.2}, {-1.7, 1.7}, {7.2, 15.0}};
  for (const auto& rl : rails) {
    const double x0 = rl[0], x1 = rl[1];
    const double g = G((x0 + x1) / 2, 0.5);
    strut(out, {x0, g + 2.1, 0.5}, {x1, g + 2.1, 0.5}, 0.06, 0.06, GREEN, met, false);
    strut(out, {x0, g + 0.2, 0.5}, {x1, g + 0.2, 0.5}, 0.06, 0.06, GREEN, met, false);
    for (double x = x0; x <= x1 + 0.01; x += (x1 - x0) / jsRound((x1 - x0) / 0.2)) {
      strut(out, {x, g, 0.5}, {x, g + 2.3, 0.5}, 0.03, 0.03, GREEN, met, false);
    }
  }
  for (double x : {-10.0, 10.0}) {
    const double g = G(x, -1.5);
    prism(out, x, -1.5, g, g + 3.8, 0.07, 6, GREEN, met);
    prism(out, x, -1.5, g + 3.8, g + 4.3, 0.22, 6, {0.95, 0.93, 0.8}, 0, 0.15);
  }
}

// ---------------------------------------------------------------------------------- tour-jean-sans-peur.ts
namespace jsp {
constexpr double HX = 4.5, HZ = 4.5;
inline void tour(MeshBuilder& out) {
  using namespace palaces;
  const Rgb STONE = hex("#c8bea6"), LOW = hex("#a69c86"), PALE = hex("#d5ccb6"), RUBBLE = hex("#8f8676"), TILE = hex("#a2553c"), DARK = hex("#1f1f22");
  block(out, -HX, HX, -HZ, HZ, 0, 8.6, LOW);
  block(out, -HX + 0.12, HX - 0.12, -HZ + 0.12, HZ - 0.12, 8.6, 15.8, STONE);
  block(out, -HX + 0.2, HX - 0.2, -HZ + 0.2, HZ - 0.2, 15.8, 23.4, PALE);
  for (double y : {8.4, 15.6}) block(out, -HX - 0.12, HX + 0.12, -HZ - 0.12, HZ + 0.12, y, y + 0.4, shade(PALE, 1.03));
  for (Face f : ALL) {
    const double s = f == Face::mz || f == Face::mx ? -1 : 1;
    const double plane = s * (HX - 0.12);
    monuments::pointedOn(out, f, plane, 0, 9.5, 2.5, 5.3, shade(STONE, 0.62), 0.06);
    monuments::pointedOn(out, f, plane, 0, 9.8, 2.0, 4.8, DARK, 0.1);
    for (double y : {17.6, 21.0}) {
      rectOn(out, f, s * (HX - 0.2), -0.62, 0.62, y, y + 1.3, shade(PALE, 0.72), 0.05);
      rectOn(out, f, s * (HX - 0.2), -0.46, 0.46, y + 0.1, y + 1.2, DARK, 0.08);
    }
  }
  archOn(out, Face::mz, -HZ, 0, 0, 2.2, 3.5, shade(LOW, 0.72), 0.06);
  archOn(out, Face::mz, -HZ, 0, 0.1, 1.5, 3.0, hex("#3b2c22"), 0.1);
  const int n = 6;
  for (Face f : ALL) {
    for (int i = 0; i < n; i++) {
      const double t = -HX + 0.4 + ((2 * HX - 0.8) * (i + 0.5)) / n;
      const double d = HX - 0.05;
      double x, z;
      if (f == Face::mz) { x = t; z = -d; } else if (f == Face::pz) { x = t; z = d; } else if (f == Face::mx) { x = -d; z = t; } else { x = d; z = t; }
      const bool zf = f == Face::mz || f == Face::pz;
      box(out, x, 23.7, z, zf ? 0.23 : 0.45, 0.42, zf ? 0.45 : 0.23, STONE, FIXED);
    }
  }
  block(out, -HX - 0.5, HX + 0.5, -HZ - 0.5, HZ + 0.5, 24.1, 25.3, PALE);
  block(out, -HX - 0.6, HX + 0.6, -HZ - 0.6, HZ + 0.6, 25.3, 25.45, shade(PALE, 0.9));
  roof(out, -HX - 0.3, HX + 0.3, -HZ - 0.3, HZ + 0.3, 25.45, 2.2, 3.2, 1.8, TILE);
  block(out, -14.5, -HX, 2.3, HZ, 0, 21.0, RUBBLE);
  const double ws[5][2] = {{-6.2, 16.5}, {-10.5, 15.0}, {-7, 9.5}, {-11.5, 5.5}, {-6.4, 4.8}};
  for (const auto& w : ws) rectOn(out, Face::mz, 2.3, w[0] - 0.25, w[0] + 0.25, w[1], w[1] + 0.7, DARK, 0.05);
  block(out, -HX - 1.2, -HX, 1.0, 2.3, 0, 12.5, PALE);
}
}  // namespace jsp
inline void jeanSansPeur(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, jsp::HX, jsp::HZ, [](MeshBuilder& q) { jsp::tour(q); }); }

}  // namespace misc_ts
}  // namespace lmt25
}  // namespace geo
