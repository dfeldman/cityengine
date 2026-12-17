// landmarks/paris/monuments/minor/: arc-deplace, buste-lucien-guitry, fontaine-du-coq, fontaine-jardin-villemin, fontaine-jarente.
// Uses paris_lmt4_kit.hpp (geo::mk_ts). `// <file>.ts:N` tags.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "column.hpp"

namespace geo {

// ---- arc-deplace.ts
namespace arc_deplace_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double R = 11;
constexpr double HX = R + 0.5, HZ = R / 2 + 0.3;
constexpr double KERB_W = 0.3, KERB_H = 0.14, TURF_H = 0.06;
constexpr int SEG = 28;
inline void draw(MeshBuilder& q) {  // arc-deplace.ts:25
  const Rgb KERB = hex("#a8a59c"), TURF = hex("#4d7a3a");
  const double zc = -R / 2;
  const int N = 14;
  for (int i = 0; i < N; i++) {
    const double z0 = (double(i) / N) * R, z1 = (double(i + 1) / N) * R;
    const double w = std::sqrt(jsMax(0.0, R * R - std::pow((z0 + z1) / 2, 2)));
    block(q, -w, w, z0 + zc, z1 + zc, G, G + TURF_H, TURF);
  }
  for (int i = 0; i < SEG; i++) {
    const double a0 = (double(i) / SEG) * PI, a1 = (double(i + 1) / SEG) * PI;
    const double r = R + KERB_W / 2, y = G + KERB_H / 2;
    beam(q, {jsCos(a0) * r, y, jsSin(a0) * r + zc}, {jsCos(a1) * r, y, jsSin(a1) * r + zc}, KERB_W / 2, shade(KERB, 0.95 + (i % 2) * 0.08), KERB_H / 2);
  }
  block(q, -R - KERB_W, R + KERB_W, zc - KERB_W, zc, G, G + KERB_H, shade(KERB, 0.9));
}
}  // namespace
inline void arcDeplace(MeshBuilder& out, const Fit& fit) { using namespace arc_deplace_ts; fitted(out, fit, HX, HZ, draw); }

