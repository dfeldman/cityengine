// lmT2: sf/civic/market-deco.ts (furnitureMart, dolbyBuilding, missionSubstation). Line-by-line; `// market-deco.ts:N` tags.
// The sign() call (DOLBY) is the signs side channel: a documented no-op.
#pragma once
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include "sf_lmt2_common.hpp"
#include "js_atrig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt2 {
namespace market_deco_ts {

inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};  // market-deco.ts:11
constexpr double EMIT_ = 0.5;
inline double T_terracotta() { return surfaceTag("terracotta"); }
inline double T_granite() { return surfaceTag("granite"); }
inline double T_metal() { return surfaceTag("metal"); }
inline double T_glass() { return surfaceTag("glass"); }
inline double T_concrete() { return surfaceTag("concrete"); }

struct Edge { P2 a, b; double tx, tz, nx, nz, L, heading; };  // :22
inline Edge edgeOf(const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return Edge{a, b, tx, tz, tz, -tx, L, jsAtan2(tz, -tx)};
}
inline std::vector<Edge> edges(const Ring& ring) {
  std::vector<Edge> r;
  for (size_t i = 0; i < ring.size(); i++) r.push_back(edgeOf(ring[i], ring[(i + 1) % ring.size()]));
  return r;
}
inline P2 at(const Edge& e, double u, double o) { return {e.a.x + e.tx * u + e.nx * o, e.a.z + e.tz * u + e.nz * o}; }
inline Edge sub(const Edge& e, double u0, double u1, double o = 0) { return edgeOf(at(e, u0, o), at(e, u1, o)); }

inline void quadOn(MeshBuilder& out, const Edge& e, double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag = 0) {
  const P2 A = at(e, u0, o);
  const P2 B = at(e, u1, o);
  out.quad({{{A.x, y0, A.z}, {B.x, y0, B.z}, {B.x, y1, B.z}, {A.x, y1, A.z}}}, {e.nx, 0, e.nz}, UV, c, tag);
}

struct SlabO { bool back = false, bottom = false, top = true, ends = true; };
// market-deco.ts:~45
inline void slab(MeshBuilder& out, const Edge& e, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = 0, const SlabO& o = {}) {
  auto P = [&](double u, double oo, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * oo, y, e.a.z + e.tz * u + e.nz * oo}; };
  out.quad({{P(u0, o1, y0), P(u1, o1, y0), P(u1, o1, y1), P(u0, o1, y1)}}, {e.nx, 0, e.nz}, UV, c, tag);
  if (o.back) out.quad({{P(u1, o0, y0), P(u0, o0, y0), P(u0, o0, y1), P(u1, o0, y1)}}, {-e.nx, 0, -e.nz}, UV, c, tag);
  if (o.ends) {
    out.quad({{P(u0, o0, y0), P(u0, o1, y0), P(u0, o1, y1), P(u0, o0, y1)}}, {-e.tx, 0, -e.tz}, UV, c, tag);
    out.quad({{P(u1, o1, y0), P(u1, o0, y0), P(u1, o0, y1), P(u1, o1, y1)}}, {e.tx, 0, e.tz}, UV, c, tag);
  }
  if (o.top) out.quad({{P(u0, o0, y1), P(u0, o1, y1), P(u1, o1, y1), P(u1, o0, y1)}}, {0, 1, 0}, UV, c, tag);
  if (o.bottom) out.quad({{P(u0, o1, y0), P(u0, o0, y0), P(u1, o0, y0), P(u1, o1, y0)}}, {0, -1, 0}, UV, c, tag);
}
inline SlabO so_(bool back, bool bottom, bool top, bool ends) { SlabO o; o.back = back; o.bottom = bottom; o.top = top; o.ends = ends; return o; }

inline double ringArea(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i]; const P2 q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  return a / 2;
}
// market-deco.ts:~75
inline int frontEdge(const Ring& ring) {
  int best = 0;
  double score = -INFINITY;
  const auto es = edges(ring);
  for (size_t i = 0; i < es.size(); i++) {
    const double s = es[i].L - es[i].nz * 0.5;
    if (s > score) { score = s; best = (int)i; }
  }
  return best;
}
// market-deco.ts:~85
inline Ring clipHalf(const Ring& poly, const std::function<double(const P2&)>& keep) {
  Ring res;
  for (size_t i = 0; i < poly.size(); i++) {
    const P2 p = poly[i];
    const P2 q = poly[(i + 1) % poly.size()];
    const double sp = keep(p);
    const double sq = keep(q);
    if (sp >= 0) res.push_back(p);
    if ((sp >= 0) != (sq >= 0)) {
      const double t = sp / (sp - sq);
      res.push_back({p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t});
    }
  }
  return res;
}

