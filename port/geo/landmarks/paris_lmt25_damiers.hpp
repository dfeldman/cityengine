// lmT25: paris/defense2/damiers-kit.ts (clipHalf, stack) and the five builders on it: damiersBretagne, damiersChampagne, damiersDauphine, damiersAnjou,
// tourVista. Line-by-line; `// file.ts:N` tags. Names in geo::lmt25::damiers_ts. Data rows are generated from the TS RING arrays.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt25 {
namespace damiers_ts {

using P2e = std::array<double, 2>;  // enframe.ts P2 (EN)
struct Step { double bearing; double from; double run; };  // damiers-kit.ts:20
struct Passage { P2e a, b; double width, floorA, floorB, clear; };  // :30
struct Lobby { double height; Rgb colour; };
struct StackSpec {  // :44
  std::vector<P2e> ring; double storeys = 0, floor = 0, solid = 0; Rgb wall{0, 0, 0}, glass{0, 0, 0}, roof{0, 0, 0};
  std::optional<Rgb> planter; std::vector<Step> steps; std::vector<Passage> passages; std::optional<Rgb> soffit;
  std::optional<double> baseY; std::optional<Lobby> lobby; std::optional<double> parapet;
};

constexpr double PLANTER_W = 0.8, PLANTER_H = 0.7, MIN_AREA = 6;  // :72
inline double dot(const P2e& p, const P2e& q) { return p[0] * q[0] + p[1] * q[1]; }  // :74
inline P2e unit(double bearingDeg) { const double r = (bearingDeg * 3.141592653589793) / 180; return {jsSin(r), jsCos(r)}; }  // :75

// :78 Sutherland-Hodgman: keep n.p <= d
inline std::vector<P2e> clipHalf(const std::vector<P2e>& ring, const P2e& n, double d) {
  std::vector<P2e> out;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2e a = ring[i], b = ring[(i + 1) % ring.size()];
    const double da = d - dot(n, a), db = d - dot(n, b);
    if (da >= 0) out.push_back(a);
    if ((da >= 0) != (db >= 0)) { const double t = da / (da - db); out.push_back({a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t}); }
  }
  return out;
}
// :89
inline double area(const std::vector<P2e>& r) {
  double A = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2e& p = r[i]; const P2e& q = r[(i + 1) % r.size()]; A += p[0] * q[1] - q[0] * p[1]; }
  return std::abs(A) / 2;
}
// :91
inline bool inside(const P2e& p, const std::vector<P2e>& r) {
  bool c = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    const double xi = r[i][0], yi = r[i][1], xj = r[j][0], yj = r[j][1];
    if ((yi > p[1]) != (yj > p[1]) && p[0] < ((xj - xi) * (p[1] - yi)) / (yj - yi) + xi) c = !c;
  }
  return c;
}

