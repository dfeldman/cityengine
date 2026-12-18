// lmT12b b: fountains/fontaine-alfred-stevens.ts (fontaineAlfredStevens). out.water pool goes to MeshBuilder.water.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace fontaine_alfred_stevens_ts {

constexpr double WALL_W = 10;
constexpr double WALL_T = 0.6;
constexpr double WALL_H = 5;
constexpr double BAND_H = 1.4;
constexpr double BAND_PROUD = 0.04;
constexpr double CORNICE_Y = 4.2;
constexpr double CORNICE_H = 0.3;
constexpr double CORNICE_PROUD = 0.22;
constexpr double PANEL_CX = 3.1;
constexpr double PANEL_W = 2.4;
constexpr double PANEL_Y0 = 1.4;
constexpr double PANEL_H = 2.0;
constexpr double PIL_W = 0.3;
constexpr double PIL_PROUD = 0.08;
constexpr double PIL_TOP = CORNICE_Y;
constexpr double AED_W = 3.2;
constexpr double AED_PROUD = 0.2;
constexpr double AED_H = 6.4;
constexpr double AED_PIL_W = 0.32;
constexpr double AED_PIL_PROUD = 0.08;
constexpr double ENTAB_H = 0.4;
constexpr double ENTAB_PROUD = 0.14;
constexpr double CROWN_RISE = 0.6;
constexpr double CROWN_STEPS = 12;
constexpr double CARTOUCHE_W = 0.5;
constexpr double CARTOUCHE_H = 0.4;
constexpr double NICHE_R = 1.0;
constexpr double NICHE_Y0 = 1.5;
constexpr double NICHE_SPRING = 4.5;
constexpr double ARCHIVOLT = 0.14;
constexpr double ARCH_STEPS = 14;
constexpr double PLAQUE_HW = 0.22;
constexpr double PLAQUE_HH = 0.12;
constexpr double PLAQUE_Y = 5.1;
constexpr double BLOCK_HW = 0.6;
constexpr double BLOCK_HZ = 0.32;
constexpr double BLOCK_Y0 = 0.25;
constexpr double BLOCK_STEP1 = 0.95;
constexpr double BLOCK_STEP2 = 1.5;
constexpr double BLOCK_CAP = 1.66;
constexpr double BLOCK_TOP = 1.8;
constexpr double MASK_Y = 1.15;
constexpr double MASK_HW = 0.16;
constexpr double MASK_HH = 0.2;
constexpr double BASIN_A = 1.3;
constexpr double BASIN_B = 0.7;
constexpr double RIM_W = 0.16;
constexpr double RIM_H = 0.5;
constexpr double WATER_DROP = 0.09;
constexpr double FLOOR_H = 0.2;
constexpr double BASIN_SIDES = 32;
constexpr double BASIN_BACK_GAP = 0.02;
inline const Rgb CREAM{0.86, 0.83, 0.74};
inline const Rgb CREAM_LIGHT{0.9, 0.88, 0.8};
inline const Rgb INFILL{0.84, 0.8, 0.68};
inline const Rgb OCHRE{0.74, 0.62, 0.38};
inline const Rgb PINK{0.78, 0.55, 0.52};
inline const Rgb STONE{0.72, 0.69, 0.62};
inline const Rgb STONE_DARK{0.5, 0.48, 0.43};
inline const Rgb WATER_FLOOR{0.38, 0.4, 0.36};

using V3 = std::array<double, 3>;
using V2 = std::array<double, 2>;
// :89 a front-facing (-z) slice between x0 and x1, from yb up to a curved top: y(x)
inline void frontStrips(MeshBuilder& out, double x0, double x1, double n, double z, double yb, const std::function<double(double)>& top, const Rgb& colour) {
  for (int i = 0; i < n; i++) {
    const double a = x0 + ((x1 - x0) * i) / n, b = x0 + ((x1 - x0) * (i + 1)) / n;
    out.quad({{V3{b, yb, z}, V3{a, yb, z}, V3{a, top(a), z}, V3{b, top(b), z}}}, V3{0, 0, -1}, UVQ, colour, FIXED);
  }
}
// :99 a curved-topped extrusion between zf (front) and zb (back)
inline void archSlab(MeshBuilder& out, double x0, double x1, double n, double zf, double zb, double yb, const std::function<double(double)>& top, const Rgb& colour, const Rgb& topColour) {
  frontStrips(out, x0, x1, n, zf, yb, top, colour);
  for (int i = 0; i < n; i++) {
    const double a = x0 + ((x1 - x0) * i) / n, b = x0 + ((x1 - x0) * (i + 1)) / n;
    const double ya = top(a), yb2 = top(b);
    const double nx = -(yb2 - ya), ny = b - a;
    const double l = jsHypot({nx, ny}) != 0 ? jsHypot({nx, ny}) : 1;
    out.quad({{V3{a, ya, zb}, V3{b, yb2, zb}, V3{b, yb2, zf}, V3{a, ya, zf}}}, V3{nx / l, ny / l, 0}, UVQ, topColour, FIXED);
  }
}
inline V2 ellipsePt(double cx, double cz, double A, double B, double a) { return {cx + jsSin(a) * A, cz + jsCos(a) * B}; }
}  // namespace fontaine_alfred_stevens_ts

