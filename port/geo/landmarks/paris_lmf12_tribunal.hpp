// lmF12: paris/museums/tribunal.ts (Tribunal de Paris). Line-by-line; `// tribunal.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_lmf4_modern.hpp"

namespace geo {
namespace lmf12 {
namespace tribunal_ts {
using lmf4::modern_ts::hull;
using lmf4::modern_ts::ribbons;
using lmf4::modern_ts::piers;
using lmf4::modern_ts::terraceTree;
using lmf4::modern_ts::YS;

constexpr double FIXED_ = 0;  // :8
constexpr double HX = 88.9;   // :11
constexpr double HZ = 84.9;
// :14
inline Ring SOCLE() { return palaces::pts({-54.6, 84.9, -83.3, 83, -73.9, 52.6, -88.8, -84.9, 79.6, -84.9, 79.9, -75.1, 86.7, -75.5, 87, -67.5, 88.8, -67.6, 88.4, -31, 85.2, -31, 85.2, -27.8, -47.7, -28.4}); }
constexpr double Y1 = 37;  // :16
constexpr double Y2 = 84;
constexpr double Y3 = 125;
constexpr double Y4 = 160;
constexpr double Z0 = -50.7;  // :21
constexpr double Z1 = -27.5;
inline const std::array<std::array<double, 4>, 3> BLOCKS = {{{-31.9, 80.4, Y1, Y2}, {1.5, 76.8, Y2, Y3}, {23.4, 74.5, Y3, Y4}}};  // :23

inline const Rgb GLASS = {0.56, 0.69, 0.81};  // :25
inline const Rgb PALE = {0.88, 0.91, 0.92};
inline const Rgb WHITE = {0.93, 0.94, 0.94};
inline const Rgb DARK = {0.24, 0.3, 0.35};
inline const Rgb LOUVRE = {0.27, 0.3, 0.34};
inline const Rgb LEAF = {0.24, 0.42, 0.19};
inline const Rgb LIFT = {0.78, 0.12, 0.1};
inline const std::array<V2, 4> UV4 = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// tribunal.ts:59
inline void socle(MeshBuilder& out) {
  const std::vector<Ring> S = {SOCLE()};
  hull(out, S, 0, Y1, GLASS, {0.38, 0.4, 0.38});
  YS floors;
  for (double y = 4.6; y < Y1 - 1; y += 4.1) floors.push_back({y, y + 0.34});
  ribbons(out, S, floors, PALE, 0.06, 0);
  piers(out, S, 0, Y1, 7.5, 0.16, PALE, 0.08, 6);
  ribbons(out, S, YS{{Y1 - 0.6, Y1 - 0.2}}, WHITE, 0.14, 0);
  ribbons(out, S, YS{{0, 4.2}}, DARK, 0.04, 0.6, 14);

  // :71
  auto q = [&](std::array<double, 2> a, std::array<double, 2> b, double y0, double y1, const Rgb& c) {
    const double L = std::hypot(b[0] - a[0], b[1] - a[1]);
    const double nx = (a[1] - b[1]) / L;
    const double nz = (b[0] - a[0]) / L;
    auto P = [&](std::array<double, 2> p, double y, double d) -> V3 { return {p[0] + nx * d, y, p[1] + nz * d}; };
    out.quad({{P(a, y0, 0.2), P(b, y0, 0.2), P(b, y1, 0.2), P(a, y1, 0.2)}}, V3{nx, 0, nz}, UV4, c, FIXED_);
  };
  q({-74, 52.5}, {-88.8, -85}, 0, Y1 + 0.3, LOUVRE);
  q({-83.3, 83}, {-74, 52.5}, 0, Y1 + 0.3, LOUVRE);
  for (double t = 0.02; t < 1; t += 0.038) {
    const double x = -74 + (-88.8 + 74) * t;
    const double z = 52.5 + (-85 - 52.5) * t;
    block(out, x - 0.28, x - 0.06, z - 0.12, z + 0.12, 0, Y1 + 0.3, shade(LOUVRE, 0.72));
  }
  for (double y = 5; y < Y1; y += 8) q({-74, 52.5}, {-88.8, -85}, y, y + 0.22, shade(LOUVRE, 0.68));

  // :88
  const double f = -84.9;
  block(out, -24, 36, f - 0.1, f + 8, 0, 21, {0.5, 0.62, 0.72});
  for (double x = -24; x <= 36; x += 7.5) block(out, x - 0.16, x + 0.16, f - 0.4, f, 0, 21, PALE);
  for (double y = 4.4; y < 21; y += 4.1) palaces::slabOn(out, Face::mz, f - 0.1, -24, 36, y, y + 0.16, 0.1, PALE);
  palaces::slabOn(out, Face::mz, f, -26, 38, 21, 21.7, 5.5, WHITE);
  palaces::rectOn(out, Face::mz, f - 0.1, -5, 17, 0, 4, DARK, 0.1);

  // :96
  const double sx = -80;
  const double sz = -84;
  for (int i = 0; i < 5; i++) {
    const double y = Y1 + 1 - i * 4.4;
    block(out, sx - 8.6, sx + 8.6, sz - 3.3, sz - 2.9, y - 0.3, y, WHITE);
    block(out, sx - 8.6, sx + 8.6, sz - 3.32, sz - 3.26, y, y + 1.1, WHITE);
    for (const double side : {-1.0, 1.0}) {
      const std::array<double, 2> a = {sx + side * 8.6, sz - 3.3};
      const std::array<double, 2> b = {sx - side * 8.6, sz - 0.2};
      out.quad({{{a[0], y - 4.4, a[1]}, {b[0], y - 0.3, b[1]}, {b[0], y, b[1]}, {a[0], y - 4.1, a[1]}}}, V3{0, 0.1, -1}, UV4, WHITE, FIXED_);
      if (i > 0) break;
    }
    block(out, sx - 8.8, sx + 8.8, sz - 3.4, sz + 0.1, y - 4.5, y - 4.32, WHITE);
  }

  // :113
  for (double x = -76; x < 74; x += 11) terraceTree(out, x + std::fmod(x * 7, 3.0), -79.5, Y1, 3.6, LEAF);
  const double TR[11][2] = {{-70, -60}, {-62, -68}, {-55, -45}, {-68, -35}, {-72, -15}, {-60, -12}, {-62, 15}, {-70, 30}, {-58, 40}, {-66, 62}, {-72, 76}};
  for (const auto& p : TR) terraceTree(out, p[0], p[1], Y1, 3.4, LEAF);
  for (double x = 50; x < 84; x += 10) terraceTree(out, x, -62, Y1, 3.2, shade(LEAF, 1.1));
}

// tribunal.ts:119
inline void tower(MeshBuilder& out, double x0, double x1, double y0, double y1) {
  const std::vector<Ring> R = {palaces::pts({x0, Z0, x1, Z0, x1, Z1, x0, Z1})};
  hull(out, R, y0, y1, GLASS, {0.42, 0.45, 0.45});
  YS floors;
  for (double y = y0 + 3.9; y < y1 - 1; y += 3.9) floors.push_back({y, y + 0.34});
  ribbons(out, R, floors, PALE, 0.08, 0);
  piers(out, R, y0, y1, 5.6, 0.14, PALE, 0.1, 6);
  // :127
  for (int e = 0; e < 2; e++) {
    const double x = e == 0 ? x0 : x1;
    const Face f = e == 0 ? Face::mx : Face::px;
    for (double y = y0 + 0.6; y < y1 - 1; y += 3.9) palaces::rectOn(out, f, x, Z0 + 0.6, Z1 - 0.6, y, y + 1.4, shade(PALE, 0.96), 0.13);
    for (double z = Z0 + 3.8; z < Z1 - 1; z += 3.8) palaces::rectOn(out, f, x, z - 0.1, z + 0.1, y0, y1, WHITE, 0.2);
  }
  // :132
  for (int e = 0; e < 2; e++) {
    const double t = e == 0 ? Z0 : Z1;
    const Face f = e == 0 ? Face::mz : Face::pz;
    palaces::rectOn(out, f, t, x0, x1, y1, y1 + 2.4, {0.62, 0.74, 0.84}, 0.02);
    palaces::rectOn(out, f, t, x0, x1, y1 + 2.3, y1 + 2.6, WHITE, 0.05);
  }
  for (int e = 0; e < 2; e++) {
    const double x = e == 0 ? x0 : x1;
    const Face f = e == 0 ? Face::mx : Face::px;
    palaces::rectOn(out, f, x, Z0, Z1, y1, y1 + 2.4, {0.62, 0.74, 0.84}, 0.02);
    palaces::rectOn(out, f, x, Z0, Z1, y1 + 2.3, y1 + 2.6, WHITE, 0.05);
  }
  // :141
  for (const auto& nx : BLOCKS) {
    if (nx[2] == y1) {
      capPolygonWithHoles(out, {palaces::pts({x0, Z0, nx[0], Z0, nx[0], Z1, x0, Z1})}, y1 + 0.2, {0.36, 0.42, 0.32}, FIXED_);
      for (double x = x0 + 4; x < nx[0] - 2; x += 6.5)
        for (const double z : {Z0 + 6, Z1 - 7}) terraceTree(out, x, z, y1, 3.4, LEAF);
    }
  }
}

// tribunal.ts:150
inline void spine(MeshBuilder& out, double z, double s) {
  const double x = 50;
  const double d = s * 1.6;
  auto zz = [&](double a, double b) -> std::array<double, 2> { return {std::min(z + a * s, z + b * s), std::max(z + a * s, z + b * s)}; };
  const auto zr = zz(0, 1.6);
  const double z0 = zr[0], z1 = zr[1];
  for (const double dx : {-3.0, 3.0}) block(out, x + dx - 0.28, x + dx + 0.28, z0, z1, Y1 - 6, Y4 + 3, WHITE);
  for (double y = Y1; y < Y4; y += 7.8) {
    block(out, x - 5.4, x + 5.4, z0, z1, y, y + 0.34, WHITE);
    out.quad({{{x - 3, y, z + d}, {x + 3, y + 7.4, z + d}, {x + 3, y + 7.8, z + d}, {x - 3, y + 0.4, z + d}}}, V3{0, 0, s}, UV4, PALE, FIXED_);
  }
  const std::array<double, 2> ys = s < 0 ? std::array<double, 2>{52, 118} : std::array<double, 2>{74, 136};
  for (const double y : ys) block(out, x - 1.2, x + 1.2, z0, z1, y, y + 3.6, LIFT);
}

// tribunal.ts:52
inline void draw(MeshBuilder& out) {
  socle(out);
  for (const auto& b : BLOCKS) tower(out, b[0], b[1], b[2], b[3]);
  spine(out, Z0 - 0.5, -1);
  spine(out, Z1 + 0.5, 1);
}

// tribunal.ts:48
inline void tribunal(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); }); }
}  // namespace tribunal_ts
}  // namespace lmf12
}  // namespace geo