inline const Rgb BUFF = {0.88, 0.75, 0.62}, BUFF_SHADE = {0.82, 0.69, 0.57}, FRIEZE = {0.78, 0.65, 0.53}, ORNAMENT = {0.93, 0.82, 0.7};
inline const Rgb SPANDREL = {0.5, 0.36, 0.29}, MART_GLASS = {0.24, 0.26, 0.26}, SHOP = {0.12, 0.13, 0.14}, BRONZE = {0.26, 0.22, 0.17};
inline const Rgb PLINTH = {0.22, 0.2, 0.2}, PENTHOUSE = {0.36, 0.44, 0.46}, MART_ROOF = {0.5, 0.48, 0.46};
constexpr double R = 0.42;
constexpr double M_plinth = 0.9, M_base = 9.0, M_frieze0 = 9.1, M_frieze1 = 10.7, M_course = 11.0, M_shaft = 11.2;  // market-deco.ts:~115

struct MartO { bool single = false, cornerA = false, cornerB = false; double pitch = 5.1; };
// market-deco.ts:~120
inline void martWall(MeshBuilder& out, const Edge& e, double u0, double u1, double H, double fh, double floors, const MartO& o = {}) {
  const double span = u1 - u0;
  if (span < 1) return;
  const double tc = T_terracotta();
  const double top = H - 0.9;
  const double hs = M_shaft + floors * fh;
  const double n = o.single ? 1 : jsMax(1, jsRound(span / o.pitch));
  const double pitch = span / n;
  quadOn(out, e, u0, u1, M_plinth, top, -R, BUFF_SHADE, tc);
  for (int k = 0; k <= n; k++) {
    const double u = u0 + k * pitch;
    const bool end = k == 0 || k == n;
    const double w = end ? ((k == 0 ? o.cornerA : o.cornerB) ? 1.9 : 0.8) : 1.6;
    const double a = k == 0 ? u : u - (end ? w : w / 2);
    const double b = k == n ? u : u + (end ? w : w / 2);
    slab(out, e, a, b, -R, 0, M_plinth, top, BUFF, tc, so_(false, false, false, true));
  }
  for (int i = 0; i < n; i++) {
    const double b0 = u0 + i * pitch + (i == 0 ? (o.cornerA ? 1.9 : 0.8) : 0.8);
    const double b1 = u0 + (i + 1) * pitch - (i == n - 1 ? (o.cornerB ? 1.9 : 0.8) : 0.8);
    if (b1 - b0 < 0.8) continue;
    quadOn(out, e, b0, b1, M_plinth, M_base - 0.2, -R + 0.03, SHOP, T_glass());
    quadOn(out, e, b0, b1, 4.7, 5.15, -R + 0.07, BRONZE, T_metal());
    quadOn(out, e, b0, b1, M_frieze0, M_frieze1, -0.16, FRIEZE, tc);
    const double c = (b0 + b1) / 2;
    const double w4 = (b1 - b0) / 4;
    quadOn(out, e, c - 0.35, c + 0.35, M_frieze0 + 0.2, M_frieze1 - 0.2, -0.12, ORNAMENT, tc);
    for (const double s : {-1.0, 1.0}) {
      quadOn(out, e, c + s * w4 * 1.35 - 0.4, c + s * w4 * 1.35 + 0.4, M_frieze0 + 0.45, M_frieze1 - 0.45, -0.12, ORNAMENT, tc);
      quadOn(out, e, c + s * w4 * 0.6 - 0.1, c + s * w4 * 0.6 + 0.1, M_frieze0 + 0.3, M_frieze1 - 0.3, -0.12, BUFF_SHADE, tc);
    }
    const double m = 0.36;
    const double g0 = b0 + 0.3;
    const double g1 = b1 - 0.3;
    if (o.single) {
      quadOn(out, e, g0, g1, M_shaft, hs, -R + 0.03, MART_GLASS, T_glass());
    } else {
      const double mid = (g0 + g1) / 2;
      quadOn(out, e, g0, mid - m / 2, M_shaft, hs, -R + 0.03, MART_GLASS, T_glass());
      quadOn(out, e, mid + m / 2, g1, M_shaft, hs, -R + 0.03, MART_GLASS, T_glass());
      slab(out, e, mid - m / 2, mid + m / 2, -R, -R + 0.24, M_shaft, hs, BUFF, tc, so_(false, false, false, true));
    }
    for (int f = 1; f < floors; f++) {
      const double y = M_shaft + f * fh;
      quadOn(out, e, g0, g1, y - 1.25, y, -R + 0.09, SPANDREL, tc);
    }
    for (int f = 0; f < floors; f++) {
      const double y = M_shaft + f * fh + (fh - 1.25) * 0.68;
      quadOn(out, e, g0, g1, y, y + 0.09, -R + 0.07, Rgb{0.5, 0.48, 0.44}, T_metal());
    }
    quadOn(out, e, b0, b1, hs + 0.15, top - 0.1, -0.16, FRIEZE, tc);
    for (const double s : {-1.0, 1.0}) quadOn(out, e, c + s * w4 - 0.4, c + s * w4 + 0.4, hs + 0.45, top - 0.4, -0.12, ORNAMENT, tc);
  }
  slab(out, e, u0, u1, -R, 0.06, 0, M_plinth, PLINTH, T_granite(), so_(false, false, true, false));
  slab(out, e, u0, u1, -R, 0.12, M_frieze1, M_course, BUFF, tc, so_(false, true, true, false));
  slab(out, e, u0, u1, -R - 0.3, 0.14, top, H, BUFF, tc, so_(false, false, true, false));
}

