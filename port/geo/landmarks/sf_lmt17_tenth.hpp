// lmT17: sf/mission-tenth.ts (mission1390), on margot.ts's at/slab/pane (sf_lmt17_margot.hpp). Line-by-line; `// mission-tenth.ts:N`.
// File-local names in geo::sf_lmt17_tenth_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <set>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "sf_lmt17_margot.hpp"
#include "../jsnum.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_lmt17_tenth_ts {

using sf_lmt17_margot_ts::at;
using sf_lmt17_margot_ts::pane;
using sf_lmt17_margot_ts::slab;

constexpr double FIXED = 0;
const Rgb CREAM{0.93, 0.9, 0.82}, TRIM{0.97, 0.96, 0.92}, PODIUM{0.72, 0.74, 0.68}, BASE{0.3, 0.31, 0.32}, CURTAIN{0.38, 0.52, 0.52}, GLASS{0.2, 0.29, 0.36}, SHOP{0.16, 0.19, 0.2};
const Rgb MULLION{0.75, 0.77, 0.77}, RED{0.8, 0.27, 0.2}, ROOF{0.52, 0.52, 0.5};
constexpr double SHOPH = 5, POD = 9.2, FH = 2.85;

// :40
inline void flat(MeshBuilder& out, const EdgeAt& e, double u, double y0, double w, double h, double o, const Rgb& c) {
  const P2 a = at(e, u - w / 2, o), b = at(e, u + w / 2, o);
  out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y0 + h, b.z}, {a.x, y0 + h, a.z}}}, {e.nx, 0, e.nz}, UVQ, c, FIXED);
}

// :45
inline void punched(MeshBuilder& out, const EdgeAt& e, double u0, double u1, double y0, double y1, double n, double w, double col0) {
  const double step = (u1 - u0) / n;
  int f = 0;
  for (double y = y0; y + FH <= y1 + 0.01; y += FH, f++) {
    for (int k = 0; k < (int)n; k++) {
      const double u = u0 + step * (k + 0.5);
      flat(out, e, u, y + 0.76, w + 0.16, 1.74, 0.03, MULLION);
      pane(out, e, u, y + 0.84, w, 1.58, 0.1, col0 + k, f, GLASS);
    }
  }
}

// :57
inline void curtain(MeshBuilder& out, const EdgeAt& e, double u0, double u1, double y0, double y1, double o, double col0) {
  const int n = (int)jsMax(1, jsRound((u1 - u0) / 1.5));
  const double w = (u1 - u0) / n;
  int f = 0;
  for (double y = y0; y < y1 - 0.5; y += FH, f++) {
    const double h = jsMin(FH, y1 - y);
    for (int k = 0; k < n; k++) pane(out, e, u0 + w * (k + 0.5), y, w, h, o, col0 + k, f, CURTAIN);
    slab(out, e, u0, u1, y - 0.05, y + 0.05, o, o + 0.08, MULLION, FIXED);
  }
  for (int k = 0; k <= n; k++) slab(out, e, u0 + w * k - 0.04, u0 + w * k + 0.04, y0, y1, o, o + 0.07, MULLION, FIXED);
}

