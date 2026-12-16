// landmarks/paris/palaces/tokyo.ts — tokyoParvis (the Palais de Tokyo's parvis: the peristyle, the portico on the avenue, the
// terraces falling to the Seine with the pool, and Bourdelle's France). Line-by-line; `// tokyo.ts:N`.
#pragma once
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace tokyoParvis_ts {

// tokyo.ts:6 — constants
constexpr double FIXED = 0;

// tokyo.ts:36 draw
inline void draw(MeshBuilder& out, const std::vector<double>& lv) {
  const palaces::Pal p = palaces::palette("#bdb6a3");
  const Rgb pier = shade(p.stone, 1.03);
  const double u = lv[0];
  const double h = 13.2 + u;
  // tokyo.ts:41 col
  auto col = [&](double x, double z) { block(out, x - 0.5, x + 0.5, z - 0.5, z + 0.5, u - 0.3, h, pier); };
  // ---- the peristyle: down both sides and across the head of the court, as OSM maps the columns (tokyo.ts:42-45)
  const std::vector<double> zs{-2.65, -6.7, -10.75, -14.8, -18.8, -22.9};
  for (const double z : zs) { col(-13.4, z); col(14.2, z); }
  for (const double x : {-13.4, -9.4, -5.5, -1.55, 2.3, 6.3, 10.2, 14.2}) col(x, -27.0);
  // its roof back to the wings' faces, the attic band over the columns (tokyo.ts:46-47)
  palaces::slab(out, palaces::pts({-16.85, -2.1, -12.85, -2.1, -12.85, -26.45, 13.65, -26.45, 13.65, -2.1, 17.95, -2.1, 17.95, -30.4, -16.85, -30.4}), h, h + 1.6, p.stone);
  // ---- the portico on the avenue, its columns on the avenue's slant, between the wings' ends (tokyo.ts:48-52)
  const std::vector<std::array<double, 2>> front{{-9.15, -39.55}, {-5.5, -39.6}, {-1.85, -40.05}, {1.75, -41.0}, {5.15, -42.2}, {8.4, -43.75}};
  for (const auto& f : front) col(f[0], f[1]);
  palaces::slab(out, palaces::pts({-13.2, -30.4, 13.8, -30.4, 13.8, -34.4, 9.5, -34.5, 9.5, -40.2, 9.1, -44.6, -8.9, -40.3, -8.9, -34.6, -13.1, -34.5}), h, h + 1.6, p.stone);
  block(out, -13, 13.6, -34.4, -30.4, u - 0.3, u, shade(p.stone, 0.95));  // its floor (tokyo.ts:52)
  block(out, -8.8, 9.4, -39.4, -34.4, u - 0.3, u, shade(p.stone, 0.95));  // tokyo.ts:53
  // ---- the terraces stepping down the court toward the river, the pool on the lowest, the steps between (tokyo.ts:54-63)
  const std::vector<std::array<double, 3>> steps{{-30.4, -8, lv[0]}, {-8, 14, lv[1]}, {14, 48, lv[2]}};  // tokyo.ts:55
  for (const auto& s : steps) block(out, -16.6, 16.6, s[0], s[1], s[2] - 0.3, s[2], shade(p.stone, 0.95));  // tokyo.ts:56
  const std::vector<std::array<double, 3>> rises{{-8, lv[0], lv[1]}, {14, lv[1], lv[2]}};  // tokyo.ts:57
  for (const auto& r : rises) {
    const double z = r[0], ya = r[1], yb = r[2];
    for (int i = 0; i < 6; i++) block(out, -10, 10, z + i * 0.45, z + (i + 1) * 0.45, yb - 0.3, ya - ((ya - yb) * i) / 6, shade(p.stone, 0.9));  // tokyo.ts:58
  }
  const double w = lv[2];  // tokyo.ts:60
  block(out, -9, 9, 20, 44, w, w + 0.1, {0.32, 0.44, 0.48});  // the pool (tokyo.ts:61)
  for (const double x : {-9.2, 9.2}) block(out, x - 0.2, x + 0.2, 20, 44, w, w + 0.5, p.trim);  // tokyo.ts:62
  for (const double z : {20.0, 44.0}) block(out, -9.2, 9.2, z - 0.2, z + 0.2, w, w + 0.5, p.trim);  // tokyo.ts:63
  // Bourdelle's France on the upper terrace (tokyo.ts:64-67)
  block(out, -1.2, 1.2, -20, -17.6, u, u + 3.2, p.trim);  // tokyo.ts:65
  box(out, 0, u + 6.4, -18.8, 0.5, 3.2, 0.45, {0.24, 0.3, 0.26}, FIXED);  // tokyo.ts:66
  box(out, 0.6, u + 9.2, -18.8, 0.12, 2.4, 0.12, {0.24, 0.3, 0.26}, FIXED);  // her spear (tokyo.ts:67)
}

}  // namespace tokyoParvis_ts

// tokyo.ts:30 tokyoParvis
inline void tokyoParvis(MeshBuilder& out, const Fit& fit) {
  // the court falls toward the river: each terrace stands on the ground measured under it, where the loader measured
  // it; otherwise on the design levels, the river terrace the datum (tokyo.ts:30-33)
  const std::vector<double> design{3.4, 1.8, 0};
  auto level = [&](int i, double z) -> double { return fit.groundAt ? fit.groundAt(0, z) : design[(size_t)i]; };
  tokyoParvis_ts::draw(out, {level(0, -20), level(1, 3), level(2, 31)});
}

}  // namespace geo