// market-deco.ts:~205
inline void martTower(MeshBuilder& out, const Edge& F, double mid, double TW, double H, double fh) {
  const double tc = T_terracotta();
  const double fwd = 0.7;
  const double Ht = H + 7;
  const Edge E = sub(F, mid - TW, mid + TW, fwd);
  const double W = 2 * TW;
  const double BP = 2.7;
  const double floors = std::floor((Ht - 3.4 - M_shaft) / fh);
  const double hs = M_shaft + floors * fh;
  slab(out, E, 0, W, -15, -R, 0, Ht - 0.9, BUFF_SHADE, tc, so_(true, false, true, true));
  quadOn(out, E, 0, W, M_plinth, Ht - 0.9, -R, BUFF_SHADE, tc);
  { Ring rr = {at(E, 0, -15), at(E, W, -15), at(E, W, -R), at(E, 0, -R)};
    std::reverse(rr.begin(), rr.end());
    capPolygon(out, rr, Ht - 0.95, MART_ROOF, 0); }
  for (const double a : {0.0, W - BP}) {
    const double inner[2] = {a == 0 ? BP * 0.35 : W - BP, a == 0 ? BP : W - BP * 0.35};
    const double outer[2] = {a == 0 ? 0 : W - BP * 0.35, a == 0 ? BP * 0.35 : W};
    slab(out, E, outer[0], outer[1], -R, 0, M_plinth, Ht + 0.5, BUFF, tc);
    slab(out, E, inner[0], inner[1], -R, 0, M_plinth, Ht + 1.4, BUFF, tc);
  }
  const double x0 = BP + 0.2;
  const double np = 0.8;
  const double ww = (W - 2 * BP - 0.4 - 2 * np) / 3;
  for (int k = 0; k < 3; k++) {
    const double a = x0 + k * (ww + np);
    quadOn(out, E, a, a + ww, M_shaft, hs, -R + 0.03, MART_GLASS, T_glass());
    for (int f = 1; f < floors; f++) {
      const double y = M_shaft + f * fh;
      quadOn(out, E, a, a + ww, y - 1.05, y, -R + 0.09, SPANDREL, tc);
    }
    slab(out, E, a + ww / 2 - 0.1, a + ww / 2 + 0.1, -R, -R + 0.15, M_shaft, hs, BUFF, tc, so_(false, false, false, true));
    if (k < 2) slab(out, E, a + ww, a + ww + np, -R, -0.05, M_plinth, hs + 0.2, BUFF, tc, so_(false, false, false, true));
    quadOn(out, E, a + 0.25, a + ww - 0.25, M_plinth, 7.4, -R + 0.03, SHOP, T_glass());
    quadOn(out, E, a + 0.05, a + ww - 0.05, 7.4, M_base, -R + 0.05, BRONZE, T_metal());
  }
  slab(out, E, BP, x0, -R, -0.05, M_plinth, Ht - 0.9, BUFF, tc, so_(false, false, false, true));
  slab(out, E, W - BP - 0.2, W - BP, -R, -0.05, M_plinth, Ht - 0.9, BUFF, tc, so_(false, false, false, true));
  quadOn(out, E, BP, W - BP, M_frieze0, M_frieze1, -0.12, FRIEZE, tc);
  quadOn(out, E, BP, W - BP, hs + 0.2, Ht - 0.9, -0.12, FRIEZE, tc);
  for (int k = 0; k < 5; k++) {
    const double c = BP + ((W - 2 * BP) * (k + 0.5)) / 5;
    quadOn(out, E, c - 0.55, c + 0.55, hs + 0.6, Ht - 1.4, -0.08, ORNAMENT, tc);
    quadOn(out, E, c - 0.5, c + 0.5, M_frieze0 + 0.3, M_frieze1 - 0.3, -0.08, ORNAMENT, tc);
  }
  slab(out, E, BP, W - BP, -R, 0.1, M_frieze1, M_course, BUFF, tc, so_(false, true, true, false));
  slab(out, E, BP - 0.1, W - BP + 0.1, -R - 0.3, 0.12, Ht - 0.9, Ht, BUFF, tc);
  const double us[2] = {0, W};
  const double ss[2] = {-1, 1};
  for (int q = 0; q < 2; q++) {
    const double u = us[q], s = ss[q];
    const Edge side = edgeOf(at(E, u, s < 0 ? -15 : 0), at(E, u, s < 0 ? 0 : -15));
    quadOn(out, side, 5, 8, H + 0.2, Ht - 1.6, 0.03, MART_GLASS, T_glass());
    slab(out, side, 0, 15, -0.3, 0.12, Ht - 0.9, Ht, BUFF, tc, so_(false, false, true, false));
  }
  const double pab[2][2] = {{-8.5, -0.2}, {W + 0.2, W + 8.5}};
  for (const auto& ab : pab) {
    const Edge P = sub(E, ab[0], ab[1], -fwd - 1.6);
    slab(out, P, 0, P.L, -10, 0, H - 0.05, H + 3.4, PENTHOUSE, T_glass(), so_(true, false, true, true));
    slab(out, P, -0.15, P.L + 0.15, -10.15, 0.15, H + 3.4, H + 3.75, Rgb{0.6, 0.6, 0.58}, T_metal(), so_(true, true, true, true));
    const double n = jsRound(P.L / 1.6);
    for (int k = 1; k < n; k++) quadOn(out, P, (P.L * k) / n - 0.06, (P.L * k) / n + 0.06, H, H + 3.4, 0.03, Rgb{0.3, 0.32, 0.33}, T_metal());
  }
}

