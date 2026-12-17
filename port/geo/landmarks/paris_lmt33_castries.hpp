// lmT33: paris/hotel-castries.ts (hotelCastries). `// hotel-castries.ts:N` tags. Names in geo::lmt29::cast_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "../roofs.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt29 {
namespace cast_ts {
using P = std::array<double, 2>;
using V3 = geo::V3;
using geo::block; using geo::hex; using geo::shade;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
constexpr double FIXED = 0;
constexpr double FLOOR = 0.5, MAIN_EAVE = 12.4, MAIN_TOP = 18.2, WEST_EAVE = 11.6, WEST_TOP = 17.2, STREET_EAVE = 10.6, STREET_TOP = 17.0;
constexpr double EAST_EAVE = 9.8, EAST_TOP = 13.2, ANNEX_N = 17.0, ANNEX_S = 12.6, STEEP_IN = 2.6, DECK_IN = 2.2;
inline const std::vector<P> RING = {  // hotel-castries.ts:30
  {-32.4, 3.4}, {-24.6, 0.4}, {-16.3, -2.7}, {-11.9, -4.3}, {-6.8, -6.4}, {-1.1, 8.1}, {-0.7, 7.9}, {0.7, 11.7}, {16.2, 5.8}, {14.7, 1.8}, {15, 1.7},
  {9.6, -12.5}, {28.7, -19.8}, {35.3, -22.3}, {35.8, -21.1}, {36, -21.2}, {37.6, -17.4}, {32.2, -15.4}, {32.3, -15.1}, {21.4, -10.9}, {23, -7}, {23.5, -7.2},
  {25.1, -6.5}, {26.6, -2.4}, {33.8, -5.1}, {36.5, 2.4}, {32.9, 3.7}, {34.4, 8.1}, {26.7, 10.9}, {27.9, 14}, {-3, 25.6}, {-4.4, 22.3}, {-22.3, 28.7},
  {-22.9, 27.2}, {-27.6, 16.1}, {-31.8, 5},
};
inline const std::vector<P> COUR = {{-24.5, 6.1}, {-20.6, 17.1}, {-11.2, 13.7}, {-15.4, 2.8}};
inline P R(int i) { return RING[i]; }
inline const P A_ = {-30.5, 8.4}, B_ = {-4.75, -1.2}, N1 = {-26.1, 19.6};
inline const std::vector<P> STREET = {R(0), R(1), R(2), R(3), R(4), B_, COUR[3], COUR[0], A_, R(35)};
inline const P GATE_AT = {-16.3, -2.7};
constexpr double WALL_BACK = 1.8;
inline P sdFn() { const double dx = R(4)[0] - R(0)[0], dz = R(4)[1] - R(0)[1], l = jsHypot({dx, dz}); return {dx / l, dz / l}; }
inline const P SD = sdFn();
inline const P NIN = {-SD[1], SD[0]};
inline P at0(double s, double d) { return {R(0)[0] + SD[0] * s + NIN[0] * d, R(0)[1] + SD[1] * s + NIN[1] * d}; }
inline const double GATE_S = (GATE_AT[0] - R(0)[0]) * SD[0] + (GATE_AT[1] - R(0)[1]) * SD[1];
constexpr double PASSAGE = 2.4;
inline const double DC = (COUR[0][0] - R(0)[0]) * NIN[0] + (COUR[0][1] - R(0)[1]) * NIN[1];
inline const double L4 = jsHypot({R(4)[0] - R(0)[0], R(4)[1] - R(0)[1]});
inline const std::vector<P> STREET_WING_W = {at0(0, WALL_BACK), at0(GATE_S - PASSAGE, WALL_BACK), at0(GATE_S - PASSAGE, DC), COUR[0], A_};
inline const std::vector<P> STREET_WING_E = {at0(GATE_S + PASSAGE, WALL_BACK), at0(L4, WALL_BACK), B_, at0(GATE_S + PASSAGE, DC)};
inline const std::vector<P> WEST = {A_, R(34), N1, COUR[1], COUR[0]};
inline const std::vector<P> EAST = {COUR[3], B_, R(5), R(6), R(7), COUR[2]};
inline const std::vector<P> MAIN = {N1, COUR[1], COUR[2], R(7), R(8), R(29), R(30), R(31), R(32), R(33)};
inline const P P_ = {11.7, -7};
inline const std::vector<P> ANNEX_NORTH = {R(10), P_, R(20), R(21), R(22), R(23), R(24), R(25), R(26), R(27), R(28), R(29), R(8), R(9)};
inline const std::vector<P> ANNEX_SOUTH = {R(11), R(12), R(13), R(14), R(15), R(16), R(17), R(18), R(19), R(20), P_};
constexpr double WALL_H = 4.2, BALU_TOP = 5.3, PAV_W = 6.4, DOOR_W = 2.9, DOOR_H = 3.9, PAV_ENT = 5.5, PAV_APEX = 7.5, PAV_PED_W = 5.2, BAY_STREET = 3.4;
constexpr double STRING_1 = 4.3, STRING_2 = 8.6, AVANT_OUT = 0.5;
constexpr int GARDEN_BAYS = 9, GARDEN_AVANT = 3;
inline const Rgb STONE = hex("#d9ccaa");
inline const Rgb STONE_D = hex("#c4b690");
inline const Rgb STONE_L = hex("#e8dec3");
inline const Rgb COURSE = hex("#b3a47e");
inline const Rgb SLATE = hex("#4d5666");
inline const Rgb SLATE_HI = hex("#5f6b7d");
inline const Rgb GLASS = {0.13, 0.16, 0.2};
inline const Rgb IRON = {0.06, 0.06, 0.07};
inline const Rgb DOOR = hex("#5a2f3a");
inline const Rgb DOOR_D = hex("#47232c");
inline const Rgb COURT_PAVE = hex("#a89d86");
inline const Rgb PLAQUE = hex("#3c3a36");
inline const Rgb CHIMNEY = hex("#d3c7a6");
inline const Rgb ANNEX_WALL = hex("#cfc4a6");
inline const Rgb ANNEX_ROOF = hex("#7d8088");

inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 normalOf(const V3& a, const V3& b, const V3& c) {
  const V3 u = sub(b, a), v = sub(c, a);
  const V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  double l = jsHypot({n[0], n[1], n[2]});
  if (l == 0) l = 1;
  return {n[0] / l, n[1] / l, n[2] / l};
}
inline void sheet(MeshBuilder& q, const std::array<V3, 4>& p, const Rgb& col) {
  V3 n = normalOf(p[0], p[1], p[2]);
  if (n[1] < 0) n = {-n[0], -n[1], -n[2]};
  q.quad(p, n, UV, col, FIXED);
}
struct Face { P o; P t; P n; double len; };
inline V3 at(const Face& f, double s, double y, double d) { return {f.o[0] + f.t[0] * s + f.n[0] * d, y, f.o[1] + f.t[1] * s + f.n[1] * d}; }
inline V3 nrm(const Face& f) { return {f.n[0], 0, f.n[1]}; }
inline void rect(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double d, const Rgb& col) {
  q.quad({{at(f, s0, y0, d), at(f, s1, y0, d), at(f, s1, y1, d), at(f, s0, y1, d)}}, nrm(f), UV, col, FIXED);
}
inline void tri(MeshBuilder& q, const Face& f, const P& a, const P& b, const P& c, double d, const Rgb& col) {
  q.quad({{at(f, a[0], a[1], d), at(f, b[0], b[1], d), at(f, c[0], c[1], d), at(f, c[0], c[1], d)}}, nrm(f), UV, col, FIXED);
}
inline void arch(MeshBuilder& q, const Face& f, double sc, double w, double y0, double spring, double top, double d, const Rgb& col) {
  rect(q, f, sc - w / 2, sc + w / 2, y0, spring, d, col);
  const double r = w / 2, h = top - spring;
  const int N = 8;
  for (int i = 0; i < N; i++) {
    const double a0 = M_PI * i / N, a1 = M_PI * (i + 1) / N;
    tri(q, f, {sc, spring}, {sc - jsCos(a0) * r, spring + jsSin(a0) * h}, {sc - jsCos(a1) * r, spring + jsSin(a1) * h}, d, col);
  }
}
inline void ledge(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double out, const Rgb& col) {
  rect(q, f, s0, s1, y0, y1, out, col);
  sheet(q, {{at(f, s0, y1, 0), at(f, s1, y1, 0), at(f, s1, y1, out), at(f, s0, y1, out)}}, shade(col, 0.92));
}
inline void obox(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double d0, double d1, const Rgb& col) {
  rect(q, f, s0, s1, y0, y1, d1, col);
  sheet(q, {{at(f, s0, y1, d0), at(f, s1, y1, d0), at(f, s1, y1, d1), at(f, s0, y1, d1)}}, shade(col, 1.04));
  const double ss[2][2] = {{s0, -1}, {s1, 1}};
  for (const auto& ssg : ss) {
    const double s = ssg[0], sg = ssg[1];
    const V3 n = {f.t[0] * sg, 0, f.t[1] * sg};
    q.quad({{at(f, s, y0, d0), at(f, s, y0, d1), at(f, s, y1, d1), at(f, s, y1, d0)}}, n, UV, shade(col, 0.9), FIXED);
  }
}
inline bool inside(const P& p, const std::vector<P>& poly) {
  bool c = false;
  for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
    const double xi = poly[i][0], zi = poly[i][1], xj = poly[j][0], zj = poly[j][1];
    if ((zi > p[1]) != (zj > p[1]) && p[0] < ((xj - xi) * (p[1] - zi)) / (zj - zi) + xi) c = !c;
  }
  return c;
}
inline Face faceOf(const std::vector<P>& poly, int i) {
  const P a = poly[i], b = poly[(i + 1) % poly.size()];
  const double dx = b[0] - a[0], dz = b[1] - a[1], len = jsHypot({dx, dz});
  const P t = {dx / len, dz / len};
  P n = {t[1], -t[0]};
  const P m = {(a[0] + b[0]) / 2, (a[1] + b[1]) / 2};
  if (inside({m[0] + n[0] * 0.3, m[1] + n[1] * 0.3}, poly)) n = {-n[0], -n[1]};
  return Face{a, t, n, len};
}
// ---- openings
inline void sqWin(MeshBuilder& q, const Face& f, double s, double y0, double y1, double w, double d, bool bars = false) {
  rect(q, f, s - w / 2 - 0.2, s + w / 2 + 0.2, y0 - 0.12, y1 + 0.22, d + 0.03, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, y0, y1, d + 0.08, bars ? IRON : GLASS);
  if (bars) {
    for (int k = 1; k < 6; k++) { const double x = s - w / 2 + (w * k) / 6; rect(q, f, x - 0.018, x + 0.018, y0, y1, d + 0.1, shade(STONE_D, 0.7)); }
  } else {
    rect(q, f, s - 0.025, s + 0.025, y0, y1, d + 0.1, STONE_L);
    const double ym = y0 + (y1 - y0) * 0.62;
    rect(q, f, s - w / 2, s + w / 2, ym - 0.025, ym + 0.025, d + 0.1, STONE_L);
  }
  ledge(q, f, s - w / 2 - 0.28, s + w / 2 + 0.28, y0 - 0.2, y0 - 0.08, d + 0.14, STONE_L);
}
inline void archWin(MeshBuilder& q, const Face& f, double s, double y0, double spring, double top, double w, double d) {
  arch(q, f, s, w + 0.5, y0 - 0.05, spring, top + 0.25, d + 0.03, STONE_L);
  arch(q, f, s, w, y0, spring, top, d + 0.08, GLASS);
  rect(q, f, s - 0.025, s + 0.025, y0, spring, d + 0.1, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, spring - 0.03, spring + 0.03, d + 0.1, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, y0 + (spring - y0) * 0.5 - 0.025, y0 + (spring - y0) * 0.5 + 0.025, d + 0.1, STONE_L);
}
inline void balconyWin(MeshBuilder& q, const Face& f, double s, double y0, double y1, double w, double d) {
  sqWin(q, f, s, y0, y1, w, d);
  obox(q, f, s - w / 2 - 0.2, s + w / 2 + 0.2, y0 - 0.02, y0 + 0.9, d + 0.02, d + 0.2, IRON);
  rect(q, f, s - w / 2 - 0.15, s + w / 2 + 0.15, y0 + 0.08, y0 + 0.82, d + 0.22, shade(GLASS, 1.6));
}
// ---- masses
inline void skirtC(MeshBuilder& q, const Ring& lower, const Ring& upper, double y0, double y1, const Rgb& col) {
  const size_t n = lower.size();
  for (size_t i = 0; i < n; i++) {
    const P2 a = lower[i], b = lower[(i + 1) % n], c = upper[(i + 1) % n], d = upper[i];
    sheet(q, {{V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{c.x, y1, c.z}, V3{d.x, y1, d.z}}}, col);
  }
}
inline Ring toPts(const std::vector<P>& poly) { Ring r; for (const P& p : poly) r.push_back(P2{p[0], p[1]}); return r; }
inline void flatRoof(MeshBuilder& q, const Ring& ring, double y, const Rgb& col) {
  RoofSpec s; s.shape = "flat"; s.y = y; s.height = 0; s.colour = col; buildRoof(q, ring, s);
}
inline void mass(MeshBuilder& q, const std::vector<P>& poly, double eave, double top) {
  const size_t n = poly.size();
  for (size_t i = 0; i < n; i++) {
    const Face f = faceOf(poly, (int)i);
    rect(q, f, 0, f.len, 0, eave, 0, STONE);
    rect(q, f, 0, f.len, 0, 0.6, 0.04, STONE_D);
  }
  const Ring ring = toPts(poly);
  const std::optional<Ring> steep = safeInset(ring, STEEP_IN);
  if (!steep) { flatRoof(q, ring, eave, SLATE); return; }
  const double yMid = eave + (top - eave) * 0.78;
  skirtC(q, ring, *steep, eave, yMid, SLATE);
  const std::optional<Ring> deck = safeInset(*steep, DECK_IN);
  if (!deck) { flatRoof(q, *steep, yMid, SLATE_HI); return; }
  skirtC(q, *steep, *deck, yMid, top, SLATE_HI);
  flatRoof(q, *deck, top, SLATE_HI);
}
inline void cornice(MeshBuilder& q, const Face& f, double y, double out = 0.5) {
  ledge(q, f, 0, f.len, y - 0.55, y + 0.05, out, STONE_L);
  rect(q, f, 0, f.len, y - 1.05, y - 0.55, 0.05, STONE_D);
}
inline void chimney(MeshBuilder& q, double x, double z, double y, double h = 2.3) {
  block(q, x - 0.55, x + 0.55, z - 0.45, z + 0.45, y - 0.3, y + h, CHIMNEY);
  block(q, x - 0.7, x + 0.7, z - 0.6, z + 0.6, y + h, y + h + 0.22, STONE_D);
}
using Row = std::array<double, 3>;
inline void windowFace(MeshBuilder& q, const Face& f, double eave, double bay, const std::vector<Row>& rows, bool arched = false) {
  cornice(q, f, eave, 0.4);
  const double nb = std::max(1.0, jsRound(f.len / bay)), b = f.len / nb;
  for (int i = 0; i < nb; i++) {
    const double s = (i + 0.5) * b;
    for (size_t r = 0; r < rows.size(); r++) {
      const double y0 = rows[r][0], y1 = rows[r][1], w = rows[r][2];
      if (arched && r == 0) archWin(q, f, s, y0, y1 - 1.0, y1, w, 0.04);
      else sqWin(q, f, s, y0, y1, w, 0.04);
    }
  }
}
inline double alongF(const Face& f, const P& p) { return (p[0] - f.o[0]) * f.t[0] + (p[1] - f.o[1]) * f.t[1]; }
inline void flatPoly(MeshBuilder& q, const std::vector<P>& poly, double y, const Rgb& col) { flatRoof(q, toPts(poly), y, col); }
inline void flatMass(MeshBuilder& q, const std::vector<P>& poly, double h) {
  for (size_t i = 0; i < poly.size(); i++) {
    const Face f = faceOf(poly, (int)i);
    rect(q, f, 0, f.len, 0, h, 0, ANNEX_WALL);
    rect(q, f, 0, f.len, 0, 0.5, 0.04, STONE_D);
    ledge(q, f, 0, f.len, h - 0.5, h + 0.1, 0.25, STONE_L);
  }
  flatPoly(q, poly, h + 0.1, ANNEX_ROOF);
}
inline void dormer(MeshBuilder& q, const Face& f, double s, double y, double d, double w = 1.0, double h = 1.5) {
  sqWin(q, f, s, y - h / 2, y + h / 2, w, d);
  q.quad({{at(f, s - w / 2 - 0.25, y + h / 2 + 0.22, d + 0.05), at(f, s + w / 2 + 0.25, y + h / 2 + 0.22, d + 0.05), at(f, s, y + h / 2 + 0.75, d + 0.05), at(f, s, y + h / 2 + 0.75, d + 0.05)}}, nrm(f), UV, STONE_L, FIXED);
  obox(q, f, s - w / 2 - 0.3, s + w / 2 + 0.3, y - h / 2 - 0.2, y + h / 2 + 0.2, d - 1.0, d - 0.02, SLATE);
}
inline void pediment(MeshBuilder& q, const Face& f, double s0, double s1, double yb, double ph, double d) {
  const double mid = (s0 + s1) / 2;
  q.quad({{at(f, s0, yb, d), at(f, s1, yb, d), at(f, mid, yb + ph, d), at(f, mid, yb + ph, d)}}, nrm(f), UV, STONE, FIXED);
  q.quad({{at(f, s0, yb, d + 0.2), at(f, mid, yb + ph, d + 0.2), at(f, mid, yb + ph, d - 0.1), at(f, s0, yb, d - 0.1)}}, {-f.t[0] * 0.5 + f.n[0] * 0.5, 0.7, -f.t[1] * 0.5 + f.n[1] * 0.5}, UV, STONE_L, FIXED);
  q.quad({{at(f, mid, yb + ph, d + 0.2), at(f, s1, yb, d + 0.2), at(f, s1, yb, d - 0.1), at(f, mid, yb + ph, d - 0.1)}}, {f.t[0] * 0.5 + f.n[0] * 0.5, 0.7, f.t[1] * 0.5 + f.n[1] * 0.5}, UV, STONE_L, FIXED);
  const int N = 10;
  const double cy = yb + ph * 0.38, r = std::min(0.5, ph * 0.26);
  for (int i = 0; i < N; i++) {
    const double a0 = (2 * M_PI * i) / N, a1 = (2 * M_PI * (i + 1)) / N;
    tri(q, f, {mid, cy}, {mid + jsCos(a0) * r * 1.3, cy + jsSin(a0) * r * 1.3}, {mid + jsCos(a1) * r * 1.3, cy + jsSin(a1) * r * 1.3}, d + 0.04, STONE_L);
    tri(q, f, {mid, cy}, {mid + jsCos(a0) * r, cy + jsSin(a0) * r}, {mid + jsCos(a1) * r, cy + jsSin(a1) * r}, d + 0.08, GLASS);
  }
}
// ---- the street
inline void streetFront(MeshBuilder& q) {
  const Face f = faceOf({R(0), R(4), at0(L4, WALL_BACK), at0(0, WALL_BACK)}, 0);
  const double gs = alongF(f, GATE_AT);
  const double p0 = gs - PAV_W / 2, p1 = gs + PAV_W / 2;
  const double seg[2][2] = {{0, p0}, {p1, f.len}};
  for (const auto& ss : seg) {
    const double s0 = ss[0], s1 = ss[1];
    rect(q, f, s0, s1, 0, WALL_H, 0, STONE);
    rect(q, f, s0, s1, 0, 0.7, 0.05, STONE_D);
    for (double y = 1.1; y < WALL_H - 0.2; y += 0.55) rect(q, f, s0, s1, y, y + 0.04, 0.02, COURSE);
    ledge(q, f, s0, s1, WALL_H - 0.3, WALL_H + 0.15, 0.2, STONE_L);
    const double bal = (BALU_TOP - WALL_H - 0.15);
    rect(q, f, s0, s1, WALL_H + 0.15, WALL_H + 0.15 + 0.2, 0.12, STONE_L);
    rect(q, f, s0, s1, BALU_TOP - 0.15, BALU_TOP, 0.14, STONE_L);
    for (double s = s0 + 0.3; s < s1 - 0.2; s += 0.42) obox(q, f, s - 0.1, s + 0.1, WALL_H + 0.35, WALL_H + 0.35 + bal - 0.2, 0.02, 0.2, STONE_L);
    obox(q, f, s0, s1, WALL_H, BALU_TOP, -0.5, 0.0, STONE);
  }
  const double pw = (PAV_W - DOOR_W) / 2;
  rect(q, f, p0, p1, 0, PAV_ENT, 0.08, STONE);
  const double pp[2][2] = {{p0, p0 + pw}, {p1 - pw, p1}};
  for (const auto& ab : pp) {
    const double a = ab[0], b = ab[1];
    rect(q, f, a, b, 0, 0.7, 0.14, STONE_D);
    int k = 0;
    for (double y = 0.7; y < DOOR_H + 0.55; y += 0.5, k++) {
      const double hh = k % 2 ? 0.34 : 0.44;
      rect(q, f, a + 0.06, b - 0.06, y, std::min(y + hh, DOOR_H + 0.55), 0.14, k % 2 ? STONE_D : STONE_L);
      rect(q, f, a + 0.06, b - 0.06, y + hh, y + hh + 0.04, 0.15, COURSE);
    }
  }
  const double dl = gs - DOOR_W / 2, dr = gs + DOOR_W / 2;
  rect(q, f, dl - 0.1, dr + 0.1, DOOR_H, DOOR_H + 0.7, 0.16, STONE_L);
  rect(q, f, gs - 1.0, gs + 1.0, DOOR_H + 0.18, DOOR_H + 0.5, 0.2, PLAQUE);
  rect(q, f, dl, dr, 0, DOOR_H, 0.0, GLASS);
  const double lv[2][2] = {{dl, gs - 0.04}, {gs + 0.04, dr}};
  for (const auto& ab : lv) {
    const double a = ab[0], b = ab[1];
    rect(q, f, a + 0.05, b - 0.05, 0.1, DOOR_H - 0.05, 0.12, DOOR);
    rect(q, f, a + 0.3, b - 0.3, 0.4, 1.7, 0.14, DOOR_D);
    rect(q, f, a + 0.3, b - 0.3, 2.0, DOOR_H - 0.4, 0.14, DOOR_D);
  }
  ledge(q, f, p0 - 0.2, p1 + 0.2, PAV_ENT - 0.6, PAV_ENT + 0.1, 0.35, STONE_L);
  rect(q, f, p0, p1, PAV_ENT + 0.1, PAV_ENT + 0.5, 0.06, STONE);
  pediment(q, f, gs - PAV_PED_W / 2, gs + PAV_PED_W / 2, PAV_ENT + 0.5, PAV_APEX - PAV_ENT - 0.5, 0.06);
  for (const Face& wf : {faceOf(STREET_WING_W, 0), faceOf(STREET_WING_E, 0)}) {
    cornice(q, wf, STREET_EAVE, 0.4);
    const double nb = std::max(1.0, jsRound(wf.len / BAY_STREET)), b = wf.len / nb;
    for (int i = 0; i < nb; i++) {
      const double s = (i + 0.5) * b;
      sqWin(q, wf, s, 6.4, 9.0, 1.2, 0.04);
      if (i % 2 == 0) dormer(q, wf, s, STREET_EAVE + 1.55, STEEP_IN * 0.3);
    }
  }
}
inline void courFront(MeshBuilder& q) {
  const Face f = faceOf(MAIN, 1);
  const int nb = 3;
  const double bay = f.len / nb;
  auto c = [&](double i) { return (i + 0.5) * bay; };
  cornice(q, f, MAIN_EAVE, 0.5);
  ledge(q, f, 0, f.len, STRING_1 - 0.2, STRING_1 + 0.2, 0.15, STONE_L);
  ledge(q, f, 0, f.len, STRING_2 - 0.15, STRING_2 + 0.15, 0.12, STONE_L);
  for (int i = 0; i < nb; i++) {
    const double s = c(i);
    archWin(q, f, s, 0.5, 2.7, 3.7, 1.5, 0.05);
    balconyWin(q, f, s, 5.2, 8.0, 1.35, 0.05);
    sqWin(q, f, s, 9.6, 11.4, 1.1, 0.05);
  }
  obox(q, f, 0.6, f.len - 0.6, 0.5, MAIN_EAVE - 0.6, 0, AVANT_OUT, STONE);
  for (int i = 0; i < nb; i++) {
    const double s = c(i);
    archWin(q, f, s, 0.5, 2.7, 3.7, 1.5, AVANT_OUT + 0.05);
    balconyWin(q, f, s, 5.2, 8.0, 1.35, AVANT_OUT + 0.05);
    sqWin(q, f, s, 9.6, 11.4, 1.1, AVANT_OUT + 0.05);
  }
  pediment(q, f, -0.3, f.len + 0.3, MAIN_EAVE + 0.05, 2.6, 0.3);
  for (double s : {c(0) - bay * 0.3, c(2) + bay * 0.3}) dormer(q, f, s, MAIN_EAVE + 1.5, STEEP_IN * 0.3);
}
inline void gardenFront(MeshBuilder& q) {
  const Face f = faceOf(MAIN, 5);
  const double bay = f.len / GARDEN_BAYS;
  auto c = [&](double i) { return (i + 0.5) * bay; };
  const int a0 = (int)std::floor((GARDEN_BAYS - GARDEN_AVANT) / 2.0), a1 = a0 + GARDEN_AVANT;
  cornice(q, f, MAIN_EAVE, 0.6);
  ledge(q, f, 0, f.len, STRING_1 - 0.2, STRING_1 + 0.2, 0.15, STONE_L);
  ledge(q, f, 0, f.len, STRING_2 - 0.15, STRING_2 + 0.15, 0.12, STONE_L);
  for (int i = 0; i < GARDEN_BAYS; i++) {
    const double s = c(i);
    const bool av = i >= a0 && i < a1;
    const double d = av ? AVANT_OUT : 0;
    archWin(q, f, s, 0.5, 2.7, 3.7, 1.5, d + 0.05);
    balconyWin(q, f, s, 5.2, 8.0, 1.35, d + 0.05);
    sqWin(q, f, s, 9.6, 11.4, 1.1, d + 0.05);
    if (i % 2 == 0) dormer(q, f, s, MAIN_EAVE + 1.5, STEEP_IN * 0.3);
  }
  obox(q, f, a0 * bay, a1 * bay, 0.5, MAIN_EAVE - 0.6, 0, AVANT_OUT, STONE);
  for (int i = a0; i < a1; i++) {
    const double s = c(i);
    archWin(q, f, s, 0.5, 2.7, 3.7, 1.5, AVANT_OUT + 0.05);
    balconyWin(q, f, s, 5.2, 8.0, 1.35, AVANT_OUT + 0.05);
    sqWin(q, f, s, 9.6, 11.4, 1.1, AVANT_OUT + 0.05);
  }
  pediment(q, f, a0 * bay - 0.3, a1 * bay + 0.3, MAIN_EAVE + 0.05, 2.7, AVANT_OUT + 0.3);
  for (double s : {bay * 2, bay * 7}) { const V3 p = at(f, s, 0, -5.0); chimney(q, p[0], p[2], MAIN_TOP); }
}
inline void elevations(MeshBuilder& q) {
  const std::vector<Row> rows = {{0.9, 3.5, 1.3}, {5.2, 8.0, 1.3}, {9.4, 11.2, 1.1}};
  windowFace(q, faceOf(WEST, 0), WEST_EAVE, 3.4, rows, true);
  windowFace(q, faceOf(WEST, 1), WEST_EAVE, 3.4, rows, true);
  windowFace(q, faceOf(WEST, 3), WEST_EAVE, 3.4, rows, true);
  windowFace(q, faceOf(EAST, 5), EAST_EAVE, 3.4, {{0.9, 3.3, 1.3}, {4.8, 7.2, 1.2}}, true);
  windowFace(q, faceOf(EAST, 1), EAST_EAVE, 3.4, {{0.9, 3.3, 1.3}, {4.8, 7.2, 1.2}}, true);
  const std::vector<Row> sw = {{0.9, 3.3, 1.3}, {5.0, 7.6, 1.2}};
  windowFace(q, faceOf(STREET_WING_W, 1), STREET_EAVE, 3.4, sw);
  windowFace(q, faceOf(STREET_WING_E, 3), STREET_EAVE, 3.4, sw);
  windowFace(q, faceOf(STREET_WING_W, 3), STREET_EAVE, 3.4, sw, true);
  windowFace(q, faceOf(EAST, 0), EAST_EAVE, 3.4, sw);
  windowFace(q, faceOf(MAIN, 9), MAIN_EAVE, 3.4, rows, true);
  windowFace(q, faceOf(MAIN, 7), MAIN_EAVE, 3.4, rows, true);
  windowFace(q, faceOf(MAIN, 6), MAIN_EAVE, 3.4, rows);
  windowFace(q, faceOf(MAIN, 3), MAIN_EAVE, 3.6, rows, true);
  for (size_t i = 0; i < ANNEX_NORTH.size(); i++) windowFace(q, faceOf(ANNEX_NORTH, (int)i), ANNEX_N, 3.6, {{1.3, 3.2, 1.2}, {5.0, 7.0, 1.2}, {9.0, 11.0, 1.2}});
  for (size_t i = 0; i < ANNEX_SOUTH.size(); i++) windowFace(q, faceOf(ANNEX_SOUTH, (int)i), ANNEX_S, 3.6, {{1.3, 3.2, 1.2}, {5.0, 7.0, 1.2}});
}
inline void buildings(MeshBuilder& q) {
  mass(q, STREET_WING_W, STREET_EAVE, STREET_TOP);
  mass(q, STREET_WING_E, STREET_EAVE, STREET_TOP);
  flatPoly(q, STREET, 0.1, COURT_PAVE);
  mass(q, WEST, WEST_EAVE, WEST_TOP);
  mass(q, EAST, EAST_EAVE, EAST_TOP);
  mass(q, MAIN, MAIN_EAVE, MAIN_TOP);
  flatMass(q, ANNEX_NORTH, ANNEX_N);
  flatMass(q, ANNEX_SOUTH, ANNEX_S);
  flatPoly(q, COUR, 0.12, COURT_PAVE);
  flatPoly(q, {R(0), R(4), at0(L4, WALL_BACK), at0(0, WALL_BACK)}, 0.12, COURT_PAVE);
  streetFront(q);
  courFront(q);
  gardenFront(q);
  elevations(q);
}
}  // namespace cast_ts

// hotel-castries.ts:407
inline void hotelCastries(MeshBuilder& out, const Fit&) {
  const size_t first = out.positions.size() / 3;
  cast_ts::buildings(out);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += cast_ts::FLOOR;
}
}  // namespace lmt29
}  // namespace geo
