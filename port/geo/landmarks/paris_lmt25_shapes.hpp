// lmT25: paris/museums/shapes.ts and paris/venues/shell.ts (the shared shape kits), then bnfTower, zenith, pagode, europeanBusinessSchool, halleCarpentier.
// Line-by-line; `// file.ts:N` tags. Names in geo::lmt25::shapes_ts. signText is a documented no-op (out.signs side channel).
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "paris_palaces_common.hpp"
#include "paris_venues_bowl.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt25 {
namespace shapes_ts {
constexpr double PI = 3.141592653589793;
using bowl_ts::quadN;
using bowl_ts::groundMid;

// ---- shapes.ts
inline double l25_jitter(double i, double k) { const double s = jsSin(i * 127.1 + k * 311.7) * 43758.5453; return s - std::floor(s); }  // :16
inline double l25_area2(const Ring& r) { double a = 0; for (size_t i = 0; i < r.size(); i++) { const P2& q = r[(i + 1) % r.size()]; a = a + r[i].x * q.z - q.x * r[i].z; } return a; }  // :24
inline Ring l25_ccw(const Ring& r) { return l25_area2(r) < 0 ? Ring(r.rbegin(), r.rend()) : r; }  // :27
// :30
inline void l25_slab(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& wall, const Rgb& top, bool cap = true) {
  const Ring r = l25_ccw(ring);
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i];
    const P2 b = r[(i + 1) % r.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const V3 n = {(b.z - a.z) / L, 0, -(b.x - a.x) / L};
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}, n, UVQ, wall, FIXED);
  }
  if (cap) capPolygon(out, r, y1, top, FIXED);
}
inline void l25_slab(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& wall) { l25_slab(out, ring, y0, y1, wall, wall, true); }
// :60
inline Ring l25_rounded(double x0, double x1, double z0, double z1, double r, int n = 3) {
  const double rr = jsMax(0, jsMin(jsMin(r, (x1 - x0) / 2 - 0.01), (z1 - z0) / 2 - 0.01));
  Ring out;
  const double corners[4][3] = {{x1 - rr, z0 + rr, -PI / 2}, {x1 - rr, z1 - rr, 0}, {x0 + rr, z1 - rr, PI / 2}, {x0 + rr, z0 + rr, PI}};
  for (const auto& c : corners) {
    for (int k = 0; k <= n; k++) {
      const double a = c[2] + ((double)k / n) * (PI / 2);
      out.push_back({c[0] + jsCos(a) * rr, c[1] + jsSin(a) * rr});
    }
  }
  return out;
}
inline Ring l25_ellipse(double cx, double cz, double rx, double rz, int n = 20) {  // :74
  Ring out;
  for (int i = 0; i < n; i++) out.push_back({cx + jsCos(((double)i / n) * PI * 2) * rx, cz + jsSin(((double)i / n) * PI * 2) * rz});
  return out;
}
// :85 A curved sheet: `at(u, v)` for u, v in [0, 1], nu x nv quads, each normalled by its own corners.
inline void sheet(MeshBuilder& out, const std::function<V3(double, double)>& at, int nu, int nv, const std::function<Rgb(double, double)>& colour, double back = 0, double tag = FIXED, bool constColour = false, const Rgb& cc = {0, 0, 0}) {
  for (int i = 0; i < nu; i++) {
    for (int j = 0; j < nv; j++) {
      const V3 p00 = at((double)i / nu, (double)j / nv);
      const V3 p10 = at((double)(i + 1) / nu, (double)j / nv);
      const V3 p11 = at((double)(i + 1) / nu, (double)(j + 1) / nv);
      const V3 p01 = at((double)i / nu, (double)(j + 1) / nv);
      const double e1[3] = {p11[0] - p00[0], p11[1] - p00[1], p11[2] - p00[2]};
      const double e2[3] = {p01[0] - p10[0], p01[1] - p10[1], p01[2] - p10[2]};
      const double n[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
      const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
      const Rgb c = constColour ? cc : colour((i + 0.5) / nu, (j + 0.5) / nv);
      const V3 nn = {n[0] / l, n[1] / l, n[2] / l};
      out.quad({p00, p10, p11, p01}, nn, UVQ, c, tag);
      if (back > 0) {
        auto m = [&](const V3& p) -> V3 { return {p[0] - nn[0] * back, p[1] - nn[1] * back, p[2] - nn[2] * back}; };
        out.quad({m(p00), m(p10), m(p11), m(p01)}, {-nn[0], -nn[1], -nn[2]}, UVQ, c, tag);
      }
    }
  }
}
inline void sheetC(MeshBuilder& out, const std::function<V3(double, double)>& at, int nu, int nv, const Rgb& colour, double back = 0, double tag = FIXED) {
  sheet(out, at, nu, nv, nullptr, back, tag, true, colour);
}

// ---- shell.ts
struct Edge { P2 a, b; double L, tx, tz, nx, nz; };  // :9
inline double l25_clamp(double v, double lo, double hi) { return jsMin(jsMax(v, lo), hi); }  // :14
// :17
inline std::vector<Edge> l25_edgesOf(const Ring& ring) {
  std::vector<Edge> r;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    r.push_back({a, b, L, tx, tz, tz, -tx});
  }
  return r;
}
using Paint = std::function<Rgb(int)>;
// :27 the band between two rings of the same count
inline void l25_skirt(MeshBuilder& out, const Ring& a, double ya, const Ring& b, double yb, int want, const Paint& c, double tag = FIXED) {  // want: 0 out, 1 up, 2 down
  for (size_t i = 0; i < a.size(); i++) {
    const size_t j = (i + 1) % a.size();
    const double L = jsHypot({a[j].x - a[i].x, a[j].z - a[i].z});
    if (L < 0.02) continue;
    const V3 n = want == 0 ? V3{(a[j].z - a[i].z) / L, 0, -(a[j].x - a[i].x) / L} : want == 1 ? V3{0, 1, 0} : V3{0, -1, 0};
    quadN(out, {{{a[i].x, ya, a[i].z}, {a[j].x, ya, a[j].z}, {b[j].x, yb, b[j].z}, {b[i].x, yb, b[i].z}}}, n, c((int)i), tag);
  }
}
inline void l25_walls(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, double tag = FIXED) { l25_skirt(out, ring, y0, ring, y1, 0, [&](int) { return c; }, tag); }  // :40
inline P2 l25_onEdge(const Edge& e, double t, double off = 0) { return {e.a.x + e.tx * t + e.nx * off, e.a.z + e.tz * t + e.nz * off}; }  // :43
// :46
inline void sheetE(MeshBuilder& out, const Edge& e, double t0, double t1, double y0, double y1, double off, const Rgb& c, double tag = FIXED) {
  const P2 p = l25_onEdge(e, t0, off), q = l25_onEdge(e, t1, off);
  quadN(out, {{{p.x, y0, p.z}, {q.x, y0, q.z}, {q.x, y1, q.z}, {p.x, y1, p.z}}}, {e.nx, 0, e.nz}, c, tag);
}
// :53
inline void l25_pier(MeshBuilder& out, const Edge& e, double t, double w, double d, double y0, double y1, const Rgb& c, double tag = FIXED) {
  auto P = [&](double s, double o, double y) -> V3 { const P2 q = l25_onEdge(e, t + s, o); return {q.x, y, q.z}; };
  quadN(out, {{P(-w / 2, d, y0), P(w / 2, d, y0), P(w / 2, d, y1), P(-w / 2, d, y1)}}, {e.nx, 0, e.nz}, c, tag);
  quadN(out, {{P(-w / 2, 0, y0), P(-w / 2, d, y0), P(-w / 2, d, y1), P(-w / 2, 0, y1)}}, {-e.tx, 0, -e.tz}, c, tag);
  quadN(out, {{P(w / 2, 0, y0), P(w / 2, d, y0), P(w / 2, d, y1), P(w / 2, 0, y1)}}, {e.tx, 0, e.tz}, c, tag);
  quadN(out, {{P(-w / 2, 0, y1), P(w / 2, 0, y1), P(w / 2, d, y1), P(-w / 2, d, y1)}}, {0, 1, 0}, c, tag);
}
// :62
inline void row(MeshBuilder& out, const Edge& e, double y0, double h, double pitch, double w, double off, const Rgb& c, double tag = FIXED, double margin = 1) {
  const double span = e.L - 2 * margin;
  if (span < w) return;
  const double n = jsMax(1, std::floor(span / pitch));
  for (int i = 0; i < (int)n; i++) {
    const double t = margin + (span * (i + 0.5)) / n;
    sheetE(out, e, t - w / 2, t + w / 2, y0, y0 + h, off, c, tag);
  }
}
// :72
inline void l25_sail(MeshBuilder& out, const V3& a, const V3& b, const V3& c, const Rgb& col, double tag = FIXED) {
  const V3 u = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  const V3 v = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
  const V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  quadN(out, {{a, b, c, c}}, n, col, tag);
  quadN(out, {{a, b, c, c}}, {-n[0], -n[1], -n[2]}, col, tag);
}
// :80
inline Ring l25_reflexCorners(const Ring& ring, double minEdge) {
  const std::vector<Edge> es = l25_edgesOf(ring);
  Ring found;
  for (size_t i = 0; i < es.size(); i++) {
    const Edge& p = es[(i + es.size() - 1) % es.size()];
    const Edge& q = es[i];
    if (p.tx * q.tz - p.tz * q.tx < -0.3 && p.L >= minEdge && q.L >= minEdge) found.push_back(q.a);
  }
  return found;
}

