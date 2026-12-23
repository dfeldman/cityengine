// lmT14: paris/museums/philharmonie.ts (philharmonie). `// philharmonie.ts:N` tags. Names in geo::lmt14. out.grounds is real.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <type_traits>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "kit.hpp"
#include "models.hpp"

namespace geo {
namespace lmt14 {
namespace philh_ts {
using Pr = std::array<double, 2>;
// philharmonie.ts:45 OSM's outline, metres east/north of its centroid
inline const std::vector<Pr> RING = {{-73.2, 38.9}, {-61.6, -41.0}, {-53.8, -72.0}, {-39.0, -69.6}, {-34.0, -68.5}, {-19.9, -63.3}, {-5.5, -57.8},
  {28.6, -45.0}, {40.3, -40.6}, {31.1, -37.2}, {31.9, -11.2}, {31.3, 0.5}, {28.1, 33.4}, {25.8, 50.5}, {22.7, 44.5}, {18.1, 71.3},
  {23.4, 75.7}, {16.8, 104.3}, {-11.0, 87.1}};
inline const Rgb TILE{0.54, 0.55, 0.57}, TILE_DARK{0.36, 0.38, 0.41}, PALE{0.72, 0.72, 0.70}, CONCRETE{0.68, 0.66, 0.62}, GLASS{0.12, 0.14, 0.16}, VOID{0.05, 0.05, 0.06};
inline const Rgb SOLAR{0.24, 0.27, 0.34}, CHROME{0.93, 0.95, 0.98}, CHROME_DARK{0.22, 0.25, 0.29};
inline Rgb mix(const Rgb& a, const Rgb& b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; }
inline Rgb tone(const Rgb& c, double f) { return {c[0] * f, c[1] * f, c[2] * f}; }
inline double hash(double a, double b) {
  const double s = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return s - std::floor(s);
}
inline V3 v3(const Pr& p, double h) { return {p[0], p[1], h}; }
// a height field given as a number or as a function of (e, n)
struct Hf {
  std::function<double(double, double)> f;
  Hf(double v) : f([v](double, double) { return v; }) {}
  template <class F, class = std::enable_if_t<std::is_invocable_r_v<double, F, double, double>>>
  Hf(F g) : f(g) {}
};
}  // namespace philh_ts

// philharmonie.ts:96
inline void philharmonie(MeshBuilder& out, const Fit& fit) {
  using namespace philh_ts;
  const double FIXED = 0;
  const double MIRROR = surfaceTag("mirror"), TESSERA = surfaceTag("tessera"), GLAZED = surfaceTag("glass");
  // philharmonie.ts:105 frame(): the affine map from (east, north) onto the builder's local (x, z)
  std::array<double, 6> M = {0.14781, -0.98902, 18.707, 0.98902, 0.14781, 16.326};
  {
    const std::optional<Ring>& ring = fit.ring;
    if (ring && ring->size() == RING.size()) {
      const int n = (int)RING.size();
      double best = INFINITY;
      for (int dir : {1, -1}) {
        for (int k = 0; k < n; k++) {
          double see = 0, sen = 0, se = 0, snn = 0, sn = 0, sx = 0, sxe = 0, sxn = 0, sz = 0, sze = 0, szn = 0;
          for (int i = 0; i < n; i++) {
            const double e = RING[i][0], nn = RING[i][1];
            const P2 q = (*ring)[(((k + dir * i) % n) + n) % n];
            see += e * e; sen += e * nn; se += e; snn += nn * nn; sn += nn;
            sx += q.x; sxe += q.x * e; sxn += q.x * nn; sz += q.z; sze += q.z * e; szn += q.z * nn;
          }
          const double det = see * (snn * n - sn * sn) - sen * (sen * n - sn * se) + se * (sen * sn - snn * se);
          if (std::fabs(det) < 1e-6) continue;
          auto solve = [&](double r0, double r1, double r2) -> std::array<double, 3> {
            return {(r0 * (snn * n - sn * sn) - sen * (r1 * n - sn * r2) + se * (r1 * sn - snn * r2)) / det,
                    (see * (r1 * n - sn * r2) - r0 * (sen * n - sn * se) + se * (sen * r2 - r1 * se)) / det,
                    (see * (snn * r2 - r1 * sn) - sen * (sen * r2 - r1 * se) + r0 * (sen * sn - snn * se)) / det};
          };
          const auto abc = solve(sxe, sxn, sx);
          const auto dfg = solve(sze, szn, sz);
          const double a = abc[0], b = abc[1], c = abc[2], d = dfg[0], f = dfg[1], g = dfg[2];
          double err = 0;
          for (int i = 0; i < n; i++) {
            const double e = RING[i][0], nn = RING[i][1];
            const P2 q = (*ring)[(((k + dir * i) % n) + n) % n];
            const double t1 = a * e + b * nn + c - q.x, t2 = d * e + f * nn + g - q.z;
            err += t1 * t1 + t2 * t2;
          }
          if (err < best) { best = err; M = {a, b, c, d, f, g}; }
        }
      }
    }
    if (ring && ring->size() >= 4 && ring->size() != RING.size()) {  // philharmonie.ts:131
      auto longest = [](const std::vector<Pr>& r) -> Pr {
        Pr best{1, 0};
        double L = 0;
        for (size_t i = 0; i < r.size(); i++) {
          const Pr p = r[i], q = r[(i + 1) % r.size()];
          const double l = jsHypot({q[0] - p[0], q[1] - p[1]});
          if (l > L) { L = l; best = {(q[0] - p[0]) / l, (q[1] - p[1]) / l}; }
        }
        return best;
      };
      const Pr mine = longest(RING);
      std::vector<Pr> rl;
      for (const P2& p : *ring) rl.push_back({p.x, p.z});
      const Pr theirs = longest(rl);
      double best = INFINITY;
      for (double flip : {1.0, -1.0}) for (double mirror : {1.0, -1.0}) {
        const double ex = mine[0], en = mine[1] * mirror, tx = theirs[0] * flip, tz = theirs[1] * flip;
        const double th = jsAtan2(tz, tx) - jsAtan2(en, ex);
        const double c = jsCos(th), s = jsSin(th);
        const double a = c, b = -s * mirror, d = s, f = c * mirror;
        double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
        for (const Pr& en2 : RING) { const double x = a * en2[0] + b * en2[1], z = d * en2[0] + f * en2[1]; x0 = jsMin(x0, x); x1 = jsMax(x1, x); z0 = jsMin(z0, z); z1 = jsMax(z1, z); }
        const double cc = -(x0 + x1) / 2, gg = -(z0 + z1) / 2;
        double err = 0;
        for (const Pr& en2 : RING) {
          const double x = a * en2[0] + b * en2[1] + cc, z = d * en2[0] + f * en2[1] + gg;
          double nearD = INFINITY;
          for (const P2& q : *ring) nearD = jsMin(nearD, (q.x - x) * (q.x - x) + (q.z - z) * (q.z - z));
          err += nearD;
        }
        if (err < best) { best = err; M = {a, b, cc, d, f, gg}; }
      }
    }
  }
  const double Ma = M[0], Mb = M[1], Mc = M[2], Md = M[3], Mf = M[4], Mg = M[5];
  const double y0f = fit.grade ? *fit.grade : 0.5;
  auto P = [&](double e, double n, double h) -> V3 { return {Ma * e + Mb * n + Mc, y0f + h, Md * e + Mf * n + Mg}; };
  auto Fn = [&](const V3& v) -> V3 { return {Ma * v[0] + Mb * v[1], v[2], Md * v[0] + Mf * v[1]}; };
  auto PV = [&](const V3& p) { return P(p[0], p[1], p[2]); };

  double tag = FIXED;  // philharmonie.ts:176
  auto poly = [&](const std::vector<V3>& pts, const Rgb& colour, const V3& inside) {
    if (pts.size() < 3) return;
    double nx = 0, ny = 0, nz = 0;
    for (size_t i = 0; i < pts.size(); i++) {
      const V3 p = pts[i], q = pts[(i + 1) % pts.size()];
      nx += (p[1] - q[1]) * (p[2] + q[2]); ny += (p[2] - q[2]) * (p[0] + q[0]); nz += (p[0] - q[0]) * (p[1] + q[1]);
    }
    const double l = jsHypot({nx, ny, nz});
    if (l < 1e-6) return;
    nx /= l; ny /= l; nz /= l;
    V3 c{0, 0, 0};
    for (const V3& p : pts) { c[0] += p[0] / pts.size(); c[1] += p[1] / pts.size(); c[2] += p[2] / pts.size(); }
    if ((c[0] - inside[0]) * nx + (c[1] - inside[1]) * ny + (c[2] - inside[2]) * nz < 0) { nx = -nx; ny = -ny; nz = -nz; }
    const V3 n = Fn({nx, ny, nz});
    for (size_t i = 1; i + 1 < pts.size(); i++) {
      out.quad({{PV(pts[0]), PV(pts[i]), PV(pts[i + 1]), PV(pts[i + 1])}}, n, UVQ, colour, tag);
    }
  };
  auto mottled = [&](const std::array<V3, 4>& q, const Rgb& colour, const V3& inside, double cell, double spread) {  // philharmonie.ts:196
    const V3 p00 = q[0], p10 = q[1], p11 = q[2], p01 = q[3];
    auto lerp = [](const V3& a, const V3& b, double t) -> V3 { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; };
    auto at = [&](double u, double v) -> V3 { return lerp(lerp(p00, p10, u), lerp(p01, p11, u), v); };
    const double nu = jsMax(1, jsRound(jsHypot({p10[0] - p00[0], p10[1] - p00[1], p10[2] - p00[2]}) / cell));
    const double nv = jsMax(1, jsRound(jsHypot({p01[0] - p00[0], p01[1] - p00[1], p01[2] - p00[2]}) / cell));
    for (int i = 0; i < (int)nu; i++) {
      for (int j = 0; j < (int)nv; j++) {
        const double t = 1 + (hash(p00[0] + i * 3.1 + p00[1], p00[2] + j * 1.7) - 0.5) * 2 * spread;
        poly({at(i / nu, j / nv), at((i + 1) / nu, j / nv), at((i + 1) / nu, (j + 1) / nv), at(i / nu, (j + 1) / nv)}, tone(colour, t), inside);
      }
    }
  };
  auto mott = [&](const std::array<V3, 4>& q, const Rgb& colour, const V3& inside) { mottled(q, colour, inside, 7, 0.04); };
  (void)mott;
  auto centroid = [](const std::vector<Pr>& ring) -> Pr {
    Pr c{0, 0};
    for (const Pr& p : ring) { c[0] += p[0] / ring.size(); c[1] += p[1] / ring.size(); }
    return c;
  };
  // philharmonie.ts:219 a prism over a plan polygon
  auto prismP = [&](const std::vector<Pr>& ring, const Hf& lo, const Hf& hi, const Rgb& side, const std::optional<Rgb>& top, const std::optional<Rgb>& bottom = std::nullopt, double mottle = 0) {
    const Pr c = centroid(ring);
    const V3 mid{c[0], c[1], (lo.f(c[0], c[1]) + hi.f(c[0], c[1])) / 2};
    for (size_t i = 0; i < ring.size(); i++) {
      const Pr a = ring[i], b = ring[(i + 1) % ring.size()];
      const std::array<V3, 4> q = {{{a[0], a[1], lo.f(a[0], a[1])}, {b[0], b[1], lo.f(b[0], b[1])}, {b[0], b[1], hi.f(b[0], b[1])}, {a[0], a[1], hi.f(a[0], a[1])}}};
      if (mottle != 0) mottled(q, side, mid, mottle, 0.04);
      else poly({q[0], q[1], q[2], q[3]}, side, mid);
    }
    if (top) { std::vector<V3> pp; for (const Pr& r : ring) pp.push_back({r[0], r[1], hi.f(r[0], r[1])}); poly(pp, *top, {mid[0], mid[1], mid[2] - 1000}); }
    if (bottom) { std::vector<V3> pp; for (const Pr& r : ring) pp.push_back({r[0], r[1], lo.f(r[0], r[1])}); poly(pp, *bottom, {mid[0], mid[1], mid[2] + 1000}); }
  };
  // philharmonie.ts:240 a roof lofted between an outer ring and an inner ring at one height
  auto loft = [&](const std::vector<V3>& outer, const std::vector<V3>& inner, const Rgb& colour, double jitter) {
    std::vector<Pr> inn;
    for (const V3& p : inner) inn.push_back({p[0], p[1]});
    const Pr c = centroid(inn);
    auto ang = [&](const V3& p) -> double { return jsAtan2(p[1] - c[1], p[0] - c[0]); };
    auto sortBy = [&](std::vector<V3> r) { std::stable_sort(r.begin(), r.end(), [&](const V3& p, const V3& q) { return ang(p) < ang(q); }); return r; };
    const std::vector<V3> A = sortBy(outer), B = sortBy(inner);
    const V3 below{c[0], c[1], -1000};
    size_t i = 0, j = 0;
    int k = 0;
    auto tri = [&](const V3& p, const V3& q, const V3& r) { poly({p, q, r}, tone(colour, 1 + (hash(k++, 3) - 0.5) * 2 * jitter), below); };
    while (i < A.size() || j < B.size()) {
      const V3 a0 = A[i % A.size()], a1 = A[(i + 1) % A.size()], b0 = B[j % B.size()], b1 = B[(j + 1) % B.size()];
      const double na = i < A.size() ? ang(a1) + (i + 1 >= A.size() ? M_PI * 2 : 0) : INFINITY;
      const double nb = j < B.size() ? ang(b1) + (j + 1 >= B.size() ? M_PI * 2 : 0) : INFINITY;
      if (na <= nb) { tri(a0, a1, b0); i++; } else { tri(a0, b1, b0); j++; }
    }
  };
  auto beamAt = [&](const V3& a, const V3& b, double r, const Rgb& colour, double rv) {  // philharmonie.ts:263
    const V3 d{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    const double len = jsHypot({d[0], d[1], d[2]});
    if (len < 1e-3) return;
    const V3 dn{d[0] / len, d[1] / len, d[2] / len};
    V3 u{-dn[1], dn[0], 0};
    const double ul = jsHypot({u[0], u[1]});
    u = ul < 1e-3 ? V3{1, 0, 0} : V3{u[0] / ul, u[1] / ul, 0};
    const V3 v{dn[1] * u[2] - dn[2] * u[1], dn[2] * u[0] - dn[0] * u[2], dn[0] * u[1] - dn[1] * u[0]};
    auto c = [&](const V3& p, double su, double sv) -> V3 { return {p[0] + u[0] * r * su + v[0] * rv * sv, p[1] + u[1] * r * su + v[1] * rv * sv, p[2] + u[2] * r * su + v[2] * rv * sv}; };
    const V3 mid{(a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2};
    const double sides[4][4] = {{1, -1, 1, 1}, {1, 1, -1, 1}, {-1, 1, -1, -1}, {-1, -1, 1, -1}};
    for (const auto& sd : sides) {
      poly({c(a, sd[0], sd[1]), c(b, sd[0], sd[1]), c(b, sd[2], sd[3]), c(a, sd[2], sd[3])}, colour, mid);
    }
    poly({c(a, -1, -1), c(a, 1, -1), c(a, 1, 1), c(a, -1, 1)}, colour, mid);
    poly({c(b, -1, -1), c(b, 1, -1), c(b, 1, 1), c(b, -1, 1)}, colour, mid);
  };
  auto beam1 = [&](const V3& a, const V3& b, double r, const Rgb& colour) { beamAt(a, b, r, colour, r); };

  // philharmonie.ts:291 the slab's axis
  const Pr U{0.938, 0.347}, Q{0.347, -0.938}, C0{-22, -50.5};
  auto along = [&](double s, double q) -> Pr { return {C0[0] + U[0] * s + Q[0] * q, C0[1] + U[1] * s + Q[1] * q}; };
  auto sOf = [&](double e, double n) -> double { return (e - C0[0]) * U[0] + (n - C0[1]) * U[1]; };
  auto qOf = [&](double e, double n) -> double { return (e - C0[0]) * Q[0] + (n - C0[1]) * Q[1]; };
  auto topH = [](double s) -> double { return 49.2 + 0.05 * s; };
  const double S_W = -43, S_E = 66;
  const double HALF = 2.75;
  const double VISOR_TOP = 34.6, VISOR_BOT = 31.4;
  const double LIP = 12.5;
  const double GAP_H = 26;
  const double BASE = -3;
  auto alongH = [&](double s, double q, double h) -> V3 { const Pr p = along(s, q); return {p[0], p[1], h}; };

  // philharmonie.ts:312 the body under everything
  {
    std::vector<Pr> r(RING.begin(), RING.begin() + 17);
    r.push_back({-25.3, 76});
    prismP(r, BASE, 10, GLASS, CONCRETE);
  }
  tag = TESSERA;
  const std::vector<Pr> DECK = {{-40, -62}, {-34, -70}, {-33, -78}, {-25, -86}, {-6, -86}, {0, -80}, {4, -74}, {6, -62}};
  prismP(DECK, BASE, LIP, GLASS, CONCRETE);
  const std::vector<Pr> lipEdge = {{-44, -66}, {-34, -70}, {-6, -70.5}, {6, -62}};
  for (size_t i = 0; i + 1 < lipEdge.size(); i++) {
    const Pr a = lipEdge[i], b = lipEdge[i + 1];
    beamAt({a[0], a[1], LIP - 0.9}, {b[0], b[1], LIP - 0.9}, 0.9, PALE, 0.9);
  }
  prismP({{-44, -62}, {-44, -70}, {-6, -71}, {8, -60}, {8, -52}, {-40, -60}}, 10, LIP, PALE, CONCRETE);
  tag = FIXED;  // philharmonie.ts:327
  tag = MIRROR;
  std::vector<V3> EAVE = {{-54, -37, 34}, {-58, -30, 32}, {-58, 24, 32}, {-48, 40, 30}, {-30, 54, 26}, {-14, 68, 19}, {-4, 78, 14}, {8, 85, 12},
    {17, 82, 12.5}, {21, 60, 20}, {22, 30, 29}, {22, -30, 33}, {19, -36, 34}};
  EAVE.push_back(alongH(40, -HALF, 35));
  EAVE.push_back(alongH(-12, -HALF, 35));
  EAVE.push_back({-46, -52, 34});
  EAVE.push_back({-50, -45, 34});
  const std::vector<V3> SUMMIT = {{-30, -30, 36.8}, {12, -30, 36.8}, {18, -8, 37}, {10, 12, 36.6}, {-14, 16, 36.5}, {-34, 2, 36.4}};
  loft(EAVE, SUMMIT, TILE, 0);
  poly(SUMMIT, tone(TILE, 1.02), {-8, -8, -1000});
  auto eaveLo = [&](double e, double n) -> double { return (e < -50 || (n < -28 && e < -28)) ? GAP_H : 10; };  // philharmonie.ts:350
  auto eaveHi = [&](double e, double n) -> double {
    V3 best = EAVE[0];
    for (const V3& v : EAVE) if (jsHypot({v[0] - e, v[1] - n}) < jsHypot({best[0] - e, best[1] - n})) best = v;
    return best[2];
  };
  for (size_t i = 0; i < EAVE.size(); i++) {
    if (i == 13) continue;
    const V3 a = EAVE[i], b = EAVE[(i + 1) % EAVE.size()];
    mottled({{{a[0], a[1], eaveLo(a[0], a[1])}, {b[0], b[1], eaveLo(b[0], b[1])}, {b[0], b[1], eaveHi(b[0], b[1])}, {a[0], a[1], eaveHi(a[0], a[1])}}}, TILE, {-8, -8, 20}, 5, 0.04);
    if (eaveLo(a[0], a[1]) > 10 || eaveLo(b[0], b[1]) > 10) {
      tag = GLAZED;
      poly({{a[0], a[1], 10}, {b[0], b[1], 10}, {b[0], b[1], eaveLo(b[0], b[1])}, {a[0], a[1], eaveLo(a[0], a[1])}}, GLASS, {-8, -8, 20});
      tag = MIRROR;
    }
  }
  auto slopeH = [](double n) -> double { return 36.8 - jsMax(0, n - 16) * 0.36; };  // philharmonie.ts:372
  for (int i = 0; i < 6; i++) {
    const Pr base{-24 + 7.2 * i, 46 + 2.4 * i};
    const Pr tip{base[0] - 13, base[1] + 22.5};
    const Pr side{0.866 * 3.0, 0.5 * 3.0};
    const double hb = slopeH(base[1]), ht = slopeH(tip[1]);
    const V3 ridge0{base[0], base[1], hb + 2.6}, ridge1{tip[0], tip[1], ht + 2.6};
    const V3 inside{(base[0] + tip[0]) / 2, (base[1] + tip[1]) / 2, (hb + ht) / 2 - 2};
    poly({{base[0] + side[0], base[1] + side[1], hb - 0.5}, {tip[0] + side[0], tip[1] + side[1], ht - 0.5}, ridge1, ridge0}, tone(TILE, 1.06), inside);
    poly({{base[0] - side[0], base[1] - side[1], hb - 0.5}, {tip[0] - side[0], tip[1] - side[1], ht - 0.5}, ridge1, ridge0}, tone(TILE, 0.9), inside);
    poly({{base[0] + side[0], base[1] + side[1], hb - 0.5}, {base[0] - side[0], base[1] - side[1], hb - 0.5}, ridge0}, tone(TILE, 0.95), inside);
  }
  tag = FIXED;  // philharmonie.ts:386
  prismP({{-61, -40}, {-57, -40}, {-57, 26}, {-50, 38}, {-44, 46}, {-36, 52}, {-46, 58}, {-56, 48}, {-65, 40}, {-71, 33}, {-70, -10}}, 10, 10.9, PALE, CONCRETE);
  prismP({{-57, 26}, {-50, 38}, {-44, 46}, {-36, 52}, {-40, 60}, {-50, 54}, {-58, 46}, {-64, 36}}, 10.9, 20, GLASS, std::nullopt);
  prismP({{-57, 26}, {-50, 38}, {-44, 46}, {-36, 52}, {-40, 60}, {-50, 54}, {-58, 46}, {-64, 36}}, 20, 21.2, PALE, CONCRETE);
  prismP({{-66, 6}, {-61, 8}, {-60, 40}, {-65, 38}}, 10.9, [](double, double n) { return 11.2 + (n - 6) * 0.28; }, CONCRETE, CONCRETE);
  prismP({{22, -36}, {29, -36}, {29, 40}, {20, 52}, {18, 52}}, 10, 18.2, GLASS, std::nullopt);
  prismP({{22, -36}, {29.5, -36}, {29.5, 40}, {20, 52}, {18, 52}}, 18.2, 19.4, PALE, CONCRETE);
  prismP({{-25.3, 76}, {23.4, 75.7}, {16.8, 104.3}, {-11, 87.1}}, BASE, 6, GLASS, CONCRETE);
  auto H = [&](double s) -> double { return topH(s); };  // philharmonie.ts:400 the slab (the blade)
  const Pr EAR_TOP{-60, -61};
  const Pr lobeNW0{-45.5, -54.5}, lobeNW1 = EAR_TOP;
  const std::vector<V3> TOP = {alongH(-20, HALF, H(-20)), alongH(S_E, HALF, H(S_E)), alongH(S_E, -HALF, H(S_E)), alongH(6, -HALF, H(6)),
    {lobeNW0[0], lobeNW0[1], H(sOf(lobeNW0[0], lobeNW0[1]))}, {EAR_TOP[0], EAR_TOP[1], H(sOf(EAR_TOP[0], EAR_TOP[1]))}};
  const V3 inSlab = [&] { const Pr p = along(10, 0); return V3{p[0], p[1], 40}; }();
  poly(TOP, PALE, {inSlab[0], inSlab[1], 0});
  prismP({along(-30, -1.6), along(62, -1.6), along(62, 1.6), along(-30, 1.6)}, [&](double e, double n) { return H(sOf(e, n)) + 0.02; }, [&](double e, double n) { return H(sOf(e, n)) + 0.5; }, SOLAR, SOLAR);
  tag = MIRROR;
  const double LEAN = 0.18;  // philharmonie.ts:414
  auto frontTop = [&](double s) -> V3 { return alongH(s, HALF, H(s)); };
  auto frontBot = [&](double s) -> V3 {
    if (s < -20) return alongH(s, HALF + 3.5, 0);
    if (s <= 22) { const double h = VISOR_TOP - 0.2; return alongH(s, HALF + (H(s) - h) * LEAN, h); }
    const double h = 34.4 - (s - 22) * (7.4 / (S_E - 22));
    return alongH(s, HALF + (H(s) - h) * LEAN, h);
  };
  {
    const double ss[3][2] = {{-20, 22}, {22, 44}, {44, S_E}};
    for (const auto& sp : ss) mottled({{frontBot(sp[0]), frontBot(sp[1]), frontTop(sp[1]), frontTop(sp[0])}}, TILE_DARK, inSlab, 4, 0.006);
  }
  auto panelFoot = [&](double s) -> V3 { return alongH(s, HALF + 3.5, 0); };  // philharmonie.ts:426
  const double EAR_H = 24;
  const V3 earEdge = alongH(S_W, HALF + 3.5 * (1 - EAR_H / H(S_W)), EAR_H);
  const V3 earTopV{EAR_TOP[0], EAR_TOP[1], H(sOf(EAR_TOP[0], EAR_TOP[1]))};
  mottled({{panelFoot(S_W), panelFoot(-20), frontTop(-20), earEdge}}, TILE_DARK, inSlab, 4, 0.006);
  poly({frontTop(-20), earEdge, earTopV}, tone(TILE_DARK, 0.9), inSlab);
  poly({frontTop(-20), earTopV, alongH(-20, HALF - 1, H(-20))}, PALE, {inSlab[0], inSlab[1], 0});
  poly({frontTop(-20), panelFoot(-20), alongH(-20, HALF + 1.6, 0)}, tone(TILE_DARK, 0.85), alongH(-30, HALF + 2, 20));
  mottled({{alongH(6, -HALF, 30), alongH(S_E, -HALF, 27), alongH(S_E, -HALF, H(S_E)), alongH(6, -HALF, H(6))}}, TILE_DARK, inSlab, 4, 0.006);
  const double NW_FOOT = 11;
  const V3 lobe0{lobeNW0[0], lobeNW0[1], H(sOf(lobeNW0[0], lobeNW0[1]))}, lobe1{lobeNW1[0], lobeNW1[1], H(sOf(lobeNW1[0], lobeNW1[1]))};
  mottled({{{-51, -43, NW_FOOT}, {-61, -51, NW_FOOT}, lobe1, lobe0}}, TILE_DARK, inSlab, 4, 0.006);
  poly({{-51, -43, NW_FOOT}, {-61, -51, NW_FOOT}, alongH(S_W, -1.5, NW_FOOT), alongH(6, -HALF, NW_FOOT)}, tone(TILE_DARK, 0.75), {inSlab[0], inSlab[1], 60});
  poly({{-49.2, -43.1, GAP_H}, {-51, -43, GAP_H}, lobe0, alongH(6, -HALF, H(6)), alongH(6, -HALF, GAP_H)}, TILE_DARK, inSlab);
  poly({{-51, -43, NW_FOOT}, {-49.2, -43.1, NW_FOOT}, {-49.2, -43.1, GAP_H}, {-51, -43, GAP_H}}, TILE_DARK, inSlab);
  poly({frontBot(S_W), earEdge, earTopV, {-61, -51, NW_FOOT}, alongH(S_W, -1.5, NW_FOOT)}, TILE_DARK, inSlab);
  poly({frontBot(S_E), frontTop(S_E), alongH(S_E, -HALF, H(S_E)), alongH(S_E, -HALF, 27)}, TILE_DARK, inSlab);
  {
    const double ss[2][2] = {{22, 44}, {44, S_E}};  // philharmonie.ts:449
    for (const auto& sp : ss) poly({frontBot(sp[0]), frontBot(sp[1]), alongH(sp[1], -HALF, frontBot(sp[1])[2]), alongH(sp[0], -HALF, frontBot(sp[0])[2])}, tone(TILE_DARK, 0.7), inSlab);
  }
  // philharmonie.ts:455 the eye
  auto foot = [&](double s) -> Pr { return along(s, HALF + 1.6); };
  auto frontBotH = [&](double s) -> double { return s <= 22 ? 34.4 : 34.4 - (s - 22) * (7.4 / (S_E - 22)); };
  const double LIP_T = 3.0;
  auto lipQ = [&](double s, double h) -> double { return HALF + (H(s) - h) * LEAN + 0.5; };
  const double LIP_D = 4.5;
  auto upperTop = [&](double s) -> double { return s <= 46 ? frontBotH(s) : frontBotH(46) - (s - 46) * ((frontBotH(46) - 22) / 15); };
  auto lowerTop = [&](double s) -> double { return s <= 50 ? 14.5 + (s - 5) * ((frontBotH(50) - 14.5) / 45) : frontBotH(s); };
  auto lipRun = [&](double s0, double s1, const std::function<double(double)>& top, const Rgb& colour, bool mottle) {  // philharmonie.ts:471
    auto pt = [&](double s, double h, double dq) -> V3 { return alongH(s, lipQ(s, h) - dq, h); };
    const double h0 = top(s0), h1 = top(s1);
    const std::array<V3, 4> f = {{pt(s0, h0 - LIP_T, 0), pt(s1, h1 - LIP_T, 0), pt(s1, h1, 0), pt(s0, h0, 0)}};
    const std::array<V3, 4> b = {{pt(s0, h0 - LIP_T, LIP_D), pt(s1, h1 - LIP_T, LIP_D), pt(s1, h1, LIP_D), pt(s0, h0, LIP_D)}};
    const V3 mid{(f[0][0] + b[2][0]) / 2, (f[0][1] + b[2][1]) / 2, (h0 + h1) / 2 - LIP_T / 2};
    if (mottle) mottled(f, colour, mid, 4, 0.006); else poly({f[0], f[1], f[2], f[3]}, colour, mid);
    poly({b[0], b[1], b[2], b[3]}, colour, mid);
    poly({f[3], f[2], b[2], b[3]}, tone(colour, 1.08), mid);
    poly({f[0], f[1], b[1], b[0]}, tone(colour, 0.7), mid);
    poly({f[0], f[3], b[3], b[0]}, colour, mid);
    poly({f[1], f[2], b[2], b[1]}, colour, mid);
  };
  auto canopyTop = [&](double e, double n) -> double {  // philharmonie.ts:490
    const double s = sOf(e, n), q = qOf(e, n);
    return frontBotH(s) - 0.1 - jsMax(0, q - HALF - 1.6) * (0.1 + jsMax(0, jsMin(s, 40)) * 0.005);
  };
  tag = MIRROR;
  const std::vector<Pr> CANOPY_W = {foot(-20), foot(6), {-4, -65.5}, {-14, -67.5}, {-24, -67}, {-34, -65.5}, {-41, -63.5}};
  prismP(CANOPY_W, [&](double e, double n) { return canopyTop(e, n) - 2.4; }, canopyTop, tone(PALE, 0.9), tone(TILE, 1.04), tone(PALE, 0.8));
  tag = MIRROR;
  const std::vector<Pr> CANOPY_E = {foot(5), foot(46), along(46, 7.5), along(38, 13), along(28, 16.5), {3, -61}, {-4, -65.5}};
  prismP(CANOPY_E, [&](double e, double n) { return canopyTop(e, n) - LIP_T; }, canopyTop, TILE_DARK, tone(TILE, 1.04), tone(TILE_DARK, 0.7), 4);
  lipRun(46, 61, upperTop, TILE_DARK, true);
  lipRun(5, 50, lowerTop, TILE_DARK, true);
  lipRun(50, 62, lowerTop, TILE_DARK, true);
  auto leanPt = [&](double s, double h) -> V3 { return alongH(s, HALF + (H(s) - h) * LEAN, h); };
  poly({leanPt(46, frontBotH(46)), leanPt(61, frontBotH(61)), leanPt(61, upperTop(61))}, TILE_DARK, inSlab);
  tag = FIXED;  // philharmonie.ts:513
  auto back = [&](double s) -> Pr { return along(s, HALF - 9); };
  const std::vector<V3> hole = {v3(foot(-20), LIP), v3(foot(20), LIP), v3(foot(20), VISOR_BOT), v3(foot(-20), VISOR_BOT)};
  const V3 inHole = alongH(0, HALF - 4, 21);
  const double GAP_S = -11;
  const double LENS_E = 44;
  poly({v3(back(GAP_S), LIP), v3(back(LENS_E), LIP), v3(back(LENS_E), 34.4), v3(back(GAP_S), 34.4)}, VOID, alongH(0, HALF + 5, 21));
  poly({v3(back(-20), GAP_H), v3(back(GAP_S), GAP_H), v3(back(GAP_S), VISOR_BOT), v3(back(-20), VISOR_BOT)}, VOID, alongH(0, HALF + 5, 21));
  poly({v3(back(-20), GAP_H), v3(back(-20), VISOR_BOT), hole[3], v3(foot(-20), GAP_H)}, VOID, inHole);
  tag = MIRROR;
  poly({alongH(-20, HALF + 0.4, VISOR_BOT - 0.5), alongH(46, HALF + 0.4, VISOR_BOT - 0.5), alongH(46, HALF + 0.4, VISOR_TOP), alongH(-20, HALF + 0.4, VISOR_TOP)}, TILE_DARK, inHole);
  tag = FIXED;
  {
    const double ss[2][2] = {{-20, 22}, {22, LENS_E}};
    for (const auto& sp : ss) {
      const double s0 = sp[0], s1 = sp[1];
      poly({v3(back(s0), frontBotH(s0) - LIP_T), v3(back(s1), frontBotH(s1) - LIP_T), v3(foot(s1), frontBotH(s1) - LIP_T), v3(foot(s0), frontBotH(s0) - LIP_T)}, VOID, inHole);
    }
  }
  poly({v3(back(-20), LIP), v3(back(8), LIP), v3(foot(8), LIP), hole[0]}, tone(PALE, 0.7), inHole);
  tag = MIRROR;
  auto fp = [&](double s, double h) -> V3 { return alongH(s, HALF + 0.4, h); };  // philharmonie.ts:541
  poly({fp(-20, VISOR_BOT), fp(-20, 20), fp(-7, VISOR_BOT)}, TILE_DARK, alongH(0, HALF - 4, 21));
  tag = FIXED;
  const int waves = 3;  // philharmonie.ts:545
  const int segs = 18, arcs = 7;
  auto lensLo = [&](double s) -> double { return jsMax(LIP + 0.6, lowerTop(s) + 0.3); };
  auto lensHi = [&](double s) -> double { return frontBotH(s) - LIP_T - 0.3; };
  for (int w = 0; w < waves; w++) {
    auto pt = [&](int i, int k) -> V3 {
      const double t = (double)i / segs;
      const double s = GAP_S + (LENS_E - 1 - GAP_S) * t;
      const double y0 = lensLo(s) + ((double)w / waves) * (lensHi(s) - lensLo(s));
      const double y1 = lensLo(s) + ((double)(w + 1) / waves) * (lensHi(s) - lensLo(s));
      const double swell = jsSin(M_PI * std::pow(t, 0.85)) * (1 - 0.25 * w);
      const double a = ((double)k / arcs) * M_PI;
      const double h = y0 + (1 - jsCos(a)) / 2 * (y1 - y0);
      const double depth = HALF - 7.6 + jsSin(a) * 8.2 * swell;
      return alongH(s, depth, h);
    };
    for (int i = 0; i < segs; i++) {
      for (int k = 0; k < arcs; k++) {
        const Rgb tint = mix(CHROME_DARK, CHROME, std::pow(jsSin((k + 0.5) / arcs * M_PI), 0.45));
        poly({pt(i, k), pt(i + 1, k), pt(i + 1, k + 1), pt(i, k + 1)}, tint, alongH(0, HALF - 9.5, 22));
      }
    }
  }
  const std::vector<Pr> WEDGE = {along(5, 7), {36.5, -36.5}, {29, -27.5}, {24, -27.5}, along(44, -HALF + 0.5), along(5, -HALF + 0.5)};  // philharmonie.ts:570
  prismP(WEDGE, 10, [&](double e, double n) { return lowerTop(sOf(e, n)) - LIP_T - 0.3; }, GLASS, tone(TILE, 0.98));
  prismP({{26.9, -40.3}, {36.5, -36.5}, {29, -27.5}, {26, -27.5}, {34, -36}, {25.5, -39.5}}, 17.4, 18.5, PALE, CONCRETE);
  const V3 xa{37.4, -36.1, 20}, xb{30, -27.1, 10.8};
  const V3 xc{37.4, -36.1, 10.8}, xd{30, -27.1, 20};
  beamAt(xa, xb, 1.7, PALE, 1.3);
  beamAt(xc, xd, 1.7, PALE, 1.3);
  beamAt({6, -62, LIP - 0.9}, {36.5, -37, LIP - 0.5}, 1.0, PALE, 0.9);
  tag = TESSERA;  // philharmonie.ts:585 the ramps
  const Pr R_TIP{-20, -154}, R_L{-25, -86}, R_R{-6, -86};
  auto rampH = [&](double, double n) -> double { return jsMax(0.2, (n - R_TIP[1]) * (10.5 / (R_L[1] - R_TIP[1]))); };
  prismP({R_TIP, R_R, R_L}, BASE, rampH, CONCRETE, CONCRETE);
  {
    const Pr seg[2][2] = {{R_TIP, R_L}, {R_TIP, R_R}};
    for (const auto& ab : seg) {
      const Pr a = ab[0], b = ab[1];
      const double d = jsHypot({b[0] - a[0], b[1] - a[1]}), nx = -(b[1] - a[1]) / d * 0.35, nz = (b[0] - a[0]) / d * 0.35;
      prismP({{a[0] - nx, a[1] - nz}, {a[0] + nx, a[1] + nz}, {b[0] + nx, b[1] + nz}, {b[0] - nx, b[1] - nz}}, rampH, [&](double e, double n) { return rampH(e, n) + 1.2; }, PALE, PALE);
    }
  }
  prismP({{-40, -60}, {-40, -66}, {-6, -72}, {-6, -86}, {4, -86}, {4, -60}}, 10, [&](double e, double) { return jsMin(LIP, 11 + jsMax(0, -22 - e) * 0.09); }, CONCRETE, CONCRETE);
  for (double e : {-41.0, -30.0}) prismP({{e - 0.4, -100}, {e + 0.4, -100}, {e + 0.4, -70}, {e - 0.4, -70}}, 0, [](double, double n) { return 1.4 + (n + 100) * 0.05; }, PALE, PALE);
  poly({{-40.5, -70.5, 0}, {-30.5, -70.5, 0}, {-30.5, -70.5, 9.5}, {-40.5, -70.5, 9.5}}, VOID, {-35, -60, 5});
  const Pr L_TIP{-104, -90}, L_A{-37, -79}, L_B{-37, -72};  // philharmonie.ts:607
  auto leftH = [&](double e, double) -> double { return jsMax(0.2, (e - L_TIP[0]) * (LIP / (L_A[0] - L_TIP[0]))); };
  prismP({L_TIP, L_A, L_B}, [&](double e, double n) { return leftH(e, n) - 1.0; }, leftH, CONCRETE, CONCRETE, tone(CONCRETE, 0.8));
  {
    const Pr seg[2][2] = {{L_TIP, L_A}, {L_TIP, L_B}};
    for (const auto& ab : seg) {
      const Pr a = ab[0], b = ab[1];
      const double d = jsHypot({b[0] - a[0], b[1] - a[1]}), nx = -(b[1] - a[1]) / d * 0.3, nz = (b[0] - a[0]) / d * 0.3;
      prismP({{a[0] - nx, a[1] - nz}, {a[0] + nx, a[1] + nz}, {b[0] + nx, b[1] + nz}, {b[0] - nx, b[1] - nz}}, leftH, [&](double e, double n) { return leftH(e, n) + 1.1; }, PALE, PALE);
    }
  }
  for (double e : {-88.0, -72.0, -56.0}) prismP({{e - 0.5, -82.5}, {e + 0.5, -82.5}, {e + 0.5, -81.5}, {e - 0.5, -81.5}}, BASE, [&](double ee, double n) { return leftH(ee, n) - 1.0; }, CONCRETE, std::nullopt);
  // philharmonie.ts:619 the plaza, paved at street level (MeshBuilder::grounds)
  {
    std::vector<P2> g;
    for (const Pr& c : {along(-70, HALF + 2), along(72, HALF + 2), along(72, HALF + 97), along(-70, HALF + 97)}) {
      const V3 q = P(c[0], c[1], 0);
      g.push_back({q[0], q[2]});
    }
    out.grounds.push_back(g);
  }
  {
    const Pr gs[3][2] = {{{-40, -62}, {-33, -78}}, {{-33, -78}, {-25, -86}}, {{-6, -86}, {4, -74}}};
    for (const auto& ab : gs) {
      const Pr a = ab[0], b = ab[1];
      const double d = jsHypot({b[0] - a[0], b[1] - a[1]}), nx = -(b[1] - a[1]) / d * 0.35, nz = (b[0] - a[0]) / d * 0.35;
      prismP({{a[0] - nx, a[1] - nz}, {a[0] + nx, a[1] + nz}, {b[0] + nx, b[1] + nz}, {b[0] - nx, b[1] - nz}}, LIP, LIP + 1.1, PALE, PALE);
    }
  }
  prismP({{-62, -40}, {-57, -40}, {-57, 0}, {-62, 0}}, 0, [](double, double n) { return jsMax(0.3, (n + 40) * 0.24); }, CONCRETE, CONCRETE);
  (void)beam1;
}

inline bool philhHas(const std::string& k) { return k == "philharmonie"; }
inline bool philhBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "philharmonie") philharmonie(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
