// lmT29: paris/hotel-vendome.ts (hotelVendome). `// hotel-vendome.ts:N` tags. Names in geo::lmt29::vend_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"

namespace geo {
namespace lmt29 {
namespace vend_ts {
using hk::Face; using hk::P; using hk::V3; using hk::UV; using hk::FIXED;
using hk::sheet; using hk::at; using hk::rect; using hk::tri; using hk::ledge;
using geo::block; using geo::beam; using geo::hex; using geo::shade;
inline const double TURN = (70.1 * M_PI) / 180;  // hotel-vendome.ts:11
inline const P ORIGIN = {-5.5, -75.4};
constexpr double FLOOR = 0.5, PLINTH = 1.5, FH = 3.7, BAY = 4.2, QUOIN = 0.9;
struct Wing { double x0, x1, z1; int floors; double mans; };
inline const Wing CORNER = {0, 22, 26, 5, 5.8};  // :22
inline const Wing WING_S = {22, 46, 24, 3, 6.0};
inline const Wing WING_N = {83, 109, 19, 3, 5.6};
inline const Wing FRONT_60 = {109, 129, 14, 3, 5.0};
constexpr double DOOR_X = 119.7;
constexpr double GATE_X0 = 51, GATE_X1 = 65, GATE_WALL_H = 9.0, GATE_W = 6.4, GATE_SPRING = 3.4, GATE_TOP = 6.6;
constexpr double HALL_X0 = 65, HALL_X1 = 81, HALL_Z1 = 22, HALL_BASE = 3.4, HALL_EAVE = 8.2, HALL_TOP = 10.0;
struct Hotel { double x0, x1, z0, z1, eave, top; int floors, bays; };
constexpr Hotel HOTEL = {42, 75, 22, 43, 15.4, 21.5, 3, 8};
constexpr int PEDIMENT_BAYS = 3;
struct Box { double x0, x1, z0, z1, eave, top; };
constexpr Box TRANSVERSE = {104, 114, 14, 65, 13.5, 18.5};
constexpr Box NORTH_BLOCK = {114, 129, 42, 63, 17.2, 23.5};
constexpr double WALL_X1 = 143, WALL_H = 2.6, DEPTH_MAX = 70;
inline const Rgb STONE = hex("#cfc5ae");  // :44
inline const Rgb STONE_D = hex("#b5aa90");
inline const Rgb STONE_L = hex("#ddd4bf");
inline const Rgb SLATE = hex("#454d5e");
inline const Rgb SLATE_HI = hex("#566074");
inline const Rgb GLASS = {0.16, 0.2, 0.25};
inline const Rgb GLASS_HALL = hex("#7f9ba3");
inline const Rgb IRON_GREEN = hex("#1f3a30");
inline const Rgb PLAQUE = hex("#3c5ea8");
inline const Rgb DOOR_WOOD = hex("#7a4a22");
inline const Rgb DOOR_GILT = hex("#c4a04a");
inline const Rgb COURT_PAVE = hex("#a69c88");
inline const Rgb CHIMNEY = hex("#c8bba2");
inline const Rgb STEEL = hex("#1e2a30");

// hotel-vendome.ts:80 (this file's arch takes a slice count, default 5)
inline void arch(MeshBuilder& q, const Face& f, double sc, double w, double y0, double spring, double top, double d, const Rgb& col, int n = 5) {
  rect(q, f, sc - w / 2, sc + w / 2, y0, spring, d, col);
  const double r = w / 2, h = top - spring;
  for (int i = 0; i < n; i++) {
    const double a0 = M_PI * i / n, a1 = M_PI * (i + 1) / n;
    tri(q, f, {sc, spring}, {sc - jsCos(a0) * r, spring + jsSin(a0) * h}, {sc - jsCos(a1) * r, spring + jsSin(a1) * h}, d, col);
  }
}
// hotel-vendome.ts:98
inline void sqWin(MeshBuilder& q, const Face& f, double s, double y0, double y1, double w, double d) {
  rect(q, f, s - w / 2 - 0.2, s + w / 2 + 0.2, y0 - 0.1, y1 + 0.28, d + 0.04, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, y0, y1, d + 0.09, GLASS);
  rect(q, f, s - 0.03, s + 0.03, y0, y1, d + 0.11, STONE_L);
  rect(q, f, s - w / 2 - 0.3, s + w / 2 + 0.3, y0 - 0.22, y0 - 0.08, d + 0.16, STONE_L);
}
// hotel-vendome.ts:104
inline void archWin(MeshBuilder& q, const Face& f, double s, double y0, double spring, double top, double w, double d) {
  arch(q, f, s, w + 0.5, y0 - 0.08, spring, top + 0.25, d + 0.04, STONE_L, 4);
  arch(q, f, s, w, y0, spring, top, d + 0.09, GLASS, 4);
  rect(q, f, s - 0.03, s + 0.03, y0, spring, d + 0.11, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, spring - 0.04, spring + 0.04, d + 0.11, STONE_L);
  rect(q, f, s - 0.2, s + 0.2, top + 0.05, top + 0.55, d + 0.12, STONE_L);
}
// hotel-vendome.ts:111
inline void strip(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double d, double step = 0.7) {
  rect(q, f, s0, s1, y0, y1, d, STONE_D);
  for (double y = y0 + step; y < y1 - 0.1; y += step) rect(q, f, s0, s1, y, y + 0.07, d + 0.02, shade(STONE_D, 0.72));
}
// hotel-vendome.ts:115
inline void mansard(MeshBuilder& q, double u0, double u1, double v0, double v1, double eave, double top, double inset) {
  const double inn = std::min(inset, std::min(u1 - u0, v1 - v0) / 2 - 0.2);
  auto ring = [&](double i, double y) -> std::array<V3, 4> { return {{V3{u0 + i, y, v0 + i}, V3{u1 - i, y, v0 + i}, V3{u1 - i, y, v1 - i}, V3{u0 + i, y, v1 - i}}}; };
  const auto rE = ring(0.1, eave), rT = ring(inn, top);
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; sheet(q, {{rE[i], rE[j], rT[j], rT[i]}}, SLATE); }
  sheet(q, {{rT[0], rT[1], rT[2], rT[3]}}, SLATE_HI);
  beam(q, {u0 + inn, top + 0.05, (v0 + v1) / 2}, {u1 - inn, top + 0.05, (v0 + v1) / 2}, 0.04, SLATE);
}
inline void chimney(MeshBuilder& q, double x, double z, double y) {  // :124
  block(q, x - 0.5, x + 0.5, z - 0.4, z + 0.4, y - 0.2, y + 1.8, CHIMNEY);
  block(q, x - 0.6, x + 0.6, z - 0.5, z + 0.5, y + 1.8, y + 2.0, STONE_D);
}
inline void dormer(MeshBuilder& q, const Face& f, double s, double y, double d) {  // :128
  rect(q, f, s - 0.85, s + 0.85, y, y + 2.0, d, STONE_L);
  rect(q, f, s - 0.5, s + 0.5, y + 0.3, y + 1.7, d + 0.05, GLASS);
  tri(q, f, {s - 1.0, y + 2.0}, {s + 1.0, y + 2.0}, {s, y + 2.9}, d + 0.05, SLATE_HI);
}
inline Face STREET(double x0) { return Face{{x0, 0}, {1, 0}, {0, -1}}; }  // :133
// hotel-vendome.ts:134
inline double wingFront(MeshBuilder& q, const Face& f, double len, int floors, double mans, int skipBay = -1) {
  (void)mans;
  const double eave = PLINTH + floors * FH;
  const double nb = std::max(1.0, jsRound(len / BAY)), bay = len / nb;
  rect(q, f, 0, len, 0, PLINTH, 0.05, STONE_D);
  for (double y = 0.5; y < PLINTH; y += 0.5) rect(q, f, 0, len, y, y + 0.05, 0.07, shade(STONE_D, 0.72));
  strip(q, f, 0, QUOIN, PLINTH, eave, 0.1);
  strip(q, f, len - QUOIN, len, PLINTH, eave, 0.1);
  for (int k = 1; k <= floors; k++) ledge(q, f, 0, len, PLINTH + k * FH - 0.18, PLINTH + k * FH + 0.12, 0.22, STONE_L);
  ledge(q, f, 0, len, eave - 0.1, eave + 0.45, 0.55, STONE_L);
  for (int i = 0; i < nb; i++) {
    const double s = (i + 0.5) * bay;
    if (skipBay == i) continue;
    arch(q, f, s, 0.7, 0.35, 0.65, 0.95, 0.07, STEEL, 3);
    for (int k = 0; k < floors; k++) {
      const double y0 = PLINTH + k * FH + 0.55;
      if (k == 0) archWin(q, f, s, y0 + 0.2, y0 + 2.2, y0 + 3.0, 1.45, 0.05);
      else sqWin(q, f, s, y0, y0 + 2.25, 1.3, 0.05);
    }
  }
  for (int i = 0; i < nb; i += 2) dormer(q, f, (i + 0.5) * bay, eave + 0.6, -0.2);
  return eave;
}
// hotel-vendome.ts:162
inline void wing(MeshBuilder& q, const Wing& w, int skipBay = -1) {
  const double len = w.x1 - w.x0;
  const double eave = PLINTH + w.floors * FH;
  block(q, w.x0, w.x1, 0, w.z1, 0, eave, STONE);
  mansard(q, w.x0, w.x1, 0, w.z1, eave, eave + w.mans, 2.4);
  wingFront(q, STREET(w.x0), len, w.floors, w.mans, skipBay);
  for (double x = w.x0 + 3; x < w.x1 - 2; x += 8) chimney(q, x, w.z1 * 0.55, eave + w.mans - 0.2);
}
// hotel-vendome.ts:170
inline void gate(MeshBuilder& q) {
  const double x0 = GATE_X0, x1 = GATE_X1, W = x1 - x0, gc = W / 2;
  const Face f = STREET(x0);
  block(q, x0, x1, 0, 1.4, 0, GATE_WALL_H, STONE);
  rect(q, f, 0, W, 0, 0.9, 0.04, STONE_D);
  const double ab[2][2] = {{0, 3.1}, {W - 3.1, W}};
  for (const auto& r : ab) {
    const double a = r[0], b = r[1];
    strip(q, f, a, b, 0.9, GATE_WALL_H - 0.9, 0.1, 0.9);
    rect(q, f, a + 0.3, b - 0.3, 2.0, 3.0, 0.14, STONE_L);
    rect(q, f, a + 0.3, b - 0.3, 4.8, 5.8, 0.14, STONE_L);
  }
  arch(q, f, gc, GATE_W + 1.4, 0, GATE_SPRING, GATE_TOP + 0.7, 0.12, STONE_L, 8);
  arch(q, f, gc, GATE_W, 0, GATE_SPRING, GATE_TOP, 0.14, shade(STONE_D, 0.45), 8);
  arch(q, f, gc, GATE_W - 0.8, 0, 3.0, 3.6, 0.2, IRON_GREEN, 6);
  for (double s = -GATE_W / 2 + 0.7; s < GATE_W / 2 - 0.6; s += 0.55) rect(q, f, gc + s - 0.03, gc + s + 0.03, 0.2, 3.5, 0.24, shade(IRON_GREEN, 1.4));
  rect(q, f, gc - 0.03, gc + 0.03, 0.2, 3.7, 0.26, DOOR_GILT);
  rect(q, f, gc - 0.4, gc + 0.4, GATE_TOP + 0.3, GATE_TOP + 1.4, 0.2, STONE_L);
  ledge(q, f, 0, W, GATE_WALL_H - 0.9, GATE_WALL_H - 0.4, 0.4, STONE_L);  // :189
  rect(q, f, gc - 3.4, gc + 3.4, GATE_WALL_H - 3.0, GATE_WALL_H - 1.7, 0.16, PLAQUE);
  rect(q, f, gc - 2.2, gc + 2.2, GATE_WALL_H - 2.65, GATE_WALL_H - 2.05, 0.18, STONE_L);
  rect(q, f, gc - 3.7, gc + 3.7, GATE_WALL_H - 0.4, GATE_WALL_H + 0.3, 0.3, STONE_L);
  const int N = 8;
  const double hh = 2.1;
  for (int i = 0; i < N; i++) {
    const double a0 = M_PI * i / N, a1 = M_PI * (i + 1) / N, r = 3.6;
    tri(q, f, {gc, GATE_WALL_H + 0.3}, {gc - jsCos(a0) * r, GATE_WALL_H + 0.3 + jsSin(a0) * hh}, {gc - jsCos(a1) * r, GATE_WALL_H + 0.3 + jsSin(a1) * hh}, 0.32, STONE_L);
  }
  rect(q, f, gc - 2.4, gc + 2.4, GATE_WALL_H + 0.45, GATE_WALL_H + 1.1, 0.34, STONE_D);
  const double cd[2][2] = {{0, gc - 3.7}, {gc + 3.7, W}};
  for (const auto& r : cd) {
    const double a = r[0], b = r[1];
    rect(q, f, a, b, GATE_WALL_H - 0.4, GATE_WALL_H + 0.2, 0.3, STONE_L);
    rect(q, f, a, b, GATE_WALL_H + 0.2, GATE_WALL_H + 0.95, 0.24, shade(STONE_D, 1.05));
    for (double s = a + 0.3; s < b - 0.2; s += 0.7) rect(q, f, s - 0.1, s + 0.1, GATE_WALL_H + 0.2, GATE_WALL_H + 0.95, 0.31, STONE_L);
    rect(q, f, a, b, GATE_WALL_H + 0.95, GATE_WALL_H + 1.15, 0.3, STONE_L);
  }
}
// hotel-vendome.ts:213
inline void hall(MeshBuilder& q) {
  const double x0 = HALL_X0, x1 = HALL_X1, W = x1 - x0;
  const Face f = STREET(x0);
  block(q, x0, x1, 0, HALL_Z1, 0, HALL_EAVE, STONE);
  rect(q, f, 0, W, 0, HALL_BASE, 0.05, STONE_D);
  for (double s = 0.8; s < W - 0.5; s += 2.0) rect(q, f, s, s + 1.0, 0.5, 1.5, 0.08, STEEL);
  ledge(q, f, 0, W, HALL_BASE - 0.2, HALL_BASE + 0.1, 0.25, STONE_L);
  rect(q, f, 0.4, W - 0.4, HALL_BASE + 0.15, HALL_EAVE - 0.5, 0.06, STEEL);
  const int nb = 8;
  const double bw = (W - 0.8) / nb;
  for (int i = 0; i < nb; i++) {
    rect(q, f, 0.4 + i * bw + 0.1, 0.4 + (i + 1) * bw - 0.1, HALL_BASE + 0.3, HALL_EAVE - 0.65, 0.1, GLASS);
    rect(q, f, 0.4 + i * bw - 0.05, 0.4 + i * bw + 0.07, HALL_BASE + 0.15, HALL_EAVE - 0.5, 0.12, STEEL);
  }
  ledge(q, f, 0, W, HALL_EAVE - 0.5, HALL_EAVE + 0.1, 0.4, STONE_L);
  auto rg = [&](double i, double y) -> std::array<V3, 4> {
    return {{V3{x0 + 0.6 + i, y, 0.6 + i}, V3{x1 - 0.6 - i, y, 0.6 + i}, V3{x1 - 0.6 - i, y, HALL_Z1 - 0.6 - i}, V3{x0 + 0.6 + i, y, HALL_Z1 - 0.6 - i}}};
  };
  const auto g0 = rg(0, HALL_EAVE), g1 = rg(3.2, HALL_TOP);
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; sheet(q, {{g0[i], g0[j], g1[j], g1[i]}}, GLASS_HALL); }
  sheet(q, {{g1[0], g1[1], g1[2], g1[3]}}, GLASS_HALL);
  for (int i = 1; i < 5; i++) { const double x = x0 + 0.6 + 3.2 + (W - 8.0) * i / 5; beam(q, {x, HALL_TOP + 0.03, 0.6 + 3.2}, {x, HALL_TOP + 0.03, HALL_Z1 - 0.6 - 3.2}, 0.04, STEEL); }
}
// hotel-vendome.ts:236
inline void carriageDoor(MeshBuilder& q, double x0) {
  const Face f = STREET(x0);
  const double s = DOOR_X - x0;
  strip(q, f, s - 2.5, s - 1.6, 0, PLINTH + 2 * FH, 0.14, 0.65);
  strip(q, f, s + 1.6, s + 2.5, 0, PLINTH + 2 * FH, 0.14, 0.65);
  arch(q, f, s, 3.4, 0, 2.7, 4.0, 0.12, STONE_L, 6);
  arch(q, f, s, 2.9, 0, 2.7, 3.7, 0.18, shade(DOOR_WOOD, 0.8), 6);
  rect(q, f, s + 0.02, s + 1.4, 0.1, 3.4, 0.22, DOOR_WOOD);
  for (double sg : {-0.7, 0.7}) rect(q, f, s + sg - 0.25, s + sg + 0.25, 3.0, 3.5, 0.24, DOOR_GILT);
  rect(q, f, s - 0.25, s + 0.25, 4.0, 4.8, 0.2, STONE_L);
}
// hotel-vendome.ts:247
inline void hotelFace(MeshBuilder& q, const Face& f, double len, int nb, double eave, bool pediment) {
  const double bay = len / nb;
  rect(q, f, 0, len, 0, 0.9, 0.05, STONE_D);
  ledge(q, f, 0, len, PLINTH + 0.1, PLINTH + 0.35, 0.28, STONE_L);
  ledge(q, f, 0, len, 8.1, 8.4, 0.3, STONE_L);
  ledge(q, f, 0, len, eave - 0.6, eave, 0.5, STONE_L);
  for (int i = 0; i <= nb; i++) rect(q, f, std::max(0.0, i * bay - 0.22), std::min(len, i * bay + 0.22), 0.9, eave - 0.6, 0.14, STONE_L);
  for (int i = 0; i < nb; i++) {
    const double s = (i + 0.5) * bay;
    archWin(q, f, s, 1.1, 3.1, 4.0, bay - 1.5, 0.08);
    archWin(q, f, s, 4.9, 7.7, 8.8, bay - 1.4, 0.08);
    sqWin(q, f, s, 10.4, eave - 1.4, bay - 1.7, 0.08);
  }
  rect(q, f, len / 2 - bay, len / 2 + bay, 4.9, 5.7, 0.4, STEEL);
  rect(q, f, 0, len, eave, eave + 0.2, 0.46, STONE_L);
  rect(q, f, 0, len, eave + 0.2, eave + 0.85, 0.4, shade(STONE_D, 1.05));
  if (pediment) {
    const double pw = PEDIMENT_BAYS * bay / 2;
    tri(q, f, {len / 2 - pw, eave + 0.2}, {len / 2 + pw, eave + 0.2}, {len / 2, eave + 0.2 + 2.6}, 0.3, STONE_L);
    tri(q, f, {len / 2 - pw + 0.6, eave + 0.45}, {len / 2 + pw - 0.6, eave + 0.45}, {len / 2, eave + 0.2 + 2.1}, 0.34, shade(STONE_D, 0.95));
    rect(q, f, len / 2 - 0.9, len / 2 + 0.9, eave + 0.45, eave + 0.85, 0.36, STONE_L);
  }
}
// hotel-vendome.ts:272
inline void buildings(MeshBuilder& q) {
  wing(q, CORNER);
  wing(q, WING_S);
  wing(q, WING_N);
  wing(q, FRONT_60);
  carriageDoor(q, FRONT_60.x0);
  gate(q);
  hall(q);
  sheet(q, {{V3{GATE_X0, 0.45, 1.4}, V3{GATE_X1, 0.45, 1.4}, V3{GATE_X1, 0.45, HOTEL.z0}, V3{GATE_X0, 0.45, HOTEL.z0}}}, COURT_PAVE);
  const Hotel& H = HOTEL;
  block(q, H.x0, H.x1, H.z0, H.z1, 0, H.eave, STONE);
  mansard(q, H.x0, H.x1, H.z0, H.z1, H.eave, H.top, 3.0);
  hotelFace(q, Face{{H.x0, H.z0}, {1, 0}, {0, -1}}, H.x1 - H.x0, H.bays, H.eave, false);
  hotelFace(q, Face{{H.x1, H.z1}, {-1, 0}, {0, 1}}, H.x1 - H.x0, H.bays, H.eave, true);
  for (double x : {H.x0 + 5, H.x0 + 14, H.x1 - 14, H.x1 - 5}) chimney(q, x, (H.z0 + H.z1) / 2, H.top - 0.2);
  block(q, WING_S.x1 - 4, GATE_X0 + 2, 6, 31, 0, 16.8, STONE);
  mansard(q, WING_S.x1 - 4, GATE_X0 + 2, 6, 31, 16.8, 22.8, 2.0);
  block(q, CORNER.x0, CORNER.x1 + 12, CORNER.z1 - 1, CORNER.z1 + 12, 0, 20.5, STONE);
  mansard(q, CORNER.x0, CORNER.x1 + 12, CORNER.z1 - 1, CORNER.z1 + 12, 20.5, 25.4, 2.4);
  const Box& T = TRANSVERSE; const Box& N = NORTH_BLOCK;
  block(q, T.x0, T.x1, T.z0, T.z1, 0, T.eave, STONE);
  mansard(q, T.x0, T.x1, T.z0, T.z1, T.eave, T.top, 2.0);
  block(q, N.x0, N.x1, N.z0, N.z1, 0, N.eave, STONE);
  mansard(q, N.x0, N.x1, N.z0, N.z1, N.eave, N.top, 2.6);
  chimney(q, T.x0 + 5, T.z0 + 20, T.top - 0.2);
  chimney(q, N.x0 + 7, N.z0 + 10, N.top - 0.2);
  const Face nf{{N.x0, N.z0}, {1, 0}, {0, -1}};
  for (int i = 0; i < 3; i++) for (int k = 0; k < 4; k++) sqWin(q, nf, (i + 0.5) * 5, 2.4 + k * FH, 4.7 + k * FH, 1.4, 0.05);
  const Face tf{{T.x1, T.z0 + 1}, {0, 1}, {1, 0}};
  for (int i = 0; i < 5; i++) for (int k = 0; k < 3; k++) sqWin(q, tf, 3 + i * 5.6, 2.4 + k * FH, 4.7 + k * FH, 1.4, 0.05);
  const Face wf = STREET(FRONT_60.x1);
  block(q, FRONT_60.x1, WALL_X1, 0, 0.7, 0, WALL_H, STONE);
  rect(q, wf, 0, WALL_X1 - FRONT_60.x1, 0, 0.8, 0.04, STONE_D);
  rect(q, wf, 0, WALL_X1 - FRONT_60.x1, WALL_H - 0.2, WALL_H + 0.1, 0.12, STONE_L);
  sheet(q, {{V3{FRONT_60.x1, 0.45, 0.7}, V3{WALL_X1, 0.45, 0.7}, V3{WALL_X1, 0.45, DEPTH_MAX - 6}, V3{FRONT_60.x1, 0.45, DEPTH_MAX - 6}}}, COURT_PAVE);
}
}  // namespace vend_ts

// hotel-vendome.ts:329
inline void hotelVendome(MeshBuilder& out, const Fit&) {
  using namespace vend_ts;
  const size_t first = out.positions.size() / 3;
  MeshBuilder q;
  buildings(q);
  const double c = jsCos(TURN), s = jsSin(TURN);
  louvre_palace_ts::into(out, q, ORIGIN, c, s);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
