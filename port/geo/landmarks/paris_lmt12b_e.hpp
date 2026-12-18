// lmT12b e: paris/cirque-hiver.ts, monument-republique.ts, cour-carree-fountain.ts (out.water pool/jets go to MeshBuilder.water), louvre-inverted.ts, louvre-moat.ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../projection.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
inline void cirqueHiver(MeshBuilder& out, const Fit&) {  // cirque-hiver.ts:14
  const Rgb stone = hex("#e3dccb"), trim = shade(stone, 1.06), frieze = hex("#8a6b4a"), roofC = hex("#6b6e70");
  const double r = 20.5;
  prism(out, 0, 0, 0, 15, r, 20, stone);
  prism(out, 0, 0, 11, 13.4, r + 0.12, 20, frieze);
  prism(out, 0, 0, 15, 16, r + 0.6, 20, trim);
  for (int i = 0; i < 20; i++) {
    const double a = (double(i) / 20) * M_PI * 2;
    box(out, jsSin(a) * (r + 0.1), 5.5, jsCos(a) * (r + 0.1), 0.5, 5.5, 0.5, trim, FIXED);
    const double b = a + M_PI / 20;
    box(out, jsSin(b) * (r + 0.05), 6, jsCos(b) * (r + 0.05), 0.8, 2.2, 0.8, hex("#2c2b29"), FIXED);
  }
  prism(out, 0, 0, 16, 21.5, r + 0.4, 20, roofC, FIXED, 3);
  prism(out, 0, 0, 21.5, 23, 3, 12, trim, FIXED, 2.2);
  const double d = 1.6;
  block(out, -7, 7, -r - d, -r + 3, 0, 13, stone);
  pediment(out, -7.4, 7.4, -r - d - 0.3, 13, 3, 3, trim);
  for (double x : {-5.0, -2.0, 2.0, 5.0}) column(out, x, -r - d - 0.4, 0.5, 12.2, 0.42, trim);
  archedPane(out, -r - d - 0.02, 0, 0.5, 3, 6, hex("#2c2b29"));
  for (int sx : {-1, 1}) {
    const double x = sx * 9.6;
    const double z = -std::sqrt(r * r - x * x) - 1.3;
    block(out, x - 1.4, x + 1.4, z - 1, z + 1, 0, 2.6, trim);
  }
}

inline void monumentRepublique(MeshBuilder& out, const Fit&) {  // monument-republique.ts:21
  const Rgb stone = hex("#d6cfbf"), step = shade(stone, 0.9), bronze{0.26, 0.31, 0.27};
  prism(out, 0, 0, 0, 0.45, 11, 32, step, FIXED);
  prism(out, 0, 0, 0.45, 0.9, 10, 32, step, FIXED);
  prism(out, 0, 0, 0.9, 1.35, 9, 32, stone, FIXED);
  prism(out, 0, 0, 1.35, 5, 3.6, 24, stone, FIXED);
  prism(out, 0, 0, 5, 7.2, 3.72, 24, bronze, FIXED);
  prism(out, 0, 0, 7.2, 7.6, 3.9, 24, shade(stone, 0.95), FIXED);
  prism(out, 0, 0, 7.6, 14.2, 2.7, 16, stone, FIXED, 2.45);
  prism(out, 0, 0, 10.6, 11, 2.72, 16, shade(stone, 0.93), FIXED);
  prism(out, 0, 0, 14.2, 14.9, 3.1, 16, shade(stone, 0.95), FIXED, 3.1);
  prism(out, 0, 0, 14.9, 15.5, 2.3, 16, stone, FIXED);
  for (double a : {M_PI / 3, M_PI, (5 * M_PI) / 3}) {
    const double x = jsSin(a) * 5.2, z = -jsCos(a) * 5.2, c = jsCos(a), s = jsSin(a);
    block(out, x - 1.6 * std::abs(c) - 1.2 * std::abs(s), x + 1.6 * std::abs(c) + 1.2 * std::abs(s),
          z - 1.6 * std::abs(s) - 1.2 * std::abs(c), z + 1.6 * std::abs(s) + 1.2 * std::abs(c), 1.35, 3.1, stone);
    prism(out, x, z, 3.1, 4.3, 1, 10, bronze, FIXED, 0.8);
    prism(out, x, z, 4.3, 5.6, 0.55, 8, bronze, FIXED, 0.35);
  }
  block(out, -2.2, 2.2, -9.2, -5.4, 1.35, 2.0, stone);
}

