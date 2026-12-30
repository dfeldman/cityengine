// landmarks/paris/audit/hotel-kit.ts — plan-frame helpers for the audit's hotels (soubise, matignon, grand-hotel, hotels-2). `// hotel-kit.ts:N`.
// Everything lives in geo::hotel_kit_ts (no collisions with the other hotel kits).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "../roofs.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace hotel_kit_ts {

using P = std::array<double, 2>;   // hotel-kit.ts:12
using Poly = std::vector<P>;
struct HFace { P o, t, n; double len; };   // :14

inline const Rgb STONE = hex("#cdc4ae");   // :18
inline const Rgb STONE_D = hex("#b3aa94");
inline const Rgb STONE_L = hex("#ded7c6");
inline const Rgb SLATE = hex("#474f60");
inline const Rgb SLATE_HI = hex("#586278");
inline const Rgb GLASS = {0.13, 0.16, 0.2};
inline const Rgb IRON = {0.06, 0.06, 0.07};
inline const Rgb CHIMNEY = hex("#cabd9f");
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};   // :15

// :27
inline Ring toPts(const Poly& poly) { Ring r; for (const P& p : poly) r.push_back(P2{p[0], p[1]}); return r; }
// :28
inline double area2(const Poly& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P& a = p[i]; s += a[0] * p[(i + 1) % p.size()][1] - p[(i + 1) % p.size()][0] * a[1]; }
  return s;
}
// :30 counter-clockwise
inline Poly ccw(const Poly& p) { if (area2(p) < 0) return Poly(p.rbegin(), p.rend()); return p; }

// :32
inline void sheet(MeshBuilder& q, const std::array<V3, 4>& p, const Rgb& col) {
  const V3 u = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]};
  const V3 v = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
  V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  n = {n[0] / l, n[1] / l, n[2] / l};
  if (n[1] < 0) n = {-n[0], -n[1], -n[2]};
  q.quad(p, n, UV, col, 0);
}