// ================================================================================================ builders
// ebs.ts:24
inline void europeanBusinessSchool(MeshBuilder& out, const Fit& fit) {
  const Rgb GLASSC = {0.24, 0.34, 0.42}, GLASS_LO = {0.1, 0.14, 0.18}, METALC = {0.72, 0.74, 0.76}, METAL_DK = {0.42, 0.44, 0.46}, ROOF = {0.5, 0.51, 0.52};
  const double FLOOR = 3.4, BASE = 4.2, SPANDREL = 0.55, MULLION = 1.5, FIN = 6, PARAPET = 1.0;
  const double glass = surfaceTag("glass"), metal = surfaceTag("metal");
  const double g = groundMid(fit);
  const Ring ring = towerRing(fit);
  const double floors = jsMax(2, jsRound((fit.height - BASE - PARAPET) / FLOOR));
  const double top = g + BASE + floors * FLOOR;
  l25_walls(out, ring, g - 0.5, top, GLASSC, glass);
  capPolygon(out, ring, top, ROOF, metal);
  for (const Edge& e : l25_edgesOf(ring)) {
    if (e.L < 1.5) continue;
    sheetE(out, e, 0, e.L, g, g + BASE - 0.6, 0.02, GLASS_LO, glass);
    sheetE(out, e, 0, e.L, g + BASE - 0.6, g + BASE, 0.12, METAL_DK, metal);
    for (int i = 1; i <= (int)floors; i++) {
      const double y = g + BASE + i * FLOOR;
      sheetE(out, e, 0, e.L, y - SPANDREL, y, 0.06, METALC, metal);
    }
    sheetE(out, e, 0, e.L, top, top + PARAPET, 0, METALC, metal);
    if (e.L < 4) continue;
    const double n = std::floor(e.L / MULLION);
    const double finEvery = jsMax(1, jsRound(FIN / MULLION));
    for (int i = 1; i < (int)n; i++) {
      const double t = (e.L * i) / n;
      const bool isFin = std::fmod((double)i, finEvery) == 0;
      l25_pier(out, e, t, isFin ? 0.3 : 0.08, isFin ? 0.45 : 0.08, g + BASE, top, isFin ? METALC : METAL_DK, metal);
    }
  }
}

