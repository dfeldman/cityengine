// landmarks/paris/monuments/minor/fontaine-alfred-stevens.ts — the screen-wall fountain (the builder the game's registry uses). `// :N`.
#pragma once
#include <algorithm>
#include <cmath>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "column.hpp"
#include "../mesh_builder.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "paris_lmt4_kit.hpp"

namespace geo {
namespace monuments_minor {
namespace fontaine_stevens_ts {
constexpr double HX = 5.2, HZ = 2.0;   // fontaine-alfred-stevens.ts:18
constexpr double WALL_Z = 0.7;
constexpr double WALL_T = 0.6;
constexpr double HALF_W = 5.0;
constexpr double FOOT_H = 1.9;
constexpr double WALL_H = 4.3;
constexpr double PAV_HW = 2.15;
constexpr double PAV_SHOULDER = 6.3;
constexpr double PAV_PROUD = 0.18;
constexpr double PANEL_X0 = 2.4, PANEL_X1 = 3.9, PANEL_Y0 = 2.45, PANEL_Y1 = 3.5;
constexpr double ARCH_HW = 1.1, ARCH_SPRING = 4.55;
constexpr double BASIN_R = 1.15, BASIN_H = 0.95, BASIN_Z = WALL_Z - 0.05;
constexpr double MASK_Y = 1.5;
constexpr double MASK_H = 1.3;
inline const Rgb FOOT = hex("#cdbf93");   // :36
inline const Rgb CREAM = hex("#e3dccb");
inline const Rgb PINK = hex("#c9a39c");
inline const Rgb STONE = hex("#d6d0c0");
inline const Rgb WATER = hex("#6d8d98");

// :45
inline void draw(MeshBuilder& q) {
  auto y = [](double v) { return plaza_common_ts::G + v; };
  const double zf = WALL_Z - WALL_T;
  const double zb = WALL_Z;
  block(q, -HALF_W, HALF_W, zf, zb, 0, y(FOOT_H), FOOT);   // :50
  block(q, -HALF_W - 0.05, HALF_W + 0.05, zf - 0.08, zb, y(FOOT_H), y(FOOT_H + 0.15), shade(FOOT, 0.92));
  block(q, -HALF_W, HALF_W, zf, zb, y(FOOT_H + 0.15), y(WALL_H), CREAM);
  block(q, -HALF_W - 0.08, HALF_W + 0.08, zf - 0.12, zb, y(WALL_H), y(WALL_H + 0.18), shade(CREAM, 0.95));
  for (const double s : {-1.0, 1.0}) {   // :55
    const double x0 = std::min(s * PANEL_X0, s * PANEL_X1), x1 = std::max(s * PANEL_X0, s * PANEL_X1);
    block(q, x0 - 0.1, x1 + 0.1, zf - 0.02, zf + 0.0, y(PANEL_Y0 - 0.1), y(PANEL_Y1 + 0.1), shade(CREAM, 0.85));
    block(q, x0, x1, zf - 0.03, zf + 0.0, y(PANEL_Y0), y(PANEL_Y1), PINK);
  }
  const double zp = zf - PAV_PROUD;   // :61
  block(q, -PAV_HW, PAV_HW, zp, zb, y(FOOT_H + 0.15), y(PAV_SHOULDER), CREAM);
  block(q, -PAV_HW - 0.12, PAV_HW + 0.12, zp - 0.1, zb, y(PAV_SHOULDER), y(PAV_SHOULDER + 0.2), STONE);
  for (const double s : {-1.0, 1.0}) block(q, s * (PAV_HW - 0.35) - 0.17, s * (PAV_HW - 0.35) + 0.17, zp - 0.06, zp, y(FOOT_H + 0.15), y(PAV_SHOULDER), STONE);
  const int N = 18;   // :66
  const double ph = 0.75;
  for (int i = 0; i < N; i++) {
    const double xa = -PAV_HW + (2 * PAV_HW * i) / N, xb = -PAV_HW + (2 * PAV_HW * (i + 1)) / N, xm = (xa + xb) / 2;
    const double t = 1 - (xm / PAV_HW) * (xm / PAV_HW);
    block(q, xa, xb, zp - 0.08, zb, y(PAV_SHOULDER + 0.2), y(PAV_SHOULDER + 0.2 + ph * std::sqrt(std::max(0.0, t))), STONE);
  }
  block(q, -0.3, 0.3, zp - 0.1, zp + 0.1, y(PAV_SHOULDER + 0.2 + ph), y(PAV_SHOULDER + 0.2 + ph + 0.55), STONE);   // :74
  block(q, -0.18, 0.18, zp - 0.14, zp + 0.1, y(PAV_SHOULDER + 0.2 + ph + 0.55), y(PAV_SHOULDER + 0.2 + ph + 0.8), shade(STONE, 1.03));
  for (const double s : {-1.0, 1.0}) column_ts::lathe(q, s * (PAV_HW - 0.15), zp + 0.1, {{0, y(PAV_SHOULDER + 0.2)}, {0.18, y(PAV_SHOULDER + 0.2)}, {0.12, y(PAV_SHOULDER + 0.5)}, {0.15, y(PAV_SHOULDER + 0.62)}, {0, y(PAV_SHOULDER + 0.7)}}, 10, STONE);
  const int N2 = 20;   // :78
  for (int i = 0; i < N2; i++) {
    const double xa = -ARCH_HW + (2 * ARCH_HW * i) / N2, xb = -ARCH_HW + (2 * ARCH_HW * (i + 1)) / N2, xm = (xa + xb) / 2;
    const double top = ARCH_SPRING + std::sqrt(std::max(0.0, ARCH_HW * ARCH_HW - xm * xm));
    block(q, xa, xb, zp - 0.03, zp, y(FOOT_H + 0.4), y(top), shade(CREAM, 0.93));
    block(q, xa, xb, zp - 0.07, zp - 0.03, y(top), y(top + 0.12), STONE);
  }
  for (const double s : {-1.0, 1.0}) block(q, s * ARCH_HW - (s > 0 ? 0 : 0.12), s * ARCH_HW + (s > 0 ? 0.12 : 0), zp - 0.07, zp - 0.03, y(FOOT_H + 0.4), y(ARCH_SPRING), STONE);
  mk_ts::PlaqueO pl;   // :86
  pl.x = 0; pl.z = zp - 0.03; pl.y0 = y(ARCH_SPRING + 0.35); pl.w = 0.55; pl.h = 0.3; pl.panel = shade(PINK, 1.05); pl.frame = STONE; pl.fw = 0.03; pl.letters = shade(STONE, 0.5); pl.lines = {0.8};
  mk_ts::plaque(q, pl);
  block(q, -0.75, 0.75, zp - 0.04, zb, y(MASK_Y - 0.1), y(MASK_Y + MASK_H), shade(STONE, 0.94));   // :88
  block(q, -0.85, 0.85, zp - 0.14, zb, y(MASK_Y + MASK_H), y(MASK_Y + MASK_H + 0.12), STONE);
  const int N3 = 10;   // :91
  for (int i = 0; i < N3; i++) {
    const double xa = -0.62 + (1.24 * i) / N3, xb = -0.62 + (1.24 * (i + 1)) / N3, xm = (xa + xb) / 2;
    const double top = 0.6 + std::sqrt(std::max(0.0, 0.62 * 0.62 - xm * xm));
    block(q, xa, xb, zp + 0.03, zp + 0.06, y(0.25), y(top), shade(FOOT, 0.55));
  }
  column_ts::lathe(q, 0, BASIN_Z, {{0.0, y(0)}, {BASIN_R * 0.75, y(0)}, {BASIN_R * 0.85, y(BASIN_H * 0.4)}, {BASIN_R, y(BASIN_H * 0.8)}, {BASIN_R * 1.05, y(BASIN_H)}, {BASIN_R * 0.86, y(BASIN_H + 0.03)}}, 24, STONE);   // :98
  column_ts::lathe(q, 0, BASIN_Z, {{0, y(BASIN_H - 0.12)}, {BASIN_R * 0.88, y(BASIN_H - 0.12)}}, 24, WATER);
}
}  // namespace fontaine_stevens_ts

// :102
inline void fontaineAlfredStevens(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, fontaine_stevens_ts::HX, fontaine_stevens_ts::HZ, fontaine_stevens_ts::draw); }
}  // namespace monuments_minor
}  // namespace geo
