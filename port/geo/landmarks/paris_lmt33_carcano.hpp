// lmT33: paris/hotel-landolfo-carcano.ts (hotelLandolfoCarcano). `// hotel-landolfo-carcano.ts:N` tags. Names in geo::lmt29::carc_ts.
// Shares the plan-face helpers of hotel-castries.ts (cast_ts), which are line-for-line the same in this file except arch (6 slices), sqWin and chimney.
#pragma once
#include "paris_lmt33_castries.hpp"

namespace geo {
namespace lmt29 {
namespace carc_ts {
using cast_ts::P; using cast_ts::V3; using cast_ts::Face; using cast_ts::at; using cast_ts::nrm; using cast_ts::rect; using cast_ts::tri;
using cast_ts::ledge; using cast_ts::obox; using cast_ts::sheet; using cast_ts::toPts; using cast_ts::flatRoof; using cast_ts::skirtC;
using geo::block; using geo::hex; using geo::shade;
using cast_ts::UV; using cast_ts::FIXED;
constexpr double FLOOR = 0.5, EAVE = 16.8, STEEP_RISE = 3.4, STEEP_IN = 2.0, DECK_IN = 2.0, MAIN_DECK_RISE = 2.6;
constexpr double MAIN_TOP = EAVE + STEEP_RISE + MAIN_DECK_RISE, WING_TOP = EAVE + STEEP_RISE;
constexpr double STRING_1 = 5.2, STRING_2 = 9.6, STRING_3 = 13.4;
using Row = std::array<double, 3>;
constexpr Row ARCH = {0.7, 4.7, 1.4}, ROW1 = {6.0, 9.1, 1.3}, ROW2 = {10.4, 13.0, 1.25}, ROW3 = {14.0, 15.6, 1.15};
constexpr double BAY_TARGET = 3.35, ORIEL_BASE = 4.8, ORIEL_TOP = 10.0, ORIEL_OUT = 0.3, RAIL_H = 2.5, RAIL_PLINTH = 0.55, RAIL_SPACING = 0.24;
inline const std::vector<P> RING = {  // hotel-landolfo-carcano.ts:42
  {1.6, -1.8}, {2.7, -1.0}, {3.4, 0.1}, {3.8, 2.3}, {3.4, 3.9}, {2.4, 5.1},
  {2.8, 8.4}, {11.8, 10.0}, {12.1, 17.0}, {11.7, 17.4}, {-3.4, 14.8}, {-11.8, 13.4},
  {-12.1, 7.4}, {-13.0, 0.1}, {-13.3, -2.2}, {-14.0, -5.3}, {-13.5, -6.1}, {-10.6, -7.4},
  {-5.4, -9.9}, {7.9, -16.2}, {8.1, -16.1}, {9.3, -10.6}, {9.6, -8.8}, {1.2, -5.0},
};
inline P R(int i) { return RING[i]; }
inline const std::vector<P> MAIN = {R(23), R(6), {2.8, 16.0}, R(10), R(11), R(12), R(13), R(14), R(15), R(16), R(17), R(18), {1.2, -13.03}};
inline const std::vector<P> WING_SE = {{-3.5, -2.9}, R(22), R(21), R(20), R(19), {-3.5, -10.8}};
inline const std::vector<P> WING_NE = {{-2, 7.55}, R(7), R(8), R(9), {-2, 15.04}};
inline const std::vector<P> BAY = {R(0), R(1), R(2), R(3), R(4), R(5)};
struct Chim { double x, z; bool wing; };
inline const Chim CHIMNEYS[5] = {{-6, 9.8, false}, {-6.5, -3.2, false}, {-2.5, 4.5, false}, {7, 13.5, true}, {4, -11, true}};
inline const Rgb STONE = hex("#d6ccb4");
inline const Rgb STONE_D = hex("#bfb59b");
inline const Rgb STONE_L = hex("#e6dec9");
inline const Rgb COURSE = hex("#a99e84");
inline const Rgb SLATE = hex("#4a5570");
inline const Rgb SLATE_HI = hex("#58647f");
inline const Rgb GLASS = {0.15, 0.18, 0.2};
inline const Rgb IRON = {0.05, 0.05, 0.06};
inline const Rgb BRICK = hex("#9c6a52");
inline const Rgb COURT = hex("#a9a08c");

inline Face faceAB(const P& a, const P& b) {  // :74
  const double dx = b[0] - a[0], dz = b[1] - a[1], len = jsHypot({dx, dz});
  const P t = {dx / len, dz / len};
  return Face{a, t, {t[1], -t[0]}, len};
}
inline Face ringFace(int i) { return faceAB(R(i), R((i + 1) % RING.size())); }
inline void arch6(MeshBuilder& q, const Face& f, double sc, double w, double y0, double spring, double top, double d, const Rgb& col) {  // :88
  rect(q, f, sc - w / 2, sc + w / 2, y0, spring, d, col);
  const double r = w / 2, h = top - spring;
  const int N = 6;
  for (int i = 0; i < N; i++) {
    const double a0 = M_PI * i / N, a1 = M_PI * (i + 1) / N;
    tri(q, f, {sc, spring}, {sc - jsCos(a0) * r, spring + jsSin(a0) * h}, {sc - jsCos(a1) * r, spring + jsSin(a1) * h}, d, col);
  }
}
inline void sqWinC(MeshBuilder& q, const Face& f, double s, double y0, double y1, double w, double d) {  // :117
  rect(q, f, s - w / 2 - 0.2, s + w / 2 + 0.2, y0 - 0.12, y1 + 0.25, d + 0.03, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, y0, y1, d + 0.08, GLASS);
  rect(q, f, s - 0.025, s + 0.025, y0, y1, d + 0.1, STONE_L);
  const double ym = y0 + (y1 - y0) * 0.64;
  rect(q, f, s - w / 2, s + w / 2, ym - 0.025, ym + 0.025, d + 0.1, STONE_L);
  ledge(q, f, s - w / 2 - 0.28, s + w / 2 + 0.28, y0 - 0.2, y0 - 0.08, d + 0.14, STONE_L);
}
inline void archWin(MeshBuilder& q, const Face& f, double s, double w, double d) {  // :125
  const double y0 = ARCH[0], top = ARCH[1], spring = top - 1.0;
  arch6(q, f, s, w + 0.5, y0 - 0.05, spring, top + 0.25, d + 0.03, STONE_L);
  arch6(q, f, s, w, y0, spring, top, d + 0.08, GLASS);
  rect(q, f, s - 0.025, s + 0.025, y0, spring, d + 0.1, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, y0 + (spring - y0) * 0.55 - 0.025, y0 + (spring - y0) * 0.55 + 0.025, d + 0.1, STONE_L);
}
inline void balconyWin(MeshBuilder& q, const Face& f, double s, const Row& row, double d, double depth = 0.22) {  // :132
  const double y0 = row[0], y1 = row[1], w = row[2];
  sqWinC(q, f, s, y0, y1, w, d);
  obox(q, f, s - w / 2 - 0.3, s + w / 2 + 0.3, y0 - 0.02, y0 + 0.95, d + 0.02, d + depth, IRON);
  rect(q, f, s - w / 2 - 0.25, s + w / 2 + 0.25, y0 + 0.08, y0 + 0.85, d + depth + 0.02, shade(GLASS, 1.8));
}
inline void dormer(MeshBuilder& q, const Face& f, double s, double y, double w = 0.95, double h = 1.45) {  // :139
  const double inset = STEEP_IN * std::min(1.0, (y - EAVE) / STEEP_RISE);
  const double d = -inset + 0.5;
  sqWinC(q, f, s, y - h / 2, y + h / 2, w, d);
  q.quad({{at(f, s - w / 2 - 0.25, y + h / 2 + 0.22, d + 0.05), at(f, s + w / 2 + 0.25, y + h / 2 + 0.22, d + 0.05), at(f, s, y + h / 2 + 0.78, d + 0.05), at(f, s, y + h / 2 + 0.78, d + 0.05)}}, nrm(f), UV, STONE_L, FIXED);
  obox(q, f, s - w / 2 - 0.3, s + w / 2 + 0.3, y - h / 2 - 0.2, y + h / 2 + 0.2, -inset - 0.1, d - 0.02, SLATE);
}
inline void flatPoly(MeshBuilder& q, const std::vector<P>& poly, double y, const Rgb& col) { flatRoof(q, toPts(poly), y, col); }
inline void mansard(MeshBuilder& q, const std::vector<P>& poly, double deck) {  // :162
  const Ring ring = toPts(poly);
  const double yMid = EAVE + STEEP_RISE;
  const std::optional<Ring> steep = safeInset(ring, STEEP_IN);
  if (!steep) { flatRoof(q, ring, yMid, SLATE); return; }
  skirtC(q, ring, *steep, EAVE, yMid, SLATE);
  std::optional<Ring> top;
  if (deck > 0) top = safeInset(*steep, DECK_IN);
  if (!top) { flatRoof(q, *steep, yMid, SLATE_HI); return; }
  skirtC(q, *steep, *top, yMid, yMid + deck, SLATE_HI);
  flatRoof(q, *top, yMid + deck, SLATE_HI);
}
inline void cornice(MeshBuilder& q, const Face& f) {  // :172
  ledge(q, f, 0, f.len, EAVE - 0.55, EAVE + 0.05, 0.5, STONE_L);
  rect(q, f, 0, f.len, EAVE - 1.05, EAVE - 0.55, 0.05, STONE_D);
  for (double s = 0.4; s < f.len - 0.2; s += 0.8) rect(q, f, s, s + 0.3, EAVE - 0.55, EAVE - 0.2, 0.12, STONE_D);
}
inline void chimney(MeshBuilder& q, double x, double z, double y, double h = 2.3) {  // :177
  block(q, x - 0.55, x + 0.55, z - 0.45, z + 0.45, y - 0.3, y + h, BRICK);
  block(q, x - 0.7, x + 0.7, z - 0.6, z + 0.6, y + h, y + h + 0.22, STONE_D);
}
inline void wall(MeshBuilder& q, const Face& f, double y0 = 0, double y1 = EAVE) {  // :181
  rect(q, f, 0, f.len, y0, y1, 0, STONE);
  if (y0 == 0) {
    rect(q, f, 0, f.len, 0, 0.6, 0.04, STONE_D);
    for (double y = 1.4; y < STRING_1 - 0.3; y += 0.85) rect(q, f, 0, f.len, y, y + 0.04, 0.02, COURSE);
  }
}
inline void strings(MeshBuilder& q, const Face& f) {  // :188
  ledge(q, f, 0, f.len, STRING_1 - 0.2, STRING_1 + 0.2, 0.16, STONE_L);
  ledge(q, f, 0, f.len, STRING_2 - 0.12, STRING_2 + 0.1, 0.1, STONE_L);
  ledge(q, f, 0, f.len, STRING_3 - 0.12, STRING_3 + 0.1, 0.1, STONE_L);
  cornice(q, f);
}
struct BayOpt { int nb = 0; std::vector<int> skip; bool balconies = true; bool dormers = true; };
inline void bays(MeshBuilder& q, const Face& f, const BayOpt& o = {}) {  // :195
  const double nb = o.nb ? o.nb : std::max(1.0, jsRound(f.len / BAY_TARGET));
  const double b = f.len / nb;
  strings(q, f);
  for (int i = 0; i < nb; i++) {
    const double s = (i + 0.5) * b;
    const bool hid = std::find(o.skip.begin(), o.skip.end(), i) != o.skip.end();
    archWin(q, f, s, ARCH[2], 0.04);
    if (!hid) {
      if (!o.balconies) sqWinC(q, f, s, ROW1[0], ROW1[1], ROW1[2], 0.04);
      else balconyWin(q, f, s, ROW1, 0.04);
    }
    sqWinC(q, f, s, ROW2[0], ROW2[1], ROW2[2], 0.04);
    sqWinC(q, f, s, ROW3[0], ROW3[1], ROW3[2], 0.04);
    if (o.dormers && (i % 2 == 0 || nb <= 2)) dormer(q, f, s, EAVE + 1.7);
  }
}
inline void quoins(MeshBuilder& q, const Face& f, bool atEnd) {  // :213
  int k = 0;
  for (double y = 0.7; y < EAVE - 0.6; y += 0.62, k++) {
    const double w = k % 2 ? 0.62 : 0.95;
    const double s0 = atEnd ? f.len - w : 0, s1 = atEnd ? f.len : w;
    rect(q, f, s0, s1, y, y + 0.54, 0.05, k % 2 ? STONE_L : STONE_D);
  }
}
inline void oriel(MeshBuilder& q) {  // :222
  for (size_t i = 0; i + 1 < BAY.size(); i++) {
    const Face f = faceAB(BAY[i], BAY[i + 1]);
    rect(q, f, 0, f.len, ORIEL_BASE, ORIEL_TOP, 0, STONE);
    ledge(q, f, -0.05, f.len + 0.05, ORIEL_BASE - 0.5, ORIEL_BASE, 0.28, STONE_D);
    rect(q, f, 0.15, f.len - 0.15, 5.9, 9.5, 0.04, GLASS);
    rect(q, f, f.len / 2 - 0.03, f.len / 2 + 0.03, 5.9, 9.5, 0.06, STONE_L);
    rect(q, f, 0.15, f.len - 0.15, 8.2, 8.26, 0.06, STONE_L);
    ledge(q, f, -0.05, f.len + 0.05, ORIEL_TOP - 0.3, ORIEL_TOP + 0.1, ORIEL_OUT + 0.05, STONE_L);
    rect(q, f, 0, f.len, ORIEL_TOP + 0.1, ORIEL_TOP + 1.0, ORIEL_OUT + 0.05, STONE_L);
    for (double s = 0.2; s < f.len - 0.1; s += 0.3) rect(q, f, s, s + 0.1, ORIEL_TOP + 0.2, ORIEL_TOP + 0.9, ORIEL_OUT + 0.07, STONE_D);
  }
  flatPoly(q, BAY, ORIEL_TOP + 0.1, STONE_D);
}
inline void railing(MeshBuilder& q) {  // :238
  const Face f = faceAB(R(22), R(7));
  const double l = f.len;
  rect(q, f, 0, l, 0, RAIL_PLINTH, 0, STONE_D);
  ledge(q, f, 0, l, RAIL_PLINTH - 0.12, RAIL_PLINTH + 0.06, 0.08, STONE_L);
  rect(q, f, 0, l, RAIL_PLINTH + 0.1, RAIL_PLINTH + 0.2, 0.03, IRON);
  rect(q, f, 0, l, RAIL_H - 0.35, RAIL_H - 0.28, 0.03, IRON);
  rect(q, f, 0, l, RAIL_H - 0.05, RAIL_H + 0.02, 0.03, IRON);
  const double gate = l * 0.5;
  for (double s = 0.15; s < l - 0.1; s += RAIL_SPACING) {
    const bool gap = std::abs(s - gate) < 0.05;
    if (gap) continue;
    rect(q, f, s - 0.025, s + 0.025, RAIL_PLINTH, RAIL_H, 0.04, IRON);
    tri(q, f, {s - 0.06, RAIL_H}, {s + 0.06, RAIL_H}, {s, RAIL_H + 0.26}, 0.04, IRON);
  }
  for (double s : {0.1, gate - 1.6, gate + 1.6, l - 0.1}) block(q, f.o[0] + f.t[0] * s - 0.2 + f.n[0] * 0.04, f.o[0] + f.t[0] * s + 0.2 + f.n[0] * 0.04, f.o[1] + f.t[1] * s - 0.2, f.o[1] + f.t[1] * s + 0.2, 0, RAIL_H + 0.45, STONE_L);
  for (int k = 0; k < 7; k++) {
    const double a = (M_PI * k) / 6;
    rect(q, f, gate - 1.4 * jsCos(a) - 0.04, gate - 1.4 * jsCos(a) + 0.04, RAIL_H + 0.2 + jsSin(a) * 0.6, RAIL_H + 0.3 + jsSin(a) * 0.6, 0.06, IRON);
  }
  flatPoly(q, {R(22), R(7), R(6), R(5), R(0), R(23)}, 0.12, COURT);
}
inline void buildings(MeshBuilder& q) {  // :258
  for (size_t i = 0; i < RING.size(); i++) {
    if (i <= 4) continue;
    const Face f = ringFace((int)i);
    wall(q, f);
  }
  const Face plane = faceAB(R(23), R(6));
  wall(q, faceAB(R(0), R(5)));
  mansard(q, MAIN, MAIN_DECK_RISE);
  mansard(q, WING_SE, 0);
  mansard(q, WING_NE, 0);
  flatPoly(q, BAY, 0.1, COURT);
  oriel(q);
  railing(q);
  { BayOpt o; o.nb = 4; o.skip = {1, 2}; o.balconies = true; bays(q, plane, o); }
  const int dormerEdges[14] = {6, 7, 9, 10, 11, 12, 13, 14, 16, 17, 18, 20, 22, 23};
  for (int i : {6, 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 18, 20, 21, 22}) {
    const Face f = ringFace(i);
    if (f.len < 2.0) continue;
    BayOpt o;
    o.dormers = std::find(std::begin(dormerEdges), std::end(dormerEdges), i) != std::end(dormerEdges);
    if (i == 7) o.nb = 2;
    bays(q, f, o);
  }
  {
    const Face f = ringFace(12);
    obox(q, f, f.len * 0.2, f.len * 0.8, STRING_1 - 0.15, STRING_1 + 0.3, 0.1, 1.0, STONE_L);
    rect(q, f, f.len * 0.2, f.len * 0.8, STRING_1 + 0.3, STRING_1 + 1.2, 1.0, STONE_L);
  }
  quoins(q, ringFace(22), false);
  quoins(q, ringFace(20), true);
  quoins(q, ringFace(7), true);
  quoins(q, ringFace(6), false);
  for (const Chim& c : CHIMNEYS) chimney(q, c.x, c.z, c.wing ? WING_TOP : MAIN_TOP);
}
}  // namespace carc_ts

// hotel-landolfo-carcano.ts:307
inline void hotelLandolfoCarcano(MeshBuilder& out, const Fit&) {
  const size_t first = out.positions.size() / 3;
  carc_ts::buildings(out);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += carc_ts::FLOOR;
}
}  // namespace lmt29
}  // namespace geo