namespace cour_carree_fountain_ts {
constexpr double R_IN = 8.4, R_OUT = 9.4, RIM_TOP = 0.45, RIM_BEVEL = 0.12, PLINTH_R = 1.3, PLINTH_H = 0.42;
constexpr int SEGS = 64;
inline const Rgb STONE{0.64, 0.61, 0.55};
}  // namespace cour_carree_fountain_ts
inline void courCarreeFountain(MeshBuilder& out, const Fit&) {  // cour-carree-fountain.ts:30
  using namespace cour_carree_fountain_ts;
  auto pt = [&](double r, int i) -> std::array<double, 2> { return {jsCos((double(i) / SEGS) * M_PI * 2) * r, jsSin((double(i) / SEGS) * M_PI * 2) * r}; };
  for (int i = 0; i < SEGS; i++) {
    const auto A = pt(R_OUT, i), Bb = pt(R_OUT, i + 1), C = pt(R_IN, i), D = pt(R_IN, i + 1), E = pt(R_OUT - 0.18, i), F = pt(R_OUT - 0.18, i + 1);
    const double ax = A[0], az = A[1], bx = Bb[0], bz = Bb[1], cx = C[0], cz = C[1], dx = D[0], dz = D[1], ex = E[0], ez = E[1], fx = F[0], fz = F[1];
    const double m = ((i + 0.5) / SEGS) * M_PI * 2, nx = jsCos(m), nz = jsSin(m);
    const double y0 = -0.1, yb = RIM_TOP - RIM_BEVEL;
    out.quad({{V3{bx, y0, bz}, V3{ax, y0, az}, V3{ax, yb, az}, V3{bx, yb, bz}}}, V3{nx, 0, nz}, UVQ, STONE, FIXED);
    out.quad({{V3{bx, yb, bz}, V3{ax, yb, az}, V3{ex, RIM_TOP, ez}, V3{fx, RIM_TOP, fz}}}, V3{nx * 0.6, 0.8, nz * 0.6}, UVQ, STONE, FIXED);
    out.quad({{V3{fx, RIM_TOP, fz}, V3{ex, RIM_TOP, ez}, V3{cx, RIM_TOP, cz}, V3{dx, RIM_TOP, dz}}}, V3{0, 1, 0}, UVQ, STONE, FIXED);
    out.quad({{V3{cx, y0, cz}, V3{dx, y0, dz}, V3{dx, RIM_TOP, dz}, V3{cx, RIM_TOP, cz}}}, V3{-nx, 0, -nz}, UVQ, STONE, FIXED);
  }
  {  // :53 the pool
    std::vector<P2> wr;
    for (int i = 0; i < SEGS; i++) { const auto q = pt(R_IN + 0.05, i); wr.push_back({q[0], q[1]}); }
    out.water.push_back(water::poolF(wr, 0.33));  // WATER_Y
  }
  prism(out, 0, 0, -0.1, PLINTH_H, PLINTH_R, 24, STONE, FIXED, PLINTH_R * 0.85);
  {  // :57 the jets: one tall in the middle, a ring of lesser ones leaning out
    constexpr double JET_H = 3.2, RING_R = 0.9, RING_H = 1.7, RING_LEAN = 0.6; constexpr int RING_N = 8;
    auto v = [](double h) { return std::sqrt(2 * 9.81 * h); };
    out.water.push_back(water::jetF({0, PLINTH_H, 0}, {0, v(JET_H), 0}, 0.12));
    for (int i = 0; i < RING_N; i++) {
      const double a = (double(i) / RING_N) * M_PI * 2, c = jsCos(a), s = jsSin(a);
      out.water.push_back(water::jetF({c * RING_R, PLINTH_H, s * RING_R}, {c * RING_LEAN, v(RING_H), s * RING_LEAN}, 0.07));
    }
  }
}

