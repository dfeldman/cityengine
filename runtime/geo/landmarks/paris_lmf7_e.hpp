// lmF7 (e): paris/trocadero-parvis.ts (trocaderoParvis). Line-by-line; `// trocadero-parvis.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"

namespace geo {
namespace lmf4 {
namespace trocparvis_ts {
constexpr double FIXED_ = 0;
constexpr double PARVIS_FIGURE_X = 23.1;  // :27
constexpr double PARVIS_FIGURE_Z0 = -16.3;
constexpr double PARVIS_FIGURE_DZ = 10.77;
constexpr bool PARVIS_MODLY_FIGURES = true;
inline const Rgb PAVE = hex("#b8af9b");  // :54
inline const Rgb JOINT = hex("#8e8a80");
inline const Rgb WALL = hex("#d3c8b2");
inline const Rgb GLASS = {0.13, 0.15, 0.16};
inline const Rgb IRON = {0.12, 0.13, 0.13};
constexpr double DEEP = -18;
using Pair = std::array<double, 2>;

// :66
inline void stoneBlock(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, surfaceTag("granite"));
}
// :60
inline void flightZ(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, int n, const Rgb& c) {
  for (int i = 0; i < n; i++) {
    const double a = z0 + ((z1 - z0) * i) / n, b = z0 + ((z1 - z0) * (i + 1)) / n;
    const double y = y0 + ((y1 - y0) * (i + 0.5)) / n;
    stoneBlock(out, x0, x1, std::min(a, b), std::max(a, b), DEEP, y, shade(c, (i % 2) ? 0.9 : 1));
  }
}
// :69
inline void flightX(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, int n, const Rgb& c) {
  for (int i = 0; i < n; i++) {
    const double a = x0 + ((x1 - x0) * i) / n, b = x0 + ((x1 - x0) * (i + 1)) / n;
    const double y = y0 + ((y1 - y0) * (i + 0.5)) / n;
    stoneBlock(out, std::min(a, b), std::max(a, b), z0, z1, DEEP, y, shade(c, (i % 2) ? 0.9 : 1));
  }
}
// :78
inline void balustrade(MeshBuilder& out, bool alongX, double a0, double a1, double at, double y, const Rgb& c) {
  auto B = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& k) {
    if (alongX) block(out, u0, u1, v0, v1, y0, y1, k);
    else block(out, v0, v1, u0, u1, y0, y1, k);
  };
  B(a0, a1, at - 0.35, at + 0.35, y, y + 0.22, shade(c, 0.95));
  for (double u = a0 + 0.3; u < a1 - 0.1; u += 0.42) B(u - 0.08, u + 0.08, at - 0.09, at + 0.09, y + 0.22, y + 0.9, c);
  for (double u = a0; u <= a1 + 0.01; u += 4.2) B(u - 0.3, u + 0.3, at - 0.38, at + 0.38, y, y + 1.05, c);
  B(a0, a1, at - 0.4, at + 0.4, y + 0.9, y + 1.05, shade(c, 1.04));
}
// :87
inline void pipeRail(MeshBuilder& out, bool alongX, double a0, double a1, double at, double y) {
  auto B = [&](double u0, double u1, double v0, double v1, double y0, double y1) {
    if (alongX) block(out, u0, u1, v0, v1, y0, y1, IRON);
    else block(out, v0, v1, u0, u1, y0, y1, IRON);
  };
  for (double u = a0; u <= a1 + 0.01; u += 2) B(u - 0.03, u + 0.03, at - 0.03, at + 0.03, y, y + 1);
  B(a0, a1, at - 0.035, at + 0.035, y + 0.97, y + 1.03);
  B(a0, a1, at - 0.025, at + 0.025, y + 0.5, y + 0.55);
}
// :95
inline void paving(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double panel) {
  box(out, (x0 + x1) / 2, (DEEP + y) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y - DEEP) / 2, (z1 - z0) / 2, PAVE, surfaceTag("granite"));
  for (double x = std::ceil(x0 / panel) * panel; x <= x1; x += panel) block(out, x - 0.22, x + 0.22, z0, z1, y, y + 0.015, JOINT);
  for (double z = std::ceil(z0 / panel) * panel; z <= z1; z += panel) block(out, x0, x1, z - 0.22, z + 0.22, y, y + 0.015, JOINT);
}