// carpentier.ts:25
inline void halleCarpentier(MeshBuilder& out, const Fit& fit) {
  const Rgb BLUE = {0.1, 0.2, 0.46}, BLUE_LT = {0.17, 0.3, 0.55}, PANEL = {0.72, 0.76, 0.8}, PANEL2 = {0.62, 0.67, 0.72}, WHITE = {0.85, 0.85, 0.83}, BRICK = {0.62, 0.27, 0.2}, GLASSC = {0.2, 0.27, 0.32}, ROOF = {0.36, 0.41, 0.5};
  const double metal = surfaceTag("metal"), glass = surfaceTag("glass"), brick = surfaceTag("brick"), conc = surfaceTag("concrete");
  const double hx = l25_clamp(fit.hx, 20, 60);
  const double hz = l25_clamp(fit.hz, 15, 50);
  const double g = groundMid(fit);
  const double HX = hx - 6;
  const double base = g + 5.2, eaves = g + 12, ridge = g + 17;
  auto top = [&](double x) { return eaves + (ridge - eaves) * (1 - std::abs(x) / HX); };
  const int bays = 14;
  for (double s : {-1.0, 1.0}) {
    const double z = s * hz;
    box(out, 0, (g - 0.5 + base) / 2, z - s * 0.5, HX, (base - g + 0.5) / 2, 0.5, WHITE, conc);
    for (int i = 0; i < bays; i++) {
      const double x0 = -HX + (2 * HX * i) / bays;
      const double x1 = -HX + (2 * HX * (i + 1)) / bays;
      quadN(out, {{{x0, base, z}, {x1, base, z}, {x1, top(x1), z}, {x0, top(x0), z}}}, {0, 0, s}, i % 2 ? PANEL : PANEL2, metal);
      const double xm = (x0 + x1) / 2;
      box(out, xm, g + 3.2, z + s * 0.04, (x1 - x0) / 2 - 0.5, 0.85, 0.04, GLASSC, glass);
      strut(out, {x0, base, z + s * 0.25}, {x0, top(x0) + 0.2, z + s * 0.25}, 0.55, 0.5, BLUE, metal);
    }
    strut(out, {HX, base, z + s * 0.25}, {HX, top(HX) + 0.2, z + s * 0.25}, 0.55, 0.5, BLUE, metal);
    for (double e : {-1.0, 1.0}) strut(out, {0, ridge + 0.2, z + s * 0.3}, {e * (HX + 0.4), eaves + 0.2, z + s * 0.3}, 0.9, 0.8, BLUE, metal);
    box(out, 0, (base + ridge + 0.6) / 2, z + s * 0.4, 1.8, (ridge + 0.6 - base) / 2, 0.4, BLUE_LT, metal);
  }
  for (double e : {-1.0, 1.0}) {
    quadN(out, {{{0, ridge, -hz}, {e * HX, eaves, -hz}, {e * HX, eaves, hz}, {0, ridge, hz}}}, {e * 0.2, 1, 0}, ROOF, metal);
    const double x = e * HX;
    quadN(out, {{{x, g - 0.5, -hz}, {x, g - 0.5, hz}, {x, eaves, hz}, {x, eaves, -hz}}}, {e, 0, 0}, WHITE, conc);
    box(out, x + e * 0.06, g + 9.2, 0, 0.05, 2.2, hz - 1, GLASSC, glass);
    for (int i = 0; i <= 10; i++) box(out, x + e * 0.14, g + 9.2, -hz + 1 + ((2 * hz - 2) * i) / 10, 0.1, 2.2, 0.1, BLUE, metal);
    strut(out, {x + e * 0.3, eaves + 0.2, -hz}, {x + e * 0.3, eaves + 0.2, hz}, 0.8, 0.8, BLUE, metal);
    const double x1 = e * hx;
    const double zb = hz * 0.72;
    box(out, (x + x1) / 2, g + 3.55, 0, std::abs(x1 - x) / 2, 4.05, zb, BRICK, brick);
    box(out, (x + x1) / 2, g + 7.8, 0, std::abs(x1 - x) / 2 + 0.3, 0.45, zb + 0.3, BLUE, metal);
    box(out, x1 + e * 0.06, g + 4.4, 0, 0.05, 1.3, zb - 2, GLASSC, glass);
    box(out, x1 + e * 0.12, g + 5.9, 0, 0.1, 0.22, zb - 1.6, BLUE, metal);
    box(out, x1 + e * 0.06, g + 1.4, 0, 0.05, 1.5, 5, GLASSC, glass);
  }
  box(out, 0, g + 5.8, -hz - 0.9, 10, 0.75, 0.15, BLUE_LT, metal);
  signText(out, "HALLE GEORGES CARPENTIER", 0, g + 5.8, -hz - 1.08, 0.8, Rgb{0.95, 0.95, 0.93}, M_PI);  // carpentier.ts:85
  box(out, 0, g + 1.5, -hz - 0.06, 4, 1.6, 0.05, GLASSC, glass);
}