// :68
inline void mission1390(MeshBuilder& out, const Fit& fit) {
  const double STUCCO = surfaceTag("stucco"), CONCRETE = surfaceTag("concrete"), GRANITE = surfaceTag("granite"), GLASS_T = surfaceTag("glass"), PANEL = surfaceTag("panel");
  Ring R;
  if (fit.ring && fit.ring->size() >= 4) R = *fit.ring;
  else R = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  if (jsHypot({R[0].x - R.back().x, R[0].z - R.back().z}) < 0.3) R.pop_back();
  double area = 0;
  for (size_t i = 0; i < R.size(); i++) { const P2 a = R[i], b = R[(i + 1) % R.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(R.begin(), R.end());
  const int n = (int)R.size();
  std::vector<EdgeAt> E;
  for (int i = 0; i < n; i++) E.push_back(edgeAt(R, i));
  const double H = fit.height;
  const double g = jsMax(0, jsMin(fit.grade ? *fit.grade : 0.0, 2));

  auto shortE = [&](int i) { return E[((i % n) + n) % n].L < 4.6; };
  int best = -1;
  double bestLen = 0;
  for (int i = 0; i < n; i++) {
    if (!shortE(i) || shortE(i - 1)) continue;
    int j = i;
    double len = 0;
    while (shortE(j) && j - i < n) { len += E[j % n].L; j++; }
    if (len > bestLen) { bestLen = len; best = i; }
  }
  std::set<int> bow;
  if (best >= 0) for (int j = best; shortE(j); j++) bow.insert(j % n);
  const int tenth = best >= 0 ? (best + n - 1) % n : 0;
  const int afterBow = best >= 0 ? (best + (int)bow.size()) % n : 1;
  const int ret = (afterBow + 1) % n;
  const double STEP_U = 4.6, STEP = 7;

  for (int i = 0; i < n; i++) {
    const EdgeAt& e = E[i];
    const bool street = bow.count(i) != 0 || i == tenth;
    const double top = i == afterBow || i == ret ? H - STEP : H;
    if (i == afterBow) {
      slab(out, e, 0, STEP_U, 0, H, -0.3, 0, CREAM, STUCCO);
      slab(out, e, STEP_U, e.L, 0, top, -0.3, 0, CREAM, STUCCO);
    } else if (i == ret) {
      slab(out, e, 0, STEP, 0, top, -0.3, 0, CREAM, STUCCO);
      slab(out, e, STEP, e.L, 0, H, -0.3, 0, CREAM, STUCCO);
      punched(out, e, STEP + 0.4, e.L - 0.4, top + 0.4, H - 1.2, jsMax(1, jsRound((e.L - STEP) / 3.4)), 1.25, 450);
    } else slab(out, e, 0, e.L, street ? g + POD : 0, top, -0.3, 0, CREAM, STUCCO);
    if (street) {
      slab(out, e, 0, e.L, 0, g + SHOPH, -0.6, -0.5, SHOP, GLASS_T);
      slab(out, e, 0, e.L, 0, g + 0.6, -0.5, -0.35, BASE, GRANITE);
      slab(out, e, 0, e.L, g + SHOPH, g + POD, -0.3, 0.25, PODIUM, CONCRETE);
      for (double y : {g + 6.6, g + 8.0}) slab(out, e, 0, e.L, y, y + 0.06, 0.25, 0.27, BASE, FIXED);
      const double piers = jsMax(1, jsRound(e.L / 4));
      for (int k = 0; k <= (int)piers; k++) {
        const double u = jsMin(e.L - 0.2, jsMax(0.2, (k * e.L) / piers));
        slab(out, e, u - 0.2, u + 0.2, 0, g + SHOPH, -0.5, 0, PODIUM, CONCRETE);
      }
      slab(out, e, 0, e.L, g + 3.6, g + 3.7, -0.5, -0.45, MULLION, FIXED);
    } else {
      slab(out, e, 0, e.L, 0, g + 0.8, -0.3, 0.05, BASE, GRANITE);
    }
    if (bow.count(i)) {
      curtain(out, e, 0.05, e.L - 0.05, g + POD + 0.2, H - 2.4, 0.02, i * 4);
      slab(out, e, 0, e.L, H - 2.4, H + 0.3, -0.3, 0.25, TRIM, STUCCO);
      slab(out, e, 0, e.L, g + POD - 0.1, g + POD + 0.25, 0, 0.45, TRIM, STUCCO);
    } else if (i == tenth) {
      const int bays = (int)jsMax(1, jsRound(e.L / 5));
      const double bw = e.L / bays;
      for (int k = 0; k < bays; k++) {
        if (k % 3 == 1) curtain(out, e, k * bw + 0.8, (k + 1) * bw - 0.8, g + POD + 0.2, H - 1.2, 0.02, 100 + k * 4);
        else punched(out, e, k * bw, (k + 1) * bw, g + POD + 0.3, H - 1.2, 2, 1.3, 100 + k * 4);
      }
    } else {
      const double pairs = jsMax(1, jsRound(e.L / 3.2));
      const double u0 = i == afterBow ? STEP_U : 0.4;
      const bool hasMid = e.L - u0 > 9;
      const double m0 = (u0 + e.L) / 2 - 1.2, m1 = (u0 + e.L) / 2 + 1.2;
      if (hasMid) {
        curtain(out, e, m0, m1, g + 3.2, top - 1.2, 0.02, 300 + i * 10);
        punched(out, e, u0, m0 - 0.4, g + 3.2, top - 1.2, jsMax(1, std::floor(pairs / 2) - 1), 1.25, 310 + i * 10);
        punched(out, e, m1 + 0.4, e.L - 0.4, g + 3.2, top - 1.2, jsMax(1, std::floor(pairs / 2) - 1), 1.25, 330 + i * 10);
      } else punched(out, e, u0, e.L - 0.4, g + 3.2, top - 1.2, jsMax(1, pairs - 1), 1.25, 310 + i * 10);
    }
    if (!bow.count(i)) slab(out, e, i == afterBow ? STEP_U : 0, e.L, top, top + 0.15, -0.35, 0.05, TRIM, FIXED);
  }
  {
    const EdgeAt& e = E[afterBow];
    Ring cap = R;
    cap.erase(cap.begin() + ret);
    cap.insert(cap.begin() + ret, {at(e, STEP_U, 0), at(e, STEP_U, -STEP), at(e, e.L, -STEP)});
    capPolygon(out, cap, H, ROOF, FIXED);
    const P2 a = at(e, STEP_U, 0), b = at(e, e.L, 0), c = at(e, e.L, -STEP), d = at(e, STEP_U, -STEP);
    out.quad({{{a.x, H - STEP, a.z}, {b.x, H - STEP, b.z}, {c.x, H - STEP, c.z}, {d.x, H - STEP, d.z}}}, {0, 1, 0}, UVQ, ROOF, FIXED);
    slab(out, e, STEP_U, e.L, H - STEP, H, -STEP - 0.3, -STEP, CREAM, STUCCO);
    slab(out, e, STEP_U - 0.3, STEP_U, H - STEP, H, -STEP, 0, CREAM, STUCCO);
    punched(out, e, STEP_U + 0.6, e.L - 0.6, H - STEP + 0.4, H - 1.2, jsMax(1, jsRound((e.L - STEP_U) / 3.4)), 1.25, 400);
  }
  if (best >= 0) {
    const EdgeAt& e = E[afterBow];
    const P2 pa = at(e, 0.9, 1.3);
    const double h = jsAtan2(e.tx, e.tz);
    boxAlong(out, pa.x, (g + H + 4) / 2, pa.z, 1.3, (H + 4 - g) / 2, 0.45, h, RED, PANEL);
    const P2 topP = at(e, 0.9, 0.7);
    boxAlong(out, topP.x, H + 5.5, topP.z, 0.25, 1.5, 0.2, h, TRIM, FIXED);
    curtain(out, e, 1.9, 3.6, g + 2, H + 1.8, 0.05, 500);
    slab(out, e, 1.8, 3.7, H + 1.8, H + 2.1, -0.3, 0.2, TRIM, FIXED);
    slab(out, e, 1.8, 3.7, g + POD + 0.1, H + 1.8, -0.3, 0.02, CREAM, STUCCO);
  }
}

}  // namespace sf_lmt17_tenth_ts
}  // namespace geo
