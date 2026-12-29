// topiary.ts cone/box (tp::topiaryCone, tp::topiaryBox), moved verbatim out of garden_plant.hpp so landmarks can include it without garden_plant's other includes.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
#include "boulevard_furniture.hpp"

namespace geo {

// ---------------------------------------------------------------- topiary.ts (cone, box)
namespace tp {
TUNE(double, CONE_FOOT, 0.09); TUNE(double, CONE_FOOT_IN, 0.86); TUNE(double, CONE_TIP, 0.07); TUNE(double, CONE_TIP_R, 0.1); TUNE(double, BOX_ROUND, 0.28);  // :41 :43 :45
// :214
inline void topiaryCone(MeshBuilder& out, double x, double y0, double z, double h, double r, const Rgb& colour, const TopiaryOpts& o = {}) {
  const double sink = o.sink ? *o.sink : TOPIARY_SINK, seed = o.seed ? *o.seed : 0;
  const double slope = std::atan2(r, h);
  V2 flank = {jsCos(slope), jsSin(slope)};
  auto rAt = [&](double y) { return r * (1 - y / h); };
  const double yF = h * CONE_FOOT, yT = h * (1 - CONE_TIP);
  std::vector<V2> profile = {{r * CONE_FOOT_IN, -sink}, {r * (CONE_FOOT_IN + 1) / 2, yF * 0.3}, {rAt(yF) * 1.01, yF}};
  std::vector<V2> normals = {{1, -0.25}, {0.97, 0}, flank};
  const double FL = jsMax(3, jsMin(7, jsRound(h * 1.4)));
  for (double k = 1; k <= FL; k++) {
    const double y = yF + ((jsMin(yT, h * (1 - CONE_TIP_R)) - yF) * k) / FL;
    profile.push_back({rAt(y), y}); normals.push_back(flank);
  }
  const V2 last = profile.back();
  profile.push_back({last[0] * 0.45, last[1] + (h - last[1]) * 0.65}); normals.push_back({flank[0] * 0.6, 0.8});
  profile.push_back({0, h}); normals.push_back({0, 1});
  for (V2& n : normals) { const double m = jsHypot({n[0], n[1]}); n[0] /= m; n[1] /= m; }
  revolve(out, x, y0, z, profile, normals, (int)sidesFor(r), colour, o.tag ? *o.tag : CLIPPED, seed, o.wobble ? *o.wobble : WOBBLE * 0.8);
}
// :241
inline void topiaryBox(MeshBuilder& out, double x, double y0, double z, double w, double d, double h, const Rgb& colour, const TopiaryOpts& o = {}, double heading = 0) {
  const double sink = o.sink ? *o.sink : TOPIARY_SINK, seed = o.seed ? *o.seed : 0, tag = o.tag ? *o.tag : CLIPPED;
  const double hx = w / 2, hz = d / 2, hy = (h + sink) / 2;
  const double rad = jsMin(jsMin(hx, hy), hz) * BOX_ROUND;
  const double inner[3] = {hx - rad, hy - rad, hz - rad};
  const double cosH = jsCos(heading), sinH = jsSin(heading);
  const double e = 0.5;
  auto axis = [&](double half) {
    const double f = rad / half;
    const double mids = jsMax(1, jsRound((half - rad) / 0.6));
    std::vector<double> v = {-1, -1 + f * e, -1 + f};
    for (double k = 1; k < mids; k++) v.push_back(-1 + f + ((2 - 2 * f) * k) / mids);
    v.push_back(1 - f); v.push_back(1 - f * e); v.push_back(1);
    return v;
  };
  const std::vector<double> AX[3] = {axis(hx), axis(hy), axis(hz)};
  const double HALF[3] = {hx, hy, hz};
  std::map<std::array<int, 3>, uint32_t> index;
  auto at = [&](int i, int j, int k) -> uint32_t {
    auto it = index.find({i, j, k});
    if (it != index.end()) return it->second;
    const double q[3] = {AX[0][i] * hx, AX[1][j] * hy, AX[2][k] * hz};
    double cl[3], dv[3];
    for (int a = 0; a < 3; a++) { cl[a] = jsMax(-inner[a], jsMin(inner[a], q[a])); dv[a] = q[a] - cl[a]; }
    const double m = jsOr1(jsHypot({dv[0], dv[1], dv[2]}));
    V3 n = {dv[0] / m, dv[1] / m, dv[2] / m};
    V3 p = {cl[0] + n[0] * rad, cl[1] + n[1] * rad, cl[2] + n[2] * rad};
    p = wobble(p, n, (o.wobble ? *o.wobble : WOBBLE) * jsMin(jsMin(hx, hy), hz) * 0.7, seed);
    const double t = (p[1] + hy) / (2 * hy);
    const V3 wp = {x + p[0] * cosH + p[2] * sinH, y0 - sink + hy + p[1], z - p[0] * sinH + p[2] * cosH};
    n = {n[0] * cosH + n[2] * sinH, n[1], -n[0] * sinH + n[2] * cosH};
    const uint32_t id = vert(out, wp, n, tone(colour, t, wp, seed), tag);
    index[{i, j, k}] = id;
    return id;
  };
  const int L[3] = {(int)AX[0].size() - 1, (int)AX[1].size() - 1, (int)AX[2].size() - 1};
  for (int a = 0; a < 3; a++) {
    const int b = (a + 1) % 3, c = (a + 2) % 3;
    for (int end : {0, L[a]}) {
      for (int u = 0; u < L[b]; u++) for (int v = 0; v < L[c]; v++) {
        auto ijk = [&](int uu, int vv) -> uint32_t { int g[3] = {0, 0, 0}; g[a] = end; g[b] = uu; g[c] = vv; return at(g[0], g[1], g[2]); };
        const uint32_t p00 = ijk(u, v), p10 = ijk(u + 1, v), p11 = ijk(u + 1, v + 1), p01 = ijk(u, v + 1);
        tri(out, p00, p10, p11); tri(out, p00, p11, p01);
      }
    }
  }
  (void)HALF;
}
}  // namespace tp

}  // namespace geo
