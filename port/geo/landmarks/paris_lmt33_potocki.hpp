// lmT33: paris/hotel-potocki.ts (hotelPotocki). `// hotel-potocki.ts:N` tags. Names in geo::lmt29::pot_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"

namespace geo {
namespace lmt29 {
namespace pot_ts {
using hk::Face; using hk::P; using hk::V3; using hk::UV; using hk::FIXED;
using hk::sheet; using hk::at; using hk::rect; using hk::tri; using hk::arch;
using geo::block; using geo::beam; using geo::hex; using geo::shade; using geo::column;
inline const double TURN = (11 * M_PI) / 180;  // hotel-potocki.ts:16
constexpr double AXIS_U = -3, FLOOR = 0.5;
constexpr double FRONT_V = 27, BLOCK_HALF = 27.5, BLOCK_DEPTH = 18, SIDE_W = 10, SIDE_BACK = 52, BASE_H = 1.1, EAVE = 12.8, BAL_H = 1.1;
constexpr double MANSARD_TOP = 16.2, MANSARD_IN = 4.4, BAY = 3.6;
constexpr double GROUND_WIN[2] = {1.6, 6.2}, UPPER_WIN[2] = {7.6, 11.6};
constexpr double PAV_HALF = 7.6, PAV_OUT = 3.6, PAV_PODIUM = 3.0, PAV_STOREY = 7.4, PAV_ORDER2 = 14.4, PAV_PED = 3.1;
constexpr double DOOR_W = 3.8, DOOR_TOP = 6.9, WIN_W = 4.4, COL_R = 0.46, DOME_TOP = 23.4;
constexpr int STEPS = 5;
constexpr double COURT_ROOF = 13, LANTERN[2] = {-2, -9}, LANTERN_R = 7.2, LANTERN_EAVE = 17.5, LANTERN_TOP = 23.2;
constexpr double RAIL_V = FRONT_V + 8.5, RAIL_H = 2.4, RAIL_EVERY = 0.38;
inline const Rgb STONE = hex("#d8ccaa");
inline const Rgb STONE_D = hex("#b9aa86");
inline const Rgb STONE_L = hex("#e8dfc4");
inline const Rgb SLATE = hex("#566070");
inline const Rgb SLATE_HI = hex("#667284");
inline const Rgb ZINC = hex("#8a98a4");
inline const Rgb GLASS = {0.18, 0.23, 0.29};
inline const Rgb DOOR = hex("#2b3a36");
inline const Rgb IRON = {0.07, 0.07, 0.08};
inline const Rgb GILT = hex("#d4a63a");
inline const Rgb PAVE = hex("#6e6f72");

// :81
inline void balustrade(MeshBuilder& q, const Face& f, double s0, double s1, double y, double h, double d) {
  rect(q, f, s0, s1, y, y + h * 0.18, d, STONE_L);
  rect(q, f, s0, s1, y + h * 0.18, y + h * 0.82, d - 0.05, STONE_D);
  rect(q, f, s0, s1, y + h * 0.82, y + h, d, STONE_L);
  for (double s = s0 + 0.35; s < s1 - 0.2; s += 0.9) rect(q, f, s - 0.12, s + 0.12, y + h * 0.18, y + h * 0.82, d + 0.02, STONE_L);
}
inline Face FRONT() { return Face{{-BLOCK_HALF, FRONT_V}, {1, 0}, {0, 1}}; }  // :88
// :89
inline void wingBay(MeshBuilder& q, const Face& f, double s) {
  const double hw = 0.7;
  arch(q, f, s, 2 * hw + 0.55, GROUND_WIN[0] - 0.05, GROUND_WIN[1] - 0.8, GROUND_WIN[1] + 0.6, 0.05, STONE_L);
  arch(q, f, s, 2 * hw, GROUND_WIN[0], GROUND_WIN[1] - 0.8, GROUND_WIN[1], 0.1, GLASS);
  rect(q, f, s - 0.04, s + 0.04, GROUND_WIN[0], GROUND_WIN[1] - 0.8, 0.12, STONE_L);
  rect(q, f, s - hw - 0.25, s + hw + 0.25, UPPER_WIN[0] - 0.1, UPPER_WIN[1] + 0.45, 0.05, STONE_L);
  rect(q, f, s - hw, s + hw, UPPER_WIN[0], UPPER_WIN[1], 0.1, GLASS);
  rect(q, f, s - 0.04, s + 0.04, UPPER_WIN[0], UPPER_WIN[1], 0.12, STONE_L);
  rect(q, f, s - hw, s + hw, UPPER_WIN[1] - 1.3, UPPER_WIN[1] - 1.22, 0.12, STONE_L);
  balustrade(q, f, s - hw - 0.3, s + hw + 0.3, UPPER_WIN[0] - 0.05, 0.9, 0.3);
  rect(q, f, s - hw - 0.4, s + hw + 0.4, UPPER_WIN[0] - 0.25, UPPER_WIN[0] - 0.05, 0.34, STONE_L);
  rect(q, f, s - hw - 0.35, s + hw + 0.35, UPPER_WIN[1] + 0.45, UPPER_WIN[1] + 0.75, 0.12, STONE_D);
}
// :105
inline void mansard(MeshBuilder& q, double u0, double u1, double v0, double v1, double eave, double top, double inset, const std::string& dormerSides) {
  auto ring = [&](double i, double y) -> std::array<V3, 4> { return {{V3{u0 + i, y, v0 + i}, V3{u1 - i, y, v0 + i}, V3{u1 - i, y, v1 - i}, V3{u0 + i, y, v1 - i}}}; };
  const double inn = std::min(inset, std::min(u1 - u0, v1 - v0) / 2 - 0.3);
  const auto rE = ring(0.25, eave), rT = ring(inn, top);
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; sheet(q, {{rE[i], rE[j], rT[j], rT[i]}}, SLATE); }
  sheet(q, {{rT[0], rT[1], rT[2], rT[3]}}, SLATE_HI);
  for (char k : dormerSides) {
    Face f; double L;
    if (k == 'N') { f = {{u0, v1}, {1, 0}, {0, 1}}; L = u1 - u0; }
    else if (k == 'S') { f = {{u0, v0}, {1, 0}, {0, -1}}; L = u1 - u0; }
    else if (k == 'E') { f = {{u1, v0}, {0, 1}, {1, 0}}; L = v1 - v0; }
    else { f = {{u0, v0}, {0, 1}, {-1, 0}}; L = v1 - v0; }
    const double nb = std::max(1.0, jsRound(L / BAY));
    for (int i = 0; i < nb; i++) {
      const double s = (i + 0.5) * L / nb;
      const double y0 = eave + (top - eave) * 0.18, d = inn * 0.28;
      rect(q, f, s - 0.65, s + 0.65, y0, y0 + 1.7, d, STONE_L);
      rect(q, f, s - 0.4, s + 0.4, y0 + 0.25, y0 + 1.45, d + 0.04, GLASS);
      const V3 a = at(f, s - 0.75, y0 + 1.7, d + 0.1), b = at(f, s + 0.75, y0 + 1.7, d + 0.1), c = at(f, s, y0 + 2.3, d - 0.7);
      sheet(q, {{a, b, c, c}}, SLATE_HI);
    }
  }
  beam(q, {u0 + inn, top + 0.2, (v0 + v1) / 2}, {u1 - inn, top + 0.2, (v0 + v1) / 2}, 0.05, IRON);
}
// :131
inline void frontStretch(MeshBuilder& q, double u0, double u1) {
  const Face f = FRONT();
  const double s0 = u0 - f.o[0], s1 = u1 - f.o[0];
  rect(q, f, s0, s1, 0, BASE_H, 0.12, STONE_D);
  for (double y = 0.45; y < BASE_H; y += 0.45) rect(q, f, s0, s1, y, y + 0.04, 0.14, shade(STONE_D, 0.8));
  for (double y = BASE_H + 0.7; y < 6.9; y += 0.7) rect(q, f, s0, s1, y, y + 0.05, 0.04, STONE_D);
  rect(q, f, s0, s1, 7.0, 7.3, 0.14, STONE_L);
  rect(q, f, s0, s1, EAVE - 0.9, EAVE, 0.4, STONE_L);
  rect(q, f, s0, s1, EAVE - 1.2, EAVE - 0.9, 0.25, STONE_D);
  balustrade(q, f, s0, s1, EAVE, BAL_H, 0.3);
  const double nb = std::max(1.0, jsRound((s1 - s0) / BAY));
  for (int i = 0; i < nb; i++) wingBay(q, f, s0 + (i + 0.5) * (s1 - s0) / nb);
}
// :146
inline void pavilion(MeshBuilder& q) {
  const double H = PAV_HALF, F = FRONT_V + PAV_OUT;
  const Face f{{-H, F}, {1, 0}, {0, 1}};
  const double W = 2 * H;
  block(q, -H, H, FRONT_V - 0.2, F, 0, PAV_ORDER2, shade(STONE, 0.86));
  rect(q, f, 0, W, 0, PAV_PODIUM, 0.1, STONE_D);
  for (double y = 0.5; y < PAV_PODIUM; y += 0.5) rect(q, f, 0, W, y, y + 0.05, 0.12, shade(STONE_D, 0.78));
  rect(q, f, -0.2, W + 0.2, PAV_PODIUM, PAV_PODIUM + 0.3, 0.3, STONE_L);
  const double c = H;
  arch(q, f, c, DOOR_W + 1.5, PAV_PODIUM - 0.1, DOOR_TOP - 1.4, DOOR_TOP + 1.3, 0.14, STONE_L);
  arch(q, f, c, DOOR_W, 0.0, DOOR_TOP - 1.9, DOOR_TOP, 0.2, DOOR);
  rect(q, f, c - 0.04, c + 0.04, 0.0, DOOR_TOP - 1.9, 0.24, GILT);
  rect(q, f, c - 0.9, c + 0.9, DOOR_TOP - 1.1, DOOR_TOP - 0.55, 0.26, GILT);
  for (double sgn : {-1.0, 1.0}) {
    rect(q, f, c + sgn * 3.6 - 0.7, c + sgn * 3.6 + 0.7, PAV_PODIUM + 1.2, PAV_STOREY - 1.6, 0.15, STONE_D);
  }
  rect(q, f, 0, W, PAV_STOREY - 0.9, PAV_STOREY, 0.55, STONE_L);
  rect(q, f, 1.2, W - 1.2, PAV_STOREY - 0.7, PAV_STOREY - 0.3, 0.6, STONE_D);
  const double wc = c;
  rect(q, f, wc - WIN_W / 2 - 0.4, wc + WIN_W / 2 + 0.4, PAV_STOREY + 0.3, PAV_ORDER2 - 1.6, 0.14, STONE_L);
  rect(q, f, wc - WIN_W / 2, wc + WIN_W / 2, PAV_STOREY + 1.0, PAV_ORDER2 - 2.0, 0.2, GLASS);
  for (double s = wc - WIN_W / 2 + 0.55; s < wc + WIN_W / 2 - 0.2; s += 0.55) rect(q, f, s - 0.03, s + 0.03, PAV_STOREY + 1.0, PAV_ORDER2 - 2.0, 0.22, IRON);
  for (double y = PAV_STOREY + 1.6; y < PAV_ORDER2 - 2.2; y += 0.55) rect(q, f, wc - WIN_W / 2, wc + WIN_W / 2, y, y + 0.03, 0.22, IRON);
  balustrade(q, f, wc - WIN_W / 2 - 0.6, wc + WIN_W / 2 + 0.6, PAV_STOREY + 0.1, 0.95, 0.55);
  rect(q, f, wc - WIN_W / 2 - 0.8, wc + WIN_W / 2 + 0.8, PAV_STOREY - 0.05, PAV_STOREY + 0.1, 0.62, STONE_L);
  for (double sgn : {-1.0, 1.0}) rect(q, f, c + sgn * 5.5 - 0.6, c + sgn * 5.5 + 0.6, PAV_STOREY + 2.4, PAV_STOREY + 4.2, 0.18, STONE_D);
  rect(q, f, -0.5, W + 0.5, PAV_ORDER2 - 1.1, PAV_ORDER2, 0.8, STONE_L);
  rect(q, f, -0.3, W + 0.3, PAV_ORDER2 - 1.6, PAV_ORDER2 - 1.1, 0.55, STONE_D);
  rect(q, f, -0.7, W + 0.7, PAV_ORDER2, PAV_ORDER2 + 0.35, 0.95, STONE_L);
  tri(q, f, {-0.7, PAV_ORDER2 + 0.35}, {W + 0.7, PAV_ORDER2 + 0.35}, {c, PAV_ORDER2 + 0.35 + PAV_PED}, 0.95, STONE_L);
  tri(q, f, {0.9, PAV_ORDER2 + 0.6}, {W - 0.9, PAV_ORDER2 + 0.6}, {c, PAV_ORDER2 + PAV_PED - 0.3}, 0.88, STONE_D);
  auto shaft = [&](double x, double z, double y0, double y1) { column(q, x, z, y0, y1, COL_R, STONE_L); };
  for (double sgn : {-1.0, 1.0}) {
    shaft(sgn * 3.55, F + 0.45, PAV_PODIUM + 0.3, PAV_STOREY - 0.9);
    shaft(sgn * 5.15, F + 0.45, PAV_PODIUM + 0.3, PAV_STOREY - 0.9);
    shaft(sgn * 6.75, F + 0.45, PAV_PODIUM + 0.3, PAV_STOREY - 0.9);
    shaft(sgn * 3.35, F + 0.45, PAV_STOREY, PAV_ORDER2 - 1.1);
    shaft(sgn * 5.0, F + 0.45, PAV_STOREY, PAV_ORDER2 - 1.1);
    shaft(sgn * 6.65, F + 0.45, PAV_STOREY, PAV_ORDER2 - 1.1);
  }
  const double yd = PAV_ORDER2 + 0.35;
  block(q, -H + 0.6, H - 0.6, FRONT_V - 1.5, F - 1.2, PAV_ORDER2 - 1, yd + 1.2, STONE);
  const double top = DOME_TOP;
  auto ringAt = [&](double i, double y) -> std::array<V3, 4> { return {{V3{-H + 0.6 + i, y, FRONT_V - 1.5 + i}, V3{H - 0.6 - i, y, FRONT_V - 1.5 + i}, V3{H - 0.6 - i, y, F - 1.2 - i}, V3{-H + 0.6 + i, y, F - 1.2 - i}}}; };
  const auto r0 = ringAt(0, yd + 1.2), r1 = ringAt(2.0, yd + 3.4), r2 = ringAt(4.2, top);
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; sheet(q, {{r0[i], r0[j], r1[j], r1[i]}}, SLATE); sheet(q, {{r1[i], r1[j], r2[j], r2[i]}}, ZINC); }
  sheet(q, {{r2[0], r2[1], r2[2], r2[3]}}, ZINC);
  beam(q, {0, top, (FRONT_V - 1.5 + F - 1.2) / 2}, {0, top + 3, (FRONT_V - 1.5 + F - 1.2) / 2}, 0.05, IRON);
  for (int k = 0; k < STEPS; k++) block(q, -DOOR_W / 2 - 1.2 - k * 0.5, DOOR_W / 2 + 1.2 + k * 0.5, F, F + 0.4 + (STEPS - k) * 0.4, 0, (k + 1) * 0.2, STONE_L);
}
// :211
inline void body(MeshBuilder& q) {
  const double f0 = FRONT_V, b0 = FRONT_V - BLOCK_DEPTH, L = BLOCK_HALF;
  const double sideBack = FRONT_V - SIDE_BACK;
  block(q, -L, L, b0, f0, 0, EAVE, STONE);
  block(q, -L, -L + SIDE_W, sideBack, b0, 0, EAVE, STONE);
  block(q, L - SIDE_W, L, sideBack, b0, 0, EAVE, STONE);
  block(q, -L + SIDE_W, L - SIDE_W, sideBack + 6, b0 + 0.1, 0, COURT_ROOF, STONE);
  q.quad({{V3{-L + SIDE_W, COURT_ROOF + 0.02, sideBack + 6}, V3{L - SIDE_W, COURT_ROOF + 0.02, sideBack + 6}, V3{L - SIDE_W, COURT_ROOF + 0.02, b0 + 0.1}, V3{-L + SIDE_W, COURT_ROOF + 0.02, b0 + 0.1}}}, {0, 1, 0}, UV, shade(SLATE, 1.15), FIXED);
  mansard(q, -L, L, b0, f0, EAVE + BAL_H * 0.3, MANSARD_TOP, MANSARD_IN, "N");
  mansard(q, -L, -L + SIDE_W, sideBack, b0, EAVE, MANSARD_TOP - 1, 3, "W");
  mansard(q, L - SIDE_W, L, sideBack, b0, EAVE, MANSARD_TOP - 1, 3, "E");
  for (double sgn : {-1.0, 1.0}) {
    const Face f = sgn < 0 ? Face{{-L, sideBack}, {0, 1}, {-1, 0}} : Face{{L, b0}, {0, -1}, {1, 0}};
    const double len = b0 - sideBack;
    const double nb = jsRound(len / BAY);
    for (int i = 0; i < nb; i++) {
      const double s = (i + 0.5) * len / nb;
      rect(q, f, s - 0.7, s + 0.7, 2.2, 5.6, 0.06, GLASS);
      rect(q, f, s - 0.7, s + 0.7, 7.6, 11.4, 0.06, GLASS);
    }
    rect(q, f, 0, len, EAVE - 0.9, EAVE, 0.35, STONE_L);
    rect(q, f, 0, len, 6.8, 7.1, 0.1, STONE_L);
  }
  const double lu = LANTERN[0], lv = LANTERN[1];
  auto ring = [&](double r, double y) { std::vector<V3> v; for (int k = 0; k < 8; k++) { const double a = (k + 0.5) * M_PI / 4; v.push_back({lu + jsSin(a) * r, y, lv + jsCos(a) * r}); } return v; };
  const auto rb = ring(LANTERN_R, COURT_ROOF), re = ring(LANTERN_R - 0.2, LANTERN_EAVE), rt = ring(2.2, LANTERN_TOP);
  for (int k = 0; k < 8; k++) {
    const int j = (k + 1) % 8;
    sheet(q, {{rb[k], rb[j], re[j], re[k]}}, GLASS);
    sheet(q, {{re[k], re[j], rt[j], rt[k]}}, ZINC);
  }
  sheet(q, {{rt[0], rt[1], rt[2], rt[3]}}, ZINC); sheet(q, {{rt[4], rt[5], rt[6], rt[7]}}, ZINC); sheet(q, {{rt[0], rt[3], rt[4], rt[7]}}, ZINC);
  for (int k = 0; k < 8; k++) beam(q, {rb[k][0], COURT_ROOF, rb[k][2]}, {re[k][0], LANTERN_EAVE, re[k][2]}, 0.08, STONE_D);
}
// :260
inline void railing(MeshBuilder& q) {
  const double u0 = -BLOCK_HALF - 4, u1 = BLOCK_HALF + 4;
  block(q, u0, u1, RAIL_V - 0.3, RAIL_V + 0.3, 0, 0.9, STONE_D);
  block(q, u0, u1, RAIL_V - 0.12, RAIL_V + 0.12, 0.9, 1.05, IRON);
  block(q, u0, u1, RAIL_V - 0.1, RAIL_V + 0.1, 2.25, 2.4, IRON);
  for (double u = u0 + RAIL_EVERY / 2; u < u1; u += RAIL_EVERY) {
    block(q, u - 0.03, u + 0.03, RAIL_V - 0.03, RAIL_V + 0.03, 1.05, RAIL_H, IRON);
    block(q, u - 0.05, u + 0.05, RAIL_V - 0.05, RAIL_V + 0.05, RAIL_H, RAIL_H + 0.28, GILT);
  }
  for (double u : {u0 + 0.4, -DOOR_W / 2 - 1.4, DOOR_W / 2 + 1.4, u1 - 0.4}) {
    block(q, u - 0.45, u + 0.45, RAIL_V - 0.45, RAIL_V + 0.45, 0, 3.0, STONE);
    block(q, u - 0.2, u + 0.2, RAIL_V - 0.2, RAIL_V + 0.2, 3.0, 3.5, GILT);
  }
  q.quad({{V3{u0, 0.04, RAIL_V}, V3{u1, 0.04, RAIL_V}, V3{u1, 0.04, FRONT_V}, V3{u0, 0.04, FRONT_V}}}, {0, 1, 0}, UV, PAVE, FIXED);
}
}  // namespace pot_ts

// hotel-potocki.ts:299
inline void hotelPotocki(MeshBuilder& out, const Fit&) {
  using namespace pot_ts;
  const size_t first = out.positions.size() / 3;
  MeshBuilder q;
  body(q);
  frontStretch(q, -BLOCK_HALF, -PAV_HALF);
  frontStretch(q, PAV_HALF, BLOCK_HALF);
  pavilion(q);
  railing(q);
  const double c = jsCos(TURN), s = jsSin(TURN);
  louvre_palace_ts::into(out, q, P{AXIS_U * c, AXIS_U * s}, c, s);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