// :42
inline HFace faceOf(const Poly& poly, int i) {
  const P a = poly[i], b = poly[(i + 1) % poly.size()];
  const double dx = b[0] - a[0], dz = b[1] - a[1];
  double len = jsHypot({dx, dz}); if (len == 0 || std::isnan(len)) len = 1e-6;
  const P t = {dx / len, dz / len};
  return HFace{a, t, P{t[1], -t[0]}, len};
}
// :48
inline V3 at(const HFace& f, double s, double y, double d) { return V3{f.o[0] + f.t[0] * s + f.n[0] * d, y, f.o[1] + f.t[1] * s + f.n[1] * d}; }
inline V3 nrm(const HFace& f) { return V3{f.n[0], 0, f.n[1]}; }   // :49
// :50
inline void rect(MeshBuilder& q, const HFace& f, double s0, double s1, double y0, double y1, double d, const Rgb& col) {
  q.quad({at(f, s0, y0, d), at(f, s1, y0, d), at(f, s1, y1, d), at(f, s0, y1, d)}, nrm(f), UV, col, 0);
}
// :53
inline void tri(MeshBuilder& q, const HFace& f, const P& a, const P& b, const P& c, double d, const Rgb& col) {
  q.quad({at(f, a[0], a[1], d), at(f, b[0], b[1], d), at(f, c[0], c[1], d), at(f, c[0], c[1], d)}, nrm(f), UV, col, 0);
}
// :56
inline void arch(MeshBuilder& q, const HFace& f, double sc, double w, double y0, double spring, double top, double d, const Rgb& col) {
  rect(q, f, sc - w / 2, sc + w / 2, y0, spring, d, col);
  const double r = w / 2, h = top - spring; const int N = 8;
  for (int i = 0; i < N; i++) {
    const double a0 = M_PI * i / N, a1 = M_PI * (i + 1) / N;
    tri(q, f, P{sc, spring}, P{sc - jsCos(a0) * r, spring + jsSin(a0) * h}, P{sc - jsCos(a1) * r, spring + jsSin(a1) * h}, d, col);
  }
}
// :64 a projecting moulding
inline void ledge(MeshBuilder& q, const HFace& f, double s0, double s1, double y0, double y1, double out, const Rgb& col) {
  rect(q, f, s0, s1, y0, y1, out, col);
  sheet(q, {at(f, s0, y1, 0), at(f, s1, y1, 0), at(f, s1, y1, out), at(f, s0, y1, out)}, shade(col, 0.92));
}
// :69 an oriented box on a face
inline void obox(MeshBuilder& q, const HFace& f, double s0, double s1, double y0, double y1, double d0, double d1, const Rgb& col) {
  rect(q, f, s0, s1, y0, y1, d1, col);
  sheet(q, {at(f, s0, y1, d0), at(f, s1, y1, d0), at(f, s1, y1, d1), at(f, s0, y1, d1)}, shade(col, 1.04));
  for (const std::array<double, 2>& ss : {std::array<double, 2>{s0, -1}, std::array<double, 2>{s1, 1}}) {
    const double s = ss[0], sg = ss[1];
    const V3 n = {f.t[0] * sg, 0, f.t[1] * sg};
    q.quad({at(f, s, y0, d0), at(f, s, y0, d1), at(f, s, y1, d1), at(f, s, y1, d0)}, n, UV, shade(col, 0.9), 0);
  }
}
// :78 a pediment on a face
inline void gable(MeshBuilder& q, const HFace& f, double s0, double s1, double y, double h, double d, const Rgb& col) {
  tri(q, f, P{s0, y}, P{s1, y}, P{(s0 + s1) / 2, y + h}, d, col);
  ledge(q, f, s0, s1, y - 0.3, y, d + 0.2, col);
}
// :84 a square window
inline void sqWin(MeshBuilder& q, const HFace& f, double s, double y0, double y1, double w, double d) {
  rect(q, f, s - w / 2 - 0.2, s + w / 2 + 0.2, y0 - 0.12, y1 + 0.22, d + 0.03, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, y0, y1, d + 0.08, GLASS);
  rect(q, f, s - 0.025, s + 0.025, y0, y1, d + 0.1, STONE_L);
  const double ym = y0 + (y1 - y0) * 0.62;
  rect(q, f, s - w / 2, s + w / 2, ym - 0.025, ym + 0.025, d + 0.1, STONE_L);
}
// :91
inline void archWin(MeshBuilder& q, const HFace& f, double s, double y0, double spring, double top, double w, double d) {
  arch(q, f, s, w + 0.5, y0 - 0.05, spring, top + 0.25, d + 0.03, STONE_L);
  arch(q, f, s, w, y0, spring, top, d + 0.08, GLASS);
  rect(q, f, s - 0.025, s + 0.025, y0, spring, d + 0.1, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, spring - 0.03, spring + 0.03, d + 0.1, STONE_L);
}
// :97
inline void cornice(MeshBuilder& q, const HFace& f, double y, double out = 0.5) {
  ledge(q, f, 0, f.len, y - 0.55, y + 0.05, out, STONE_L);
  rect(q, f, 0, f.len, y - 1.05, y - 0.55, 0.05, STONE_D);
}
using Row = std::array<double, 3>;
struct WinOpts { std::optional<double> arched; std::function<bool(double)> skip; std::optional<double> minLen; };
// :107 a face's bays of windows
inline void windowFace(MeshBuilder& q, const HFace& f, double eave, double bay, const std::vector<Row>& rows, const WinOpts& o = {}) {
  if (f.len < (o.minLen ? *o.minLen : 4.5)) return;
  cornice(q, f, eave, 0.4);
  const double nb = std::max(1.0, jsRound(f.len / bay)), b = f.len / nb;
  for (int i = 0; i < nb; i++) {
    const double s = (i + 0.5) * b;
    if (o.skip && o.skip(s)) continue;
    for (size_t r = 0; r < rows.size(); r++) {
      const double y0 = rows[r][0], y1 = rows[r][1], w = rows[r][2];
      if ((double)r < (o.arched ? *o.arched : 0)) archWin(q, f, s, y0, y1 - 1.0, y1, w, 0.04);
      else sqWin(q, f, s, y0, y1, w, 0.04);
    }
  }
}
// :123 three storeys of windows under an eave
inline std::vector<Row> storeyRows(double eave) {
  const double sh = eave / 3;
  return {{0.7, sh + 0.2, 1.3}, {sh + 1.0, 2 * sh - 0.1, 1.3}, {2 * sh + 1.0, eave - 1.5, 1.0}};
}
// :128
inline void hkSkirt(MeshBuilder& q, const Ring& lower, const Ring& upper, double y0, double y1, const Rgb& col) {
  const size_t n = lower.size();
  for (size_t i = 0; i < n; i++) {
    const P2 a = lower[i], b = lower[(i + 1) % n], c = upper[(i + 1) % n], d = upper[i];
    sheet(q, {V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{c.x, y1, c.z}, V3{d.x, y1, d.z}}, col);
  }
}
struct MassOpts { std::optional<double> steep, deck; bool wallsOnly = false; };
// :135 walls to eave, a plinth, and a mansard
inline void mass(MeshBuilder& q, const Poly& poly, double eave, double top, const MassOpts& o = {}) {
  const size_t n = poly.size();
  for (size_t i = 0; i < n; i++) {
    const HFace f = faceOf(poly, (int)i);
    rect(q, f, 0, f.len, 0, eave, 0, STONE);
    rect(q, f, 0, f.len, 0, 0.6, 0.04, STONE_D);
  }
  if (o.wallsOnly) return;
  const Ring ring = toPts(poly);
  const std::optional<Ring> steep = safeInset(ring, o.steep ? *o.steep : 2.4);
  if (!steep) { RoofSpec s; s.shape = "flat"; s.y = eave; s.height = 0; s.colour = SLATE; buildRoof(q, ring, s); return; }
  const double yMid = eave + (top - eave) * 0.78;
  hkSkirt(q, ring, *steep, eave, yMid, SLATE);
  const std::optional<Ring> deck = safeInset(*steep, o.deck ? *o.deck : 1.8);
  if (!deck) { RoofSpec s; s.shape = "flat"; s.y = yMid; s.height = 0; s.colour = SLATE_HI; buildRoof(q, *steep, s); return; }
  hkSkirt(q, *steep, *deck, yMid, top, SLATE_HI);
  RoofSpec s; s.shape = "flat"; s.y = top; s.height = 0; s.colour = SLATE_HI; buildRoof(q, *deck, s);
}
// :153 a building ring with its courts
inline void ringMass(MeshBuilder& q, const Poly& outer, const std::vector<Poly>& holes, double eave, double roofH) {
  std::vector<Poly> all = {outer}; all.insert(all.end(), holes.begin(), holes.end());
  for (const Poly& poly : all) for (size_t i = 0; i < poly.size(); i++) {
    const HFace f = faceOf(poly, (int)i);
    rect(q, f, 0, f.len, 0, eave, 0, STONE);
    rect(q, f, 0, f.len, 0, 0.6, 0.04, STONE_D);
  }
  std::vector<Ring> hs;
  for (const Poly& h : holes) { Poly r(h.rbegin(), h.rend()); hs.push_back(toPts(r)); }
  RoofSpec s; s.shape = "hipped"; s.y = eave; s.height = roofH; s.colour = SLATE;
  buildRoofAroundCourts(q, toPts(outer), hs, s);
}
// :161
inline void chimney(MeshBuilder& q, double x, double z, double y, double h = 2.3) {
  block(q, x - 0.55, x + 0.55, z - 0.45, z + 0.45, y - 0.3, y + h, CHIMNEY);
  block(q, x - 0.7, x + 0.7, z - 0.6, z + 0.6, y + h, y + h + 0.22, STONE_D);
}
// :166 lift a builder's new vertices by dy
inline void lifted(MeshBuilder& out, double dy, const std::function<void()>& draw) {
  const size_t first = out.positions.size() / 3;
  draw();
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += dy;
}
}  // namespace hotel_kit_ts
}  // namespace geo