// bnf-tower.ts:17
inline void bnfTower(MeshBuilder& out, const Fit& fit) {
  const double H = jsMin(jsMax(fit.height != 0 ? fit.height : 79, 60), 82);
  Ring ring;
  if (fit.ring && fit.ring->size() >= 3) ring = l25_ccw(*fit.ring);
  else {
    const double t = jsMin(fit.hx, fit.hz) * 0.6;
    ring = l25_ccw({{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, -fit.hz + t}, {-fit.hx + t, -fit.hz + t}, {-fit.hx + t, fit.hz}, {-fit.hx, fit.hz}});
  }
  const Rgb wood = hex("#c8a678"), dark = {0.24, 0.31, 0.36}, frame = {0.62, 0.66, 0.68};
  const double floor = 3.5, pitch = 1.8, shutters = H - 7;
  if (!TOWER_SHEETS) l25_slab(out, ring, 0, H, dark, {0.5, 0.53, 0.54});
  double seed = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 2) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
    const double bays = jsMax(1, jsRound(L / pitch));
    const double bw = L / bays;
    const V3 n = {nx, 0, nz};
    if (TOWER_SHEETS) {   // (port) the wooden shutters stand behind the glass (glassCode)
      const double nf = jsRound(shutters / floor); auto P = [&](double u, double y) -> V3 { return {a.x + tx * u, y, a.z + tz * u}; };
      for (int s = 0; s < 2; s++) { const V2 k = glassCode(frame, false, s == 0); const double y0 = s ? shutters : 0, y1 = s ? H : shutters, r = s ? 2 : nf; out.quad({P(0, y0), P(L, y0), P(L, y1), P(0, y1)}, n, {{{k[0], k[1]}, {k[0] + bays, k[1]}, {k[0] + bays, k[1] + r}, {k[0], k[1] + r}}}, {0.30, 0.38, 0.43}, surfaceTag("glass")); }
    } else for (int j = 0; j < (int)bays; j++) {
      for (int f = 0; f * floor < shutters; f++) {
        seed++;
        if (l25_jitter(seed, (double)i) > 0.38 + f * 0.012) continue;
        const double u0 = j * bw + 0.12, u1 = (j + 1) * bw - 0.12;
        const double y0 = 0.8 + f * floor;
        const double y1 = jsMin(shutters, y0 + floor - 0.4);
        const double o = 0.08;
        auto p = [&](double u, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
        out.quad({p(u0, y0), p(u1, y0), p(u1, y1), p(u0, y1)}, n, UVQ, shade(wood, 0.9 + l25_jitter(seed, 7) * 0.2), FIXED);
      }
    }
    for (int j = 0; j <= (int)bays; j += 2) {
      const double u = j * bw;
      box(out, a.x + tx * u + nx * 0.14, H / 2, a.z + tz * u + nz * 0.14, 0.07, H / 2, 0.07, frame, FIXED);
    }
    for (double y = floor; y < H; y += floor * 2) {
      auto m = [&](double u) -> V3 { return {a.x + tx * u + nx * 0.15, y, a.z + tz * u + nz * 0.15}; };
      beam(out, m(0), m(L), 0.06, frame);
    }
  }
  l25_slab(out, ring, H, H + 0.6, frame, frame, true);
}

