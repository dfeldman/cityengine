// lmT33: paris/hotel-gaillard.ts (hotelGaillard). `// hotel-gaillard.ts:N` tags. Names in geo::lmt29::gail_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt29 {
namespace gail_ts {
using hk::P; using hk::V3; using hk::UV; using hk::FIXED;
using hk::sheet;
using geo::block; using geo::beam; using geo::hex; using geo::shade;
inline const std::array<P, 4> CORNERS = {{{-33.5, -7.3}, {5.2, -34.8}, {36.5, 1.9}, {-8.3, 34.1}}};  // hotel-gaillard.ts:14
constexpr double WING = 13.5, FLOOR = 0.5;
constexpr double BASE[2] = {0, 2.7}, F1[2] = {3.1, 7.7}, F2[2] = {8.1, 11.2};
constexpr double EAVES = 12.4, RIDGE = 18.8, COURT_ROOF = 12.9, BAY = 4.4, WIN_W = 0.5;
constexpr int DORMER_EVERY = 2;
constexpr double DORMER_W = 2.3, DORMER_UP = 5.6, POST = 2.6, DIAPER = 1.6;
struct Tw { P c; double side, top, apex; };
inline const Tw TOWERS[6] = {{{-8, -4}, 13, 15.5, 24.6}, {{-22, -1}, 11, 14.2, 21.4}, {{-6, 26}, 10, 14.5, 23.2}, {{14, 13.5}, 10, 14.8, 23.2}, {{5, -27}, 10, 14.0, 21.4}, {{29, 1}, 8, 13.6, 17.6}};
inline const Rgb BRICK = hex("#a24d38");
inline const Rgb BRICK_D = hex("#5b2b2a");
inline const Rgb STONE = hex("#cfc4a9");
inline const Rgb STONE_D = shade(STONE, 0.8);
inline const Rgb SLATE = hex("#454d5c");
inline const Rgb SLATE_HI = hex("#566073");
inline const Rgb GLASS = {0.17, 0.2, 0.25};
inline const Rgb SKY_GLASS = hex("#6f8794");
inline const Rgb IRON = {0.1, 0.1, 0.11};
inline double hash(double n) { const double s = jsSin(n * 127.1 + 311.7) * 43758.5453; return s - std::floor(s); }  // :49
inline void face(MeshBuilder& q, double x0, double x1, double y0, double y1, double d, const Rgb& c) {  // :50
  q.quad({{V3{x0, y0, -d}, V3{x1, y0, -d}, V3{x1, y1, -d}, V3{x0, y1, -d}}}, {0, 0, -1}, UV, c, FIXED);
}
// :62
inline void sheetAway(MeshBuilder& q, const std::array<V3, 4>& p, const Rgb& col, const V3& from) {
  V3 n = hk::normalOf(p[0], p[1], p[2]);
  const V3 m = {(p[0][0] + p[2][0]) / 2, (p[0][1] + p[2][1]) / 2, (p[0][2] + p[2][2]) / 2};
  if (n[0] * (m[0] - from[0]) + n[1] * (m[1] - from[1]) + n[2] * (m[2] - from[2]) < 0) n = {-n[0], -n[1], -n[2]};
  q.quad(p, n, UV, col, FIXED);
}
inline void tq(MeshBuilder& q, const V3& a, const V3& b, const V3& c, const Rgb& col) {  // a 'quad(a,b,c,c)' facing -z
  q.quad({{a, b, c, c}}, {0, 0, -1}, UV, col, FIXED);
}
// :69
inline std::vector<P> inset(const std::vector<P>& ring, double d) {
  const size_t n = ring.size();
  struct Ln { P p, t; };
  std::vector<Ln> lines;
  for (size_t i = 0; i < n; i++) {
    const P& a = ring[i]; const P& b = ring[(i + 1) % n];
    const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
    const P t = {(b[0] - a[0]) / L, (b[1] - a[1]) / L};
    const P nl = {-t[1], t[0]};
    lines.push_back({{a[0] + nl[0] * d, a[1] + nl[1] * d}, t});
  }
  std::vector<P> res;
  for (size_t i = 0; i < n; i++) {
    const Ln& l0 = lines[(i + n - 1) % n]; const Ln& l1 = lines[i];
    const double den = l0.t[0] * l1.t[1] - l0.t[1] * l1.t[0];
    const double s = ((l1.p[0] - l0.p[0]) * l1.t[1] - (l1.p[1] - l0.p[1]) * l1.t[0]) / den;
    res.push_back({l0.p[0] + l0.t[0] * s, l0.p[1] + l0.t[1] * s});
  }
  return res;
}
// :87
inline void diaper(MeshBuilder& q, double x0, double x1, double y0, double y1, double seed) {
  face(q, x0, x1, y0, y1, 0.02, BRICK);
  const double sx = DIAPER, sy = DIAPER;
  const double nx = std::max(1.0, jsRound((x1 - x0) / sx)), ny = std::max(1.0, jsRound((y1 - y0) / sy));
  const double dx = (x1 - x0) / nx, dy = (y1 - y0) / ny;
  for (int i = 0; i < nx; i++) {
    for (int j = 0; j < ny; j++) {
      if (hash(seed + i * 7 + j * 13) < 0.08) continue;
      const double cx = x0 + dx * (i + 0.5), cy = y0 + dy * (j + 0.5);
      const double ox = (j % 2) * 0;
      q.quad({{V3{cx - dx * 0.42 + ox, cy, -0.06}, V3{cx, cy - dy * 0.42, -0.06}, V3{cx + dx * 0.42 + ox, cy, -0.06}, V3{cx, cy + dy * 0.42, -0.06}}}, {0, 0, -1}, UV, BRICK_D, FIXED);
    }
  }
}
// :104
inline void window(MeshBuilder& q, double x, double y0, double y1, double w, bool big) {
  const double hw = w / 2, f = 0.28;
  face(q, x - hw - f, x - hw, y0 - 0.05, y1 + f, 0.2, STONE);
  face(q, x + hw, x + hw + f, y0 - 0.05, y1 + f, 0.2, STONE);
  face(q, x - hw - f, x + hw + f, y1, y1 + f, 0.22, STONE);
  face(q, x - hw - f - 0.1, x + hw + f + 0.1, y0 - 0.22, y0 - 0.02, 0.34, STONE);
  face(q, x - hw, x + hw, y0, y1, 0.05, GLASS);
  face(q, x - 0.04, x + 0.04, y0, y1, 0.12, STONE);
  face(q, x - hw, x + hw, y0 + (y1 - y0) * 0.66, y0 + (y1 - y0) * 0.66 + 0.08, 0.12, STONE);
  if (big) tq(q, {x - hw - f, y1 + f, -0.26}, {x + hw + f, y1 + f, -0.26}, {x, y1 + f + 0.9, -0.26}, STONE_D);
}
// :118
inline void dormer(MeshBuilder& q, double x, double w, double up, double seed) {
  const double y0 = EAVES - 0.8, y1 = EAVES + up;
  const double hw = w / 2;
  block(q, x - hw, x - hw + 0.42, -0.5, 1.9, y0, y1 - 1.6, STONE);
  block(q, x + hw - 0.42, x + hw, -0.5, 1.9, y0, y1 - 1.6, STONE);
  face(q, x - hw + 0.42, x + hw - 0.42, y0 + 0.5, y1 - 1.9, 0.4, hash(seed) < 0.5 ? GLASS : shade(GLASS, 1.3));
  face(q, x - 0.04, x + 0.04, y0 + 0.5, y1 - 1.9, 0.46, STONE);
  face(q, x - hw + 0.42, x + hw - 0.42, y0 + (y1 - y0) * 0.45, y0 + (y1 - y0) * 0.45 + 0.07, 0.46, STONE);
  tq(q, {x - hw - 0.1, y1 - 1.6, -0.5}, {x + hw + 0.1, y1 - 1.6, -0.5}, {x, y1, -0.5}, STONE);
  tq(q, {x - hw + 0.5, y1 - 1.9, -0.52}, {x + hw - 0.5, y1 - 1.9, -0.52}, {x, y1 - 0.5, -0.52}, shade(GLASS, 1.15));
  sheet(q, {{V3{x - hw, y1 - 1.6, -0.5}, V3{x, y1, -0.5}, V3{x, y1, 1.9}, V3{x - hw, y1 - 1.6, 1.9}}}, SLATE_HI);
  sheet(q, {{V3{x + hw, y1 - 1.6, -0.5}, V3{x, y1, -0.5}, V3{x, y1, 1.9}, V3{x + hw, y1 - 1.6, 1.9}}}, SLATE_HI);
  beam(q, {x, y1, -0.5}, {x, y1 + 1.0, -0.5}, 0.05, STONE);
  for (double sx : {x - hw + 0.2, x + hw - 0.2}) tq(q, {sx - 0.2, y1 - 1.6, -0.5}, {sx + 0.2, y1 - 1.6, -0.5}, {sx, y1 - 0.45, -0.5}, STONE);
}
// :140
inline void front(MeshBuilder& q, double L, double seed, bool court) {
  const double nb = std::max(2.0, jsRound(L / BAY)), bw = L / nb;
  face(q, 0, L, BASE[0] - 1, BASE[1], 0, STONE);
  face(q, 0, L, BASE[1], BASE[1] + 0.4, 0.14, STONE);
  face(q, 0, L, F1[1] + 0.05, F1[1] + 0.45, 0.14, STONE);
  face(q, 0, L, F2[1] + 0.1, EAVES - 0.7, 0.1, STONE_D);
  face(q, 0, L, EAVES - 0.7, EAVES - 0.45, 0.4, STONE);
  face(q, 0, L, EAVES - 0.45, EAVES - 0.05, 0.3, IRON);
  face(q, 0, L, EAVES - 0.05, EAVES + 0.12, 0.34, STONE);
  for (int i = 0; i < nb; i++) {
    const double x0 = i * bw, x1 = x0 + bw, xc = x0 + bw / 2, s = seed + i * 31;
    const double hw = bw * WIN_W / 2;
    diaper(q, x0 + 0.3, x1 - 0.3, F1[0] - 0.2, F1[1], s);
    if (!court) diaper(q, x0 + 0.3, x1 - 0.3, F2[0], F2[1] + 0.1, s + 5);
    window(q, xc, F1[0] + 0.5, F1[1] - 0.6, hw * 2, !court);
    window(q, xc, F2[0] + 0.45, F2[1] - 0.5, hw * 2, false);
    face(q, xc - 0.55, xc + 0.55, 1.1, 2.1, 0.06, GLASS);
    face(q, xc - 0.03, xc + 0.03, 1.1, 2.1, 0.1, IRON);
    block(q, x0 - 0.2, x0 + 0.2, -0.42, 0, 0, EAVES - 0.05, STONE);
    face(q, x0 - 0.13, x0 + 0.13, EAVES, EAVES + 1.1, 0.3, STONE);
    tq(q, {x0 - 0.18, EAVES + 1.1, -0.34}, {x0 + 0.18, EAVES + 1.1, -0.34}, {x0, EAVES + 1.8, -0.16}, STONE);
    if (!court && i % DORMER_EVERY == 0) dormer(q, xc, DORMER_W, DORMER_UP, s);
    else if (i % DORMER_EVERY == 0) dormer(q, xc, DORMER_W * 0.8, DORMER_UP * 0.8, s);
    else {
      face(q, xc - 0.5, xc + 0.5, EAVES + 1.5, EAVES + 3.0, -1.35, STONE_D);
      face(q, xc - 0.38, xc + 0.38, EAVES + 1.65, EAVES + 2.85, -1.4, GLASS);
    }
  }
  block(q, L - 0.2, L + 0.2, -0.42, 0, 0, EAVES - 0.05, STONE);
  if (!court && seed == 17) {
    const double xc = L / 2;
    q.quad({{V3{xc - 1.4, 0, -0.5}, V3{xc + 1.4, 0, -0.5}, V3{xc + 1.4, 3.4, -0.5}, V3{xc - 1.4, 3.4, -0.5}}}, {0, 0, -1}, UV, shade(STONE, 0.7), FIXED);
    face(q, xc - 1.0, xc + 1.0, 0, 2.7, 0.55, shade(BRICK_D, 0.8));
  }
}
// :180
inline void roofRing(MeshBuilder& out, const std::vector<P>& outer, const std::vector<P>& ridge, const std::vector<P>& inner) {
  const size_t n = outer.size();
  for (size_t i = 0; i < n; i++) {
    const size_t j = (i + 1) % n;
    const V3 oa = {outer[i][0], EAVES, outer[i][1]}, ob = {outer[j][0], EAVES, outer[j][1]};
    const V3 ra = {ridge[i][0], RIDGE, ridge[i][1]}, rb = {ridge[j][0], RIDGE, ridge[j][1]};
    const V3 ia = {inner[i][0], EAVES, inner[i][1]}, ib = {inner[j][0], EAVES, inner[j][1]};
    sheet(out, {{oa, ob, rb, ra}}, SLATE);
    sheet(out, {{ra, rb, ib, ia}}, shade(SLATE, 1.07));
    beam(out, {ra[0], RIDGE, ra[2]}, {rb[0], RIDGE + 0.0, rb[2]}, 0.09, IRON);
    beam(out, {ra[0], RIDGE, ra[2]}, {ra[0], RIDGE + 1.6, ra[2]}, 0.07, IRON);
    const double L = jsHypot({rb[0] - ra[0], rb[2] - ra[2]}), k = std::max(1.0, jsRound(L / POST));
    for (int s = 0; s < k; s++) {
      const double t = (s + 0.5) / k, px = ra[0] + (rb[0] - ra[0]) * t, pz = ra[2] + (rb[2] - ra[2]) * t;
      block(out, px - 0.04, px + 0.04, pz - 0.04, pz + 0.04, RIDGE, RIDGE + 0.55, IRON);
    }
  }
}
inline V3 midv(const V3& u, const V3& v, double t) { return {u[0] + (v[0] - u[0]) * t, u[1] + (v[1] - u[1]) * t, u[2] + (v[2] - u[2]) * t}; }
// :203
inline void tower(MeshBuilder& out, const P& c, double side, double top, double apex, double th, double seed) {
  const double h = side / 2;
  const double co = jsCos(th), si = jsSin(th);
  auto R = [&](double x, double z) -> P { return {c[0] + x * co - z * si, c[1] + x * si + z * co}; };
  const P pts[4] = {R(-h, h), R(-h, -h), R(h, -h), R(h, h)};
  const double y0 = EAVES - 4.4;
  for (int i = 0; i < 4; i++) {
    const P A = pts[i], B = pts[(i + 1) % 4];
    louvre_palace_ts::along(out, A, B, [&](MeshBuilder& q, double L) {
      face(q, 0, L, y0, top, 0, BRICK);
      for (int k = 0; k < 2; k++) diaper(q, 0.9, L - 0.9, y0 + 0.2 + k * 2.4, y0 + 2.1 + k * 2.4, seed + i * 11 + k);
      window(q, L / 2, top - 4.1, top - 1.8, std::min(1.4, L * 0.16), false);
      block(q, -0.2, 0.35, -0.3, 0.3, y0, top, STONE);
      block(q, L - 0.35, L + 0.2, -0.3, 0.3, y0, top, STONE);
      face(q, -0.2, L + 0.2, top - 0.5, top + 0.1, 0.45, STONE);
      face(q, -0.2, L + 0.2, top - 0.1, top + 0.45, 0.35, IRON);
      face(q, -0.2, L + 0.2, top + 0.45, top + 0.6, 0.4, STONE);
    });
  }
  const double ov = 0.35;
  P e[4];
  for (int i = 0; i < 4; i++) { const P& p = pts[i]; e[i] = {p[0] + (p[0] - c[0]) * (ov / h), p[1] + (p[1] - c[1]) * (ov / h)}; }
  const V3 ap = {c[0], apex, c[1]};
  const V3 from = {c[0], 0, c[1]};
  for (int i = 0; i < 4; i++) {
    const P a = e[i], b = e[(i + 1) % 4];
    const V3 A = {a[0], top + 0.4, a[1]}, B = {b[0], top + 0.4, b[1]};
    const V3 A2 = midv(A, ap, 0.62), B2 = midv(B, ap, 0.62);
    sheetAway(out, {{A, B, B2, A2}}, SLATE, from);
    sheetAway(out, {{A2, B2, ap, ap}}, SLATE_HI, from);
    const V3 m = midv(A, B, 0.5), m2 = midv(m, ap, 0.18);
    sheetAway(out, {{V3{m[0] - (B[0] - A[0]) * 0.08, m[1] + 0.2, m[2] - (B[2] - A[2]) * 0.08}, V3{m[0] + (B[0] - A[0]) * 0.08, m[1] + 0.2, m[2] + (B[2] - A[2]) * 0.08}, V3{m2[0] + (B[0] - A[0]) * 0.05, m2[1] + 0.3, m2[2] + (B[2] - A[2]) * 0.05}, V3{m2[0] - (B[0] - A[0]) * 0.05, m2[1] + 0.3, m2[2] - (B[2] - A[2]) * 0.05}}}, shade(STONE, 0.9), from);
  }
  beam(out, {c[0], apex - 0.5, c[1]}, {c[0], apex + 2.8, c[1]}, 0.07, IRON);
  block(out, c[0] - 0.2, c[0] + 0.2, c[1] - 0.2, c[1] + 0.2, apex - 0.6, apex - 0.2, IRON);
}
}  // namespace gail_ts

