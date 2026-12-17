// lmT33: paris/hotel-colbert-torcy.ts (hotelColbertTorcy). `// hotel-colbert-torcy.ts:N` tags. Names in geo::lmt29::colb_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"

namespace geo {
namespace lmt29 {
namespace colb_ts {
using hk::Face; using hk::P; using hk::V3; using hk::UV; using hk::FIXED;
using hk::sheet; using hk::at; using hk::rect; using hk::tri; using hk::ledge; using hk::arch;
using geo::block; using geo::beam; using geo::hex; using geo::shade;
inline const double TURN = (-109.9 * M_PI) / 180;  // hotel-colbert-torcy.ts:27
inline const P ORIGIN = {-17.4, 28.7};
constexpr double FLOOR = 0.5, LOT_W = 36.6, LOT_D = 52.3;
constexpr double FRONT_D = 5.4, PAV_W = 8.2, STRING = 6.1, EAVE = 9.8, FRONT_TOP = 14.3, FRONT_IN = 1.9, PAV_TOP = 16.0, PAV_IN = 2.6;
constexpr double WING_TOP = 15.0, WING_IN = 2.3, QUOIN = 0.95, GATE_W = 3.2, GATE_SPRING = 2.9, GATE_TOP = 4.5, GATE_PIER = 1.3;
constexpr double WIN_W = 1.4, UP_SILL = 6.9, UP_HEAD = 9.1, ARCH_W = 1.8;
constexpr double BAYS_BODY[5] = {2.0, 6.0, 10.1, 14.2, 18.2};
constexpr double COURT_V0 = FRONT_D, COURT_V1 = 29.0, LOGIS_V1 = 36.3, LOGIS_EAVE = 14.6, LOGIS_TOP = 19.8, LOGIS_IN = 2.9;
constexpr double GARDEN_WING_S = 5.4, GARDEN_WING_N = 6.5, GARDEN_TOP = 18.0, HALL_EAVE = 7.0, HALL_TOP = 9.4;
inline const Rgb STONE = hex("#d3c8ae");
inline const Rgb STONE_D = hex("#bdb08f");
inline const Rgb STONE_L = hex("#e2d9c1");
inline const Rgb PANEL = hex("#cfc6b4");
inline const Rgb SLATE = hex("#3f4759");
inline const Rgb SLATE_HI = hex("#4d566a");
inline const Rgb GLASS = {0.17, 0.21, 0.27};
inline const Rgb GLASS_HALL = hex("#7d98a0");
inline const Rgb DOOR = hex("#2a4a9c");
inline const Rgb DOOR_D = hex("#1d3678");
inline const Rgb COURT_PAVE = hex("#aa9f89");
inline const Rgb CHIMNEY = hex("#c9bda4");

// :107
inline void strip(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double d, double step = 0.62) {
  rect(q, f, s0, s1, y0, y1, d, STONE_D);
  for (double y = y0 + step; y < y1 - 0.1; y += step) rect(q, f, s0, s1, y, y + 0.07, d + 0.02, shade(STONE_D, 0.72));
}
// :112
inline void sqWin(MeshBuilder& q, const Face& f, double s, double y0, double y1, double w, double d) {
  rect(q, f, s - w / 2 - 0.22, s + w / 2 + 0.22, y0 - 0.15, y1 + 0.3, d + 0.04, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, y0, y1, d + 0.09, GLASS);
  rect(q, f, s - 0.03, s + 0.03, y0, y1, d + 0.11, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, (y0 + y1) / 2 + 0.2, (y0 + y1) / 2 + 0.26, d + 0.11, STONE_L);
  ledge(q, f, s - w / 2 - 0.3, s + w / 2 + 0.3, y0 - 0.25, y0 - 0.1, d + 0.2, STONE_L);
}
// :119
inline void archWin(MeshBuilder& q, const Face& f, double s, double y0, double spring, double top, double w, double d) {
  arch(q, f, s, w + 0.6, y0 - 0.1, spring, top + 0.3, d + 0.04, STONE_L);
  arch(q, f, s, w, y0, spring, top, d + 0.09, GLASS);
  rect(q, f, s - 0.03, s + 0.03, y0, spring, d + 0.11, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, spring - 0.04, spring + 0.04, d + 0.11, STONE_L);
}
// :127
inline void mansard(MeshBuilder& q, double u0, double u1, double v0, double v1, double eave, double top, double inset) {
  const double inn = std::min(inset, std::min(u1 - u0, v1 - v0) / 2 - 0.2);
  auto ring = [&](double i, double y) -> std::array<V3, 4> { return {{V3{u0 + i, y, v0 + i}, V3{u1 - i, y, v0 + i}, V3{u1 - i, y, v1 - i}, V3{u0 + i, y, v1 - i}}}; };
  const auto rE = ring(0.1, eave), rT = ring(inn, top);
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; sheet(q, {{rE[i], rE[j], rT[j], rT[i]}}, SLATE); }
  sheet(q, {{rT[0], rT[1], rT[2], rT[3]}}, SLATE_HI);
  beam(q, {u0 + inn, top + 0.05, (v0 + v1) / 2}, {u1 - inn, top + 0.05, (v0 + v1) / 2}, 0.04, SLATE);
}
// :135
inline void chimney(MeshBuilder& q, double x, double z, double y) {
  block(q, x - 0.5, x + 0.5, z - 0.4, z + 0.4, y - 0.2, y + 1.9, CHIMNEY);
  block(q, x - 0.6, x + 0.6, z - 0.5, z + 0.5, y + 1.9, y + 2.1, STONE_D);
}
inline const Face STREET = {{0, 0}, {1, 0}, {0, -1}};  // :140

// :143 The street front
inline void streetFront(MeshBuilder& q) {
  const Face& f = STREET;
  const double W = LOT_W;
  const double gc = W / 2, bodyS = PAV_W;
  rect(q, f, 0, W, 0, 0.7, 0.04, STONE_D);
  ledge(q, f, 0, W, STRING - 0.25, STRING + 0.18, 0.28, STONE_L);
  ledge(q, f, 0, W, EAVE - 0.55, EAVE + 0.05, 0.5, STONE_L);
  rect(q, f, 0, W, EAVE - 1.1, EAVE - 0.55, 0.06, STONE_D);
  const double quo[4][2] = {{0, QUOIN}, {PAV_W - QUOIN, PAV_W}, {W - PAV_W, W - PAV_W + QUOIN}, {W - QUOIN, W}};
  for (const auto& ab : quo) strip(q, f, ab[0], ab[1], 0, EAVE - 0.55, 0.12);
  for (double c : {PAV_W / 2, W - PAV_W / 2}) {
    rect(q, f, c - 2.45, c + 2.45, 0.9, STRING - 0.45, 0.06, PANEL);
    rect(q, f, c - 2.45, c + 2.45, STRING + 0.4, EAVE - 1.25, 0.06, PANEL);
    archWin(q, f, c, 1.3, 3.1, 4.1, ARCH_W, 0.06);
    rect(q, f, c - 1.1, c + 1.1, 0.75, 1.15, 0.12, STONE_L);
    archWin(q, f, c, UP_SILL - 0.1, 8.3, 9.3, ARCH_W, 0.06);
    ledge(q, f, c - 1.3, c + 1.3, UP_SILL - 0.4, UP_SILL - 0.25, 0.24, STONE_L);
  }
  auto bs = [&](double r) { return bodyS + r; };
  for (double r : {4.0, 16.2}) strip(q, f, bs(r - 0.4), bs(r + 0.4), 0.7, STRING - 0.25, 0.1);
  const double pan[4][2] = {{0.9, 3.5}, {4.5, 7.3}, {12.9, 15.8}, {16.9, 19.3}};
  for (const auto& ab : pan) {
    const double a = ab[0], b = ab[1];
    rect(q, f, bs(a), bs(b), 1.1, STRING - 0.7, 0.07, PANEL);
    rect(q, f, bs(a) + 0.08, bs(b) - 0.08, 1.18, STRING - 0.78, 0.09, shade(PANEL, 1.05));
  }
  for (double r : BAYS_BODY) {
    rect(q, f, bs(r - 1.25), bs(r + 1.25), UP_SILL - 0.9, EAVE - 1.25, 0.05, PANEL);
    sqWin(q, f, bs(r), UP_SILL, UP_HEAD, WIN_W, 0.05);
  }
  for (double r : {4.0, 16.2}) strip(q, f, bs(r - 0.4), bs(r + 0.4), STRING + 0.2, EAVE - 0.6, 0.1);
  const double piers = GATE_W / 2 + GATE_PIER;
  strip(q, f, gc - piers, gc - GATE_W / 2, 0, GATE_SPRING, 0.2, 0.55);
  strip(q, f, gc + GATE_W / 2, gc + piers, 0, GATE_SPRING, 0.2, 0.55);
  arch(q, f, gc, 2 * piers, GATE_SPRING - 0.01, GATE_SPRING, GATE_TOP + GATE_PIER, 0.2, STONE_D);
  for (int i = 1; i < 7; i++) {
    const double a = M_PI * i / 7, r0 = GATE_W / 2, r1 = piers;
    const V3 p0 = at(f, gc - jsCos(a) * r0, GATE_SPRING + jsSin(a) * (GATE_TOP - GATE_SPRING), 0.23);
    const V3 p1 = at(f, gc - jsCos(a) * r1, GATE_SPRING + jsSin(a) * (GATE_TOP - GATE_SPRING + GATE_PIER), 0.23);
    beam(q, p0, p1, 0.035, shade(STONE_D, 0.7));
  }
  rect(q, f, gc - 0.35, gc + 0.35, GATE_TOP - 0.1, GATE_TOP + GATE_PIER + 0.35, 0.3, STONE_L);
  arch(q, f, gc, GATE_W, 0.0, GATE_SPRING, GATE_TOP, 0.26, DOOR);
  rect(q, f, gc - 0.03, gc + 0.03, 0.0, GATE_SPRING, 0.3, DOOR_D);
  for (double sg : {-1.0, 1.0}) {
    const double yy[2][2] = {{0.25, 1.35}, {1.55, 2.65}};
    for (const auto& y01 : yy) {
      const double s0 = gc + sg * 0.2, s1 = gc + sg * (GATE_W / 2 - 0.2);
      rect(q, f, std::min(s0, s1), std::max(s0, s1), y01[0], y01[1], 0.29, DOOR_D);
    }
  }
  const int N = 10;
  for (int i = 0; i < N; i++) {
    const double a0 = 2 * M_PI * i / N, a1 = 2 * M_PI * (i + 1) / N, cy = GATE_SPRING + 0.7, r = 0.5;
    tri(q, f, {gc, cy}, {gc + jsCos(a0) * r, cy + jsSin(a0) * r}, {gc + jsCos(a1) * r, cy + jsSin(a1) * r}, 0.3, DOOR_D);
  }
  ledge(q, f, gc - piers - 0.2, gc + piers + 0.2, STRING - 0.4, STRING + 0.22, 0.42, STONE_L);
}

// :213
inline void courtFace(MeshBuilder& q, const Face& f, double len, int nb, int tiers, double eave) {
  const double bay = len / nb;
  rect(q, f, 0, len, 0, 0.6, 0.04, STONE_D);
  const double ground = tiers == 3 ? 5.0 : 4.6;
  for (int i = 0; i <= nb; i++) {
    const double s = i * bay, a = std::max(0.0, s - 0.28), b = std::min(len, s + 0.28);
    rect(q, f, a, b, 0.6, eave - 0.9, 0.2, STONE_L);
  }
  ledge(q, f, 0, len, ground - 0.3, ground + 0.3, 0.32, STONE_L);
  ledge(q, f, 0, len, eave - 0.9, eave, 0.5, STONE_L);
  for (int i = 0; i < nb; i++) {
    const double s = (i + 0.5) * bay;
    archWin(q, f, s, 0.9, ground - 1.5, ground - 0.5, bay - 1.25, 0.08);
    if (tiers == 3) {
      sqWin(q, f, s, ground + 1.0, ground + 4.3, bay - 1.5, 0.08);
      sqWin(q, f, s, ground + 6.0, ground + 7.7, bay - 1.9, 0.08);
    } else sqWin(q, f, s, ground + 1.0, eave - 1.6, bay - 1.6, 0.08);
  }
  if (tiers == 3) ledge(q, f, 0, len, ground + 4.9, ground + 5.15, 0.3, STONE_L);
  rect(q, f, 0, len, eave, eave + 0.18, 0.4, STONE_L);
  rect(q, f, 0, len, eave + 0.18, eave + 0.78, 0.38, STONE_D);
  for (double s = 0.3; s < len - 0.1; s += 0.8) rect(q, f, s - 0.12, s + 0.12, eave + 0.18, eave + 0.78, 0.42, STONE_L);
  rect(q, f, 0, len, eave + 0.78, eave + 0.95, 0.4, STONE_L);
}
// :243
inline void fronton(MeshBuilder& q, const Face& f, double s, double y, double d) {
  rect(q, f, s - 1.4, s + 1.4, y, y + 1.5, d, STONE_L);
  rect(q, f, s - 0.7, s + 0.7, y + 0.3, y + 1.2, d + 0.05, GLASS);
  tri(q, f, {s - 1.6, y + 1.5}, {s + 1.6, y + 1.5}, {s, y + 2.5}, d + 0.05, STONE_L);
}
// :249
inline void buildings(MeshBuilder& q) {
  const double W = LOT_W;
  const double eS = PAV_W, eN = W - PAV_W;
  block(q, 0, W, 0, FRONT_D, 0, EAVE, STONE);
  block(q, 0, PAV_W, 0, COURT_V1, 0, EAVE, STONE);
  block(q, W - PAV_W, W, 0, COURT_V1, 0, EAVE, STONE);
  block(q, 0, W, COURT_V1, LOGIS_V1, 0, LOGIS_EAVE, STONE);
  block(q, 0, GARDEN_WING_S, LOGIS_V1, LOT_D, 0, LOGIS_EAVE, STONE);
  block(q, W - GARDEN_WING_N, W, LOGIS_V1, LOT_D, 0, LOGIS_EAVE, STONE);
  block(q, GARDEN_WING_S, W - GARDEN_WING_N, LOGIS_V1, LOT_D, 0, HALL_EAVE, shade(STONE_D, 0.9));
  mansard(q, 0, W, 0, FRONT_D, EAVE, FRONT_TOP, FRONT_IN);
  const double px[2][2] = {{0, PAV_W}, {W - PAV_W, W}};
  for (const auto& xx : px) {
    mansard(q, xx[0], xx[1], 0, PAV_W, EAVE, PAV_TOP, PAV_IN);
    mansard(q, xx[0], xx[1], PAV_W, COURT_V1, EAVE, WING_TOP, WING_IN);
  }
  mansard(q, 0, W, COURT_V1, LOGIS_V1, LOGIS_EAVE + 0.95, LOGIS_TOP, LOGIS_IN);
  mansard(q, 0, GARDEN_WING_S, LOGIS_V1, LOT_D, LOGIS_EAVE, GARDEN_TOP, 2.2);
  mansard(q, W - GARDEN_WING_N, W, LOGIS_V1, LOT_D, LOGIS_EAVE, GARDEN_TOP, 2.1);
  const double h0 = GARDEN_WING_S + 0.1, h1 = W - GARDEN_WING_N - 0.1;
  sheet(q, {{V3{h0, HALL_EAVE + 0.02, LOGIS_V1}, V3{h1, HALL_EAVE + 0.02, LOGIS_V1}, V3{h1, HALL_EAVE + 0.02, LOT_D}, V3{h0, HALL_EAVE + 0.02, LOT_D}}}, shade(SLATE_HI, 1.1));
  const double lv0 = LOGIS_V1 + 4, lv1 = LOT_D - 3;
  auto rg = [&](double i, double y) -> std::array<V3, 4> { return {{V3{h0 + 1.5 + i, y, lv0 + i}, V3{h1 - 1.5 - i, y, lv0 + i}, V3{h1 - 1.5 - i, y, lv1 - i}, V3{h0 + 1.5 + i, y, lv1 - i}}}; };
  const auto g0 = rg(0, HALL_EAVE), g1 = rg(3.5, HALL_TOP);
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; sheet(q, {{g0[i], g0[j], g1[j], g1[i]}}, GLASS_HALL); }
  sheet(q, {{g1[0], g1[1], g1[2], g1[3]}}, GLASS_HALL);
  sheet(q, {{V3{eS, 0.7, COURT_V0}, V3{eN, 0.7, COURT_V0}, V3{eN, 0.7, COURT_V1}, V3{eS, 0.7, COURT_V1}}}, COURT_PAVE);
  const double ch[6][3] = {{4, 32.5, LOGIS_TOP}, {14, 32.5, LOGIS_TOP}, {24, 32.5, LOGIS_TOP}, {33, 32.5, LOGIS_TOP}, {4.1, 14, WING_TOP}, {W - 4.1, 14, WING_TOP}};
  for (const auto& c : ch) chimney(q, c[0], c[1], c[2]);
  courtFace(q, Face{{eN, COURT_V1}, {-1, 0}, {0, -1}}, eN - eS, 5, 3, LOGIS_EAVE);
  courtFace(q, Face{{eS, COURT_V0}, {0, 1}, {1, 0}}, COURT_V1 - COURT_V0, 3, 2, EAVE);
  courtFace(q, Face{{eN, COURT_V1}, {0, -1}, {-1, 0}}, COURT_V1 - COURT_V0, 3, 2, EAVE);
  courtFace(q, Face{{eS, COURT_V0}, {1, 0}, {0, 1}}, eN - eS, 5, 2, EAVE);
  const Face G{{W, LOGIS_V1}, {-1, 0}, {0, 1}};
  const double gl = W;
  courtFace(q, G, gl, 10, 3, LOGIS_EAVE);
  fronton(q, G, W / 2, LOGIS_EAVE + 1.6, 0.6);
  rect(q, Face{{W - GARDEN_WING_N, LOT_D}, {-1, 0}, {0, 1}}, 0, W - GARDEN_WING_N - GARDEN_WING_S, 0, HALL_EAVE, 0.02, shade(STONE_D, 0.95));
  rect(q, Face{{W, LOT_D}, {-1, 0}, {0, 1}}, 0, W, 0, LOGIS_EAVE, 0.01, shade(STONE, 0.93));
}
}  // namespace colb_ts

// hotel-colbert-torcy.ts:296
inline void hotelColbertTorcy(MeshBuilder& out, const Fit&) {
  using namespace colb_ts;
  const size_t first = out.positions.size() / 3;
  MeshBuilder q;
  buildings(q);
  streetFront(q);
  const double c = jsCos(TURN), s = jsSin(TURN);
  louvre_palace_ts::into(out, q, ORIGIN, c, s);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