inline void louvreInverted(MeshBuilder& out, const Fit&) {  // louvre-inverted.ts:20
  constexpr double INV_GLASS_HALF = 7.2, INV_FRAME_HALF = 11.4, INV_RIM_Y = 0.8, INV_FRAME_Y = 0.5, INV_HANG = 7, INV_FLOOR_Y = -9;
  constexpr int INV_LID_BARS = 6;
  const Rgb glass{0.5, 0.58, 0.62}, steel{0.3, 0.32, 0.34}, stone{0.6, 0.58, 0.55}, hall{0.62, 0.6, 0.56};
  const double g = INV_GLASS_HALF, f = INV_FRAME_HALF, y = INV_RIM_Y, ceil = y - 0.25;
  const double corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  const std::array<V2, 4> UV4{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  const std::array<V2, 4> UVT{{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}};
  for (int i = 0; i < 4; i++) {
    const double ax = corners[i][0], az = corners[i][1], bx = corners[(i + 1) % 4][0], bz = corners[(i + 1) % 4][1];
    const double nx = (ax + bx) / 2, nz = (az + bz) / 2;
    out.quad({{V3{ax * f, INV_FRAME_Y, az * f}, V3{bx * f, INV_FRAME_Y, bz * f}, V3{bx * g, y, bz * g}, V3{ax * g, y, az * g}}}, V3{nx * 0.15, 1, nz * 0.15}, UV4, stone, FIXED);
    out.quad({{V3{ax * f, -0.6, az * f}, V3{bx * f, -0.6, bz * f}, V3{bx * f, INV_FRAME_Y, bz * f}, V3{ax * f, INV_FRAME_Y, az * f}}}, V3{nx, 0, nz}, UV4, stone, FIXED);
    out.quad({{V3{bx * g, INV_FLOOR_Y, bz * g}, V3{ax * g, INV_FLOOR_Y, az * g}, V3{ax * g, y, az * g}, V3{bx * g, y, bz * g}}}, V3{-nx, 0, -nz}, UV4, hall, FIXED);
    const V3 tip{0, ceil - INV_HANG, 0}, a{ax * g, ceil, az * g}, b{bx * g, ceil, bz * g};
    const double s = jsHypot({g, INV_HANG});
    out.quad({{b, a, tip, tip}}, V3{-nx * INV_HANG / s, g / s, -nz * INV_HANG / s}, UVT, glass, FIXED);
    auto up = [&](const V3& p) -> V3 { return {p[0] - nx * 0.05, p[1] + 0.05, p[2] - nz * 0.05}; };
    for (int k = 1; k < INV_LID_BARS; k++) {
      const double t = double(k) / INV_LID_BARS;
      const V3 p{a[0] + (b[0] - a[0]) * t, ceil, a[2] + (b[2] - a[2]) * t};
      beam(out, up(p), up({p[0] + (tip[0] - a[0]) * (1 - t), p[1] + (tip[1] - ceil) * (1 - t), p[2] + (tip[2] - a[2]) * (1 - t)}), 0.05, steel);
      beam(out, up(p), up({p[0] + (tip[0] - b[0]) * t, p[1] + (tip[1] - ceil) * t, p[2] + (tip[2] - b[2]) * t}), 0.05, steel);
    }
    beam(out, a, tip, 0.1, steel);
    beam(out, {ax * g, y, az * g}, {bx * g, y, bz * g}, 0.12, steel);
  }
  for (int k = 1; k < INV_LID_BARS; k++) {
    const double t = -g + (2 * g * k) / INV_LID_BARS;
    beam(out, {t, y, -g}, {t, y, g}, 0.05, steel);
    beam(out, {-g, y, t}, {g, y, t}, 0.05, steel);
  }
  out.quad({{V3{-g, INV_FLOOR_Y, g}, V3{g, INV_FLOOR_Y, g}, V3{g, INV_FLOOR_Y, -g}, V3{-g, INV_FLOOR_Y, -g}}}, V3{0, 1, 0}, UV4, hall, FIXED);
  const double sp = 1.4, sh = 1.4;
  for (int i = 0; i < 4; i++) {
    const double ax = corners[i][0], az = corners[i][1], bx = corners[(i + 1) % 4][0], bz = corners[(i + 1) % 4][1];
    const double nx = (ax + bx) / 2, nz = (az + bz) / 2;
    out.quad({{V3{ax * sp, INV_FLOOR_Y, az * sp}, V3{bx * sp, INV_FLOOR_Y, bz * sp}, V3{0, INV_FLOOR_Y + sh, 0}, V3{0, INV_FLOOR_Y + sh, 0}}}, V3{nx * 0.7, 0.7, nz * 0.7}, UVT, stone, FIXED);
  }
}

namespace louvre_moat_ts {
constexpr double MOAT_LAT = 48.86084, MOAT_LON = 2.33107, CELL = 3, SLAB_TOP = 0.06, GRATE_PITCH = 12, GRATE_W = 0.7, GRATE_TOP = 0.09;
inline const Rgb STONE{0.62, 0.6, 0.56}, GRATE{0.12, 0.12, 0.13};
using Poly = std::vector<std::array<double, 2>>;
inline const std::vector<Poly>& RINGS() {
  static const std::vector<Poly> R = {
    {{48.8606417, 2.3302317}, {48.8606417, 2.3318703}, {48.8608573, 2.3318703}, {48.8608933, 2.331761}, {48.861019, 2.3312422},
     {48.861037, 2.3311602}, {48.861037, 2.3305048}, {48.8609651, 2.3303137}, {48.8609292, 2.3302864}},
    {{48.861037, 2.3303683}, {48.861037, 2.330696}, {48.8611628, 2.330696}, {48.8611628, 2.3303683}},
  };
  return R;
}
inline Poly metres(const Poly& ring) {  // louvre-moat.ts:22
  const double kx = lonScale(MOAT_LAT), kz = latScale();
  Poly o;
  for (const auto& p : ring) o.push_back({(p[1] - MOAT_LON) * kx, (p[0] - MOAT_LAT) * kz});
  return o;
}
inline bool inside(const Poly& poly, double x, double z) {  // louvre-moat.ts:27
  bool c = false;
  for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
    const double xi = poly[i][0], zi = poly[i][1], xj = poly[j][0], zj = poly[j][1];
    if ((zi > z) != (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) c = !c;
  }
  return c;
}
}  // namespace louvre_moat_ts
inline void louvreMoat(MeshBuilder& out, const Fit&) {  // louvre-moat.ts:35
  using namespace louvre_moat_ts;
  std::vector<Poly> polys;
  for (const auto& r : RINGS()) polys.push_back(metres(r));
  double x0 = polys[0][0][0], x1 = x0, z0 = polys[0][0][1], z1 = z0;
  for (const auto& p : polys) for (const auto& q : p) { x0 = std::min(x0, q[0]); x1 = std::max(x1, q[0]); z0 = std::min(z0, q[1]); z1 = std::max(z1, q[1]); }
  auto at = [&](double x, double z) { for (const auto& p : polys) if (inside(p, x, z)) return true; return false; };
  for (double x = x0; x < x1; x += CELL) {
    for (double z = z0; z < z1; z += CELL) {
      const double cx = x + CELL / 2, cz = z + CELL / 2;
      if (!at(cx, cz)) continue;
      block(out, x, x + CELL, z, z + CELL, 0, SLAB_TOP, STONE);
    }
  }
  for (double x = std::ceil(x0 / GRATE_PITCH) * GRATE_PITCH; x < x1; x += GRATE_PITCH) {
    for (double z = std::ceil(z0 / GRATE_PITCH) * GRATE_PITCH; z < z1; z += GRATE_PITCH) {
      if (!at(x, z)) continue;
      block(out, x - GRATE_W / 2, x + GRATE_W / 2, z - GRATE_W / 2, z + GRATE_W / 2, SLAB_TOP, GRATE_TOP, GRATE);
    }
  }
}
}  // namespace geo