// zenith.ts:11
inline void zenith(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx, hz = fit.hz;
  const double H = jsMin(jsMax(fit.height != 0 ? fit.height : 20, 15), 24);
  const Rgb fabric = hex("#b6b8b6"), dark = hex("#2f3336"), steel = hex("#8d9498"), red = hex("#b63a2c");
  auto rim = [&](double a, double k) -> V3 {
    const double c = jsCos(a), s = jsSin(a), e = 0.72;
    return {jsSign(c) * std::pow(std::abs(c), e) * hx * k, 0, jsSign(s) * std::pow(std::abs(s), e) * hz * k};
  };
  const int nr = 20;
  const double wallH = 3.2;
  for (int i = 0; i < nr; i++) {
    const double a0 = ((double)i / nr) * PI * 2, a1 = ((double)(i + 1) / nr) * PI * 2;
    const V3 p0 = rim(a0, 0.86), p1 = rim(a1, 0.86);
    sheetC(out, [=](double u, double v) -> V3 { return {p0[0] + (p1[0] - p0[0]) * u, v * wallH, p0[2] + (p1[2] - p0[2]) * u}; }, 1, 1, dark, 0.04);
  }
  auto membrane = [&](double u, double v) -> V3 {
    const double a = u * PI * 2;
    const double k = 0.86 * (1 - v) + 0.14 * v;
    const V3 p = rim(a, k);
    const double sag = std::abs(jsSin(u * nr * PI)) * 1.6 * jsSin(v * PI);
    const double y = wallH + (H - 1.4 - wallH) * std::pow(jsSin((v * PI) / 2), 0.8) + (1 - v) * (2 - std::abs(jsSin(u * nr * PI)) * 2) - sag * 0.25;
    return {p[0], y, p[2]};
  };
  sheet(out, membrane, nr * 2, 7, [&](double u, double v) { return shade(fabric, 0.88 + 0.12 * v + (std::fmod(std::floor(u * nr * 2), 2.0)) * 0.05); }, 0.05);
  const double top = H - 1.4;
  sheetC(out, [&](double u, double v) -> V3 { const V3 p = rim(u * PI * 2, 0.14 * (1 - v)); return {p[0], top + v * 1.4, p[2]}; }, 14, 1, shade(fabric, 1.03), 0.05);
  for (int i = 0; i < nr; i += 2) {
    const double a = ((i + 0.5) / nr) * PI * 2;
    auto P = [&](double t) -> V3 { return membrane((i + 0.5) / nr, t); };
    for (int k = 0; k < 7; k++) {
      const V3 p = P(k / 7.0);
      const V3 q = P((k + 1) / 7.0);
      beam(out, {p[0], p[1] + 0.12, p[2]}, {q[0], q[1] + 0.12, q[2]}, 0.09, steel);
    }
    const V3 p = rim(a, 1);
    const V3 hi = P(0.15);
    beam(out, {p[0] * 1.05, 0.2, p[2] * 1.05}, {hi[0], hi[1] + 0.15, hi[2]}, 0.04, shade(steel, 1.2));
    block(out, p[0] * 1.05 - 0.4, p[0] * 1.05 + 0.4, p[2] * 1.05 - 0.4, p[2] * 1.05 + 0.4, 0, 0.5, dark);
  }
  const double mx = 0, mz = -hz * 0.92;
  const double dd[4][2] = {{-0.7, -0.7}, {0.7, -0.7}, {0.7, 0.7}, {-0.7, 0.7}};
  for (const auto& d : dd) block(out, mx + d[0] - 0.09, mx + d[0] + 0.09, mz + d[1] - 0.09, mz + d[1] + 0.09, 0, 34, red);
  for (double y = 1.5; y < 34; y += 2.4) {
    block(out, mx - 0.8, mx + 0.8, mz - 0.75, mz - 0.65, y, y + 0.1, red);
    block(out, mx - 0.8, mx + 0.8, mz + 0.65, mz + 0.75, y, y + 0.1, red);
    block(out, mx - 0.75, mx - 0.65, mz - 0.8, mz + 0.8, y, y + 0.1, red);
    block(out, mx + 0.65, mx + 0.75, mz - 0.8, mz + 0.8, y, y + 0.1, red);
  }
  block(out, mx - 3.5, mx + 3.5, mz - 1, mz - 0.75, 22, 25, shade(red, 1.05));
}

