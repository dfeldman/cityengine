// lmT29: paris/hotel-miramion.ts (hotelMiramion). `// hotel-miramion.ts:N` tags. Names in geo::lmt29::miramion_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt29 {
namespace miramion_ts {
using hk::Face; using hk::P; using hk::V3; using hk::UV; using hk::FIXED;
using hk::at; using hk::rect; using hk::tri;
using geo::block; using geo::beam; using geo::hex; using geo::shade; using geo::roof;
inline const double TURN = -jsAtan2(22.6, 52.3);  // hotel-miramion.ts:11
inline const P ORIGIN = {-18.3, 28.9};
constexpr double FLOOR = 0.5, FRONT_LEN = 56, RANGE_DEPTH = 10, EAVE = 8.8, RIDGE = 12.8, BAY = 3.4, PLINTH = 0.7;
constexpr double SILL0 = 1.0, HEAD0 = 3.3, SILL1 = 4.6, HEAD1 = 7.6, GATE_U = 20.5, GATE_W = 3.1, GATE_H = 3.9, PORTAL_H = 5.6, DORMER_EVERY = 6.8;
constexpr double EAST_U0 = 31, EAST_U1 = 47, EAST_EAVE = 10.0, EAST_RIDGE = 15.8;
constexpr double WEST_W = 9.5, WING_BACK = 38, WING_EAVE = 9.4, WING_RIDGE = 16.5;
constexpr double COURT_Z = -9.5, MAIN_Z = -19, MAIN_BACK = -38, MAIN_U0 = 9.5, MAIN_U1 = 36.5, MAIN_EAVE = 10.6, MAIN_RIDGE = 22;
constexpr double EASTWING_U0 = 36.5, EASTWING_U1 = 50, EASTWING_TOP = 12.8;
inline const Rgb STONE = hex("#d6c9a5");  // :41
inline const Rgb STONE_D = hex("#b8a984");
inline const Rgb STONE_L = hex("#e6dcc0");
inline const Rgb COURT_STONE = hex("#c9b78c");
inline const Rgb SLATE = hex("#6a6f77");
inline const Rgb GLASS = {0.2, 0.24, 0.3};
inline const Rgb FRAME = hex("#e9e6dc");
inline const Rgb DOOR = hex("#2d4a78");
inline const Rgb IRON = {0.1, 0.1, 0.11};
inline const Rgb PAVE = hex("#7d7a74");
inline const Rgb ZINC = hex("#8e9aa3");
inline const Rgb BRICK = hex("#a56a50");

inline Face faceN(const P& o, const P& n) { return Face{o, {n[1], -n[0]}, n}; }  // :55
// hotel-miramion.ts:64 (7 slices)
inline void arch7(MeshBuilder& q, const Face& f, double sc, double w, double y0, double spring, double top, double d, const Rgb& col) {
  rect(q, f, sc - w / 2, sc + w / 2, y0, spring, d, col);
  const double r = w / 2, h = top - spring;
  const int N = 7;
  for (int i = 0; i < N; i++) {
    const double a0 = M_PI * i / N, a1 = M_PI * (i + 1) / N;
    tri(q, f, {sc, spring}, {sc - jsCos(a0) * r, spring + jsSin(a0) * h}, {sc - jsCos(a1) * r, spring + jsSin(a1) * h}, d, col);
  }
}
// hotel-miramion.ts:73
inline void oculus(MeshBuilder& q, const Face& f, double s, double y, double r, double d) {
  const int N = 10;
  struct Ring { double rr; Rgb col; double dd; };
  const Ring rings[2] = {{r + 0.22, STONE_L, d}, {r, GLASS, d + 0.04}};
  for (const Ring& rg : rings) {
    for (int i = 0; i < N; i++) {
      const double a0 = 2 * M_PI * i / N, a1 = 2 * M_PI * (i + 1) / N;
      tri(q, f, {s, y}, {s + jsCos(a0) * rg.rr, y + jsSin(a0) * rg.rr}, {s + jsCos(a1) * rg.rr, y + jsSin(a1) * rg.rr}, rg.dd, rg.col);
    }
  }
}
// hotel-miramion.ts:82
inline void dormer(MeshBuilder& q, const Face& f, double s, double y0, double w, double h, double d) {
  rect(q, f, s - w / 2 - 0.25, s + w / 2 + 0.25, y0, y0 + h + 0.1, d, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, y0 + 0.25, y0 + h - 0.1, d + 0.04, GLASS);
  rect(q, f, s - 0.04, s + 0.04, y0 + 0.25, y0 + h - 0.1, d + 0.07, FRAME);
  rect(q, f, s - w / 2, s + w / 2, y0 + h * 0.55, y0 + h * 0.55 + 0.06, d + 0.07, FRAME);
  tri(q, f, {s - w / 2 - 0.4, y0 + h + 0.1}, {s + w / 2 + 0.4, y0 + h + 0.1}, {s, y0 + h + w * 0.45}, d + 0.08, STONE_L);
  tri(q, f, {s - w / 2 - 0.2, y0 + h + 0.12}, {s + w / 2 + 0.2, y0 + h + 0.12}, {s, y0 + h + w * 0.4}, d + 0.1, STONE);
}
// hotel-miramion.ts:90
inline void window(MeshBuilder& q, const Face& f, double s, double y0, double y1, double w, double d, bool bars = false, const Rgb& surround = STONE_L) {
  rect(q, f, s - w / 2 - 0.22, s + w / 2 + 0.22, y0 - 0.12, y1 + 0.3, d, surround);
  rect(q, f, s - w / 2, s + w / 2, y0, y1, d + 0.04, GLASS);
  if (bars) {
    for (int k = 1; k < 4; k++) rect(q, f, s - w / 2 + (k * w) / 4 - 0.03, s - w / 2 + (k * w) / 4 + 0.03, y0, y1, d + 0.07, IRON);
    rect(q, f, s - w / 2, s + w / 2, (y0 + y1) / 2 - 0.03, (y0 + y1) / 2 + 0.03, d + 0.07, IRON);
    return;
  }
  rect(q, f, s - 0.04, s + 0.04, y0, y1, d + 0.07, FRAME);
  for (double y = y0 + (y1 - y0) / 4; y < y1 - 0.1; y += (y1 - y0) / 4) rect(q, f, s - w / 2, s + w / 2, y - 0.03, y + 0.03, d + 0.07, FRAME);
  rect(q, f, s - w / 2, s + w / 2, y0 - 0.1, y0, d + 0.12, STONE_D);
}
// hotel-miramion.ts:129
inline void portal(MeshBuilder& q, const Face& f, double c) {
  const double W = GATE_W + 2.1;
  rect(q, f, c - W / 2, c + W / 2, 0, PORTAL_H, 0.12, STONE_D);
  for (double y = 0.4; y < PORTAL_H; y += 0.45) for (double sg : {-1.0, 1.0}) rect(q, f, c + sg * (GATE_W / 2 + 0.1), c + sg * (W / 2), y, y + 0.04, 0.16, shade(STONE_D, 0.75));
  arch7(q, f, c, GATE_W + 0.5, 0, GATE_H - 1.1, GATE_H + 0.35, 0.16, STONE_L);
  arch7(q, f, c, GATE_W, 0, GATE_H - 1.5, GATE_H, 0.2, DOOR);
  rect(q, f, c - 0.03, c + 0.03, 0, GATE_H - 1.5, 0.24, IRON);
  for (double y = 0.5; y < GATE_H - 1.3; y += 0.6) rect(q, f, c - GATE_W / 2, c + GATE_W / 2, y, y + 0.04, 0.23, shade(DOOR, 0.7));
  rect(q, f, c - W / 2 - 0.3, c + W / 2 + 0.3, PORTAL_H, PORTAL_H + 0.45, 0.4, STONE_L);
  rect(q, f, c - W / 2 + 0.3, c + W / 2 - 0.3, GATE_H + 0.7, PORTAL_H - 0.2, 0.2, STONE_L);
  rect(q, f, c - W / 2 + 0.6, c + W / 2 - 0.6, GATE_H + 0.95, GATE_H + 1.25, 0.24, DOOR);
  window(q, f, c, PORTAL_H + 0.7, PORTAL_H + 1.9, 1.0, 0.08);
  dormer(q, f, c, EAVE + 0.1, 1.3, 2.3, 0.05);
}
// hotel-miramion.ts:101
inline void quaiFront(MeshBuilder& q) {
  const Face f = faceN({0, 0}, {0, 1});
  const double L = FRONT_LEN;
  rect(q, f, 0, L, 0, PLINTH, 0.08, STONE_D);
  rect(q, f, 0, L, 3.75, 3.95, 0.1, STONE_L);
  rect(q, f, 0, L, EAVE - 0.5, EAVE, 0.3, STONE_L);
  rect(q, f, 0, L, EAVE - 0.7, EAVE - 0.5, 0.2, STONE_D);
  const double nb = jsRound(L / BAY);
  const double du = L / nb;
  const double gateBay = jsRound((GATE_U - du / 2) / du);
  for (int i = 0; i < nb; i++) {
    const double s = (i + 0.5) * du;
    if (i == gateBay) continue;
    window(q, f, s, SILL0, HEAD0, 1.1, 0.06, true, STONE_D);
    window(q, f, s, SILL1, HEAD1, 1.2, 0.06);
  }
  const double c = (gateBay + 0.5) * du;
  portal(q, f, c);
  for (double s = 6; s < L - 4; s += DORMER_EVERY) {
    const bool ok = s > EAST_U0 - 1 && s < EAST_U1 + 1;
    if (ok) continue;
    dormer(q, f, s, EAVE + 0.1, 1.1, 2.1, 0.05);
  }
}
inline void chimney(MeshBuilder& q, double x, double z, double y0, double y1) {  // :148
  block(q, x - 0.5, x + 0.5, z - 0.35, z + 0.35, y0, y1, BRICK);
  block(q, x - 0.6, x + 0.6, z - 0.45, z + 0.45, y1, y1 + 0.2, STONE_L);
}
// hotel-miramion.ts:152
inline void body(MeshBuilder& q) {
  const double L = FRONT_LEN;
  block(q, 0, EAST_U0, -RANGE_DEPTH, 0, 0, EAVE, STONE);
  block(q, EAST_U1, L, -RANGE_DEPTH, 0, 0, EAVE, STONE);
  block(q, EAST_U0, EAST_U1, -RANGE_DEPTH - 2, 0, 0, EAST_EAVE, STONE);
  auto hip = [&](double x0, double x1, double z0, double z1, double eave, double ridge, double ix, double iz) {
    roof(q, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, eave, ridge - eave, ix, iz, SLATE);
  };
  hip(0, EAST_U0, -RANGE_DEPTH, 0, EAVE, RIDGE, 3.4, (RANGE_DEPTH + 0.6) / 2);
  hip(EAST_U1, L, -RANGE_DEPTH, 0, EAVE, RIDGE, 3.4, (RANGE_DEPTH + 0.6) / 2);
  hip(EAST_U0, EAST_U1, -RANGE_DEPTH - 2, 0, EAST_EAVE, EAST_RIDGE, 4.5, (RANGE_DEPTH + 2.6) / 2 - 0.4);
  block(q, 0, WEST_W, -WING_BACK, -RANGE_DEPTH + 0.1, 0, WING_EAVE, STONE);
  roof(q, -0.3, WEST_W + 0.3, -WING_BACK - 0.3, -RANGE_DEPTH + 0.1, WING_EAVE, WING_RIDGE - WING_EAVE, (WEST_W + 0.6) / 2, 3.5, SLATE);
  block(q, MAIN_U0, MAIN_U1, MAIN_BACK, MAIN_Z, 0, MAIN_EAVE, COURT_STONE);
  roof(q, MAIN_U0 - 0.4, MAIN_U1 + 0.4, MAIN_BACK - 0.4, MAIN_Z + 0.4, MAIN_EAVE, MAIN_RIDGE - MAIN_EAVE, 4.2, 4.6, SLATE);
  block(q, EASTWING_U0, EASTWING_U1, MAIN_BACK + 1, -RANGE_DEPTH + 0.1, 0, EASTWING_TOP, STONE);
  block(q, EASTWING_U0 + 0.4, EASTWING_U1 - 0.4, MAIN_BACK + 1.4, -RANGE_DEPTH - 0.3, EASTWING_TOP, EASTWING_TOP + 0.12, ZINC);
  q.quad({{V3{WEST_W, 0.04, COURT_Z - 0.01}, V3{EASTWING_U0, 0.04, COURT_Z - 0.01}, V3{EASTWING_U0, 0.04, MAIN_Z}, V3{WEST_W, 0.04, MAIN_Z}}}, {0, 1, 0}, UV, PAVE, FIXED);
  q.quad({{V3{0, 0.05, 0.2}, V3{FRONT_LEN, 0.05, 0.2}, V3{FRONT_LEN, 0.05, 3.0}, V3{0, 0.05, 3.0}}}, {0, 1, 0}, UV, PAVE, FIXED);
  for (double u : {6.0, 14.0, 26.0, 44.0, 52.0}) chimney(q, u, -RANGE_DEPTH * 0.45, RIDGE - 0.5, RIDGE + 1.6);
  chimney(q, 14, -33, MAIN_RIDGE - 0.6, MAIN_RIDGE + 1.8);
  chimney(q, 30, -33, MAIN_RIDGE - 0.6, MAIN_RIDGE + 1.8);
  chimney(q, 4.5, -25, WING_RIDGE - 0.4, WING_RIDGE + 1.6);
  const Face back = faceN({MAIN_U1, MAIN_BACK}, {0, -1});
  const double gl = MAIN_U1 - MAIN_U0;
  for (double s = 1.5; s < gl - 0.5; s += 3.3) { window(q, back, s, 1.2, 4.3, 1.1, 0.05); window(q, back, s, 5.2, 8.6, 1.1, 0.05); }
  rect(q, back, 0, gl, MAIN_EAVE - 0.5, MAIN_EAVE, 0.25, STONE_L);
}
// hotel-miramion.ts:190
inline void mainFront(MeshBuilder& q) {
  const Face f = faceN({MAIN_U0, MAIN_Z}, {0, 1});
  const double L = MAIN_U1 - MAIN_U0;
  rect(q, f, 0, L, 0, 0.8, 0.06, STONE_D);
  for (double y = 0.9; y < 4.1; y += 0.62) rect(q, f, 0, L, y, y + 0.05, 0.04, STONE_D);
  rect(q, f, 0, L, 4.45, 4.8, 0.12, STONE_L);
  rect(q, f, 0, L, MAIN_EAVE - 0.7, MAIN_EAVE, 0.35, STONE_L);
  rect(q, f, 0, L, MAIN_EAVE - 0.9, MAIN_EAVE - 0.7, 0.2, STONE_D);
  const double nb = jsRound(L / 3.4);
  const double du = L / nb;
  const double mid = std::floor(nb / 2);
  for (int i = 0; i < nb; i++) {
    const double s = (i + 0.5) * du;
    if (i == mid) {
      rect(q, f, s - 1.0, s + 1.0, 0.8, 3.6, 0.1, STONE_L);
      rect(q, f, s - 0.8, s + 0.8, 0.8, 3.2, 0.14, FRAME);
      rect(q, f, s - 0.02, s + 0.02, 0.8, 3.2, 0.18, IRON);
      for (int k = 0; k < 3; k++) block(q, MAIN_U0 + s - 1.0 - k * 0.15, MAIN_U0 + s + 1.0 + k * 0.15, MAIN_Z, MAIN_Z + 0.5 - k * 0.15, 0, 0.18 * (3 - k), STONE_L);
    } else {
      window(q, f, s, 1.1, 3.8, 1.2, 0.08, false, STONE_L);
    }
    window(q, f, s, 5.3, 9.0, 1.2, 0.08, false, STONE_L);
    rect(q, f, s - 0.4, s + 0.4, 4.0, 4.4, 0.12, STONE_D);
    const double y0 = MAIN_EAVE + 0.1;
    if (i % 2 == (int)mid % 2) dormer(q, f, s, y0, 1.2, 2.3, 0.05);
    else oculus(q, f, s, y0 + 1.3, 0.7, 0.05);
  }
}
}  // namespace miramion_ts

// hotel-miramion.ts:227
inline void hotelMiramion(MeshBuilder& out, const Fit&) {
  using namespace miramion_ts;
  const size_t first = out.positions.size() / 3;
  MeshBuilder q;
  body(q);
  quaiFront(q);
  mainFront(q);
  for (double u = 2; u < FRONT_LEN; u += 4.5) beam(q, {u, 0.05, 2.2}, {u, 0.8, 2.2}, 0.06, IRON);
  const double c = jsCos(TURN), s = jsSin(TURN);
  louvre_palace_ts::into(out, q, ORIGIN, c, s);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
