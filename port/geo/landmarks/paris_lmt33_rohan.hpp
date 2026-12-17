// lmT33: paris/hotel-rohan.ts (hotelRohan). `// hotel-rohan.ts:N` tags. Names in geo::lmt29::rohan_ts.
// The plan-face helpers (sheet .. windowFace) are the same text as hotel-castries.ts's, over this file's colours.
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
namespace rohan_ts {
using P = std::array<double, 2>;
using V3 = geo::V3;
using geo::block; using geo::hex; using geo::shade; using geo::beam; using geo::column;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
constexpr double FIXED = 0;
constexpr double FLOOR = 0.5, BLOCK_EAVE = 12.9, BLOCK_TOP = 17.4, SWING_EAVE = 9.4, SWING_TOP = 13.6, STREET_EAVE = 7.5, STREET_TOP = 13.2;
constexpr double STRIP_EAVE = 8.6, STRIP_TOP = 13.8, NEWING_EAVE = 9.0, NEWING_TOP = 15.4, STEEP_IN = 2.6, DECK_IN = 2.0;
inline const std::vector<P> BLOCK = {{-42.4, 5.4}, {-12.4, 44.2}, {0.2, 34.7}, {-31.2, -3.4}};  // hotel-rohan.ts:27
inline const std::vector<P> SWING = {{-31.2, -3.4}, {-24.8, 4.0}, {-9.74, -8.13}, {-11.2, -19.5}};
inline const std::vector<P> STREET = {{-12.8, -33.8}, {3.1, -17.8}, {4.5, -11.3}, {-0.3, -12.8}, {-9.74, -8.13}, {-11.2, -19.5}, {-15.3, -24.0}};
inline const std::vector<P> STRIP = {{-12.8, -33.8}, {-38.1, -13.3}, {-34.4, -8.4}, {-15.3, -24.0}};
inline const std::vector<P> NEWING = {{-11.2, 20.5}, {-6.65, 26.6}, {15.8, 8.2}, {20.4, -0.5}, {8.4, -7.2}, {10.4, -0.2}, {3.7, 8.2}};
inline const P GATE_AT = {-7.65, -28.1};
constexpr double GATE_W = 2.8, GATE_SPRING = 3.2, GATE_TOP = 5.2, GATE_FRAME = 0.55, GATE_PED_W = 6.7, GATE_ENT = 7.3, GATE_PED_TOP = 8.8, BAY_STREET = 3.5;
constexpr int GARDEN_BAYS = 13, AVANT = 3;
constexpr double AVANT_OUT = 1.1, STRING_1 = 4.9, STRING_2 = 9.1;
constexpr double RELIEF_W = 6.2, RELIEF_H = 4.0, RELIEF_Y = 4.4, RELIEF_S = 14.0;
inline const Rgb STONE = hex("#cbc3b0");
inline const Rgb STONE_D = hex("#b0a791");
inline const Rgb STONE_L = hex("#dcd5c4");
inline const Rgb COURSE = hex("#9c9380");
inline const Rgb SLATE = hex("#454d5e");
inline const Rgb SLATE_HI = hex("#566074");
inline const Rgb GLASS = {0.13, 0.16, 0.2};
inline const Rgb IRON = {0.06, 0.06, 0.07};
inline const Rgb DOOR = hex("#7e5849");
inline const Rgb DOOR_D = hex("#6d4638");
inline const Rgb COURT_PAVE = hex("#a89d86");
inline const Rgb RELIEF_C = hex("#c9bfa4");
inline const Rgb CHIMNEY = hex("#cabd9f");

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

// hotel-rohan.ts:175
inline void oval(MeshBuilder& q, const Face& f, double s, double y, double d, double rw, double rh) {
  const int N = 10;
  for (int i = 0; i < N; i++) {
    const double a0 = (2 * M_PI * i) / N, a1 = (2 * M_PI * (i + 1)) / N;
    auto p = [&](double a, double k) -> P { return {s + jsCos(a) * rw * k, y + jsSin(a) * rh * k}; };
    tri(q, f, p(a0, 1.25), p(a1, 1.25), {s, y}, d, STONE_L);
    tri(q, f, p(a0, 0.82), p(a1, 0.82), {s, y}, d + 0.04, GLASS);
  }
  obox(q, f, s - rw * 1.25, s + rw * 1.25, y - rh * 1.3, y + rh * 1.3, d - 0.9, d - 0.02, SLATE);
}
// hotel-rohan.ts:226 the garden front (BLOCK edge 0)
inline void gardenFront(MeshBuilder& q) {
  const Face f = faceOf(BLOCK, 0);
  const double bay = f.len / GARDEN_BAYS;
  auto c = [&](double i) { return (i + 0.5) * bay; };
  const int a0 = (int)std::floor((GARDEN_BAYS - AVANT) / 2.0), a1 = a0 + AVANT;
  cornice(q, f, BLOCK_EAVE, 0.6);
  ledge(q, f, 0, f.len, STRING_1 - 0.2, STRING_1 + 0.2, 0.2, STONE_L);
  ledge(q, f, 0, f.len, STRING_2 - 0.18, STRING_2 + 0.18, 0.18, STONE_L);
  const double ee[2][2] = {{0, 0.5}, {f.len - 0.5, f.len}};
  for (const auto& ss : ee) rect(q, f, ss[0], ss[1], 0.6, BLOCK_EAVE - 1, 0.12, STONE_D);
  for (int i = 0; i < GARDEN_BAYS; i++) {
    const double s = c(i);
    const bool av = i >= a0 && i < a1;
    const double d = av ? AVANT_OUT : 0;
    if (i == 0 || i == GARDEN_BAYS - 1 || i == 1 || i == GARDEN_BAYS - 2) sqWin(q, f, s, 1.0, 3.7, 1.3, 0.05);
    else archWin(q, f, s, 0.45, 2.7, 3.9, 1.5, d + 0.05);
    balconyWin(q, f, s, 5.7, 8.5, 1.3, d + 0.05);
    sqWin(q, f, s, 10.1, 11.9, 1.15, d + 0.05);
  }
  const double s0 = a0 * bay, s1 = a1 * bay;
  obox(q, f, s0, s1, 0.5, BLOCK_EAVE, 0, AVANT_OUT, STONE);
  for (int i = 0; i < GARDEN_BAYS; i++) if (i >= a0 && i < a1) {
    const double s = c(i);
    archWin(q, f, s, 0.45, 2.7, 3.9, 1.5, AVANT_OUT + 0.05);
    balconyWin(q, f, s, 5.7, 8.5, 1.3, AVANT_OUT + 0.05);
    sqWin(q, f, s, 10.1, 11.9, 1.15, AVANT_OUT + 0.05);
  }
  for (double s : {s0 + 0.35, s0 + (s1 - s0) / 3, s0 + (2 * (s1 - s0)) / 3, s1 - 0.35}) {
    const V3 p = at(f, s, 0, AVANT_OUT + 0.55);
    column(q, p[0], p[2], 0.5, STRING_2 - 0.2, 0.3, STONE_L);
  }
  ledge(q, f, s0 - 0.2, s1 + 0.2, STRING_1 - 0.3, STRING_1 + 0.2, AVANT_OUT + 1.1, STONE_L);
  ledge(q, f, s0 - 0.2, s1 + 0.2, STRING_2 - 0.2, STRING_2 + 0.3, AVANT_OUT + 1.0, STONE_L);
  const double pw = s1 - s0 + 0.6, ph = 2.1, yb = BLOCK_EAVE + 0.05;
  const double mid = (s0 + s1) / 2;
  q.quad({{at(f, mid - pw / 2, yb, AVANT_OUT + 0.3), at(f, mid + pw / 2, yb, AVANT_OUT + 0.3), at(f, mid, yb + ph, AVANT_OUT + 0.3), at(f, mid, yb + ph, AVANT_OUT + 0.3)}}, nrm(f), UV, STONE_L, FIXED);
  q.quad({{at(f, mid - pw / 2, yb, AVANT_OUT + 0.3), at(f, mid, yb + ph, AVANT_OUT + 0.3), at(f, mid, yb + ph, 0), at(f, mid - pw / 2, yb, 0)}}, {-f.t[0] * 0.5 + f.n[0] * 0.5, 0.7, -f.t[1] * 0.5 + f.n[1] * 0.5}, UV, shade(STONE_L, 0.9), FIXED);
  q.quad({{at(f, mid, yb + ph, AVANT_OUT + 0.3), at(f, mid + pw / 2, yb, AVANT_OUT + 0.3), at(f, mid + pw / 2, yb, 0), at(f, mid, yb + ph, 0)}}, {f.t[0] * 0.5 + f.n[0] * 0.5, 0.7, f.t[1] * 0.5 + f.n[1] * 0.5}, UV, shade(STONE_L, 0.9), FIXED);
  const double dy = BLOCK_EAVE + 1.35, dd = STEEP_IN * 0.3;
  for (int i = 0; i < GARDEN_BAYS; i += 2) oval(q, f, c(i), dy, dd, 0.55, 0.42);
  for (double s : {bay * 3, bay * 10}) {
    const V3 p = at(f, s, 0, -7.2);
    chimney(q, p[0], p[2], BLOCK_TOP);
  }
}
// hotel-rohan.ts:262 the street front (STREET edge 0)
inline void streetFront(MeshBuilder& q) {
  const Face f = faceOf(STREET, 0);
  const double gs = (GATE_AT[0] - f.o[0]) * f.t[0] + (GATE_AT[1] - f.o[1]) * f.t[1];
  for (double y = 0.9; y < STREET_EAVE - 0.7; y += 0.62) rect(q, f, 0, f.len, y, y + 0.045, 0.02, COURSE);
  rect(q, f, 0, f.len, 0, 0.9, 0.05, STONE_D);
  ledge(q, f, 0, f.len, 4.1, 4.3, 0.12, STONE_L);
  cornice(q, f, STREET_EAVE, 0.45);
  for (int k = -3; k <= 3; k++) {
    if (k == 0) continue;
    const double s = gs + k * BAY_STREET;
    if (s < 1.2 || s > f.len - 1.0) continue;
    sqWin(q, f, s, 1.2, 3.3, 1.25, 0.05, true);
    sqWin(q, f, s, 4.8, 6.6, 1.25, 0.05);
  }
  const double fr = GATE_FRAME, w = GATE_W;
  rect(q, f, gs - w / 2 - fr - 0.35, gs + w / 2 + fr + 0.35, 0, GATE_ENT, 0.1, STONE_L);
  arch(q, f, gs, w + 2 * fr, 0, GATE_SPRING, GATE_TOP + fr, 0.16, STONE_D);
  for (int i = 1; i < 8; i++) {
    const double a = (M_PI * i) / 8, r0 = w / 2, r1 = w / 2 + fr;
    const V3 p0 = at(f, gs - jsCos(a) * r0, GATE_SPRING + jsSin(a) * (GATE_TOP - GATE_SPRING), 0.19);
    const V3 p1 = at(f, gs - jsCos(a) * r1, GATE_SPRING + jsSin(a) * (GATE_TOP - GATE_SPRING + fr), 0.19);
    beam(q, p0, p1, 0.03, shade(STONE_D, 0.7));
  }
  rect(q, f, gs - 0.32, gs + 0.32, GATE_TOP + 0.05, GATE_ENT - 0.1, 0.22, STONE_L);
  rect(q, f, gs - 0.2, gs + 0.2, GATE_TOP - 0.3, GATE_TOP + 0.05, 0.22, STONE_D);
  arch(q, f, gs, w, 0, GATE_SPRING, GATE_TOP, 0.2, DOOR);
  rect(q, f, gs - 0.025, gs + 0.025, 0, GATE_SPRING, 0.23, DOOR_D);
  rect(q, f, gs - w / 2, gs + w / 2, GATE_SPRING - 0.04, GATE_SPRING + 0.04, 0.23, DOOR_D);
  for (double sg : {-1.0, 1.0}) {
    const double a = gs + sg * 0.12, b = gs + sg * (w / 2 - 0.15);
    rect(q, f, std::min(a, b), std::max(a, b), 0.2, 0.95, 0.24, DOOR_D);
    rect(q, f, std::min(a, b), std::max(a, b), 1.1, 2.9, 0.24, shade(DOOR, 0.92));
  }
  const int N = 12;
  for (int i = 0; i < N; i++) {
    const double a0 = (2 * M_PI * i) / N, a1 = (2 * M_PI * (i + 1)) / N, cy = GATE_SPRING + 0.75, r = 0.5;
    tri(q, f, {gs, cy}, {gs + jsCos(a0) * r, cy + jsSin(a0) * r}, {gs + jsCos(a1) * r, cy + jsSin(a1) * r}, 0.24, DOOR_D);
  }
  ledge(q, f, gs - GATE_PED_W / 2 - 0.2, gs + GATE_PED_W / 2 + 0.2, GATE_ENT - 0.55, GATE_ENT + 0.1, 0.34, STONE_L);
  const double pb = GATE_ENT + 0.1, pw = GATE_PED_W;
  q.quad({{at(f, gs - pw / 2, pb, 0.2), at(f, gs + pw / 2, pb, 0.2), at(f, gs, GATE_PED_TOP, 0.2), at(f, gs, GATE_PED_TOP, 0.2)}}, nrm(f), UV, STONE, FIXED);
  q.quad({{at(f, gs - pw / 2, pb, 0.34), at(f, gs, GATE_PED_TOP, 0.34), at(f, gs, GATE_PED_TOP, 0), at(f, gs - pw / 2, pb, 0)}}, {-f.t[0] * 0.5 + f.n[0] * 0.5, 0.7, -f.t[1] * 0.5 + f.n[1] * 0.5}, UV, STONE_L, FIXED);
  q.quad({{at(f, gs, GATE_PED_TOP, 0.34), at(f, gs + pw / 2, pb, 0.34), at(f, gs + pw / 2, pb, 0), at(f, gs, GATE_PED_TOP, 0)}}, {f.t[0] * 0.5 + f.n[0] * 0.5, 0.7, f.t[1] * 0.5 + f.n[1] * 0.5}, UV, STONE_L, FIXED);
  for (int i = 0; i < 10; i++) {
    const double a0 = (2 * M_PI * i) / 10, a1 = (2 * M_PI * (i + 1)) / 10, cy = pb + 0.62, r = 0.4;
    tri(q, f, {gs, cy}, {gs + jsCos(a0) * r, cy + jsSin(a0) * r}, {gs + jsCos(a1) * r, cy + jsSin(a1) * r}, 0.22, shade(GLASS, 1.8));
  }
}
// hotel-rohan.ts:309
inline void stableFace(MeshBuilder& q, const Face& f) {
  windowFace(q, f, NEWING_EAVE, 3.4, {{1.4, 3.3, 1.2}, {5.3, 7.3, 1.2}});
  const double s = std::min(RELIEF_S, f.len - RELIEF_W / 2 - 1);
  rect(q, f, s - 2.1, s + 2.1, 0, RELIEF_Y + RELIEF_H + 0.3, 0.12, STONE_L);
  arch(q, f, s, 3.0, 0, 2.6, 3.9, 0.17, DOOR);
  rect(q, f, s - 0.025, s + 0.025, 0, 2.6, 0.2, DOOR_D);
  rect(q, f, s - RELIEF_W / 2 - 0.35, s + RELIEF_W / 2 + 0.35, RELIEF_Y - 0.35, RELIEF_Y + RELIEF_H + 0.3, 0.14, STONE_D);
  rect(q, f, s - RELIEF_W / 2, s + RELIEF_W / 2, RELIEF_Y, RELIEF_Y + RELIEF_H, 0.2, RELIEF_C);
  auto rel = [&](double a, double b, double y0, double y1, double d, const Rgb& col) {
    obox(q, f, s - RELIEF_W / 2 + a * RELIEF_W, s - RELIEF_W / 2 + b * RELIEF_W, RELIEF_Y + y0 * RELIEF_H, RELIEF_Y + y1 * RELIEF_H, 0.2, 0.2 + d, col);
  };
  rel(0.06, 0.94, 0.06, 0.32, 0.22, shade(RELIEF_C, 0.9));
  rel(0.22, 0.46, 0.32, 0.88, 0.3, shade(RELIEF_C, 1.04));
  rel(0.5, 0.74, 0.3, 0.74, 0.28, shade(RELIEF_C, 0.96));
  rel(0.4, 0.5, 0.3, 0.62, 0.34, shade(RELIEF_C, 1.1));
  rel(0.78, 0.92, 0.5, 0.9, 0.2, shade(RELIEF_C, 0.88));
  for (double sg : {-1.0, 1.0}) obox(q, f, s + sg * 2.6 - 0.9, s + sg * 2.6 + 0.9, 0, 0.7, 0.1, 0.65, STONE_D);
}
// hotel-rohan.ts:331
inline void courtFaces(MeshBuilder& q) {
  const Face fb = faceOf(BLOCK, 2);
  const double c0 = alongF(fb, {-11.2, 20.5}), c1 = alongF(fb, {-24.8, 4.0}), sc = (c0 + c1) / 2;
  cornice(q, fb, BLOCK_EAVE, 0.4);
  ledge(q, fb, 0, fb.len, STRING_1 - 0.2, STRING_1 + 0.2, 0.15, STONE_L);
  auto bay = [&](double s0, double s1, bool hasSkip, double skip) {
    const double nb = std::max(1.0, jsRound((s1 - s0) / 3.4)), b = (s1 - s0) / nb;
    for (int i = 0; i < nb; i++) {
      const double s = s0 + (i + 0.5) * b;
      if (hasSkip && std::abs(s - skip) < 1.7) continue;
      archWin(q, fb, s, 0.45, 2.9, 4.0, 1.4, 0.05);
      sqWin(q, fb, s, 5.7, 8.4, 1.25, 0.05);
      sqWin(q, fb, s, 10.0, 11.8, 1.1, 0.05);
    }
  };
  bay(c0, c1, true, sc);
  bay(0.8, alongF(fb, {-6.65, 26.6}) - 0.3, false, 0);
  arch(q, fb, sc, 2.4, 0, 3.0, 4.2, 0.1, STONE_D);
  arch(q, fb, sc, 1.8, 0, 3.0, 3.8, 0.14, DOOR);
  sqWin(q, fb, sc, 5.7, 8.4, 1.25, 0.05);
  sqWin(q, fb, sc, 10.0, 11.8, 1.1, 0.05);
  windowFace(q, faceOf(SWING, 1), SWING_EAVE, 3.5, {{1.4, 3.6, 1.2}, {5.2, 7.4, 1.2}}, true);
  windowFace(q, faceOf(SWING, 3), SWING_EAVE, 3.7, {{1.4, 3.4, 1.2}, {5.2, 7.4, 1.2}});
  windowFace(q, faceOf(STREET, 2), STREET_EAVE, 3.5, {{1.4, 3.5, 1.2}, {4.8, 6.4, 1.2}}, true);
  windowFace(q, faceOf(STREET, 3), STREET_EAVE, 3.5, {{1.4, 3.5, 1.2}, {4.8, 6.4, 1.2}}, true);
  windowFace(q, faceOf(STREET, 1), STREET_EAVE, 3.5, {{1.4, 3.5, 1.2}, {4.8, 6.4, 1.2}});
  windowFace(q, faceOf(NEWING, 5), NEWING_EAVE, 3.5, {{1.4, 3.6, 1.2}, {5.3, 7.4, 1.2}}, true);
  windowFace(q, faceOf(NEWING, 6), NEWING_EAVE, 3.5, {{1.4, 3.6, 1.2}, {5.3, 7.4, 1.2}}, true);
}
// hotel-rohan.ts:361
inline void ends(MeshBuilder& q) {
  windowFace(q, faceOf(BLOCK, 3), BLOCK_EAVE, 3.6, {{1.1, 3.6, 1.3}, {5.7, 8.4, 1.25}, {10.0, 11.8, 1.1}});
  windowFace(q, faceOf(BLOCK, 1), BLOCK_EAVE, 3.6, {{1.1, 3.6, 1.3}, {5.7, 8.4, 1.25}, {10.0, 11.8, 1.1}});
  stableFace(q, faceOf(NEWING, 1));
  for (int i : {2, 3, 4}) windowFace(q, faceOf(NEWING, i), NEWING_EAVE, 3.4, {{1.4, 3.3, 1.2}, {5.3, 7.3, 1.2}});
  for (int i : {0, 1, 2}) windowFace(q, faceOf(STRIP, i), STRIP_EAVE, 3.6, {{1.3, 3.2, 1.1}, {4.9, 6.9, 1.1}});
  windowFace(q, faceOf(STREET, 5), STREET_EAVE, 3.5, {{1.4, 3.5, 1.2}, {4.8, 6.4, 1.2}});
}
inline void buildings(MeshBuilder& q) {
  mass(q, BLOCK, BLOCK_EAVE, BLOCK_TOP);
  mass(q, SWING, SWING_EAVE, SWING_TOP);
  mass(q, STREET, STREET_EAVE, STREET_TOP);
  mass(q, STRIP, STRIP_EAVE, STRIP_TOP);
  mass(q, NEWING, NEWING_EAVE, NEWING_TOP);
  const std::vector<P> court = {{-24.8, 4.0}, {-11.2, 20.5}, {3.7, 8.2}, {10.4, -0.2}, {8.4, -7.2}, {4.5, -11.3}, {-0.3, -12.8}, {-9.74, -8.13}};
  flatRoof(q, toPts(court), 0.12, COURT_PAVE);
  gardenFront(q);
  streetFront(q);
  courtFaces(q);
  ends(q);
}
}  // namespace rohan_ts

// hotel-rohan.ts:386
inline void hotelRohan(MeshBuilder& out, const Fit&) {
  const size_t first = out.positions.size() / 3;
  rohan_ts::buildings(out);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += rohan_ts::FLOOR;
}
}  // namespace lmt29
}  // namespace geo