// market-deco.ts:~185 furnitureMart
inline void furnitureMart(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = (fit.height >= 34 && fit.height <= 46) ? fit.height : 41;
  const double floors = 9;
  const double fh = (H - 2.9 - M_shaft) / floors;
  const auto es = edges(ring);
  const int fi = frontEdge(ring);
  const Edge F = es[fi];
  capPolygon(out, offsetRing(ring, -0.5), H - 0.05, MART_ROOF, 0);
  const double mid = F.L / 2;
  const double TW = 8;
  const double SIDE = 3.9;
  for (size_t i = 0; i < es.size(); i++) {
    const Edge e = es[i];
    if (e.L < 1.2) continue;
    const Edge prev = es[(i + es.size() - 1) % es.size()];
    const Edge next = es[(i + 1) % es.size()];
    auto convex = [](const Edge& p, const Edge& q) { return p.tx * q.tz - p.tz * q.tx > 0.3; };
    const bool cornerA = convex(prev, e);
    const bool cornerB = convex(e, next);
    if ((int)i == fi && F.L > 60) {
      { MartO o; o.cornerA = cornerA; martWall(out, e, 0, mid - TW - SIDE, H, fh, floors, o); }
      { MartO o; o.single = true; martWall(out, e, mid - TW - SIDE, mid - TW, H, fh, floors, o); }
      { MartO o; o.single = true; martWall(out, e, mid + TW, mid + TW + SIDE, H, fh, floors, o); }
      { MartO o; o.cornerB = cornerB; martWall(out, e, mid + TW + SIDE, e.L, H, fh, floors, o); }
    } else {
      MartO o; o.cornerA = cornerA; o.cornerB = cornerB;
      martWall(out, e, 0, e.L, H, fh, floors, o);
    }
  }
  if (F.L > 60) martTower(out, F, mid, TW, H, fh);
}