// :101
inline void terraces(MeshBuilder& out, const Rgb& stone) {
  const double PLACE = -1.5, THEATRE = -14, LANDING = -7, LOWER = -15;
  paving(out, -27.4, 27.4, -28, 22.6, 0, 6.5);
  flightZ(out, -27.4, 27.4, 22.6, 24.9, 0, -0.5, 3, PAVE);
  paving(out, -27.4, 27.4, 24.9, 30, -0.5, 6.5);
  paving(out, -55.6, 55.6, 30, 35.3, -0.5, 6.5);
  flightZ(out, -55.6, 55.6, 35.3, 37.3, -0.5, PLACE, 6, PAVE);
  paving(out, -45.5, 45.5, 37.3, 68, PLACE, 6.5);
  for (const double s : {-1.0, 1.0}) {
    auto X = [&](double a, double b) -> Pair { return s > 0 ? Pair{a, b} : Pair{-b, -a}; };
    { const Pair x = X(45.5, 55.6); paving(out, x[0], x[1], 37.3, 55, PLACE, 6.5); }
    { const Pair x = X(45.5, 52.5); flightZ(out, x[0], x[1], 55, 69.5, PLACE, LANDING, 19, PAVE); }
    { const Pair x = X(52.5, 55.6); block(out, x[0], x[1], 55, 82, DEEP, PLACE + 0.2, WALL); }
    { const Pair x = X(44.9, 45.5); block(out, x[0], x[1], 55, 69.5, DEEP, PLACE + 0.9, WALL); }
    balustrade(out, false, 55, 82, s * 54.05, PLACE + 0.2, stone);
    { const Pair x = X(42, 52.5); paving(out, x[0], x[1], 69.5, 82, LANDING, 4); }
    flightX(out, s * 42, s * 22, 69.5, 82, LANDING, THEATRE, 26, PAVE);
    { const Pair x = X(22, 55.6); block(out, x[0], x[1], 82, 82.8, DEEP, LANDING + 0.3, WALL); }
    for (double x = 24; x < 55; x += 3.4) { const Pair xx = X(x, x + 3.25); block(out, xx[0], xx[1], 82.8, 82.85, LOWER, LANDING, shade(WALL, std::fmod(x, 6.8) < 3.4 ? 0.96 : 1.02)); }
    { const Pair x = X(22, 55.6); balustrade(out, true, x[0], x[1], 82.4, LANDING + 0.3, stone); }
    { const Pair x = X(55.6, 56.2); block(out, x[0], x[1], 37.3, 82.8, DEEP, PLACE + 0.25, WALL); }
  }
  balustrade(out, true, -45.5, 45.5, 68.4, PLACE, stone);
  const double F = 69.5;
  block(out, -42, 42, 68, F - 0.6, THEATRE, PLACE, shade(WALL, 0.9));
  const int N = 12;
  for (int i = 0; i <= N; i++) {
    const double x = -22 + (44.0 * i) / N;
    block(out, x - 0.75, x + 0.75, F - 0.6, F + 0.8, THEATRE, -5.2, WALL);
    if (i == N) break;
    const double m = x + 44.0 / N / 2;
    block(out, m - 1.05, m + 1.05, F - 0.65, F - 0.5, THEATRE + 3.6, -5.6, GLASS);
    for (const double y : {-11.0, -8.2}) block(out, m - 1.05, m + 1.05, F - 0.5, F - 0.42, y - 0.06, y + 0.06, IRON);
    block(out, m - 0.95, m + 0.95, F - 0.5, F - 0.38, THEATRE, THEATRE + 3.4, {0.78, 0.6, 0.27});
    block(out, m - 0.05, m + 0.05, F - 0.38, F - 0.34, THEATRE, THEATRE + 3.4, {0.5, 0.38, 0.16});
  }
  block(out, -22.8, 22.8, F - 0.6, F + 0.9, -5.2, -4.8, shade(WALL, 1.04));
  for (int i = 0; i < 16; i++) {
    const double x = -22 + i * 2.75;
    block(out, x + 0.1, x + 2.65, F + 0.3, F + 0.55, -4.75, -2.6, shade(WALL, 1.02));
    block(out, x + 0.6, x + 2.15, F + 0.55, F + 0.75, -4.4, -2.95, shade(WALL, (i % 2) ? 0.86 : 0.92));
  }
  block(out, -23, 23, F - 0.6, F + 0.95, -2.6, PLACE, shade(WALL, 1.05));
  paving(out, -22, 22, F, 82, THEATRE, 4);
  flightZ(out, -22, 22, 82, 85.7, THEATRE, LOWER, 8, PAVE);
  paving(out, -45, 45, 85.7, 111, LOWER, 5);
  for (const double s : {-1.0, 1.0}) {
    block(out, s * 45 - 0.35, s * 45 + 0.35, 82.8, 111, DEEP, LOWER + 0.7, WALL);
    pipeRail(out, false, 83, 111, s * 45, LOWER + 0.7);
    block(out, s > 0 ? 22 : -45, s > 0 ? 45 : -22, 82.8, 85.7, DEEP, LOWER + 0.02, PAVE);
    block(out, s > 0 ? 7 : -45, s > 0 ? 45 : -7, 110.6, 111.3, DEEP, LOWER + 0.6, WALL);
    pipeRail(out, true, s > 0 ? 7 : -45, s > 0 ? 45 : -7, 110.95, LOWER + 0.6);
  }
  flightZ(out, -7, 7, 111, 115.5, LOWER, -16.5, 6, PAVE);
}

// :36
inline void trocaderoParvis(MeshBuilder& out, const Fit&) {
  const Rgb stone = hex("#e2d9c6");
  const Rgb gilt = {0.88, 0.7, 0.3};
  for (const double sx : {-1.0, 1.0}) {
    for (int i = 0; i < 4; i++) {
      const double x = sx * PARVIS_FIGURE_X;
      const double z = PARVIS_FIGURE_Z0 + i * PARVIS_FIGURE_DZ;
      block(out, x - 1.1, x + 1.1, z - 1.1, z + 1.1, 0, 0.35, shade(stone, 0.92));
      block(out, x - 0.85, x + 0.85, z - 0.85, z + 0.85, 0.35, 2.3, stone);
      block(out, x - 0.95, x + 0.95, z - 0.95, z + 0.95, 2.3, 2.5, shade(stone, 1.03));
      if (PARVIS_MODLY_FIGURES) continue;
      prism(out, x, z, 2.5, 4.3, 0.42, 8, gilt, FIXED_, 0.3);
      prism(out, x, z, 4.3, 5.0, 0.3, 8, gilt, FIXED_, 0.24);
      prism(out, x, z, 5.0, 5.35, 0.14, 8, gilt, FIXED_, 0.13);
      box(out, x - sx * 0.25, 5.2, z + ((i % 2) ? 0.2 : -0.2), 0.08, 0.45, 0.08, gilt, FIXED_);
    }
  }
  terraces(out, stone);
}
}  // namespace trocparvis_ts
}  // namespace lmf4
}  // namespace geo