inline void fontaineAlfredStevens(MeshBuilder& out, const Fit&) {  // fontaine-alfred-stevens.ts:118
  using namespace fontaine_alfred_stevens_ts;
  const double zf = -WALL_T / 2, zb = WALL_T / 2;
  box(out, 0, WALL_H / 2, 0, WALL_W / 2, WALL_H / 2, WALL_T / 2, CREAM, FIXED);
  box(out, 0, BAND_H / 2, zf - BAND_PROUD / 2, WALL_W / 2, BAND_H / 2, BAND_PROUD / 2, OCHRE, FIXED);
  const double sideHalf = WALL_W / 2, aedHalf = AED_W / 2, corniceHalf = (sideHalf - aedHalf) / 2;
  for (int s : {-1, 1}) {
    box(out, s * (aedHalf + corniceHalf), CORNICE_Y + CORNICE_H / 2, zf - CORNICE_PROUD / 2 + 0.0, corniceHalf, CORNICE_H / 2, CORNICE_PROUD / 2 + WALL_T / 2, CREAM_LIGHT);
    box(out, s * (aedHalf + corniceHalf), CORNICE_Y - 0.04, zf - CORNICE_PROUD * 0.4, corniceHalf, 0.04, CORNICE_PROUD * 0.4, STONE_DARK);
  }
  for (int s : {-1, 1}) {
    box(out, s * PANEL_CX, PANEL_Y0 + PANEL_H / 2, zf - 0.01, PANEL_W / 2, PANEL_H / 2, 0.01, PINK, FIXED);
    for (int e : {-1, 1}) {
      const double px = s * PANEL_CX + e * (PANEL_W / 2 + PIL_W / 2);
      const double h = PIL_TOP - BAND_H;
      box(out, px, BAND_H + h / 2, zf - PIL_PROUD / 2, PIL_W / 2, h / 2, PIL_PROUD / 2, CREAM_LIGHT, FIXED);
    }
    box(out, s * PANEL_CX, PANEL_Y0 - 0.05, zf - 0.04, PANEL_W / 2 + 0.05, 0.05, 0.04, CREAM_LIGHT, FIXED);
    box(out, s * PANEL_CX, PANEL_Y0 + PANEL_H + 0.05, zf - 0.04, PANEL_W / 2 + 0.05, 0.05, 0.04, CREAM_LIGHT, FIXED);
  }
  const double azf = zf - AED_PROUD;
  box(out, 0, AED_H / 2, (azf + zb) / 2, aedHalf, AED_H / 2, (zb - azf) / 2, CREAM, FIXED);
  for (int s : {-1, 1}) {
    box(out, s * (aedHalf - AED_PIL_W / 2), (AED_H - ENTAB_H) / 2, azf - AED_PIL_PROUD / 2, AED_PIL_W / 2, (AED_H - ENTAB_H) / 2, AED_PIL_PROUD / 2, CREAM_LIGHT);
  }
  box(out, 0, AED_H - ENTAB_H / 2, azf - ENTAB_PROUD / 2, aedHalf + 0.06, ENTAB_H / 2, ENTAB_PROUD / 2, CREAM_LIGHT, FIXED);
  const double chord = aedHalf + 0.06;
  auto crownTop = [&](double x) { return AED_H + CROWN_RISE * (1 - std::pow(x / chord, 2)); };
  archSlab(out, -chord, chord, CROWN_STEPS, azf - 0.06, zb, AED_H, crownTop, CREAM_LIGHT, STONE);
  const double cy = AED_H + CROWN_RISE;
  box(out, 0, cy + CARTOUCHE_H / 2, azf - 0.06, CARTOUCHE_W / 2, CARTOUCHE_H / 2, 0.1, STONE, FIXED);
  box(out, 0, cy + CARTOUCHE_H * 0.55, azf - 0.18, CARTOUCHE_W * 0.22, CARTOUCHE_H * 0.22, 0.04, STONE_DARK, FIXED);
  box(out, 0, cy + CARTOUCHE_H + 0.05, azf - 0.06, CARTOUCHE_W * 0.3, 0.05, 0.08, STONE, FIXED);
  const double nz = azf - 0.012;
  auto archTop = [](double r) { return [r](double x) { return NICHE_SPRING + std::sqrt(jsMax(0, r * r - x * x)); }; };
  const double rOut = NICHE_R + ARCHIVOLT;
  frontStrips(out, -rOut, rOut, ARCH_STEPS * 2, nz, NICHE_Y0 - ARCHIVOLT, archTop(rOut), CREAM_LIGHT);
  frontStrips(out, -NICHE_R, NICHE_R, ARCH_STEPS * 2, nz - 0.012, NICHE_Y0, archTop(NICHE_R), INFILL);
  box(out, 0, PLAQUE_Y, nz - 0.03, PLAQUE_HW, PLAQUE_HH, 0.015, STONE, FIXED);
  const double bz = azf - BLOCK_HZ;
  box(out, 0, (BLOCK_Y0 + BLOCK_STEP1) / 2, bz, BLOCK_HW, (BLOCK_STEP1 - BLOCK_Y0) / 2, BLOCK_HZ, STONE, FIXED);
  box(out, 0, (BLOCK_STEP1 + BLOCK_STEP2) / 2, bz, BLOCK_HW * 0.75, (BLOCK_STEP2 - BLOCK_STEP1) / 2, BLOCK_HZ * 0.8, STONE, FIXED);
  box(out, 0, (BLOCK_STEP2 + BLOCK_CAP) / 2, bz, BLOCK_HW * 0.92, (BLOCK_CAP - BLOCK_STEP2) / 2, BLOCK_HZ * 0.95, CREAM_LIGHT, FIXED);
  box(out, 0, (BLOCK_CAP + BLOCK_TOP) / 2, bz, BLOCK_HW * 0.4, (BLOCK_TOP - BLOCK_CAP) / 2, BLOCK_HZ * 0.5, STONE, FIXED);
  const double mz = bz - BLOCK_HZ * 0.8 - 0.02;
  box(out, 0, MASK_Y, mz, MASK_HW, MASK_HH, 0.03, STONE_DARK, FIXED);
  for (int e : {-1, 1}) box(out, e * MASK_HW * 0.45, MASK_Y + MASK_HH * 0.3, mz - 0.03, 0.03, 0.025, 0.012, CREAM_LIGHT, FIXED);
  box(out, 0, MASK_Y - MASK_HH * 0.4, mz - 0.03, MASK_HW * 0.4, 0.03, 0.012, CREAM_LIGHT, FIXED);
  const double cz = azf - BASIN_B - BASIN_BACK_GAP;
  const double Ai = BASIN_A - RIM_W, Bi = BASIN_B - RIM_W;
  for (int i = 0; i < BASIN_SIDES; i++) {
    const double a0 = (double(i) / BASIN_SIDES) * M_PI * 2, a1 = (double(i + 1) / BASIN_SIDES) * M_PI * 2, am = (a0 + a1) / 2;
    const V2 o0 = ellipsePt(0, cz, BASIN_A, BASIN_B, a0), o1 = ellipsePt(0, cz, BASIN_A, BASIN_B, a1);
    const V2 i0 = ellipsePt(0, cz, Ai, Bi, a0), i1 = ellipsePt(0, cz, Ai, Bi, a1);
    out.quad({{V3{o0[0], 0, o0[1]}, V3{o1[0], 0, o1[1]}, V3{o1[0], RIM_H, o1[1]}, V3{o0[0], RIM_H, o0[1]}}}, V3{jsSin(am) / BASIN_A, 0, jsCos(am) / BASIN_B}, UVQ, STONE, FIXED);
    out.quad({{V3{i1[0], FLOOR_H, i1[1]}, V3{i0[0], FLOOR_H, i0[1]}, V3{i0[0], RIM_H, i0[1]}, V3{i1[0], RIM_H, i1[1]}}}, V3{-jsSin(am) / BASIN_A, 0, -jsCos(am) / BASIN_B}, UVQ, STONE_DARK, FIXED);
    out.quad({{V3{o0[0], RIM_H, o0[1]}, V3{o1[0], RIM_H, o1[1]}, V3{i1[0], RIM_H, i1[1]}, V3{i0[0], RIM_H, i0[1]}}}, V3{0, 1, 0}, UVQ, CREAM_LIGHT, FIXED);
    out.quad({{V3{i0[0], FLOOR_H, i0[1]}, V3{i1[0], FLOOR_H, i1[1]}, V3{0, FLOOR_H, cz}, V3{0, FLOOR_H, cz}}}, V3{0, 1, 0}, UVQ, WATER_FLOOR, FIXED);
  }
  {  // :209 water just below the rim
    std::vector<P2> wr;
    for (int i = 0; i < BASIN_SIDES; i++) { const V2 p = ellipsePt(0, cz, Ai, Bi, (double(i) / BASIN_SIDES) * M_PI * 2); wr.push_back({p[0], p[1]}); }
    out.water.push_back(water::poolF(wr, RIM_H - WATER_DROP));
  }
}
}  // namespace geo