inline const Rgb TAUPE = {0.73, 0.69, 0.7}, TAUPE_LIGHT = {0.8, 0.76, 0.76}, RIBBON = {0.19, 0.2, 0.24}, LOBBY = {0.15, 0.17, 0.19}, DOLBY_ROOF = {0.5, 0.48, 0.48};

// market-deco.ts:~255
inline void dolbyWall(MeshBuilder& out, const Edge& e, double y0, double y1, double base, double fh) {
  const double tc = T_concrete();
  if (y1 - y0 < 0.5 || e.L < 1) return;
  quadOn(out, e, 0, e.L, y0, y1, 0, TAUPE, tc);
  if (y0 < base) {
    quadOn(out, e, 0, e.L, y0, base - 0.6, 0.02, LOBBY, T_glass());
    const double n = jsMax(1, jsRound(e.L / 7.5));
    for (int k = 0; k <= n; k++) {
      const double u = (e.L * k) / n;
      slab(out, e, jsMax(0, u - 0.6), jsMin(e.L, u + 0.6), 0, 0.5, y0, base, TAUPE, tc, so_(false, false, false, true));
    }
    slab(out, e, 0, e.L, 0, 0.5, base - 0.6, base, TAUPE_LIGHT, tc, so_(false, true, true, false));
  }
  const double seg = jsMax(1, jsRound(e.L / 9));
  const double sl = e.L / seg;
  for (double y = base; y + fh <= y1 - 1.2 + 0.01; y += fh) {
    if (y + 1.0 < y0) continue;
    for (int s = 0; s < seg; s++) {
      const double a = s * sl + (s == 0 ? 1.1 : 0.45);
      const double b = (s + 1) * sl - (s == seg - 1 ? 1.1 : 0.45);
      if (b - a > 0.8) quadOn(out, e, a, b, y + 1.0, y + 2.75, 0.03, RIBBON, T_glass());
    }
  }
  slab(out, e, 0, e.L, -0.2, 0.12, y1 - 0.5, y1, TAUPE_LIGHT, tc, so_(false, false, true, false));
}

