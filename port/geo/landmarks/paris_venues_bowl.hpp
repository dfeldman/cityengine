// landmarks/paris/venues/bowl.ts — the venues' shared kit, the part roland-garros/racecourses/parks/extras use: Sup, supR, supAt, quadN,
// band, disc, groundMid, LINE, CLAY, clayCourt. Line-by-line; `// bowl.ts:N`. Namespace geo::bowl_ts. (fin, evenly, footballPitch, grow, supRing
// are not ported: no placed builder of lmR21 uses them.)
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"

namespace geo {
namespace bowl_ts {
// bowl.ts:14
struct Sup { double a, b, n; };
// bowl.ts:19 — the superellipse's radius along the polar angle th
inline double supR(const Sup& s, double th) {
  const double c = std::fabs(jsCos(th)) / s.a;
  const double d = std::fabs(jsSin(th)) / s.b;
  return std::pow(std::pow(c, s.n) + std::pow(d, s.n), -1 / s.n);
}
// bowl.ts:24
inline V3 supAt(const Sup& s, double th, double y) {
  const double r = supR(s, th);
  return {jsCos(th) * r, y, jsSin(th) * r};
}
// bowl.ts:39 — a quad whose normal is worked out from its corners and turned to agree with `want`
inline void quadN(MeshBuilder& out, const std::array<V3, 4>& p, const V3& want, const Rgb& c, double tag = FIXED) {
  const double d1[3] = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
  const double d2[3] = {p[3][0] - p[1][0], p[3][1] - p[1][1], p[3][2] - p[1][2]};
  V3 n = {d1[1] * d2[2] - d1[2] * d2[1], d1[2] * d2[0] - d1[0] * d2[2], d1[0] * d2[1] - d1[1] * d2[0]};
  const double l = jsHypot({n[0], n[1], n[2]});
  if (l < 1e-9) return;
  n = {n[0] / l, n[1] / l, n[2] / l};
  if (n[0] * want[0] + n[1] * want[1] + n[2] * want[2] < 0) n = {-n[0], -n[1], -n[2]};
  out.quad(p, n, UVQ, c, tag);
}
// a number or a function of theta (bowl.ts:58 `number | ((th) => number)`)
struct YH {
  std::function<double(double)> f;
  YH(double v) : f([v](double) { return v; }) {}
  template <class F, class = decltype(std::declval<F>()(0.0))> YH(F fn) : f(fn) {}
};
struct BandOpts { int segs = 96; double th0 = 0; double th1 = 3.141592653589793 * 2; double tag = FIXED; };
// bowl.ts:56 — a band between two rings; face: 0 in, 1 out, 2 down, 3 up
enum Face { IN, OUT, DOWN, UP };
inline void band(MeshBuilder& out, const Sup& s0, const YH& y0, const Sup& s1, const YH& y1, Face face,
                 const std::function<Rgb(int, double)>& colour, const BandOpts& o = {}) {
  const int segs = o.segs;
  const double th0 = o.th0, th1 = o.th1;
  for (int i = 0; i < segs; i++) {  // bowl.ts:68
    const double ta = th0 + ((th1 - th0) * i) / segs;
    const double tb = th0 + ((th1 - th0) * (i + 1)) / segs;
    const double tm = (ta + tb) / 2;
    const std::array<V3, 4> p = {supAt(s0, ta, y0.f(ta)), supAt(s0, tb, y0.f(tb)), supAt(s1, tb, y1.f(tb)), supAt(s1, ta, y1.f(ta))};
    const double rx = jsCos(tm);
    const double rz = jsSin(tm);
    const V3 want = face == IN ? V3{-rx * 0.3, 1, -rz * 0.3} : face == OUT ? V3{rx, 0, rz} : face == UP ? V3{0, 1, 0} : V3{0, -1, 0};
    quadN(out, p, want, colour(i, tm), o.tag);
  }
}
// bowl.ts:90 — a filled superellipse at height y, facing up
inline void disc(MeshBuilder& out, const Sup& s, double y, const Rgb& c, int segs = 64, double tag = FIXED) {
  for (int i = 0; i < segs; i++) {
    const V3 a = supAt(s, ((double)i / segs) * 3.141592653589793 * 2, y);
    const V3 b = supAt(s, ((double)(i + 1) / segs) * 3.141592653589793 * 2, y);
    quadN(out, {{V3{0, y, 0}, a, b, V3{0, y, 0}}}, V3{0, 1, 0}, c, tag);
  }
}
// bowl.ts:148 — the ground at the middle of the model above its base; half a metre where the loader did not measure it
inline double groundMid(const Fit& fit) { return fit.groundAt ? fit.groundAt(0, 0) : 0.5; }
inline const Rgb LINE = {0.93, 0.94, 0.9};  // bowl.ts:150
inline const Rgb CLAY = {0.66, 0.3, 0.16};  // bowl.ts:195
inline const Rgb CLAY_DK = {0.58, 0.26, 0.14};
struct ClayOpts { bool net = true; bool brushed = true; };
// bowl.ts:203 — a clay court at (cx, cz) turned by ang
inline void clayCourt(MeshBuilder& out, double cx, double cz, double ang, double y, double hx, double hz, const ClayOpts& o = {}) {
  const double c = jsCos(ang);
  const double s = jsSin(ang);
  auto P = [&](double x, double yy, double z) -> V3 { return {cx + x * c - z * s, yy, cz + x * s + z * c}; };
  auto flat = [&](double x0, double z0, double x1, double z1, double yy, const Rgb& col) {
    quadN(out, {{P(x0, yy, z0), P(x1, yy, z0), P(x1, yy, z1), P(x0, yy, z1)}}, V3{0, 1, 0}, col);
  };
  flat(-hx, -hz, hx, hz, y, CLAY);
  if (o.brushed) for (double e : {-1.0, 1.0}) flat(e * 11.9 - 2.5, -4.6, e * 11.9 + 2.5, 4.6, y + 0.03, CLAY_DK);  // bowl.ts:213
  const double L = 11.885;
  const double W = 5.485;
  const double S = 4.115;
  const double w = 0.05;
  auto line = [&](double x0, double z0, double x1, double z1) {
    flat(jsMin(x0, x1) - w, jsMin(z0, z1) - w, jsMax(x0, x1) + w, jsMax(z0, z1) + w, y + 0.06, LINE);
  };
  line(-L, -W, L, -W); line(-L, W, L, W); line(-L, -S, L, -S); line(-L, S, L, S);  // bowl.ts:221
  line(-L, -W, -L, W); line(L, -W, L, W);
  line(-6.4, -S, -6.4, S); line(6.4, -S, 6.4, S); line(-6.4, 0, 6.4, 0);
  if (o.net) {  // bowl.ts:224
    const V3 n0 = P(0, y, -W - 0.9);
    const V3 n1 = P(0, y, W + 0.9);
    box(out, n0[0], y + 0.53, n0[2], 0.05, 0.53, 0.05, Rgb{0.2, 0.22, 0.2}, FIXED);
    box(out, n1[0], y + 0.53, n1[2], 0.05, 0.53, 0.05, Rgb{0.2, 0.22, 0.2}, FIXED);
    for (double f : {-1.0, 1.0}) {  // bowl.ts:229
      quadN(out, {{P(0.01 * f, y + 0.1, -W - 0.9), P(0.01 * f, y + 0.1, W + 0.9), P(0.01 * f, y + 0.9, W + 0.9), P(0.01 * f, y + 0.9, -W - 0.9)}}, V3{c * f, 0, s * f}, Rgb{0.12, 0.13, 0.12});
      quadN(out, {{P(0.012 * f, y + 0.86, -W - 0.9), P(0.012 * f, y + 0.86, W + 0.9), P(0.012 * f, y + 0.94, W + 0.9), P(0.012 * f, y + 0.94, -W - 0.9)}}, V3{c * f, 0, s * f}, LINE);
    }
  }
}
}  // namespace bowl_ts
}  // namespace geo
