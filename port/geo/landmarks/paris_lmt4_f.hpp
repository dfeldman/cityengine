// landmarks/paris/monuments/minor/: fontaine-dejean, fontaine-gavarni, fontaine-grenelle. Uses paris_lmt4_kit.hpp (geo::mk_ts).
#pragma once
#include "paris_lmt4_kit.hpp"
#include "column.hpp"

namespace geo {

// ---- fontaine-dejean.ts
namespace fontaine_dejean_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.6, HZ = 1.6;
constexpr double OCT = (PI * 7) / 8;
constexpr double STEP_R = 1.05, STEP_H = 0.1, BASE_R = 0.56, BASE_TOP = 1.05, FRIEZE_TOP = 1.3, SHELL_X = 0.8, SHELL_Y = 1.1, SHELL_R = 0.42, NECK_TOP = 1.6, BOWL_TOP = 2.05;
constexpr double SHAFT_R0 = 0.4, SHAFT_R1 = 0.33, SHAFT_TOP = 3.0, MED_Y = 2.52, MED_A = 0.19, MED_B = 0.25, SPHERE_Y = 3.5, SPHERE_R = 0.14;
inline double shaftR(double y) { return SHAFT_R0 + (SHAFT_R1 - SHAFT_R0) * ((y - BOWL_TOP) / (SHAFT_TOP - BOWL_TOP)); }
inline void oval(MeshBuilder& q, double x, double z, double yc, double a, double b, double d, const Rgb& c) {
  const int N = 14;
  for (int i = 0; i < N; i++) {
    const double t0 = -1 + (2.0 * i) / N, t1 = -1 + (2.0 * (i + 1)) / N;
    const double tm = (t0 + t1) / 2;
    const double w = a * std::sqrt(jsMax(0.0, 1 - tm * tm));
    block(q, x - w, x + w, z - d, z, yc + t0 * b, yc + t1 * b, c);
  }
}
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#c9c0ab"), PALE = hex("#d6cdb8"), DARK = hex("#a89f8b"), WATER = hex("#6d93a0"), STEPC = hex("#b4ac9a");
  const double AP = jsCos(PI / 8);
  auto y = [](double v) { return G + v; };
  prism(q, 0, 0, 0, y(STEP_H), STEP_R, 8, STEPC, FIXED, STEP_R, true, OCT);
  prism(q, 0, 0, y(STEP_H), y(0.3), BASE_R * 1.1, 8, DARK, FIXED, BASE_R * 1.1, true, OCT);
  prism(q, 0, 0, y(0.3), y(BASE_TOP), BASE_R, 8, STONE, FIXED, BASE_R * 0.96, true, OCT);
  prism(q, 0, 0, y(BASE_TOP), y(FRIEZE_TOP), BASE_R * 1.07, 8, PALE, FIXED, BASE_R * 1.07, true, OCT);
  for (int k = 0; k < 16; k++) {
    const double a = (double(k) / 16) * PI * 2 + 0.2;
    const double r = BASE_R * 1.07 * AP + 0.01;
    block(q, jsSin(a) * r - 0.025, jsSin(a) * r + 0.025, -jsCos(a) * r * 0 + jsCos(a) * r - 0.025, jsCos(a) * r + 0.025, y(BASE_TOP + 0.04), y(FRIEZE_TOP - 0.04), DARK);
  }
  for (int sx : {-1, 1}) {
    const double cx = sx * SHELL_X;
    { FountainBowlO fb; fb.depth = 0.2; fb.stem = 0.12; fb.body = PALE; fb.water = WATER; fb.sides = 12; fountainBowl(q, cx, 0, y(SHELL_Y), SHELL_R, fb); }
    block(q, sx * (SHELL_X + SHELL_R - 0.03) - 0.07, sx * (SHELL_X + SHELL_R - 0.03) + 0.07, -0.18, 0.18, y(SHELL_Y + 0.14), y(SHELL_Y + 0.32), PALE);
    block(q, jsMin(0.0, sx * 0.4), jsMax(0.0, sx * 0.4) + sx * 0.12 * 0, -0.1, 0.1, y(SHELL_Y - 0.02), y(SHELL_Y + 0.1), STONE);
  }
  prism(q, 0, 0, y(FRIEZE_TOP), y(NECK_TOP), BASE_R * 0.9, 8, STONE, FIXED, 0.42, true, OCT);
  column_ts::lathe(q, 0, 0, {{0.42, y(NECK_TOP)}, {0.56, y(NECK_TOP + 0.12)}, {0.58, y(NECK_TOP + 0.3)}, {0.5, y(BOWL_TOP - 0.05)}, {0.42, y(BOWL_TOP)}}, 24, PALE);
  prism(q, 0, 0, y(BOWL_TOP), y(SHAFT_TOP), SHAFT_R0, 8, STONE, FIXED, SHAFT_R1, true, OCT);
  const double zf = -shaftR(MED_Y) * AP;
  oval(q, 0, zf, y(MED_Y), MED_A + 0.04, MED_B + 0.04, 0.03, DARK);
  oval(q, 0, zf - 0.03, y(MED_Y), MED_A, MED_B, 0.015, shade(PALE, 1.05));
  oval(q, 0, zf - 0.045, y(MED_Y + 0.03), MED_A * 0.55, MED_B * 0.6, 0.03, PALE);
  const double zp = -shaftR(MED_Y - MED_B - 0.2) * AP;
  { PlaqueO p; p.x = 0; p.z = zp; p.y0 = y(MED_Y - MED_B - 0.4); p.w = 0.5; p.h = 0.28; p.panel = shade(PALE, 1.03); p.frame = DARK; p.fw = 0.03; p.letters = shade(STONE, 0.55); p.lines = {0.9, 0.95, 0.9, 0.7}; plaque(q, p); }
  prism(q, 0, 0, y(SHAFT_TOP), y(SHAFT_TOP + 0.08), 0.5, 8, DARK, FIXED, 0.5, true, OCT);
  prism(q, 0, 0, y(SHAFT_TOP + 0.08), y(SHAFT_TOP + 0.2), 0.45, 8, PALE, FIXED, 0.3, true, OCT);
  column_ts::lathe(q, 0, 0, {{0.0, y(SHAFT_TOP + 0.2)}, {0.2, y(SHAFT_TOP + 0.2)}, {0.24, y(SHAFT_TOP + 0.32)}, {0.16, y(SHAFT_TOP + 0.4)}, {0.09, y(SHAFT_TOP + 0.46)}, {0.0, y(SHAFT_TOP + 0.46)}}, 16, STONE);
  const double sy = SPHERE_Y;
  column_ts::lathe(q, 0, 0, {{0.0, y(sy - SPHERE_R)}, {SPHERE_R * 0.7, y(sy - SPHERE_R * 0.7)}, {SPHERE_R, y(sy)}, {SPHERE_R * 0.7, y(sy + SPHERE_R * 0.7)}, {0.0, y(sy + SPHERE_R)}}, 16, PALE);
}
}  // namespace
inline void fontaineDejean(MeshBuilder& out, const Fit& fit) { using namespace fontaine_dejean_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-gavarni.ts
namespace fontaine_gavarni_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.6, HZ = 3.6;
constexpr double RING_R = 3.3, RAIL_R = 2.7, RAIL_H = 1.0, BASIN_R = 1.95, BASIN_H = 0.5, PLINTH_W = 0.95, PLINTH_Y0 = 0.3, PLINTH_Y1 = 1.85, COR1 = 2.0;
constexpr double SHAFT_Y1 = 5.5, SHAFT_R0 = 0.52, SHAFT_R1 = 0.47, FRIEZE_Y1 = 5.95, CORN_Y1 = 6.1, MASK_Y = 1.15;
inline void railing(MeshBuilder& q) {
  const Rgb IRON = hex("#26302c");
  const int n = 64;
  for (int i = 0; i < n; i++) {
    const double a = (double(i) / n) * PI * 2, b = (double(i + 1) / n) * PI * 2;
    const double x = jsSin(a) * RAIL_R, z = jsCos(a) * RAIL_R;
    block(q, x - 0.012, x + 0.012, z - 0.012, z + 0.012, G, G + RAIL_H, IRON);
    for (double h : {0.12, RAIL_H - 0.05}) {
      const double x1 = jsSin(b) * RAIL_R, z1 = jsCos(b) * RAIL_R;
      block(q, jsMin(x, x1) - 0.012, jsMax(x, x1) + 0.012, jsMin(z, z1) - 0.012, jsMax(z, z1) + 0.012, G + h, G + h + 0.03, IRON);
    }
    if (i % 4 == 0) block(q, x - 0.03, x + 0.03, z - 0.03, z + 0.03, G + RAIL_H, G + RAIL_H + 0.08, IRON);
  }
}
inline void carnival(MeshBuilder& q) {
  const Rgb STONE = hex("#cdc6b4"), PALE = hex("#d9d2bf"), DARK = hex("#aaa290");
  auto y = [](double v) { return G + v; };
  const double zf = -SHAFT_R0 * 0.93;
  auto lump = [&](double cx, double cz, double y0, double h, double r, const Rgb& c) {
    column_ts::lathe(q, cx, cz, {{0, y(y0)}, {r * 0.8, y(y0 + h * 0.1)}, {r, y(y0 + h * 0.5)}, {r * 0.7, y(y0 + h * 0.9)}, {0, y(y0 + h)}}, 10, c);
  };
  lump(-0.05, zf - 0.06, 2.5, 1.0, 0.2, STONE);
  lump(-0.15, zf - 0.05, 2.4, 0.55, 0.07, DARK);
  lump(0.05, zf - 0.05, 2.4, 0.55, 0.07, DARK);
  lump(-0.05, zf - 0.09, 3.3, 0.22, 0.1, PALE);
  prism(q, -0.05, zf - 0.09, y(3.2), y(3.28), 0.17, 12, PALE, FIXED, 0.17, true);
  prism(q, -0.02, zf - 0.09, y(3.5), y(3.78), 0.12, 10, DARK, FIXED, 0.02, true);
  lump(0.3, zf - 0.04, 2.6, 0.55, 0.12, STONE);
  lump(0.3, zf - 0.06, 3.1, 0.14, 0.07, PALE);
  lump(-0.32, zf - 0.03, 3.0, 0.3, 0.09, DARK);
}
inline void mask(MeshBuilder& q, double dir) {
  const Rgb BRONZE = hex("#5a6e4e");
  auto y = [](double v) { return G + v; };
  const double x0 = dir * (PLINTH_W + 0.01), x1 = dir * (PLINTH_W + 0.07), x2 = dir * (PLINTH_W + 0.13);
  auto bx = [&](double a, double b, double z0, double z1, double y0, double y1) { block(q, jsMin(a, b), jsMax(a, b), z0, z1, y(y0), y(y1), BRONZE); };
  bx(x0, x1, -0.15, 0.15, MASK_Y - 0.17, MASK_Y + 0.17);
  bx(x1, x2, -0.03, 0.03, MASK_Y - 0.08, MASK_Y + 0.06);
  bx(x1, x2, -0.14, 0.14, MASK_Y + 0.07, MASK_Y + 0.11);
  bx(x1, x2, -0.06, 0.06, MASK_Y - 0.14, MASK_Y - 0.08);
}
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#cdc6b4"), PALE = hex("#d9d2bf"), DARK = hex("#aaa290"), WATER = hex("#6d93a0"), STEPC = hex("#b6ae9c");
  auto y = [](double v) { return G + v; };
  prism(q, 0, 0, G, y(0.1), RING_R, 32, STEPC, FIXED, RING_R, true);
  steppedBase(q, 0, 0, y(0.1), {{2.4, 0.1}}, STEPC, true);
  { RoundBasinO o; o.rim = 0.3; o.depth = BASIN_H - 0.2; o.lip = 0.06; o.stone = STONE; o.water = WATER; o.sides = 32; roundBasin(q, 0, 0, y(0.2), BASIN_R, o); }
  block(q, -PLINTH_W - 0.12, PLINTH_W + 0.12, -PLINTH_W - 0.12, PLINTH_W + 0.12, y(PLINTH_Y0), y(0.7), DARK);
  block(q, -PLINTH_W, PLINTH_W, -PLINTH_W, PLINTH_W, y(0.7), y(PLINTH_Y1), STONE);
  block(q, -PLINTH_W - 0.1, PLINTH_W + 0.1, -PLINTH_W - 0.1, PLINTH_W + 0.1, y(PLINTH_Y1), y(PLINTH_Y1 + 0.08), PALE);
  block(q, -PLINTH_W - 0.04, PLINTH_W + 0.04, -PLINTH_W - 0.04, PLINTH_W + 0.04, y(PLINTH_Y1 + 0.08), y(COR1), DARK);
  { PlaqueO p; p.x = 0; p.z = -PLINTH_W - 0.001; p.y0 = y(1.1); p.w = 0.9; p.h = 0.5; p.panel = shade(PALE, 1.03); p.frame = DARK; p.fw = 0.04; p.letters = shade(STONE, 0.55); p.lines = {0.9, 0.7, 0.8}; plaque(q, p); }
  for (int sx : {-1, 1}) block(q, sx * (PLINTH_W + 0.02) - 0.02, sx * (PLINTH_W + 0.02) + 0.02, -0.3, 0.3, y(MASK_Y - 0.2), y(MASK_Y + 0.5), DARK);
  prism(q, 0, 0, y(COR1), y(COR1 + 0.15), SHAFT_R0 * 1.18, 24, DARK, FIXED, SHAFT_R0 * 1.18, true);
  prism(q, 0, 0, y(COR1 + 0.15), y(SHAFT_Y1), SHAFT_R0, 24, STONE, FIXED, SHAFT_R1, true);
  column_ts::lathe(q, 0, 0, {{SHAFT_R1, y(SHAFT_Y1)}, {SHAFT_R1 * 1.2, y(SHAFT_Y1 + 0.04)}, {SHAFT_R1 * 1.18, y(SHAFT_Y1 + 0.1)}, {SHAFT_R1 * 1.12, y(SHAFT_Y1 + 0.14)}}, 24, PALE);
  prism(q, 0, 0, y(SHAFT_Y1 + 0.14), y(FRIEZE_Y1), SHAFT_R1 * 1.12, 24, PALE, FIXED, SHAFT_R1 * 1.12, true);
  for (int k = 0; k < 14; k++) {
    const double a = (double(k) / 14) * PI * 2, r = SHAFT_R1 * 1.12;
    block(q, jsSin(a) * r - 0.04, jsSin(a) * r + 0.04, jsCos(a) * r - 0.04, jsCos(a) * r + 0.04, y(SHAFT_Y1 + 0.24), y(FRIEZE_Y1 - 0.12), DARK);
  }
  prism(q, 0, 0, y(FRIEZE_Y1), y(CORN_Y1), SHAFT_R1 * 1.35, 24, DARK, FIXED, SHAFT_R1 * 1.35, true);
  carnival(q);
  mask(q, -1);
  mask(q, 1);
  railing(q);
}
}  // namespace
inline void fontaineGavarni(MeshBuilder& out, const Fit& fit) { using namespace fontaine_gavarni_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-grenelle.ts
namespace fontaine_grenelle_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.7, HZ = 1.7;
constexpr double RING_R = 1.7, RING_H = 0.4, RING_T = 0.2, PL_H = 1.05, PL_TOP = 1.2, SH_H = 0.8, SH_TOP = 3.15, COL_R = 0.15, COL_BASE = 1.3, CAP_TOP = 3.4;
constexpr double FRIEZE_TOP = 3.7, CORNICE_TOP = 3.95, ROOF_TOP = 4.55, BALL_R = 0.17, MED_Y = 2.3, MED_A = 0.27, MED_B = 0.34, MASK_Y = 0.55;
constexpr double SQRT2 = 1.4142135623730951;
inline void oval(MeshBuilder& q, char ax, double s, double w, double yc, double a, double b, double d, const Rgb& c) {
  const int N = 14;
  for (int i = 0; i < N; i++) {
    const double t0 = -1 + (2.0 * i) / N, t1 = -1 + (2.0 * (i + 1)) / N;
    const double tm = (t0 + t1) / 2;
    const double hw = a * std::sqrt(jsMax(0.0, 1 - tm * tm));
    const double y0 = yc + t0 * b, y1 = yc + t1 * b;
    if (ax == 'z') block(q, -hw, hw, s < 0 ? s * w - d : s * w, s < 0 ? s * w : s * w + d, y0, y1, c);
    else block(q, s < 0 ? s * w - d : s * w, s < 0 ? s * w : s * w + d, -hw, hw, y0, y1, c);
  }
}
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#c4baa3"), PALE = hex("#d3cab5"), DARK = hex("#a39a86"), SOIL = hex("#5b4a38"), GREEN = hex("#52703c"), WATER = hex("#6d93a0"), BRONZE = hex("#3f4a3c");
  auto y = [](double v) { return G + v; };
  column_ts::lathe(q, 0, 0, {{RING_R, y(0)}, {RING_R, y(RING_H)}, {RING_R - RING_T, y(RING_H)}, {RING_R - RING_T, y(0.1)}}, 28, DARK);
  prism(q, 0, 0, y(0.08), y(0.18), RING_R - RING_T, 20, SOIL, FIXED, RING_R - RING_T, true);
  for (int k = 0; k < 14; k++) {
    const double a = (double(k) / 14) * PI * 2 + 0.3;
    const double r = 1.25 + (k % 3) * 0.08;
    prism(q, jsSin(a) * r, jsCos(a) * r, y(0.18), y(0.4 + (k % 2) * 0.1), 0.12, 5, GREEN, FIXED, 0.03, true);
  }
  block(q, -PL_H - 0.1, PL_H + 0.1, -PL_H - 0.1, PL_H + 0.1, y(0.15), y(0.3), DARK);
  block(q, -PL_H, PL_H, -PL_H, PL_H, y(0.3), y(PL_TOP - 0.12), STONE);
  block(q, -PL_H - 0.06, PL_H + 0.06, -PL_H - 0.06, PL_H + 0.06, y(PL_TOP - 0.12), y(PL_TOP), PALE);
  block(q, -0.3, 0.3, -PL_H - 0.03, -PL_H, y(MASK_Y - 0.28), y(MASK_Y + 0.3), DARK);
  block(q, -0.3, 0.3, -PL_H - 0.28, -PL_H, y(MASK_Y - 0.4), y(MASK_Y - 0.28), PALE);
  block(q, -0.24, 0.24, -PL_H - 0.24, -PL_H, y(MASK_Y - 0.28), y(MASK_Y - 0.25), WATER);
  const double mz = -PL_H - 0.03, my = y(MASK_Y);
  column_ts::lathe(q, 0, mz - 0.01, {{0, my - 0.15}, {0.09, my - 0.1}, {0.12, my}, {0.1, my + 0.09}, {0.0, my + 0.14}}, 12, BRONZE);
  for (int k = 0; k < 7; k++) {
    const double a = -PI * 0.1 + (double(k) / 6) * PI * 1.2 - PI * 0.05;
    block(q, jsCos(a) * 0.13 - 0.025, jsCos(a) * 0.13 + 0.025, mz - 0.07, mz - 0.01, my + 0.04 + jsSin(a) * 0.12, my + 0.12 + jsSin(a) * 0.12, BRONZE);
  }
  block(q, -0.1, 0.1, mz - 0.05, mz - 0.01, my - 0.26, my - 0.14, BRONZE);
  block(q, -SH_H, SH_H, -SH_H, SH_H, y(PL_TOP), y(SH_TOP), STONE);
  for (int c = 0; c < 9; c++) {
    const double yc = PL_TOP + 0.2 + c * 0.2;
    if (yc > MED_Y - 0.4 && yc < MED_Y + 0.4) continue;
    const double h = SH_H + 0.012;
    block(q, -h, h, -h, h, y(yc), y(yc) + 0.014, DARK);
  }
  for (int sx : {-1, 1}) for (int sz : {-1, 1}) {
    const double cx = sx * (SH_H - 0.05), cz = sz * (SH_H - 0.05);
    block(q, cx - 0.2, cx + 0.2, cz - 0.2, cz + 0.2, y(PL_TOP), y(COL_BASE), PALE);
    ColumnOpts co; co.order = ColumnOrder::corinthian;
    classicalColumn(q, cx, cz, y(COL_BASE), y(SH_TOP), COL_R, PALE, co);
    block(q, cx - 0.22, cx + 0.22, cz - 0.22, cz + 0.22, y(SH_TOP), y(CAP_TOP), PALE);
  }
  block(q, -SH_H - 0.1, SH_H + 0.1, -SH_H - 0.1, SH_H + 0.1, y(CAP_TOP), y(FRIEZE_TOP), STONE);
  block(q, -SH_H - 0.3, SH_H + 0.3, -SH_H - 0.3, SH_H + 0.3, y(FRIEZE_TOP), y(CORNICE_TOP - 0.1), PALE);
  block(q, -SH_H - 0.34, SH_H + 0.34, -SH_H - 0.34, SH_H + 0.34, y(CORNICE_TOP - 0.1), y(CORNICE_TOP), DARK);
  for (int s : {-1, 1}) {
    oval(q, 'z', s, SH_H, y(MED_Y), MED_A + 0.07, MED_B + 0.07, 0.04, DARK);
    oval(q, 'z', s, SH_H + 0.04, y(MED_Y), MED_A, MED_B, 0.02, shade(PALE, 1.05));
    oval(q, 'z', s, SH_H + 0.06, y(MED_Y + 0.03), MED_A * 0.58, MED_B * 0.62, 0.04, PALE);
    oval(q, 'x', s, SH_H, y(MED_Y), MED_A + 0.07, MED_B + 0.07, 0.04, DARK);
    oval(q, 'x', s, SH_H + 0.04, y(MED_Y), MED_A, MED_B, 0.02, shade(PALE, 1.05));
    oval(q, 'x', s, SH_H + 0.06, y(MED_Y + 0.03), MED_A * 0.58, MED_B * 0.62, 0.04, PALE);
  }
  { PlaqueO p; p.x = 0; p.z = -SH_H; p.y0 = y(MED_Y - MED_B - 0.4); p.w = 0.5; p.h = 0.2; p.panel = shade(PALE, 1.03); p.frame = DARK; p.fw = 0.02; p.letters = shade(STONE, 0.55); p.lines = {0.9, 0.7}; plaque(q, p); }
  const double RT = SH_H + 0.34;
  for (int k = 0; k < 4; k++) {
    const double y0 = CORNICE_TOP + k * 0.12;
    const double r0 = (RT - 0.04) * (1 - std::pow(k / 5.0, 1.6));
    const double r1 = (RT - 0.04) * (1 - std::pow((k + 1) / 5.0, 1.6));
    prism(q, 0, 0, y(y0), y(y0 + 0.12), r0 * SQRT2, 4, (k % 2) ? PALE : STONE, FIXED, r1 * SQRT2, true, PI / 4);
  }
  prism(q, 0, 0, y(CORNICE_TOP + 0.48), y(ROOF_TOP - BALL_R * 1.6), 0.24 * SQRT2, 4, PALE, FIXED, 0.15, true, PI / 4);
  const double by = ROOF_TOP - BALL_R * 0.4;
  column_ts::lathe(q, 0, 0, {{0, y(by - BALL_R)}, {BALL_R * 0.7, y(by - BALL_R * 0.7)}, {BALL_R, y(by)}, {BALL_R * 0.7, y(by + BALL_R * 0.8)}, {BALL_R * 0.25, y(by + BALL_R * 1.2)}, {0, y(by + BALL_R * 1.3)}}, 12, PALE);
}
}  // namespace
inline void fontaineGrenelle(MeshBuilder& out, const Fit& fit) { using namespace fontaine_grenelle_ts; fitted(out, fit, HX, HZ, draw); }
}  // namespace geo