// :99
inline void stack(MeshBuilder& out, const Fit& fit, const StackSpec& s) {
  const Frame F0 = registerRing(s.ring, fit);
  Frame F = F0;
  F.p = [F0](double e, double n, double h) { return F0.p(e, n, h - F0.y0); };
  F.y0 = 0;
  Tools T = tools(out, F);
  const std::vector<P2e> ring = ccwEN(s.ring);
  const std::vector<Step>& steps = s.steps;
  std::vector<double> ext;
  for (const Step& st : steps) {
    const P2e n = unit(st.bearing);
    double m = -std::numeric_limits<double>::infinity();
    for (const P2e& p : ring) m = jsMax(m, dot(n, p));
    ext.push_back(m);
  }
  auto plan = [&](double k) -> std::vector<P2e> {
    std::vector<P2e> r = ring;
    for (size_t i = 0; i < steps.size(); i++) { const Step& st = steps[i]; if (k > st.from) r = clipHalf(r, unit(st.bearing), ext[i] - (k - st.from) * st.run); }
    return r.size() >= 3 && area(r) > MIN_AREA ? ccwEN(r) : std::vector<P2e>();
  };
  auto ground = [&](const P2e& p, double world) -> double {
    if (fit.groundAt) { const P2 q = F0.xz(p[0], p[1]); return fit.groundAt(q.x, q.z); }
    return world - (s.baseY ? *s.baseY : 0);
  };
  struct Strip { P2e v; double c, w, top; };
  std::vector<Strip> strips;
  for (const Passage& pa : s.passages) {
    const double L = jsHypot({pa.b[0] - pa.a[0], pa.b[1] - pa.a[1]});
    const P2e u = {(pa.b[0] - pa.a[0]) / L, (pa.b[1] - pa.a[1]) / L}, v = {-u[1], u[0]};
    double top = 0;
    for (double t = 0; t <= 1; t += 0.25) {
      const P2e p = {pa.a[0] + (pa.b[0] - pa.a[0]) * t, pa.a[1] + (pa.b[1] - pa.a[1]) * t};
      top = jsMax(top, ground(p, pa.floorA + (pa.floorB - pa.floorA) * t) + pa.clear);
    }
    const double top2 = std::ceil(top / s.floor - 1e-6) * s.floor;
    strips.push_back({v, dot(v, pa.a), pa.width / 2, top2});
  }
  auto pieces = [&](const std::vector<P2e>& r, double y) -> std::vector<std::vector<P2e>> {
    std::vector<std::vector<P2e>> ps = {r};
    for (const Strip& st : strips) {
      if (y >= st.top - 1e-6) continue;
      std::vector<std::vector<P2e>> next;
      for (const auto& q : ps) {
        const auto A = clipHalf(q, st.v, st.c - st.w), B = clipHalf(q, {-st.v[0], -st.v[1]}, -(st.c + st.w));
        for (const auto* x : {&A, &B}) if (x->size() >= 3 && area(*x) > 1) next.push_back(ccwEN(*x));
      }
      ps = next;
    }
    return ps;
  };
  for (int k = 0; k < (int)s.storeys; k++) {
    const std::vector<P2e> r = plan(k);
    if (r.empty()) break;
    const double y = k * s.floor, yT = y + s.floor;
    const std::vector<P2e> up = k + 1 < s.storeys ? plan(k + 1) : std::vector<P2e>();
    for (const auto& q : pieces(r, y)) {
      for (size_t i = 0; i < q.size(); i++) {
        const P2e a = q[i], b = q[(i + 1) % q.size()];
        if (s.lobby && yT <= s.lobby->height + 1e-6) { T.wall(a, b, y, yT, s.lobby->colour); continue; }
        const double ys = y + s.solid * s.floor;
        T.wall(a, b, y, ys, s.wall, 1.8, 0.03);
        T.wall(a, b, ys, yT, s.glass);
      }
      T.cap(q, yT, s.roof);
    }
    for (size_t i = 0; i < r.size(); i++) {
      const P2e a = r[i], b = r[(i + 1) % r.size()];
      const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
      if (L < 1.2) continue;
      const P2e inw = {-(b[1] - a[1]) / L, (b[0] - a[0]) / L};
      const P2e mid = {(a[0] + b[0]) / 2 + inw[0] * 0.4, (a[1] + b[1]) / 2 + inw[1] * 0.4};
      const bool exposed = up.empty() || !inside(mid, up);
      if (!exposed) continue;
      const bool top = up.empty();
      const double w = top ? 0.25 : PLANTER_W, h = top ? (s.parapet ? *s.parapet : 1.1) : PLANTER_H;
      const std::vector<P2e> quad = {a, b, {b[0] + inw[0] * w, b[1] + inw[1] * w}, {a[0] + inw[0] * w, a[1] + inw[1] * w}};
      const Rgb col = top ? s.wall : (s.planter ? *s.planter : s.wall);
      T.prism(quad, yT, yT + h, col, std::optional<Rgb>(col));
    }
  }
  for (const Strip& st : strips) {
    const double k = jsRound(st.top / s.floor);
    const std::vector<P2e> r = plan(k);
    if (r.empty()) continue;
    const auto band = clipHalf(clipHalf(r, {-st.v[0], -st.v[1]}, -(st.c - st.w)), st.v, st.c + st.w);
    if (band.size() < 3) continue;
    const std::vector<P2e> P = ccwEN(band);
    for (size_t i = 1; i + 1 < P.size(); i++)
      T.poly({V3{P[0][0], P[0][1], st.top}, V3{P[i + 1][0], P[i + 1][1], st.top}, V3{P[i][0], P[i][1], st.top}}, s.soffit ? *s.soffit : s.roof, {0, 0, -1});
  }
}

//@@GEN
}  // namespace damiers_ts
}  // namespace lmt25
}  // namespace geo
