// lmT33: paris/hotel-gunsburg.ts (hotelGunsburg). `// hotel-gunsburg.ts:N` tags. Names in geo::lmt29::gun_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"

namespace geo {
namespace lmt29 {
namespace gun_ts {
using hk::Face; using hk::P; using hk::V3; using hk::UV; using hk::FIXED;
using hk::sheet; using hk::at; using hk::rect; using hk::tri; using hk::arch;
using geo::block; using geo::beam; using geo::hex; using geo::shade; using geo::column;
inline const double TURN = (-21 * M_PI) / 180;  // hotel-gunsburg.ts:19
inline const P ANCHOR = {8, 12.5};
constexpr double FLOOR = 0.4;
constexpr double U0 = -17.5, U1 = 11.5, FRONT_V = 4, BLOCK_DEPTH = 14, PAV_W = 6.4, PAV_OUT = 1.1, WING_W = 7.2, BACK_V = -27, REAR_DEPTH = 7;
constexpr double GROUND_TOP = 5.6, FIRST_TOP = 11.4, EAVE = 16.4, MANSARD_TOP = 20.4, MANSARD_IN = 4.2, PAV_TOP = 22.8;
constexpr double GATE_W = 3.4, ENTRY_W = 5.4, ENTRY_TOP = 5.0, CARY_H = 2.6, PED_RISE = 1.5;
constexpr double COURT_ROOF = 13, LANTERN_R = 5.2, LANTERN_EAVE = 17.2, LANTERN_TOP = 21;
inline const P LANTERN = {-3, -18};
constexpr double RAIL_OUT = 4.4, RAIL_H = 2.2, RAIL_EVERY = 0.4;
inline const Rgb STONE = hex("#dccfae");
inline const Rgb STONE_D = hex("#bfb08c");
inline const Rgb STONE_L = hex("#ebe2c8");
inline const Rgb ZINC = hex("#8d97a4");
inline const Rgb ZINC_HI = hex("#a2abb6");
inline const Rgb GLASS = {0.2, 0.25, 0.3};
inline const Rgb GLASS_LIT = hex("#6d7c82");
inline const Rgb IRON = {0.06, 0.06, 0.07};
inline const Rgb GILT = hex("#c9a14a");
inline const Rgb BRONZE = hex("#4a8a82");
inline const Rgb PAVE = hex("#77736a");
inline const Rgb BRICK = hex("#9a6a52");

// :75
inline void balcony(MeshBuilder& q, const Face& f, double s0, double s1, double y, double d, bool stone) {
  rect(q, f, s0, s1, y - 0.22, y, d, STONE_L);
  if (stone) {
    rect(q, f, s0, s1, y, y + 0.9, d - 0.05, STONE_D);
    rect(q, f, s0, s1, y + 0.8, y + 0.95, d, STONE_L);
    for (double s = s0 + 0.4; s < s1 - 0.2; s += 0.7) rect(q, f, s - 0.1, s + 0.1, y, y + 0.8, d + 0.02, STONE_L);
  } else {
    rect(q, f, s0, s1, y + 0.05, y + 0.1, d, IRON); rect(q, f, s0, s1, y + 0.9, y + 0.95, d, IRON);
    for (double s = s0 + 0.15; s < s1; s += 0.3) rect(q, f, s - 0.02, s + 0.02, y + 0.1, y + 0.9, d, IRON);
  }
}
struct WOpt { bool arched = false; bool ped = false; char bal = 0; };
// :86
inline void window(MeshBuilder& q, const Face& f, double sc, double w, double y0, double y1, const WOpt& opt) {
  const double sp = y1 - w / 2;
  if (opt.arched) {
    arch(q, f, sc, w + 0.5, y0 - 0.05, sp, y1 + 0.28, 0.08, STONE_L);
    arch(q, f, sc, w, y0, sp, y1, 0.14, GLASS);
  } else {
    rect(q, f, sc - w / 2 - 0.22, sc + w / 2 + 0.22, y0 - 0.1, y1 + 0.3, 0.08, STONE_L);
    rect(q, f, sc - w / 2, sc + w / 2, y0, y1, 0.14, GLASS);
  }
  rect(q, f, sc - 0.04, sc + 0.04, y0, y1 - (opt.arched ? 0.6 : 0), 0.16, STONE_L);
  rect(q, f, sc - w / 2, sc + w / 2, y0 + (y1 - y0) * 0.62, y0 + (y1 - y0) * 0.62 + 0.05, 0.16, STONE_L);
  if (opt.ped) {
    const double t = y1 + 0.35;
    rect(q, f, sc - w / 2 - 0.45, sc + w / 2 + 0.45, t, t + 0.2, 0.18, STONE_L);
    tri(q, f, {sc - w / 2 - 0.45, t + 0.2}, {sc + w / 2 + 0.45, t + 0.2}, {sc, t + 0.2 + 0.55}, 0.18, STONE_L);
  }
  if (opt.bal) balcony(q, f, sc - w / 2 - 0.35, sc + w / 2 + 0.35, y0 + 0.05, 0.4, opt.bal == 's');
}
// :108
inline void dormer(MeshBuilder& q, const Face& f, double s, double y0, double d, double w, bool big) {
  const double h = big ? 2.4 : 1.8;
  rect(q, f, s - w / 2 - 0.3, s + w / 2 + 0.3, y0, y0 + h, d, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, y0 + 0.25, y0 + h - 0.35, d + 0.05, GLASS);
  rect(q, f, s - 0.04, s + 0.04, y0 + 0.25, y0 + h - 0.35, d + 0.07, STONE_L);
  const V3 a = at(f, s - w / 2 - 0.45, y0 + h, d + 0.1), b = at(f, s + w / 2 + 0.45, y0 + h, d + 0.1), c = at(f, s, y0 + h + 0.9, d - 0.5);
  sheet(q, {{a, b, c, c}}, ZINC_HI);
}
// :117
inline void mansard(MeshBuilder& q, double u0, double u1, double v0, double v1, double eave, double top, double inset, const std::string& dormerSides, double dbay = 3.0) {
  auto ring = [&](double i, double y) -> std::array<V3, 4> { return {{V3{u0 + i, y, v0 + i}, V3{u1 - i, y, v0 + i}, V3{u1 - i, y, v1 - i}, V3{u0 + i, y, v1 - i}}}; };
  const double inn = std::min(inset, std::min(u1 - u0, v1 - v0) / 2 - 0.3);
  const auto rE = ring(0.2, eave), rT = ring(inn, top);
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; sheet(q, {{rE[i], rE[j], rT[j], rT[i]}}, ZINC); }
  sheet(q, {{rT[0], rT[1], rT[2], rT[3]}}, ZINC_HI);
  for (char k : dormerSides) {
    Face f; double L;
    if (k == 'N') { f = {{u0, v1}, {1, 0}, {0, 1}}; L = u1 - u0; }
    else if (k == 'S') { f = {{u0, v0}, {1, 0}, {0, -1}}; L = u1 - u0; }
    else if (k == 'E') { f = {{u1, v0}, {0, 1}, {1, 0}}; L = v1 - v0; }
    else { f = {{u0, v0}, {0, 1}, {-1, 0}}; L = v1 - v0; }
    const double nb = std::max(1.0, jsRound(L / dbay));
    for (int i = 0; i < nb; i++) dormer(q, f, (i + 0.5) * L / nb, eave + (top - eave) * 0.14, inn * 0.24, 0.8, false);
  }
}
inline Face FRONT() { return Face{{U0, FRONT_V}, {1, 0}, {0, 1}}; }  // :134
inline const double PAVS[2][2] = {{U0, U0 + PAV_W}, {U1 - PAV_W, U1}};
inline const double MID0 = U0 + PAV_W, MID1 = U1 - PAV_W;
inline const double CENTRE = (MID0 + MID1) / 2;
// :140
inline void courses(MeshBuilder& q, const Face& f, double s0, double s1, double d) {
  rect(q, f, s0, s1, 0, 0.9, d + 0.12, STONE_D);
  for (double y = 1.3; y < GROUND_TOP - 0.4; y += 0.65) rect(q, f, s0, s1, y, y + 0.05, d + 0.03, STONE_D);
  rect(q, f, s0, s1, GROUND_TOP - 0.45, GROUND_TOP + 0.2, d + 0.12, STONE_L);
  rect(q, f, s0, s1, FIRST_TOP - 0.5, FIRST_TOP + 0.1, d + 0.1, STONE_L);
  rect(q, f, s0, s1, EAVE - 1.2, EAVE - 0.4, d + 0.2, STONE_D);
  rect(q, f, s0, s1, EAVE - 0.4, EAVE, d + 0.45, STONE_L);
  for (double s = s0 + 0.3; s < s1 - 0.1; s += 0.7) rect(q, f, s - 0.12, s + 0.12, EAVE - 0.95, EAVE - 0.4, d + 0.3, STONE_L);
}
// :150
inline void frontWall(MeshBuilder& q) {
  auto S = [](double u) { return u - U0; };
  block(q, U0, U1, FRONT_V - BLOCK_DEPTH, FRONT_V, 0, EAVE, STONE);
  for (const auto& ab : PAVS) {
    const double a = ab[0], b = ab[1];
    block(q, a, b, FRONT_V - 0.2, FRONT_V + PAV_OUT, 0, EAVE, shade(STONE, 0.97));
    const Face pf{{U0, FRONT_V + PAV_OUT}, {1, 0}, {0, 1}};
    courses(q, pf, S(a), S(b), 0);
    const double c = S((a + b) / 2);
    window(q, pf, c, 1.3, 1.6, 4.8, WOpt{false});
    block(q, (a + b) / 2 - 1.5, (a + b) / 2 + 1.5, FRONT_V + PAV_OUT, FRONT_V + PAV_OUT + 0.7, 5.6, 14.6, STONE_L);
    const double yy[2][2] = {{6.7, 10.4}, {12.2, 14.9}};
    for (const auto& y01 : yy) {
      const double y0 = y01[0], y1 = y01[1];
      rect(q, pf, c - 1.1, c + 1.1, y0, y1, 0.74, GLASS);
      rect(q, pf, c - 0.04, c + 0.04, y0, y1, 0.76, STONE_L);
      rect(q, pf, c - 1.25, c + 1.25, y1 + 0.05, y1 + 0.3, 0.76, STONE_D);
    }
    rect(q, pf, c - 1.7, c + 1.7, 14.6, 14.9, 0.8, STONE_L);
    for (double e : {S(a) + 0.35, S(b) - 0.35}) rect(q, pf, e - 0.35, e + 0.35, 0.9, EAVE - 1.2, 0.06, STONE_D);
  }
  const Face mf{{U0, FRONT_V}, {1, 0}, {0, 1}};
  courses(q, mf, S(MID0), S(MID1), 0);
  const double gates[2] = {MID0 + (CENTRE - ENTRY_W / 2 - 1.4 - MID0) / 2, MID1 - (MID1 - CENTRE - ENTRY_W / 2 - 1.4) / 2};
  for (double g : gates) {
    const double c = S(g);
    arch(q, mf, c, GATE_W + 0.8, 0.9, 3.4, 5.1, 0.14, STONE_L);
    arch(q, mf, c, GATE_W, 0.9, 3.2, 4.8, 0.2, IRON);
    for (double s = c - GATE_W / 2 + 0.3; s < c + GATE_W / 2 - 0.1; s += 0.3) rect(q, mf, s - 0.02, s + 0.02, 0.9, 3.2, 0.24, GILT);
    rect(q, mf, c - 1.7, c + 1.7, 6.7, 10.2, 0.1, STONE_D);
    rect(q, mf, c - 1.45, c + 1.45, 6.95, 9.95, 0.14, STONE_L);
    rect(q, mf, c - 1.9, c + 1.9, 10.2, 10.45, 0.2, STONE_L);
    tri(q, mf, {c - 1.9, 10.45}, {c + 1.9, 10.45}, {c, 10.45 + 0.8}, 0.2, STONE_L);
    window(q, mf, c, 1.2, 12.3, 14.6, WOpt{true, false, 'i'});
  }
  const double c = S(CENTRE);
  arch(q, mf, c, ENTRY_W + 1.6, 0.9, ENTRY_TOP - 1.2, ENTRY_TOP + 1.0, 0.16, STONE_L);
  arch(q, mf, c, ENTRY_W, 0.9, ENTRY_TOP - 1.9, ENTRY_TOP, 0.22, GLASS_LIT);
  rect(q, mf, c - 0.04, c + 0.04, 0.9, ENTRY_TOP - 1.9, 0.26, GILT);
  for (int k = 0; k < 6; k++) {
    const double a0 = M_PI * k / 6 - M_PI / 2 + 0, a1 = M_PI * (k + 1) / 6 - M_PI / 2;
    q.quad({{at(mf, c + jsSin(a0) * 1.7, 0.9, 0.4 + jsCos(a0) * 0.9), at(mf, c + jsSin(a1) * 1.7, 0.9, 0.4 + jsCos(a1) * 0.9), at(mf, c + jsSin(a1) * 1.7, 3.5, 0.4 + jsCos(a1) * 0.9), at(mf, c + jsSin(a0) * 1.7, 3.5, 0.4 + jsCos(a0) * 0.9)}},
      {mf.n[0], 0, mf.n[1]}, UV, shade(GILT, 0.8), FIXED);
  }
  rect(q, mf, c - 1.8, c + 1.8, 3.5, 3.9, 0.45, BRONZE);
  for (double sgn : {-1.0, 1.0}) {
    rect(q, mf, c + sgn * 4.6 - 0.9, c + sgn * 4.6 + 0.9, 1.8, 5.0, 0.1, STONE_D);
    rect(q, mf, c + sgn * 4.6 - 0.55, c + sgn * 4.6 + 0.55, 2.2, 4.6, 0.14, STONE_L);
    rect(q, mf, c + sgn * (ENTRY_W / 2 + 0.55) - 0.3, c + sgn * (ENTRY_W / 2 + 0.55) + 0.3, 1.0, ENTRY_TOP + 0.5, 0.2, STONE_L);
    const double s = c + sgn * (ENTRY_W / 2 + 1.7);
    block(q, mf.o[0] + s - 0.35, mf.o[0] + s + 0.35, FRONT_V + 0.5, FRONT_V + 1.2, 0, 0.9, STONE_D);
    column(q, mf.o[0] + s, FRONT_V + 0.85, 0.9, 0.9 + CARY_H, 0.24, BRONZE);
    block(q, mf.o[0] + s - 0.22, mf.o[0] + s + 0.22, FRONT_V + 0.63, FRONT_V + 1.07, 0.9 + CARY_H, 0.9 + CARY_H + 0.4, GILT);
  }
  rect(q, mf, c - ENTRY_W / 2 - 1.5, c + ENTRY_W / 2 + 1.5, GROUND_TOP - 0.5, GROUND_TOP, 0.4, STONE_L);
  rect(q, mf, c - ENTRY_W / 2 - 0.6, c + ENTRY_W / 2 + 0.6, GROUND_TOP, GROUND_TOP + 0.9, 0.5, STONE);
  rect(q, mf, c - 2.4, c + 2.4, GROUND_TOP + 0.2, GROUND_TOP + 0.9, 0.62, STONE_L);
  balcony(q, mf, c - 3.5, c + 3.5, GROUND_TOP + 1.2, 0.8, true);
  rect(q, mf, c - 3.7, c + 3.7, GROUND_TOP + 0.9, GROUND_TOP + 1.0, 0.85, STONE_L);
  for (double sgn : {-1.0, 1.0}) {
    window(q, mf, c + sgn * 1.25, 1.6, GROUND_TOP + 1.6, 9.6, WOpt{true});
    column(q, mf.o[0] + c + sgn * 3.15, FRONT_V + 0.45, GROUND_TOP + 1.2, 9.5, 0.38, STONE_L);
    block(q, mf.o[0] + c + sgn * 3.15 - 0.45, mf.o[0] + c + sgn * 3.15 + 0.45, FRONT_V + 0.05, FRONT_V + 0.85, GROUND_TOP + 1.2, GROUND_TOP + 1.5, STONE_D);
  }
  rect(q, mf, c - 3.9, c + 3.9, 10.4, 10.7, 0.3, STONE_L);
  tri(q, mf, {c - 3.9, 10.7}, {c + 3.9, 10.7}, {c, 10.7 + PED_RISE}, 0.3, STONE_L);
  tri(q, mf, {c - 2.7, 10.75}, {c + 2.7, 10.75}, {c, 10.75 + PED_RISE * 0.6}, 0.32, STONE_D);
  for (double sgn : {-1.0, 1.0}) window(q, mf, c + sgn * 1.25, 1.2, 12.3, 14.8, WOpt{true, false, 'i'});
  rect(q, mf, c - 3.2, c + 3.2, 11.9, 15.4, 0.06, shade(STONE, 0.95));
}
// :228
inline void frontRoofs(MeshBuilder& q) {
  const Face f = FRONT();
  mansard(q, MID0, MID1, FRONT_V - BLOCK_DEPTH, FRONT_V, EAVE, MANSARD_TOP, MANSARD_IN, "N", 3.6);
  for (const auto& ab : PAVS) mansard(q, ab[0], ab[1], FRONT_V - BLOCK_DEPTH, FRONT_V + PAV_OUT, EAVE, PAV_TOP, 2.6, "N");
  const double c = CENTRE - U0;
  rect(q, f, c - 1.6, c + 1.6, EAVE + 0.4, EAVE + 3.6, 1.2, STONE_L);
  rect(q, f, c - 0.9, c + 0.9, EAVE + 1.0, EAVE + 2.8, 1.3, GLASS);
  rect(q, f, c - 1.9, c + 1.9, EAVE + 3.6, EAVE + 3.8, 1.4, STONE_L);
  tri(q, f, {c - 1.9, EAVE + 3.8}, {c + 1.9, EAVE + 3.8}, {c, EAVE + 5.0}, 1.4, STONE_L);
  for (double u : {U0 + 9, U1 - 9, CENTRE - 3, CENTRE + 3}) block(q, u - 0.5, u + 0.5, FRONT_V - 8.5, FRONT_V - 7.5, MANSARD_TOP - 0.2, MANSARD_TOP + 2.2, BRICK);
}
// :243
inline void body(MeshBuilder& q) {
  const double vb = FRONT_V - BLOCK_DEPTH;
  block(q, U0, U0 + WING_W, BACK_V, vb, 0, EAVE, STONE);
  block(q, U1 - WING_W, U1, BACK_V, vb, 0, EAVE, STONE);
  block(q, U0, U1, BACK_V, BACK_V + REAR_DEPTH, 0, EAVE, STONE);
  const double cu0 = U0 + WING_W, cu1 = U1 - WING_W, cv0 = BACK_V + REAR_DEPTH, cv1 = vb + 0.1;
  block(q, cu0, cu1, cv0, cv1, 0, COURT_ROOF, STONE);
  q.quad({{V3{cu0, COURT_ROOF + 0.02, cv0}, V3{cu1, COURT_ROOF + 0.02, cv0}, V3{cu1, COURT_ROOF + 0.02, cv1}, V3{cu0, COURT_ROOF + 0.02, cv1}}}, {0, 1, 0}, UV, shade(ZINC, 0.9), FIXED);
  mansard(q, U0, U0 + WING_W, BACK_V, vb, EAVE, MANSARD_TOP - 0.6, 2.6, "W");
  mansard(q, U1 - WING_W, U1, BACK_V, vb, EAVE, MANSARD_TOP - 0.6, 2.6, "E");
  mansard(q, U0, U1, BACK_V, BACK_V + REAR_DEPTH, EAVE, MANSARD_TOP, MANSARD_IN, "S", 3.0);
  for (double sgn : {-1.0, 1.0}) {
    const Face f = sgn < 0 ? Face{{U0, BACK_V}, {0, 1}, {-1, 0}} : Face{{U1, vb}, {0, -1}, {1, 0}};
    const double len = vb - BACK_V;
    const double nb = jsRound(len / 3.2);
    for (int i = 0; i < nb; i++) {
      const double s = (i + 0.5) * len / nb;
      const double yy[3][2] = {{1.5, 4.7}, {6.9, 10.5}, {12.2, 14.9}};
      for (const auto& y01 : yy) {
        const double y0 = y01[0], y1 = y01[1];
        rect(q, f, s - 0.62, s + 0.62, y0 - 0.08, y1 + 0.12, 0.04, STONE_L);
        rect(q, f, s - 0.55, s + 0.55, y0, y1, 0.08, GLASS);
      }
    }
    rect(q, f, 0, len, EAVE - 1.2, EAVE, 0.3, STONE_L);
    rect(q, f, 0, len, 5.6, 5.9, 0.12, STONE_L); rect(q, f, 0, len, FIRST_TOP - 0.4, FIRST_TOP, 0.12, STONE_L);
  }
  const Face g{{U1, BACK_V}, {-1, 0}, {0, -1}};
  const double W = U1 - U0;
  const int nb = 13;
  rect(q, g, 0, W, 0, 0.8, 0.12, STONE_D);
  rect(q, g, 0, W, 5.6, 5.9, 0.12, STONE_L); rect(q, g, 0, W, FIRST_TOP - 0.4, FIRST_TOP, 0.12, STONE_L);
  rect(q, g, 0, W, EAVE - 1.2, EAVE, 0.3, STONE_L);
  for (int i = 0; i < nb; i++) {
    const double s = (i + 0.5) * W / nb;
    const bool mid = std::abs(i - 6) <= 1;
    if (!mid || i != 6) window(q, g, s, 1.15, 1.2, 4.9, WOpt{true});
    window(q, g, s, 1.15, 6.9, 10.6, WOpt{false, i % 3 == 0});
    window(q, g, s, 1.0, 12.4, 14.9, WOpt{false, false, 'i'});
  }
  const double cu = (U0 + U1) / 2 - 3;
  block(q, cu - 4.5, cu + 4.5, BACK_V - 5.2, BACK_V - 0.1, 0, 0.5, STONE_D);
  block(q, cu - 4.5, cu + 4.5, BACK_V - 5.2, BACK_V - 0.1, 0.5, 4.2, GLASS);
  block(q, cu - 4.7, cu + 4.7, BACK_V - 5.4, BACK_V + 0.1, 4.2, 4.5, IRON);
  for (int k = 0; k <= 6; k++) block(q, cu - 4.5 + k * 1.5 - 0.05, cu - 4.5 + k * 1.5 + 0.05, BACK_V - 5.25, BACK_V - 5.15, 0.5, 4.2, IRON);
  const double lu = LANTERN[0], lv = LANTERN[1];
  auto ring = [&](double r, double y) { std::vector<V3> v; for (int k = 0; k < 8; k++) { const double a = (k + 0.5) * M_PI / 4; v.push_back({lu + jsSin(a) * r, y, lv + jsCos(a) * r}); } return v; };
  const auto rb = ring(LANTERN_R, COURT_ROOF), re = ring(LANTERN_R - 0.2, LANTERN_EAVE), rt = ring(1.6, LANTERN_TOP);
  for (int k = 0; k < 8; k++) {
    const int j = (k + 1) % 8;
    sheet(q, {{rb[k], rb[j], re[j], re[k]}}, GLASS);
    sheet(q, {{re[k], re[j], rt[j], rt[k]}}, ZINC);
    beam(q, {rb[k][0], COURT_ROOF, rb[k][2]}, {re[k][0], LANTERN_EAVE, re[k][2]}, 0.07, STONE_D);
  }
  sheet(q, {{rt[0], rt[1], rt[2], rt[3]}}, ZINC); sheet(q, {{rt[4], rt[5], rt[6], rt[7]}}, ZINC); sheet(q, {{rt[0], rt[3], rt[4], rt[7]}}, ZINC);
}
// :313
inline void railing(MeshBuilder& q) {
  const double u0 = U0 - 1.5, u1 = U1 + 1.5, rv = FRONT_V + RAIL_OUT;
  block(q, u0, u1, rv - 0.25, rv + 0.25, 0, 0.6, STONE_D);
  block(q, u0, u1, rv - 0.1, rv + 0.1, 0.6, 0.72, IRON);
  block(q, u0, u1, rv - 0.08, rv + 0.08, RAIL_H - 0.12, RAIL_H, IRON);
  for (double u = u0 + RAIL_EVERY / 2; u < u1; u += RAIL_EVERY) {
    block(q, u - 0.025, u + 0.025, rv - 0.025, rv + 0.025, 0.72, RAIL_H, IRON);
    block(q, u - 0.045, u + 0.045, rv - 0.045, rv + 0.045, RAIL_H, RAIL_H + 0.25, GILT);
  }
  for (double u : {u0 + 0.35, MID0 + 0.4, MID1 - 0.4, u1 - 0.35}) {
    block(q, u - 0.35, u + 0.35, rv - 0.35, rv + 0.35, 0, 2.6, STONE);
    block(q, u - 0.17, u + 0.17, rv - 0.17, rv + 0.17, 2.6, 3.0, GILT);
  }
  q.quad({{V3{u0, 0.04, rv}, V3{u1, 0.04, rv}, V3{u1, 0.04, FRONT_V}, V3{u0, 0.04, FRONT_V}}}, {0, 1, 0}, UV, PAVE, FIXED);
}
}  // namespace gun_ts

// hotel-gunsburg.ts:329
inline void hotelGunsburg(MeshBuilder& out, const Fit&) {
  using namespace gun_ts;
  const size_t first = out.positions.size() / 3;
  MeshBuilder q;
  body(q);
  frontWall(q);
  frontRoofs(q);
  railing(q);
  const double c = jsCos(TURN), s = jsSin(TURN);
  louvre_palace_ts::into(out, q, P{ANCHOR[0], ANCHOR[1]}, c, s);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