struct Strip { Ring poly; double u0, u1, d, h; };
// market-deco.ts:~280 dolbyBuilding
inline void dolbyBuilding(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = (fit.height >= 72 && fit.height <= 92) ? fit.height : 80;
  const double base = 8.5;
  const double fh = 4.1;
  const int fi = frontEdge(ring);
  const Edge F = edges(ring)[fi];
  auto U = [&](const P2& p) -> double { return (p.x - F.a.x) * F.tx + (p.z - F.a.z) * F.tz; };
  auto O = [&](const P2& p) -> double { return (p.x - F.a.x) * F.nx + (p.z - F.a.z) * F.nz; };
  std::vector<double> us;
  for (const P2& p : ring) us.push_back(U(p));
  std::stable_sort(us.begin(), us.end(), [](double a, double b) { return a < b; });
  std::vector<double> cuts;
  for (const double u : us) if (cuts.empty() || u - cuts.back() > 1.5) cuts.push_back(u);
  cuts.back() = us.back();
  std::vector<Strip> strips;
  for (size_t i = 0; i + 1 < cuts.size(); i++) {
    const double u0 = cuts[i];
    const double u1 = cuts[i + 1];
    Ring poly = clipHalf(ring, [&](const P2& p) { return U(p) - u0 + 1e-6; });
    poly = clipHalf(poly, [&](const P2& p) { return u1 - U(p) + 1e-6; });
    if (poly.size() < 3 || std::fabs(ringArea(poly)) < 4) continue;
    const double um = (u0 + u1) / 2;
    const Ring core = clipHalf(clipHalf(poly, [&](const P2& p) { return U(p) - um + 0.05; }), [&](const P2& p) { return um + 0.05 - U(p); });
    const Ring& src = core.empty() ? poly : core;
    double d = -INFINITY;
    for (const P2& p : src) d = jsMax(d, -O(p));
    strips.push_back(Strip{poly, u0, u1, d, H});
  }
  double dMax = -INFINITY, dMin = INFINITY;
  for (const Strip& s : strips) { dMax = jsMax(dMax, s.d); dMin = jsMin(dMin, s.d); }
  for (Strip& s : strips) {
    const double f = dMax - dMin > 4 ? (s.d - dMin) / (dMax - dMin) : 1;
    s.h = f >= 0.98 ? H : jsMin(H - fh, base + jsRound(4 + f * 12) * fh + 1.2);
  }
  auto nearF = [](double a, double b) { return std::fabs(a - b) < 0.3; };
  for (int k = 0; k < (int)strips.size(); k++) {
    const Strip& s = strips[k];
    capPolygon(out, s.poly, s.h - 0.02, DOLBY_ROOF, 0);
    for (const Edge& e : edges(s.poly)) {
      if (e.L < 0.5) continue;
      const double ua = U(e.a);
      const double ub = U(e.b);
      const Strip* nb = nullptr;
      if (nearF(ua, ub)) {
        if (nearF(ua, s.u0)) nb = (k - 1 >= 0) ? &strips[k - 1] : nullptr;
        else if (nearF(ua, s.u1)) nb = (k + 1 < (int)strips.size()) ? &strips[k + 1] : nullptr;
      }
      if (!nb) { dolbyWall(out, e, 0, s.h, base, fh); continue; }
      if (nb->h >= s.h - 0.5) continue;
      const double oa = -O(e.a);
      const double ob = -O(e.b);
      const double split = std::fabs(ob - oa) > 0.01 ? (nb->d - oa) / (ob - oa) : -1;
      if (split <= 0.02 || split >= 0.98) {
        dolbyWall(out, e, (oa + ob) / 2 < nb->d ? nb->h : 0, s.h, base, fh);
        continue;
      }
      const P2 m = {e.a.x + (e.b.x - e.a.x) * split, e.a.z + (e.b.z - e.a.z) * split};
      const Edge c0 = oa < ob ? edgeOf(e.a, m) : edgeOf(m, e.b);
      const Edge c1 = oa < ob ? edgeOf(m, e.b) : edgeOf(e.a, m);
      dolbyWall(out, c0, nb->h, s.h, base, fh);
      dolbyWall(out, c1, 0, s.h, base, fh);
    }
  }
  const Strip* top = &strips[0];
  for (const Strip& b : strips) if (b.h > top->h) top = &b;
  double cx = 0, cz = 0;
  for (const P2& p : top->poly) cx = cx + p.x;
  for (const P2& p : top->poly) cz = cz + p.z;
  cx /= top->poly.size();
  cz /= top->poly.size();
  const Edge pe = sub(F, 0, 1);
  const P2 c0 = {cx - F.a.x, cz - F.a.z};
  const double cu = c0.x * F.tx + c0.z * F.tz;
  const double co = c0.x * F.nx + c0.z * F.nz;
  slab(out, pe, cu - 9, cu + 9, co - 7, co + 7, top->h - 0.05, top->h + 4, TAUPE, T_concrete(), so_(true, false, true, true));
  const auto es = edges(ring);
  const Edge side = es[(fi + 1) % es.size()];
  const Rgb white = {0.94, 0.94, 0.93};
  const double ub = 1.6;
  slab(out, side, ub - 0.3, ub + 0.3, 0.1, 2.0, 7.5, 27, white, T_metal(), so_(true, true, true, true));
  for (const double sd : {-1.0, 1.0}) {  // market-deco.ts:429
    const P2 p = at(side, ub + sd * 0.32, 1.05);
    SignSpec ss; ss.type = "flat"; ss.text = "DOLBY"; ss.h = 1.25; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.18, 0.18, 0.2}; ss.vertical = true; ss.lit = "front";
    sign(out, ss, signPoint(p.x, 17.2, p.z, jsAtan2(side.tx * sd, side.tz * sd)));
  }
}

inline const Rgb SUB_GRANITE = {0.33, 0.37, 0.35}, SUB_PILASTER = {0.37, 0.41, 0.39}, SUB_PANEL = {0.58, 0.59, 0.56}, SUB_BASE = {0.17, 0.18, 0.19};
inline const Rgb SUB_DARK = {0.09, 0.09, 0.09}, SUB_SLAT = {0.6, 0.59, 0.55}, SUB_RELIEF = {0.44, 0.48, 0.45}, SCREEN = {0.2, 0.21, 0.22}, SUB_ROOF = {0.38, 0.4, 0.39};

