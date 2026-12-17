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

using enframe::Frame; using enframe::Tools; using enframe::tools; using enframe::registerRing; using enframe::ccwEN;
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
inline double l25_dot(const P2e& p, const P2e& q) { return p[0] * q[0] + p[1] * q[1]; }  // :74
inline P2e l25_unit(double bearingDeg) { const double r = (bearingDeg * 3.141592653589793) / 180; return {jsSin(r), jsCos(r)}; }  // :75

// :78 Sutherland-Hodgman: keep n.p <= d
inline std::vector<P2e> l25_clipHalf(const std::vector<P2e>& ring, const P2e& n, double d) {
  std::vector<P2e> out;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2e a = ring[i], b = ring[(i + 1) % ring.size()];
    const double da = d - l25_dot(n, a), db = d - l25_dot(n, b);
    if (da >= 0) out.push_back(a);
    if ((da >= 0) != (db >= 0)) { const double t = da / (da - db); out.push_back({a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t}); }
  }
  return out;
}
// :89
inline double l25_area(const std::vector<P2e>& r) {
  double A = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2e& p = r[i]; const P2e& q = r[(i + 1) % r.size()]; A += p[0] * q[1] - q[0] * p[1]; }
  return std::abs(A) / 2;
}
// :91
inline bool l25_inside(const P2e& p, const std::vector<P2e>& r) {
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
    const P2e n = l25_unit(st.bearing);
    double m = -std::numeric_limits<double>::infinity();
    for (const P2e& p : ring) m = jsMax(m, l25_dot(n, p));
    ext.push_back(m);
  }
  auto plan = [&](double k) -> std::vector<P2e> {
    std::vector<P2e> r = ring;
    for (size_t i = 0; i < steps.size(); i++) { const Step& st = steps[i]; if (k > st.from) r = l25_clipHalf(r, l25_unit(st.bearing), ext[i] - (k - st.from) * st.run); }
    return r.size() >= 3 && l25_area(r) > MIN_AREA ? ccwEN(r) : std::vector<P2e>();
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
    strips.push_back({v, l25_dot(v, pa.a), pa.width / 2, top2});
  }
  auto pieces = [&](const std::vector<P2e>& r, double y) -> std::vector<std::vector<P2e>> {
    std::vector<std::vector<P2e>> ps = {r};
    for (const Strip& st : strips) {
      if (y >= st.top - 1e-6) continue;
      std::vector<std::vector<P2e>> next;
      for (const auto& q : ps) {
        const auto A = l25_clipHalf(q, st.v, st.c - st.w), B = l25_clipHalf(q, {-st.v[0], -st.v[1]}, -(st.c + st.w));
        for (const auto* x : {&A, &B}) if (x->size() >= 3 && l25_area(*x) > 1) next.push_back(ccwEN(*x));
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
      const bool exposed = up.empty() || !l25_inside(mid, up);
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
    const auto band = l25_clipHalf(l25_clipHalf(r, {-st.v[0], -st.v[1]}, -(st.c - st.w)), st.v, st.c + st.w);
    if (band.size() < 3) continue;
    const std::vector<P2e> P = ccwEN(band);
    for (size_t i = 1; i + 1 < P.size(); i++)
      T.poly({V3{P[0][0], P[0][1], st.top}, V3{P[i + 1][0], P[i + 1][1], st.top}, V3{P[i][0], P[i][1], st.top}}, s.soffit ? *s.soffit : s.roof, {0, 0, -1});
  }
}

// damiersBretagne.ts
inline void damiersBretagne(MeshBuilder& out, const Fit& fit) {
  StackSpec s; s.ring = {{-5782.0,3179.0},{-5774.7,3194.1},{-5772.0,3199.7},{-5769.7,3204.6},{-5771.6,3205.5},{-5769.6,3209.7},{-5768.6,3209.3},{-5763.0,3206.6},{-5757.3,3203.9},{-5741.0,3196.0},{-5740.2,3195.6},{-5735.3,3205.7},{-5736.2,3206.1},{-5739.6,3207.7},{-5741.1,3208.4},{-5743.9,3209.8},{-5744.4,3210.0},{-5744.9,3210.2},{-5749.4,3212.4},{-5749.9,3212.7},{-5752.5,3213.9},{-5753.9,3214.6},{-5758.2,3216.6},{-5762.8,3218.9},{-5763.4,3219.2},{-5767.3,3221.0},{-5768.3,3221.5},{-5776.1,3225.2},{-5780.9,3215.2},{-5782.9,3210.9},{-5783.9,3209.0},{-5785.0,3206.6},{-5785.2,3206.1},{-5786.6,3203.3},{-5788.0,3200.4},{-5790.7,3194.7},{-5795.5,3184.9},{-5803.7,3167.7},{-5790.5,3161.3}}; s.storeys = 12; s.floor = 3.1; s.solid = 0.42;
  s.wall = hex("#d9d2c2"); s.glass = hex("#4a5560"); s.roof = hex("#a39c8e"); s.planter = hex("#5d7a45"); s.soffit = hex("#5b5650"); s.baseY = -0.5;
  s.lobby = Lobby{3.1, hex("#5b5650")};
  s.steps = {{115, 4, 1.6},{205, 6, 2.4},{25, 8, 2.0}};
  stack(out, fit, s);
}

// damiersChampagne.ts
inline void damiersChampagne(MeshBuilder& out, const Fit& fit) {
  StackSpec s; s.ring = {{-5744.6,3268.2},{-5759.7,3275.4},{-5787.1,3288.6},{-5790.1,3282.3},{-5791.2,3280.0},{-5792.3,3277.8},{-5812.6,3235.8},{-5813.7,3233.4},{-5820.5,3236.7},{-5823.9,3238.3},{-5827.2,3239.9},{-5826.0,3242.3},{-5825.1,3244.3},{-5822.7,3249.2},{-5818.3,3258.5},{-5815.8,3263.6},{-5805.8,3284.3},{-5804.7,3286.5},{-5803.6,3288.8},{-5800.3,3295.7},{-5798.3,3300.0},{-5794.0,3308.7},{-5792.8,3308.2},{-5779.7,3301.8},{-5750.3,3287.7},{-5738.0,3281.8}}; s.storeys = 18; s.floor = 3.1; s.solid = 0.42;
  s.wall = hex("#d9d2c2"); s.glass = hex("#4a5560"); s.roof = hex("#a39c8e"); s.planter = hex("#5d7a45"); s.soffit = hex("#5b5650"); s.baseY = -0.5;
  s.lobby = Lobby{3.1, hex("#5b5650")};
  s.steps = {{115, 5, 1.5},{205, 8, 2.2},{25, 11, 2.2}};
  stack(out, fit, s);
}

// damiersDauphine.ts
inline void damiersDauphine(MeshBuilder& out, const Fit& fit) {
  StackSpec s; s.ring = {{-5873.1,3311.6},{-5872.7,3312.4},{-5872.6,3312.7},{-5871.8,3314.3},{-5864.2,3330.1},{-5857.5,3343.9},{-5856.3,3346.6},{-5834.2,3335.9},{-5816.1,3327.2},{-5802.0,3320.4},{-5800.1,3324.4},{-5795.5,3333.9},{-5803.2,3337.5},{-5804.4,3338.1},{-5806.9,3339.4},{-5809.4,3340.5},{-5811.9,3341.7},{-5825.5,3348.3},{-5859.1,3364.5},{-5863.4,3366.5},{-5873.8,3344.8},{-5874.7,3343.0},{-5885.4,3320.8},{-5886.7,3318.1}}; s.storeys = 23; s.floor = 3.1; s.solid = 0.42;
  s.wall = hex("#d9d2c2"); s.glass = hex("#4a5560"); s.roof = hex("#a39c8e"); s.planter = hex("#5d7a45"); s.soffit = hex("#5b5650"); s.baseY = -0.5;
  s.lobby = Lobby{3.1, hex("#5b5650")};
  s.steps = {{115, 7, 1.3},{295, 12, 1.0},{25, 10, 2.0}};
  stack(out, fit, s);
}

// damiersAnjou.ts
inline void damiersAnjou(MeshBuilder& out, const Fit& fit) {
  StackSpec s; s.ring = {{-5764.9,3143.8},{-5764.6,3144.4},{-5764.0,3144.1},{-5761.4,3142.9},{-5758.8,3141.7},{-5758.4,3141.4},{-5755.4,3140.0},{-5742.9,3134.0},{-5736.4,3147.6},{-5740.2,3149.5},{-5752.3,3155.3},{-5754.9,3156.5},{-5757.4,3157.7},{-5758.8,3158.4},{-5772.1,3164.8},{-5778.9,3150.6},{-5781.9,3144.4},{-5794.3,3118.6},{-5787.6,3115.4},{-5780.3,3111.9},{-5775.6,3121.6},{-5772.6,3127.8},{-5767.9,3137.6}}; s.storeys = 12; s.floor = 3.1; s.solid = 0.42;
  s.wall = hex("#d9d2c2"); s.glass = hex("#4a5560"); s.roof = hex("#a39c8e"); s.planter = hex("#5d7a45"); s.soffit = hex("#5b5650"); s.baseY = -0.5;
  s.lobby = Lobby{3.1, hex("#5b5650")};
  s.steps = {{115, 4, 1.6},{205, 6, 2.4},{25, 8, 2.0}};
  s.passages = {{{-5761.4, 3142.9}, {-5755.5, 3156.6}, 7.5, 7.8, 8.3, 4}, {{-5777.9, 3140.8}, {-5771.3, 3137.7}, 5.5, 3.8, 2.5, 4.5}};
  stack(out, fit, s);
}

// tourVista.ts
inline void tourVista(MeshBuilder& out, const Fit& fit) {
  StackSpec s; s.ring = {{-6117.6,2698.8},{-6123.8,2690.9},{-6101.1,2672.8},{-6093.8,2663.2},{-6097.0,2659.1},{-6103.1,2651.6},{-6112.1,2640.1},{-6117.0,2634.2},{-6104.6,2624.0},{-6099.6,2630.2},{-6090.8,2641.2},{-6084.6,2648.9},{-6083.2,2650.8},{-6081.2,2653.2},{-6070.3,2648.6},{-6057.1,2638.3},{-6050.9,2646.2},{-6062.8,2655.5},{-6063.1,2655.8},{-6067.2,2659.0},{-6072.9,2663.6},{-6085.6,2673.5},{-6088.2,2675.6},{-6094.8,2680.8}}; s.storeys = 23; s.floor = 3.4; s.solid = 0.32;
  s.wall = hex("#c3cad0"); s.glass = hex("#5f8f9a"); s.roof = hex("#7b7f83"); s.soffit = hex("#3b4248"); s.baseY = -4.6;
  s.lobby = Lobby{3.4, hex("#3b4248")}; s.parapet = 1.5;
  s.passages = {{{-6110, 2660}, {-6085, 2640}, 16, -2.9, -2.9, 6}};
  stack(out, fit, s);
}

}  // namespace damiers_ts
}  // namespace lmt25
}  // namespace geo