// ---- buste-lucien-guitry.ts
namespace buste_lucien_guitry_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 0.5, HZ = 0.45;
constexpr double BASE_HW = 0.45, BASE_H = 0.3, PED_HW = 0.34, PED_H = 1.35, BUST_H = 0.62, SHOULDER_HW = 0.28, SHOULDER_D = 0.16, HEAD_R = 0.12;
inline void draw(MeshBuilder& q) {  // buste-lucien-guitry.ts:22
  const Rgb STONE = hex("#c9c4b8"), BRONZE = hex("#4a4238");
  auto y = [](double v) { return G + v; };
  const double METAL = surfaceTag("metal");
  block(q, -BASE_HW, BASE_HW, -BASE_HW, BASE_HW, y(0), y(BASE_H), shade(STONE, 0.94));
  block(q, -PED_HW, PED_HW, -PED_HW, PED_HW, y(BASE_H), y(BASE_H + PED_H), STONE);
  const double top = BASE_H + PED_H;
  block(q, -PED_HW - 0.05, PED_HW + 0.05, -PED_HW - 0.05, PED_HW + 0.05, y(top), y(top + 0.08), shade(STONE, 0.92));
  const double b = top + 0.08;
  box(q, 0, y(b + 0.17), 0, SHOULDER_HW, 0.17, SHOULDER_D, BRONZE, METAL);
  box(q, 0, y(b + 0.4), 0, 0.2, 0.1, 0.13, BRONZE, METAL);
  prism(q, 0, 0.01, y(b + 0.35), y(b + BUST_H + 0.12), HEAD_R, 10, BRONZE, METAL, HEAD_R * 0.8);
  box(q, 0, y(b + BUST_H + 0.02), 0.07, 0.04, 0.045, 0.04, BRONZE, METAL);
}
}  // namespace
inline void busteLucienGuitry(MeshBuilder& out, const Fit& fit) { using namespace buste_lucien_guitry_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-du-coq.ts
namespace fontaine_du_coq_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.9, HZ = 1.3;
constexpr double PIER_W = 0.85, FRONT_Z = 0.3, BACK_Z = 1.3, NICHE_BACK = 0.75, SPRING = 2.95, ARCH_R = 0.8, TOP = 3.75, COURSE = 0.46;
constexpr double FRIEZE_H = 0.3, CORNICE_H = 0.4, CORNICE_OUT = 0.22, FLOOR = 0.5, BASIN_R = 1.12, BASIN_H = 0.5, RIM = 0.13;
inline Ring arc(double r) {
  Ring pts;
  for (int i = 0; i <= 18; i++) {
    const double a = (double(i) / 18) * PI;
    pts.push_back({jsCos(a) * r, FRONT_Z - 0.15 - jsSin(a) * r});
  }
  return pts;
}
inline void draw(MeshBuilder& q) {  // fontaine-du-coq.ts:41
  const Rgb STONE = hex("#c9c0ad"), WEATHERED = hex("#b4aa95"), CARVED = hex("#bfb5a0"), WATER = hex("#5f7a60");
  auto y = [](double v) { return G + v; };
  for (int s : {-1, 1}) {
    const double x0 = s > 0 ? ARCH_R : -(HX), x1 = s > 0 ? HX : -ARCH_R;
    block(q, x0, x1, FRONT_Z, BACK_Z, y(0), y(TOP), STONE);
    block(q, x0 - (s > 0 ? 0 : 0.0), x1, FRONT_Z - 0.06, FRONT_Z, y(0), y(0.35), WEATHERED);
    for (double c = COURSE; c < TOP - 0.2; c += COURSE) block(q, x0, x1, FRONT_Z - 0.025, FRONT_Z, y(c), y(c + 0.03), shade(STONE, 0.7));
  }
  block(q, -ARCH_R, ARCH_R, NICHE_BACK, BACK_Z, y(0), y(SPRING + ARCH_R), shade(STONE, 0.9));
  block(q, -ARCH_R, ARCH_R, NICHE_BACK - 0.03, NICHE_BACK, y(FLOOR), y(SPRING), shade(STONE, 0.78));
  block(q, -ARCH_R, ARCH_R, FRONT_Z - 0.04, NICHE_BACK, y(0), y(FLOOR), WEATHERED);
  const int N = 24;
  for (int i = 0; i < N; i++) {
    const double xa = -ARCH_R + (2 * ARCH_R * i) / N, xb = -ARCH_R + (2 * ARCH_R * (i + 1)) / N, xm = (xa + xb) / 2;
    const double ri = std::sqrt(jsMax(0.0, ARCH_R * ARCH_R - xm * xm));
    block(q, xa, xb, FRONT_Z, NICHE_BACK + 0.05, y(SPRING + ri), y(TOP), STONE);
    block(q, xa, xb, FRONT_Z - 0.05, FRONT_Z, y(SPRING + ri), y(SPRING + ri + 0.2), CARVED);
  }
  for (int i = 0; i <= 10; i++) {
    const double a = (double(i) / 10) * PI;
    beam(q, {0, y(SPRING), NICHE_BACK - 0.05}, {jsCos(a) * (ARCH_R - 0.03), y(SPRING + jsSin(a) * (ARCH_R - 0.03)), NICHE_BACK - 0.05}, 0.035, shade(STONE, 1.08));
  }
  const double yk = SPRING + ARCH_R + 0.22;
  block(q, -0.1, 0.1, FRONT_Z - 0.07, FRONT_Z, y(yk - 0.2), y(yk + 0.1), CARVED);
  const double fy = yk + 0.1;
  for (int i = 0; i < 5; i++) block(q, -0.32 + i * 0.12 - 0.0, -0.2 + i * 0.12, FRONT_Z - 0.05, FRONT_Z, y(fy + 0.04 + 0.03 * (2 - std::fabs(double(i - 2)))), y(fy + 0.12 + 0.05 * (2 - std::fabs(double(i - 2)))), CARVED);
  block(q, 0.35, 0.37, FRONT_Z - 0.05, FRONT_Z, y(fy - 0.02), y(fy + 0.3), CARVED);
  block(q, 0.31, 0.41, FRONT_Z - 0.05, FRONT_Z, y(fy + 0.26), y(fy + 0.3), CARVED);
  const double fz0 = TOP, fz1 = TOP + FRIEZE_H;
  block(q, -HX, HX, FRONT_Z - 0.04, BACK_Z, y(fz0), y(fz1), shade(STONE, 0.95));
  for (int i = 0; i < 14; i++) {
    const double x = -HX + 0.2 + (i * (2 * HX - 0.4)) / 13;
    block(q, x - 0.07, x + 0.07, FRONT_Z - 0.08, FRONT_Z - 0.04, y(fz0 + 0.05), y(fz1 - 0.05), CARVED);
  }
  const double c0 = fz1;
  block(q, -HX - CORNICE_OUT, HX + CORNICE_OUT, FRONT_Z - CORNICE_OUT, BACK_Z + 0.05, y(c0), y(c0 + CORNICE_H), shade(STONE, 1.04));
  for (int i = 0; i < 22; i++) {
    const double x = -HX + 0.1 + (i * (2 * HX - 0.2)) / 21;
    block(q, x - 0.05, x + 0.05, FRONT_Z - 0.08, FRONT_Z, y(c0 - 0.05), y(c0), shade(STONE, 0.8));
  }
  block(q, -HX - CORNICE_OUT, HX + CORNICE_OUT, FRONT_Z - CORNICE_OUT - 0.04, FRONT_Z - CORNICE_OUT, y(c0 + CORNICE_H - 0.08), y(c0 + CORNICE_H), shade(STONE, 1.1));
  Ring outer = arc(BASIN_R);
  outer.push_back({-BASIN_R, FRONT_Z + 0.2}); outer.push_back({BASIN_R, FRONT_Z + 0.2});
  outer = Ring(outer.rbegin(), outer.rend());
  Ring inner = arc(BASIN_R - RIM);
  inner.push_back({-(BASIN_R - RIM), FRONT_Z + 0.2}); inner.push_back({BASIN_R - RIM, FRONT_Z + 0.2});
  inner = Ring(inner.rbegin(), inner.rend());
  basin(q, outer, inner, y(0), y(BASIN_H), shade(STONE, 1.02), WATER);
}
}  // namespace
inline void fontaineDuCoq(MeshBuilder& out, const Fit& fit) { using namespace fontaine_du_coq_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-jardin-villemin.ts
namespace fontaine_jardin_villemin_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.0, HZ = 0.8;
constexpr double FOOT_HX = 0.78, FOOT_HZ = 0.62, FOOT_H = 0.08, BASE_HX = 0.53, BASE_HZ = 0.42, BASE_H = 0.12, DIE_HX = 0.47, DIE_HZ = 0.36;
constexpr double CAP_HX = 0.52, CAP_HZ = 0.41, CAP_H = 0.07, PLINTH_H = 0.62;
inline void draw(MeshBuilder& q) {  // fontaine-jardin-villemin.ts:27
  const Rgb IRON = hex("#2d4538"), STONE = hex("#cfcabc");
  auto y = [](double v) { return G + v; };
  block(q, -FOOT_HX, -0.04, -FOOT_HZ, FOOT_HZ, y(0), y(FOOT_H), STONE);
  block(q, 0.04, FOOT_HX, -FOOT_HZ, FOOT_HZ, y(0), y(FOOT_H), shade(STONE, 0.96));
  block(q, -0.04, 0.04, -FOOT_HZ, FOOT_HZ, y(0), y(FOOT_H * 0.7), shade(STONE, 0.4));
  block(q, -BASE_HX, BASE_HX, -BASE_HZ, BASE_HZ, y(FOOT_H), y(FOOT_H + BASE_H), shade(IRON, 0.9));
  block(q, -DIE_HX, DIE_HX, -DIE_HZ, DIE_HZ, y(FOOT_H + BASE_H), y(PLINTH_H - CAP_H), IRON);
  block(q, -CAP_HX, CAP_HX, -CAP_HZ, CAP_HZ, y(PLINTH_H - CAP_H), y(PLINTH_H), shade(IRON, 1.08));
  const double pw = 0.3, py0 = FOOT_H + BASE_H + 0.06, py1 = PLINTH_H - CAP_H - 0.06;
  for (int s : {-1, 1}) {
    block(q, -pw, pw, s * DIE_HZ - (s < 0 ? 0.02 : 0), s * DIE_HZ + (s > 0 ? 0.02 : 0), y(py0), y(py1), shade(IRON, 1.12));
    block(q, -0.1, 0.1, s * (DIE_HZ + 0.02) - (s < 0 ? 0.03 : 0), s * (DIE_HZ + 0.02) + (s > 0 ? 0.03 : 0), y(py0 + 0.1), y(py1 - 0.07), shade(IRON, 1.3));
  }
  for (int s : {-1, 1}) block(q, s * DIE_HX - (s < 0 ? 0.02 : 0), s * DIE_HX + (s > 0 ? 0.02 : 0), -0.22, 0.22, y(py0), y(py1), shade(IRON, 1.12));
  block(q, 0.2, 0.23, -DIE_HZ - 0.03, -DIE_HZ, y(0.4), y(0.43), hex("#b8a45a"));
}
}  // namespace
inline void fontaineJardinVillemin(MeshBuilder& out, const Fit& fit) { using namespace fontaine_jardin_villemin_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-jarente.ts
namespace fontaine_jarente_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.7, HZ = 1.6;
constexpr double WALL_Z = 1.0, SLAB_T = 0.6, W = 2.25, PIL_W = 0.5, PIL_PROUD = 0.22, PIL_TOP = 5.35, ARCH_H = 0.35, FRIEZE_H = 0.4, CORN_H = 0.3, CORN_OUT = 0.3;
constexpr double PED_H = 1.1, PED_OUT = 0.5, PANEL_W = 0.85, TROUGH_Y = 0.55;
constexpr double STEPS[4][3] = {{1.55, 0.45, 0.85}, {1.25, 0.4, 0.7}, {0.95, 0.4, 0.55}, {0.6, 0.3, 0.4}};
inline const Rgb& PALE() { static const Rgb c = hex("#ddd0b0"); return c; }
inline const Rgb& DARK() { static const Rgb c = hex("#a99d82"); return c; }
inline void cartouche(MeshBuilder& q, double x, double z, double y0, double w, double h) {  // fontaine-jarente.ts:107
  const double yc = y0 + h / 2;
  const Rgb c = shade(PALE(), 0.97);
  block(q, x - w * 0.14, x + w * 0.14, z - 0.06, z, yc - h * 0.14, yc + h * 0.14, shade(DARK(), 1.05));
  block(q, x - w * 0.07, x + w * 0.07, z - 0.09, z - 0.05, yc - h * 0.07, yc + h * 0.07, c);
  roof(q, x - w * 0.24, x + w * 0.24, z - 0.07, z, yc + h * 0.14, h * 0.28, w * 0.1, 0, c);
  roof(q, x - w * 0.24, x + w * 0.24, z - 0.07, z, yc - h * 0.14 - h * 0.01, -h * 0.28, w * 0.1, 0, c);
  block(q, x - w * 0.46, x - w * 0.14, z - 0.06, z, yc - h * 0.17, yc + h * 0.17, c);
  block(q, x + w * 0.14, x + w * 0.46, z - 0.06, z, yc - h * 0.17, yc + h * 0.17, c);
  block(q, x - w * 0.46, x - w * 0.36, z - 0.075, z - 0.05, yc - h * 0.3, yc + h * 0.3, shade(c, 1.04));
  block(q, x + w * 0.36, x + w * 0.46, z - 0.075, z - 0.05, yc - h * 0.3, yc + h * 0.3, shade(c, 1.04));
}
inline void draw(MeshBuilder& q) {  // fontaine-jarente.ts:42
  const Rgb STONE = hex("#cdbf9f"), WATER = hex("#6d93a0"), FALL = hex("#c4d8dc"), LEAD = hex("#6c6f6c");
  const Rgb& PALE_ = PALE(); const Rgb& DARK_ = DARK();
  auto y = [](double v) { return G + v; };
  const double z0 = WALL_Z - SLAB_T, zp = z0 - PIL_PROUD, entY = PIL_TOP + ARCH_H + FRIEZE_H;
  block(q, -W, W, z0, WALL_Z, y(0), y(PIL_TOP), STONE);
  block(q, -W - 0.06, W + 0.06, zp - 0.05, WALL_Z, y(0), y(0.35), DARK_);
  for (int sx : {-1, 1}) {
    const double xc = sx * (W - PIL_W);
    const double x0 = xc - PIL_W, x1 = xc + PIL_W;
    double yy = 0.35; int i = 0;
    while (yy < PIL_TOP - 0.02) {
      const double h = jsMin(i % 2 ? 0.55 : 0.42, PIL_TOP - yy);
      block(q, x0, x1, zp, z0 + 0.02, y(yy), y(yy + h - 0.04), i % 2 ? shade(STONE, 0.97) : shade(STONE, 1.03));
      block(q, x0 + 0.08, x1 - 0.08, zp - 0.025, zp, y(yy + 0.05), y(yy + h - 0.1), shade(PALE_, 0.98 + (i % 3) * 0.02));
      yy += h; i++;
    }
    block(q, x0 - 0.05, x1 + 0.05, zp - 0.06, z0, y(PIL_TOP - 0.15), y(PIL_TOP), PALE_);
  }
  block(q, -W - 0.05, W + 0.05, zp - 0.04, WALL_Z, y(PIL_TOP), y(PIL_TOP + ARCH_H), PALE_);
  block(q, -W, W, z0 - 0.03, WALL_Z, y(PIL_TOP + ARCH_H), y(entY), shade(STONE, 0.94));
  for (int i = 0; i < 9; i++) {
    const double x = -W + 0.45 + i * ((2 * W - 0.9) / 8);
    block(q, x - 0.17, x + 0.17, z0 - 0.06, z0 - 0.03, y(PIL_TOP + ARCH_H + 0.07), y(entY - 0.07), shade(PALE_, 0.96));
  }
  block(q, -W - CORN_OUT, W + CORN_OUT, zp - CORN_OUT, WALL_Z, y(entY), y(entY + CORN_H), PALE_);
  const double py = entY + CORN_H;
  roof(q, -W - 0.1, W + 0.1, z0 - PED_OUT * 0.6, WALL_Z, y(py), PED_H, W + 0.1, 0, shade(STONE, 1.02));
  cartouche(q, 0, z0 - PED_OUT * 0.6, y(py + 0.1), 0.4, 0.5);
  double sy = py + PED_H * 0.55;
  for (const auto& st : STEPS) {
    const double hw = st[0], h = st[1], hd = st[2];
    block(q, -hw, hw, WALL_Z - hd * 1.2, WALL_Z, y(sy), y(sy + h), shade(STONE, 1.0 - std::fmod(sy, 0.2)));
    block(q, -hw - 0.05, hw + 0.05, WALL_Z - hd * 1.2 - 0.05, WALL_Z, y(sy + h - 0.06), y(sy + h), PALE_);
    sy += h;
  }
  roof(q, -0.45, 0.45, WALL_Z - 0.55, WALL_Z, y(sy), 0.5, 0.45, 0, shade(STONE, 0.9));
  block(q, -0.09, 0.09, WALL_Z - 0.3, WALL_Z - 0.12, y(sy + 0.5), y(sy + 0.9), PALE_);
  block(q, -PANEL_W - 0.1, PANEL_W + 0.1, z0 - 0.06, z0, y(4.1), y(5.15), PALE_);
  block(q, -PANEL_W, PANEL_W, z0 - 0.07, z0 - 0.06, y(4.18), y(5.07), shade(STONE, 0.9));
  cartouche(q, 0, z0 - 0.07, y(4.2), 0.78, 0.85);
  { PlaqueO p; p.x = 0; p.z = z0; p.y0 = y(2.0); p.w = 1.5; p.h = 1.75; p.panel = shade(PALE_, 1.03); p.frame = DARK_; p.fw = 0.08; p.letters = shade(STONE, 0.6); p.lines = {0.7, 0.8, 0.75, 0.8, 0.6, 0.75, 0.7}; plaque(q, p); }
  const double mz = z0 - 0.05;
  block(q, -0.14, 0.14, mz - 0.12, mz + 0.05, y(1.15), y(1.43), LEAD);
  block(q, -0.07, 0.07, mz - 0.17, mz - 0.1, y(1.2), y(1.3), shade(LEAD, 0.8));
  beam(q, {0, y(1.2), mz - 0.17}, {0, y(TROUGH_Y + 0.12), mz - 0.3}, 0.025, FALL);
  block(q, -0.7, 0.7, z0 - 0.55, z0 + 0.02, y(0.35), y(TROUGH_Y), shade(STONE, 0.95));
  block(q, -0.62, 0.62, z0 - 0.47, z0, y(TROUGH_Y - 0.01), y(TROUGH_Y + 0.02), WATER);
  block(q, -0.75, 0.75, z0 - 0.6, z0 - 0.5, y(TROUGH_Y), y(TROUGH_Y + 0.08), PALE_);
}
}  // namespace
inline void fontaineJarente(MeshBuilder& out, const Fit& fit) { using namespace fontaine_jarente_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