// market-deco.ts:~365
inline void relief(MeshBuilder& out, const Edge& e, double u, double y, double w, double h) {
  const double g = T_granite();
  quadOn(out, e, u - w / 2, u + w / 2, y - h / 2, y + h / 2, 0.03, Rgb{0.36, 0.4, 0.37}, g);
  const double parts[6][5] = {
    {-0.18, 0.1, 0.16, 0.34, 0.35}, {0.12, 0.18, 0.2, 0.22, 0.45}, {0.05, -0.2, 0.3, 0.12, 0.3},
    {-0.28, -0.3, 0.12, 0.14, 0.25}, {0.3, -0.05, 0.1, 0.3, 0.3}, {-0.02, 0.38, 0.12, 0.08, 0.25},
  };
  for (const auto& p : parts) {
    const double du = p[0], dy = p[1], hw = p[2], hh = p[3], d = p[4];
    const double c = u + du * w;
    slab(out, e, c - hw * w, c + hw * w, 0, d, y + (dy - hh) * h, y + (dy + hh) * h, SUB_RELIEF, g, so_(false, true, true, true));
  }
}

// market-deco.ts:~380 missionSubstation
inline void missionSubstation(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = (fit.height >= 26 && fit.height <= 42) ? fit.height : 34;
  const double g = T_granite();
  const auto es = edges(ring);
  const int fi = frontEdge(ring);
  const Edge F = es[fi];
  const int i8 = (fi + 1) % es.size();
  const Edge E8 = es[i8];
  const double PIL = 0.55;
  const double BASE = 2.6;
  const double COPE = H - 2.4;
  for (const Edge& e : es) quadOn(out, e, 0, e.L, 0, H, 0, SUB_GRANITE, g);
  capPolygon(out, offsetRing(ring, -0.3), H - 0.1, SUB_ROOF, 0);
  for (size_t i = 0; i < es.size(); i++) {
    const Edge& e = es[i];
    slab(out, e, 0, e.L, -0.3, 0.2, H - 0.7, H, SUB_PILASTER, g, so_(false, false, true, false));
    slab(out, e, 0, e.L, -0.1, 0.12, 0, (int)i == fi ? BASE : 1.2, SUB_BASE, g, so_(false, false, true, false));
  }

  const double CM = jsMin(9.5, F.L * 0.14);
  const double span0 = CM;
  const double span1 = F.L - CM;
  const double n = jsMax(3, jsRound((span1 - span0) / 5.1));
  const double pitch = (span1 - span0) / n;
  for (int k = 0; k < n; k++) {
    const double a = span0 + k * pitch + PIL * 0 + 0.95;
    const double b = span0 + (k + 1) * pitch - 0.95;
    quadOn(out, F, a, b, BASE, COPE, 0.02, SUB_PANEL, g);
  }
  for (int k = 0; k <= n; k++) {
    const double u = span0 + k * pitch;
    slab(out, F, u - 0.95, u + 0.95, 0, PIL, BASE, COPE + 0.6, SUB_PILASTER, g);
  }
  slab(out, F, span0, span1, 0, 0.22, COPE, H - 0.7, SUB_PILASTER, g, so_(false, true, true, false));
  const double wings[2][3] = {{0, span0, 1.4}, {span1, F.L, 3.2}};
  for (const auto& w : wings) {
    const double u0 = w[0], u1 = w[1], up = w[2];
    slab(out, F, u0, u1, -9, 0.3, BASE, H + up, SUB_GRANITE, g, so_(true, false, true, true));
    slab(out, F, u0 - 0.1, u1 + 0.1, -9.1, 0.42, H + up - 0.5, H + up, SUB_PILASTER, g, so_(true, true, true, true));
    slab(out, F, u0, u1, -0.1, 0.42, 0, BASE, SUB_BASE, g, so_(false, false, true, false));
  }
  quadOn(out, F, span1 + span0 * 0.2, span1 + span0 * 0.8, 9.5, 11.4, 0.33, Rgb{0.48, 0.5, 0.47}, g);
  for (int k = 0; k < 3; k++) quadOn(out, F, span1 + span0 * 0.28, span1 + span0 * 0.72, 10.0 + k * 0.45, 10.2 + k * 0.45, 0.35, Rgb{0.3, 0.32, 0.3}, g);
  const double so = PIL + 0.35;
  slab(out, F, span0, span1, so - 0.05, so + 0.05, BASE - 0.1, BASE + 0.05, SCREEN, T_metal(), so_(false, false, true, false));
  const double pn = jsRound((span1 - span0) / 0.42);
  for (int k = 0; k <= pn; k++) {
    const double u = span0 + ((span1 - span0) * k) / pn;
    const double ph = std::fmod((u - span0) / pitch, 1.0);
    const double top = BASE + 1.6 + jsSin(ph * M_PI) * 1.1;
    const P2 A = at(F, u - 0.07, so);
    const P2 B = at(F, u + 0.07, so);
    const P2 tip = at(F, u, so + 0.45);
    out.quad({{{A.x, BASE, A.z}, {B.x, BASE, B.z}, {B.x, top, B.z}, {A.x, top, A.z}}}, {F.nx, 0, F.nz}, UV, SCREEN, T_metal());
    out.quad({{{A.x, top, A.z}, {B.x, top, B.z}, {tip.x, top + 0.7, tip.z}, {tip.x, top + 0.7, tip.z}}}, {F.nx, 0.5, F.nz}, UV, SCREEN, T_metal());
  }

  const double L8 = E8.L;
  const double l0 = L8 * 0.45;
  const double l1 = L8 * 0.72;
  quadOn(out, E8, l0, l1, 1.2, H - 1.2, 0.02, SUB_DARK, g);
  for (const double s : {-1.0, 1.0}) slab(out, E8, s < 0 ? l0 - 0.3 : l1, s < 0 ? l0 : l1 + 0.3, 0, 0.3, 1.2, H - 0.7, SUB_GRANITE, g, so_(false, false, false, true));
  for (double y = 2.0; y < H - 1.6; y += 1.0) slab(out, E8, l0, l1, 0.02, 0.2, y, y + 0.5, SUB_SLAT, g, so_(false, true, true, false));
  relief(out, E8, l0 * 0.45, H * 0.6, jsMin(8, l0 * 0.5), 10);
  relief(out, E8, (l1 + L8) / 2, H * 0.55, jsMin(6, (L8 - l1) * 0.6), 8);
  const double du = l0 - 3.2;
  quadOn(out, E8, du - 1.1, du + 1.1, 0, 3.6, 0.13, SUB_DARK, g);
  for (int i = 0; i < 6; i++) {
    const double a0 = M_PI - ((double)i / 6) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / 6) * M_PI;
    auto p = [&](double a) -> V3 { const P2 q = at(E8, du + jsCos(a) * 1.1, 0.13); return {q.x, 3.6 + jsSin(a) * 1.1, q.z}; };
    const P2 c = at(E8, du, 0.13);
    out.quad({{{c.x, 3.6, c.z}, p(a0), p(a1), {c.x, 3.6, c.z}}}, {E8.nx, 0, E8.nz}, UV, SUB_DARK, g);
  }

  const int iSW = (fi - 1 + (int)es.size()) % (int)es.size();
  const Edge SW = es[iSW];
  const double nw = jsMax(2, jsRound((SW.L - 10) / 5.1));
  for (int k = 0; k <= nw; k++) {
    const double u = 5 + ((SW.L - 10) * k) / nw;
    if (k < nw) quadOn(out, SW, u + 0.9, u + (SW.L - 10) / nw - 0.9, 1.2, COPE, 0.02, SUB_PANEL, g);
    slab(out, SW, u - 0.9, u + 0.9, 0, 0.4, 1.2, COPE + 0.6, SUB_PILASTER, g);
  }
  for (int i = 0; i < (int)es.size(); i++) {
    if (i == fi || i == i8 || i == iSW || es[i].L < 12) continue;
    const Edge e = es[i];
    const double nb = jsMax(2, jsRound(e.L / 8));
    for (int k = 1; k < nb; k++) slab(out, e, (e.L * k) / nb - 0.7, (e.L * k) / nb + 0.7, 0, 0.3, 1.2, COPE, SUB_PILASTER, g);
  }
  const P2 lp = at(E8, du, 0.3);
  slab(out, edgeOf(lp, at(E8, du + 1, 0.3)), -0.15, 0.15, -0.1, 0.15, 4.9, 5.2, Rgb{1, 0.88, 0.6}, EMIT_, so_(false, true, true, true));
}

}  // namespace market_deco_ts

inline bool buildMarketDeco(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "furnitureMart") { market_deco_ts::furnitureMart(out, fit); return true; }
  if (key == "dolbyBuilding") { market_deco_ts::dolbyBuilding(out, fit); return true; }
  if (key == "missionSubstation") { market_deco_ts::missionSubstation(out, fit); return true; }
  return false;
}
inline bool hasMarketDeco(const std::string& key) { return key == "furnitureMart" || key == "dolbyBuilding" || key == "missionSubstation"; }

}  // namespace lmt2
}  // namespace geo
