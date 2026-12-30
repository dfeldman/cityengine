// lmT14: paris/museums/philharmonie.ts (philharmonie), corrected here on 2026-12-30 from IGN's lidar and the architect's models: it no longer matches the TypeScript. `// philharmonie.ts:N` tags. Names in geo::lmt14. out.grounds is real.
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
inline const Rgb TILE{0.56, 0.56, 0.56}, TILE_DARK{0.40, 0.40, 0.41}, PAVE{0.55, 0.54, 0.52}, PALE{0.72, 0.72, 0.70}, CONCRETE{0.68, 0.66, 0.62}, GLASS{0.12, 0.14, 0.16}, VOID{0.05, 0.05, 0.06};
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
  bool chrome = false;   // MIRROR faces: the bird-shaped tiles (uv.x -40), or the hall's smooth steel (-70)
  const std::array<V2, 4> UV_TILES = {{{-40, 0}, {-40, 0}, {-40, 0}, {-40, 0}}}, UV_CHROME = {{{-70, 0}, {-70, 0}, {-70, 0}, {-70, 0}}};
  std::vector<std::array<V3, 3>> roof;   // the hill's facets, for what lies on them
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
      out.quad({{PV(pts[0]), PV(pts[i]), PV(pts[i + 1]), PV(pts[i + 1])}}, n, tag != MIRROR ? UVQ : chrome ? UV_CHROME : UV_TILES, colour, tag);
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
    auto tri = [&](const V3& p, const V3& q, const V3& r) { roof.push_back({p, q, r}); poly({p, q, r}, tone(colour, 1 + (hash(k++, 3) - 0.5) * 2 * jitter), below); };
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
  const double S_W = -35.5, S_E = 65;   // (lidar, 2026-12-30: the west tip at (-55, -62))
  const double HALF = 3.4, FLARE = 0.3;
  auto backQ = [](double s) -> double { return -jsMax(0.2, jsMin(4, 4 - (s - 6) * 0.065)); };   // the back face: 4 m behind the axis, closing on it eastward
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
  const std::vector<Pr> DECK = {{-46, -62}, {-23, -81}, {-15, -87}, {-4, -83}, {2, -86}, {2, -57}, {-40, -60}};
  prismP(DECK, BASE, LIP - 0.06, GLASS, PAVE);
  const std::vector<Pr> lipEdge = {{-46, -62}, {-23, -81}, {-15, -87}, {-4, -83}, {2, -86}};
  for (size_t i = 0; i + 1 < lipEdge.size(); i++) {
    const Pr a = lipEdge[i], b = lipEdge[i + 1];
    beamAt({a[0], a[1], LIP - 0.9}, {b[0], b[1], LIP - 0.9}, 0.9, PALE, 0.9);
  }
  prismP({{-45, -62}, {-36, -69.5}, {-6, -71}, {8, -60}, {8, -52}, {-40, -60}}, 10, LIP, PALE, PAVE);
  tag = FIXED;  // philharmonie.ts:327
  tag = MIRROR;
  std::vector<V3> EAVE = {{-54, -37, 34}, {-58, -30, 32}, {-58, 30, 32}, {-46, 41.5, 30}, {-30, 54, 26}, {-16, 64.5, 20}, {-6, 72, 14.5},
    {15.5, 101, 6.4}, {19.5, 59, 18.5}, {21.5, 45, 23}, {24.5, 14, 31.5}, {26.5, 0, 34}, {27, -30, 30.5}, {25.5, -34, 32}};
  EAVE.push_back(alongH(40, backQ(40), 35));
  EAVE.push_back(alongH(-12, backQ(-12), 35));
  EAVE.push_back({-46, -52, 34});
  EAVE.push_back({-50, -45, 34});
  const std::vector<V3> SUMMIT = {{-30, -30, 36.8}, {12, -30, 36.8}, {18, -8, 37}, {10, 12, 36.6}, {-14, 16, 36.5}, {-34, 2, 36.4}};
  loft(EAVE, SUMMIT, TILE, 0);
  poly(SUMMIT, tone(TILE, 1.02), {-8, -8, -1000});
  auto eaveLo = [&](double e, double n) -> double { return (e < -50 || (n < -28 && e < -28)) ? GAP_H : n > 60 ? 4 : 10; };  // philharmonie.ts:350
  auto eaveHi = [&](double e, double n) -> double {
    V3 best = EAVE[0];
    for (const V3& v : EAVE) if (jsHypot({v[0] - e, v[1] - n}) < jsHypot({best[0] - e, best[1] - n})) best = v;
    return best[2];
  };
  for (size_t i = 0; i < EAVE.size(); i++) {
    if (i == 14) continue;
    const V3 a = EAVE[i], b = EAVE[(i + 1) % EAVE.size()];
    mottled({{{a[0], a[1], eaveLo(a[0], a[1])}, {b[0], b[1], eaveLo(b[0], b[1])}, {b[0], b[1], eaveHi(b[0], b[1])}, {a[0], a[1], eaveHi(a[0], a[1])}}}, TILE, {-8, -8, 20}, 5, 0.04);
    if (eaveLo(a[0], a[1]) > 10 || eaveLo(b[0], b[1]) > 10) {
      tag = GLAZED;
      poly({{a[0], a[1], 10}, {b[0], b[1], 10}, {b[0], b[1], eaveLo(b[0], b[1])}, {a[0], a[1], eaveLo(a[0], a[1])}}, GLASS, {-8, -8, 20});
      tag = MIRROR;
    }
  }
  // the pleats of the north slope: one folded strip, back and forth from edge to edge (aerial photograph, lidar)
  auto roofH = [&](double e, double n) -> double {
    for (const auto& t : roof) {
      const double d = (t[1][1] - t[2][1]) * (t[0][0] - t[2][0]) + (t[2][0] - t[1][0]) * (t[0][1] - t[2][1]);
      if (std::fabs(d) < 1e-9) continue;
      const double u = ((t[1][1] - t[2][1]) * (e - t[2][0]) + (t[2][0] - t[1][0]) * (n - t[2][1])) / d, v = ((t[2][1] - t[0][1]) * (e - t[2][0]) + (t[0][0] - t[2][0]) * (n - t[2][1])) / d;
      if (u > -1e-4 && v > -1e-4 && u + v < 1.0001) return u * t[0][2] + v * t[1][2] + (1 - u - v) * t[2][2];
    }
    return -1;
  };
  const double PLEAT_W = 1.5, PLEAT_H = 1.3;   // half a fold's width, how proud it stands
  const std::vector<Pr> PLEATS = {{-31, 51.5}, {3, 52.5}, {-24, 57.5}, {12, 55.5}, {-17, 62}, {17, 61.5}, {-7, 70}, {16.5, 69.6}, {-1.4, 75}, {15.5, 76}, {4, 81}, {15, 82}, {9, 88}, {15, 89}};
  for (size_t i = 0; i + 1 < PLEATS.size(); i++) {
    const Pr a = PLEATS[i], b = PLEATS[i + 1];
    const double len = jsHypot({b[0] - a[0], b[1] - a[1]}), ox = -(b[1] - a[1]) / len * PLEAT_W, oy = (b[0] - a[0]) / len * PLEAT_W;
    for (int k = 0; k < 5; k++) {
      auto at = [&](double t, double side) -> V3 { const double e = a[0] + (b[0] - a[0]) * t + ox * side, n = a[1] + (b[1] - a[1]) * t + oy * side, h = roofH(e, n); return {e, n, h < 0 ? -1 : h + (side == 0 ? PLEAT_H : -0.15)}; };
      const double t0 = k / 5.0, t1 = (k + 1) / 5.0;
      const V3 r0 = at(t0, 0), r1 = at(t1, 0);
      if (r0[2] < 0 || r1[2] < 0) continue;
      for (double side : {1.0, -1.0}) {
        const V3 f0 = at(t0, side), f1 = at(t1, side);
        if (f0[2] < 0 || f1[2] < 0) continue;
        poly({f0, f1, r1, r0}, tone(TILE, side > 0 ? 1.3 : 0.85), {r0[0], r0[1], r0[2] - 50});
      }
    }
  }
  tag = FIXED;  // philharmonie.ts:386
  prismP({{-61, -40}, {-57, -40}, {-57, 26}, {-50, 38}, {-44, 46}, {-36, 52}, {-46, 58}, {-56, 48}, {-65, 40}, {-71, 33}, {-70, -10}}, 10, 10.9, PALE, CONCRETE);
  prismP({{-57, 26}, {-50, 38}, {-44, 46}, {-36, 52}, {-40, 60}, {-50, 54}, {-58, 46}, {-64, 36}}, 10.9, 20, GLASS, std::nullopt);
  prismP({{-57, 26}, {-50, 38}, {-44, 46}, {-36, 52}, {-40, 60}, {-50, 54}, {-58, 46}, {-64, 36}}, 20, 21.2, PALE, CONCRETE);
  prismP({{-66, 6}, {-61, 8}, {-60, 40}, {-65, 38}}, 10.9, [](double, double n) { return 11.2 + (n - 6) * 0.28; }, CONCRETE, CONCRETE);
  prismP({{24, 9}, {29, 4}, {29, 40}, {20, 52}, {18, 52}}, 10, 18.2, GLASS, std::nullopt);
  prismP({{24, 9}, {29.5, 4}, {29.5, 40}, {20, 52}, {18, 52}}, 18.2, 19.4, PALE, CONCRETE);
  prismP({{-25.3, 76}, {23.4, 75.7}, {16.8, 104.3}, {-11, 87.1}}, BASE, 5.6, GLASS, CONCRETE);
  auto H = [&](double s) -> double { return topH(s); };  // philharmonie.ts:400 the slab (the blade)
  const Pr EAR_TOP{-55.5, -60.5};
  const Pr lobeNW0{-45.5, -54.5}, lobeNW1 = EAR_TOP;
  const std::vector<V3> TOP = {alongH(-20, HALF, H(-20)), alongH(S_E, HALF, H(S_E)), alongH(S_E, backQ(S_E), H(S_E)), alongH(6, backQ(6), H(6)),
    {lobeNW0[0], lobeNW0[1], H(sOf(lobeNW0[0], lobeNW0[1]))}, {EAR_TOP[0], EAR_TOP[1], H(sOf(EAR_TOP[0], EAR_TOP[1]))}};
  const V3 inSlab = [&] { const Pr p = along(10, 0); return V3{p[0], p[1], 40}; }();
  poly(TOP, PALE, {inSlab[0], inSlab[1], 0});
  prismP({along(-30, -1.6), along(62, 0.9), along(62, 2.6), along(-30, 1.6)}, [&](double e, double n) { return H(sOf(e, n)) + 0.02; }, [&](double e, double n) { return H(sOf(e, n)) + 0.5; }, SOLAR, SOLAR);
  tag = MIRROR;
  const double LEAN = 0.05;  // philharmonie.ts:414
  auto frontTop = [&](double s) -> V3 { return alongH(s, HALF, H(s)); };
  auto frontBot = [&](double s) -> V3 {
    if (s < -20) return alongH(s, HALF + FLARE, 0);
    if (s <= 22) { const double h = VISOR_TOP - 0.2; return alongH(s, HALF + (H(s) - h) * LEAN, h); }
    const double h = 34.4 - (s - 22) * (7.4 / (S_E - 22));
    return alongH(s, HALF + (H(s) - h) * LEAN, h);
  };
  {
    const double ss[3][2] = {{-20, 22}, {22, 44}, {44, S_E}};
    for (const auto& sp : ss) mottled({{frontBot(sp[0]), frontBot(sp[1]), frontTop(sp[1]), frontTop(sp[0])}}, TILE_DARK, inSlab, 4, 0.006);
  }
  auto panelFoot = [&](double s) -> V3 { return alongH(s, HALF + FLARE, 0); };  // philharmonie.ts:426
  const double EAR_H = 24;
  const V3 earEdge = alongH(S_W, HALF + FLARE * (1 - EAR_H / H(S_W)), EAR_H);
  const V3 earTopV{EAR_TOP[0], EAR_TOP[1], H(sOf(EAR_TOP[0], EAR_TOP[1]))};
  mottled({{panelFoot(S_W), panelFoot(-20), frontTop(-20), earEdge}}, TILE_DARK, inSlab, 4, 0.006);
  poly({frontTop(-20), earEdge, earTopV}, tone(TILE_DARK, 0.9), inSlab);
  poly({frontTop(-20), earTopV, alongH(-20, HALF - 1, H(-20))}, PALE, {inSlab[0], inSlab[1], 0});
  poly({frontTop(-20), panelFoot(-20), alongH(-20, HALF + 1.6, 0)}, tone(TILE_DARK, 0.85), alongH(-30, HALF + 2, 20));
  mottled({{alongH(6, backQ(6), 30), alongH(S_E, backQ(S_E), 27), alongH(S_E, backQ(S_E), H(S_E)), alongH(6, backQ(6), H(6))}}, TILE_DARK, inSlab, 4, 0.006);
  const double NW_FOOT = 11;
  const V3 lobe0{lobeNW0[0], lobeNW0[1], H(sOf(lobeNW0[0], lobeNW0[1]))}, lobe1{lobeNW1[0], lobeNW1[1], H(sOf(lobeNW1[0], lobeNW1[1]))};
  mottled({{{-51, -43, NW_FOOT}, {-58, -54, NW_FOOT}, lobe1, lobe0}}, TILE_DARK, inSlab, 4, 0.006);
  poly({{-51, -43, NW_FOOT}, {-58, -54, NW_FOOT}, alongH(S_W, -1.0, NW_FOOT), alongH(6, backQ(6), NW_FOOT)}, tone(TILE_DARK, 0.75), {inSlab[0], inSlab[1], 60});
  poly({{-49.2, -43.1, GAP_H}, {-51, -43, GAP_H}, lobe0, alongH(6, backQ(6), H(6)), alongH(6, backQ(6), GAP_H)}, TILE_DARK, inSlab);
  poly({{-51, -43, NW_FOOT}, {-49.2, -43.1, NW_FOOT}, {-49.2, -43.1, GAP_H}, {-51, -43, GAP_H}}, TILE_DARK, inSlab);
  poly({frontBot(S_W), earEdge, earTopV, {-58, -54, NW_FOOT}, alongH(S_W, -1.0, NW_FOOT)}, TILE_DARK, inSlab);
  poly({frontBot(S_E), frontTop(S_E), alongH(S_E, backQ(S_E), H(S_E)), alongH(S_E, backQ(S_E), 27)}, TILE_DARK, inSlab);
  {
    const double ss[2][2] = {{22, 44}, {44, S_E}};  // philharmonie.ts:449
    for (const auto& sp : ss) poly({frontBot(sp[0]), frontBot(sp[1]), alongH(sp[1], backQ(sp[1]), frontBot(sp[1])[2]), alongH(sp[0], backQ(sp[0]), frontBot(sp[0])[2])}, tone(TILE_DARK, 0.7), inSlab);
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
  // (the architect's model: one swollen body, its ripples running along it, not separate shelves)
  auto lensLo = [&](double s) -> double { return jsMax(LIP + 0.1, lowerTop(s) - 0.4); };
  auto lensHi = [&](double s) -> double { return frontBotH(s) - LIP_T + 0.2; };
  // place(t, v): a point of the unswollen face and the way out of it; out_ is how far it stands proud
  auto swollen = [&](int nt, int nv, double ripple, const std::function<V3(double, double, double)>& place, const std::function<double(double, double)>& body) {
    auto at = [&](double t, double v) -> V3 {
      const double r = std::sin(2 * M_PI * (3.2 * v - 0.9 * t + 0.22 * std::sin(5.0 * t + 2.0))) + 0.45 * std::sin(2 * M_PI * (5.3 * v + 1.3 * t));
      return place(t, v, body(t, v) + ripple * r * std::sin(M_PI * jsMin(1, jsMax(0, v))));
    };
    auto normal = [&](double t, double v) -> V3 {
      const V3 a = at(t - 0.004, v), b = at(t + 0.004, v), c = at(t, jsMax(0.001, v - 0.01)), d = at(t, jsMin(0.999, v + 0.01)), o = place(t, v, 1), i = place(t, v, 0);
      const V3 p{b[0] - a[0], b[1] - a[1], b[2] - a[2]}, q{d[0] - c[0], d[1] - c[1], d[2] - c[2]};
      V3 n{p[1] * q[2] - p[2] * q[1], p[2] * q[0] - p[0] * q[2], p[0] * q[1] - p[1] * q[0]};
      const double l = jsMax(1e-9, jsHypot({n[0], n[1], n[2]})), side = n[0] * (o[0] - i[0]) + n[1] * (o[1] - i[1]) + n[2] * (o[2] - i[2]) < 0 ? -1 : 1;
      return Fn({n[0] / l * side, n[1] / l * side, n[2] / l * side});
    };
    for (int i = 0; i < nt; i++) for (int k = 0; k < nv; k++) {
      const double t0 = (double)i / nt, t1 = (double)(i + 1) / nt, v0 = (double)k / nv, v1 = (double)(k + 1) / nv;
      const V3 n[4] = {normal(t0, v0), normal(t1, v0), normal(t1, v1), normal(t0, v1)};
      const size_t first = out.normals.size();
      out.quad({{PV(at(t0, v0)), PV(at(t1, v0)), PV(at(t1, v1)), PV(at(t0, v1))}}, normal((t0 + t1) / 2, (v0 + v1) / 2), UV_CHROME, CHROME, MIRROR);
      for (int c = 0; c < 4; c++) for (int x = 0; x < 3; x++) out.normals[first + c * 3 + x] = n[c][x];
    }
  };
  swollen(44, 22, 0.75, [&](double t, double v, double proud) -> V3 {
    const double s = GAP_S + (LENS_E - 1 - GAP_S) * t, lo = lensLo(s), top = jsMin(1, t / 0.42), hi = lo + (lensHi(s) - lo) * (0.12 + 0.88 * std::sin(top * M_PI / 2));
    return alongH(s, HALF - 8.2 + proud, lo + (hi - lo) * v);
  }, [](double t, double v) { return 8.6 * std::pow(std::sin(M_PI * std::pow(jsMin(0.999, jsMax(0.001, t)), 0.8)), 0.6) * std::pow(jsMax(0, std::sin(M_PI * (0.06 + 0.88 * v))), 0.7); });
  // the west flank: the same skin between the roof's overhang and the terrace
  swollen(36, 14, 0.5, [&](double t, double v, double proud) -> V3 { const double n = -36 + 62 * t; return {-57.1 - 0.6 * std::sin(M_PI * jsMin(1, jsMax(0, t * 1.2))) - proud, n, 10.9 + 15.2 * v}; },
    [](double t, double v) { return 2.6 * std::pow(std::sin(M_PI * jsMin(0.999, jsMax(0.001, t))), 0.5) * std::pow(jsMax(0, std::sin(M_PI * (0.05 + 0.9 * v))), 0.7); });
  tag = MIRROR;   // ... and the roof's edge standing out over it, a thick tiled band
  prismP({{-54, -37}, {-55, -37}, {-59, -28}, {-60.6, -3}, {-59.6, 27}, {-57.5, 27}, {-57.5, -28}}, 26, 28.4, tone(TILE, 1.1), tone(TILE, 1.0), tone(TILE_DARK, 0.7));
  tag = FIXED;
  const std::vector<Pr> WEDGE = {along(5, 7), {36.5, -36.5}, {29, -27.5}, {24, -27.5}, along(44, -HALF + 0.5), along(5, -HALF + 0.5)};  // philharmonie.ts:570
  prismP(WEDGE, 10, [&](double e, double n) { return lowerTop(sOf(e, n)) - LIP_T - 0.3; }, GLASS, tone(TILE, 0.98));
  prismP({{26.9, -40.3}, {36.5, -36.5}, {29, -27.5}, {26, -27.5}, {34, -36}, {25.5, -39.5}}, 17.4, 18.5, PALE, CONCRETE);
  const V3 xa{37.4, -36.1, 20}, xb{30, -27.1, 10.8};
  const V3 xc{37.4, -36.1, 10.8}, xd{30, -27.1, 20};
  beamAt(xa, xb, 1.7, PALE, 1.3);
  beamAt(xc, xd, 1.7, PALE, 1.3);
  beamAt({6, -62, LIP - 0.9}, {36.5, -37, LIP - 0.5}, 1.0, PALE, 0.9);
  tag = TESSERA;  // philharmonie.ts:585 the ramps
  // the main ramp (lidar and IGN's outline, 2026-12-30): from the deck south-east along the street, 32 m wide at its head,
  // to a point 120 m off; 9.4 m at the head, 4.7 at the point, where the street has risen to meet it
  auto rampN = [](double, double n) -> double {
    const double at[5][2] = {{-207, 4.8}, {-180, 5.8}, {-140, 7.2}, {-105, 8.2}, {-75, 9.4}};
    if (n <= at[0][0]) return at[0][1];
    for (int i = 0; i < 4; i++) if (n < at[i + 1][0]) return at[i][1] + (n - at[i][0]) * (at[i + 1][1] - at[i][1]) / (at[i + 1][0] - at[i][0]);
    return at[4][1];
  };
  auto step = [&](double e, double n) -> double { const double t = jsMax(0, jsMin(1, (e - 2) / 12)); return (LIP - 0.06) * (1 - t) + rampN(e, n) * t; };   // the deck falling to the ramp's head
  prismP({{2, -57}, {14, -51}, {14, -86}, {2, -86}}, BASE, step, PAVE, PAVE);
  prismP({{14, -51}, {27, -46}, {31.3, -75}, {14, -75}}, BASE, rampN, PAVE, PAVE);
  const double rows[7][3] = {{-75, 14, 31.3}, {-86, 14, 33}, {-105, 9.6, 35.9}, {-140, 25.5, 44.2}, {-180, 43.7, 54.5}, {-190, 48.3, 56}, {-207, 56, 56.3}};   // n, west edge, east edge
  for (int i = 0; i < 6; i++) prismP({{rows[i][1], rows[i][0]}, {rows[i][2], rows[i][0]}, {rows[i + 1][2], rows[i + 1][0]}, {rows[i + 1][1], rows[i + 1][0]}}, BASE, rampN, PAVE, PAVE);
  prismP({{2, -86}, {14, -86}, {9.6, -105}}, BASE, [&](double e, double n) { return n < -100 ? rampN(e, n) : step(e, n); }, PAVE, PAVE);
  auto parapet = [&](const Pr& a, const Pr& b, const Hf& h) {
    const double d = jsHypot({b[0] - a[0], b[1] - a[1]}), nx = -(b[1] - a[1]) / d * 0.35, nz = (b[0] - a[0]) / d * 0.35;
    prismP({{a[0] - nx, a[1] - nz}, {a[0] + nx, a[1] + nz}, {b[0] + nx, b[1] + nz}, {b[0] - nx, b[1] - nz}}, [h](double e, double n) { return h.f(e, n) - 0.5; }, [h](double e, double n) { return h.f(e, n) + 1.2; }, tone(PAVE, 1.1), tone(PAVE, 1.2));
  };
  parapet({2, -86}, {9.6, -105}, [&](double e, double n) { return n < -96 ? rampN(e, n) : step(2, n); });
  for (int i = 2; i < 6; i++) parapet({rows[i][1], rows[i][0]}, {rows[i + 1][1], rows[i + 1][0]}, rampN);
  parapet({27, -46}, {31.3, -75}, rampN);
  for (int i = 0; i < 6; i++) parapet({rows[i][2], rows[i][0]}, {rows[i + 1][2], rows[i + 1][0]}, rampN);
  // the short ramp down to the park from the deck's point
  prismP({{-24, -83}, {0, -86}, {-20, -98.5}, {-30, -94}}, BASE, [](double e, double) { return jsMax(1.5, 7.6 + e * 0.2); }, PAVE, PAVE);
  // the lower way in at the left, under the deck: its stone walls and the dark mouth
  for (double e : {-41.0, -30.0}) prismP({{e - 0.4, -100}, {e + 0.4, -100}, {e + 0.4, -75}, {e - 0.4, -75}}, 0, [](double, double n) { return 1.4 + (n + 100) * 0.05; }, PAVE, PAVE);
  poly({{-41, -66.4, 0}, {-30, -75.5, 0}, {-30, -75.5, 9.5}, {-41, -66.4, 9.5}}, VOID, {-30, -60, 5});
  const Pr L_TIP{-104, -90}, L_A{-29, -76.5}, L_B{-37, -70};  // philharmonie.ts:607
  auto leftH = [&](double e, double) -> double { return jsMax(0.2, (e - L_TIP[0]) * (LIP / (L_A[0] - L_TIP[0]))); };
  prismP({L_TIP, L_A, L_B}, [&](double e, double n) { return leftH(e, n) - 1.0; }, leftH, PAVE, PAVE, tone(PAVE, 0.8));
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
    const Pr gs[3][2] = {{{-46, -62}, {-23, -81}}, {{-23, -81}, {-15, -87}}, {{-15, -87}, {-4, -83}}};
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