// hotel-gaillard.ts:263
inline void hotelGaillard(MeshBuilder& out, const Fit&) {
  using namespace gail_ts;
  const double TURN = jsAtan2(CORNERS[1][1] - CORNERS[0][1], CORNERS[1][0] - CORNERS[0][0]);
  const size_t first = out.positions.size() / 3;
  const std::vector<P> outer(CORNERS.begin(), CORNERS.end());
  const std::vector<P> ridge = inset(outer, WING / 2);
  const std::vector<P> court = inset(outer, WING);
  for (int i = 0; i < 4; i++) {
    const P A = outer[i], B = outer[(i + 1) % 4];
    louvre_palace_ts::along(out, A, B, [&](MeshBuilder& q, double L) { front(q, L, i == 2 ? 17 : 100 + i * 50, false); });
  }
  for (int i = 0; i < 4; i++) {
    const P A = court[(i + 1) % 4], B = court[i];
    louvre_palace_ts::along(out, A, B, [&](MeshBuilder& q, double L) { front(q, L, 400 + i * 50, true); });
  }
  roofRing(out, outer, ridge, court);
  sheet(out, {{V3{court[0][0], COURT_ROOF, court[0][1]}, V3{court[1][0], COURT_ROOF, court[1][1]}, V3{court[2][0], COURT_ROOF, court[2][1]}, V3{court[3][0], COURT_ROOF, court[3][1]}}}, SKY_GLASS);
  for (const Tw& t : TOWERS) tower(out, t.c, t.side, t.top, t.apex, TURN, jsRound(t.c[0] * 7 + t.c[1]));
  for (int i = 0; i < 4; i++) {
    const P a = ridge[i], b = ridge[(i + 1) % 4];
    for (double t : {0.25, 0.7}) {
      const double x = a[0] + (b[0] - a[0]) * t, z = a[1] + (b[1] - a[1]) * t;
      block(out, x - 0.7, x + 0.7, z - 0.5, z + 0.5, RIDGE - 1, RIDGE + 3.0, BRICK);
      block(out, x - 0.8, x + 0.8, z - 0.6, z + 0.6, RIDGE + 3.0, RIDGE + 3.3, STONE);
    }
  }
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