// pagode.ts:19
inline void sweep(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, double ix, double iz, double flare, double lift, const Rgb& c) {
  auto p = [&](double t, double v, int side) -> V3 {
    const double ease = v * v;
    const double out0 = flare * (1 - v) * (1 - v);
    const double cx0 = x0 - out0 + (ix + 0) * ease;
    const double cx1 = x1 + out0 - ix * ease;
    const double cz0 = z0 - out0 + iz * ease;
    const double cz1 = z1 + out0 - iz * ease;
    const double edge = std::abs(t * 2 - 1);
    const double y = y0 + (y1 - y0) * (v * 0.35 + ease * 0.65) + lift * std::pow(edge, 4) * (1 - v) * (1 - v);
    switch (side) {
      case 0: return {cx0 + (cx1 - cx0) * t, y, cz0};
      case 1: return {cx1, y, cz0 + (cz1 - cz0) * t};
      case 2: return {cx1 - (cx1 - cx0) * t, y, cz1};
      default: return {cx0, y, cz1 - (cz1 - cz0) * t};
    }
  };
  for (int side = 0; side < 4; side++) sheet(out, [&](double u, double v) { return p(u, v, side); }, 8, 4, [&](double u, double v) { return shade(c, 0.9 + 0.12 * std::floor(v * 4) / 4 + (std::fmod(std::floor(u * 8), 2.0)) * 0.03); }, 0.04);
  block(out, x0 + ix - 0.02, x1 - ix + 0.02, z0 + iz - 0.02, z1 - iz + 0.02, y1 - 0.06, y1 + 0.16, shade(c, 0.72));
}
inline void pagodeDraw(MeshBuilder& out) {
  const Rgb wall = hex("#d8bf8f"), timber = hex("#3a2a22"), tile = hex("#4f6a5c"), gold = hex("#b98f3a"), red = hex("#8a3a2b"), glass = {0.15, 0.17, 0.18};
  const double x0 = -14, x1 = 14.8, z0 = 2, z1 = 11.6;
  block(out, x0, x1, z0, z1, 0, 7.4, wall);
  for (double x = x0; x <= x1 + 0.01; x += (x1 - x0) / 8) {
    block(out, x - 0.16, x + 0.16, z0 - 0.08, z0 + 0.1, 0, 7.4, timber);
    block(out, x - 0.16, x + 0.16, z1 - 0.1, z1 + 0.08, 0, 7.4, timber);
  }
  for (double y : {0.9, 3.6, 7.0}) block(out, x0 - 0.05, x1 + 0.05, z0 - 0.09, z1 + 0.09, y, y + 0.22, timber);
  const double stepX = (x1 - x0) / 8;
  for (int i = 0; i < 8; i++) {
    const double x = x0 + (i + 0.5) * stepX;
    block(out, x - 1.1, x + 1.1, z0 - 0.11, z0, 4.3, 6.5, gold);
    block(out, x - 0.7, x + 0.7, z0 - 0.13, z0 - 0.1, 4.6, 6.2, red);
    block(out, x - 0.8, x + 0.8, z1, z1 + 0.11, 1.4, 3, glass);
  }
  sweep(out, x0, x1, z0, z1, 7.4, 11, 2.2, 2.2, 1.7, 0.9, tile);
  block(out, x0 + 3, x1 - 3, z0 + 2.4, z1 - 2.4, 10.7, 12.6, timber);
  sweep(out, x0 + 3.2, x1 - 3.2, z0 + 2.5, z1 - 2.5, 12.4, 15, 1.1, 1.3, 1.2, 0.7, shade(tile, 1.05));
  block(out, x0 + 5, x1 - 5, 6.6, 7, 15, 15.5, shade(tile, 0.7));
  const double a = 4.8, b = 14.8, c = -7.2;
  block(out, a, b, c, z0, 0, 6, wall);
  for (double x : {a, (a + b) / 2, b}) block(out, x - 0.16, x + 0.16, c - 0.08, c, 0, 6, timber);
  block(out, a - 0.05, b + 0.05, c - 0.09, z0, 5.7, 6, timber);
  sweep(out, a, b, c, z0, 6, 9.2, 2.4, 2.4, 1.3, 0.8, tile);
  block(out, 4.5, 8.6, -11.6, c, 0, 4.6, shade(wall, 0.95));
  block(out, 5.6, 7.5, -11.65, -11.6, 0.1, 3.5, timber);
  block(out, 4.4, 8.7, -11.7, -11.5, 3.6, 4, timber);
  sweep(out, 4.5, 8.6, -11.6, c, 4.6, 6.8, 1.4, 1.4, 1, 1.1, tile);
  block(out, 5.4, 7.7, -11.74, -11.68, 4, 4.5, gold);
}
inline void pagode(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 14.85, 11.6, [](MeshBuilder& q) { pagodeDraw(q); }); }

}  // namespace shapes_ts
}  // namespace lmt25
}  // namespace geo
