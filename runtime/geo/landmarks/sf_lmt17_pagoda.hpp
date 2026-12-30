// lmT17: sf/peace-pagoda.ts (peacePagoda). Line-by-line; `// peace-pagoda.ts:N`. File-local names in geo::sf_lmt17_pagoda_ts.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt17_pagoda_ts {

const Rgb WHITE{0.9, 0.89, 0.86}, CORE{0.74, 0.73, 0.7}, ROOF{0.33, 0.27, 0.22}, PLINTH{0.27, 0.27, 0.28};  // :18
const Rgb SORIN{0.36, 0.42, 0.38}, SORIN_EDGE{0.5, 0.56, 0.5}, GILT{0.82, 0.66, 0.24};
constexpr int SIDES = 48;
struct Tier { double ys, R, rc, dish, slope; };  // :29
constexpr double R_CORE = 1.35, R_FIN = 2.1, R_CORE_0 = 2.0, R_FIN_0 = 2.85;
inline const std::array<Tier, 5> TIERS = {{{4.3, 6.6, R_CORE_0, 1.0, 0.16}, {8.3, 6.2, R_CORE, 0.8, 0.1}, {12.2, 5.8, R_CORE, 0.8, 0.1}, {15.9, 5.4, R_CORE, 0.8, 0.1}, {19.3, 5.0, R_CORE, 0.8, 0.1}}};
constexpr double FASCIA = 0.4;

inline double under(const Tier& t, double r) {  // :41
  const double u = jsMin(1, jsMax(0, (r - t.rc) / (t.R - t.rc)));
  return t.ys + t.dish * (1 - u * u);
}
inline double underSlope(const Tier& t, double r) { return -2 * t.dish * jsMin(1, jsMax(0, (r - t.rc) / (t.R - t.rc))) / (t.R - t.rc); }  // :45
inline double over(const Tier& t, double r) { return under(t, r) + FASCIA + jsMax(0, t.R - 0.2 - r) * t.slope; }  // :46

constexpr int STEPS = 6;
inline std::vector<double> radii(double r0, double r1) {  // :49
  std::vector<double> v;
  for (int k = 0; k <= STEPS; k++) v.push_back(r0 + (r1 - r0) * ((double)k / STEPS));
  return v;
}
inline std::array<double, 2> at(double r, double a) { return {jsSin(a) * r, jsCos(a) * r}; }  // :52

// :54
inline void bracket(MeshBuilder& out, const Tier& t, double a, double r0, double r1, double d0, double d1, double w, double tag) {
  const double s = jsSin(a), c = jsCos(a);
  auto P = [&](double r, double q, double y) -> V3 { return {s * r + c * q, y, c * r - s * q}; };
  const double h = w / 2;
  const auto rs = radii(r0, r1);
  auto depth = [&](double r) { return d0 + (d1 - d0) * (r - r0) / (r1 - r0); };
  for (int k = 0; k < STEPS; k++) {
    const double ra = rs[k], rb = rs[k + 1];
    const double ta = under(t, ra) + 0.02, tb = under(t, rb) + 0.02;
    const double ba = ta - depth(ra), bb = tb - depth(rb);
    const double fall = (ba - bb) / (rb - ra);
    const double nl = jsHypot({fall, 1});
    out.quad({{P(ra, -h, ba), P(ra, h, ba), P(rb, h, bb), P(rb, -h, bb)}}, {-s * fall / nl, -1 / nl, -c * fall / nl}, UVQ, WHITE, tag);
    out.quad({{P(ra, h, ba), P(ra, h, ta), P(rb, h, tb), P(rb, h, bb)}}, {c, 0, -s}, UVQ, WHITE, tag);
    out.quad({{P(ra, -h, ba), P(rb, -h, bb), P(rb, -h, tb), P(ra, -h, ta)}}, {-c, 0, s}, UVQ, WHITE, tag);
  }
  const double te = under(t, r1) + 0.02, be = te - d1;
  out.quad({{P(r1, -h, be), P(r1, h, be), P(r1, h, te), P(r1, -h, te)}}, {s, 0, c}, UVQ, WHITE, tag);
}

// :113
inline void soffit(MeshBuilder& out, const Tier& t, double tag) {
  const auto rs = radii(t.rc, t.R);
  for (int k = 0; k < STEPS; k++) {
    const double r0 = rs[k], r1 = rs[k + 1], y0 = under(t, r0), y1 = under(t, r1);
    const double lean = 0.92 + 1.5 * underSlope(t, (r0 + r1) / 2);
    for (int i = 0; i < SIDES; i++) {
      const double a0 = ((double)i / SIDES) * M_PI * 2, a1 = ((double)(i + 1) / SIDES) * M_PI * 2, am = (a0 + a1) / 2;
      out.quad({{{jsSin(a0) * r0, y0, jsCos(a0) * r0}, {jsSin(a1) * r0, y0, jsCos(a1) * r0}, {jsSin(a1) * r1, y1, jsCos(a1) * r1}, {jsSin(a0) * r1, y1, jsCos(a0) * r1}}},
               {jsSin(am) * lean, -0.4, jsCos(am) * lean}, UVQ, WHITE, tag);
    }
  }
}

// :75
inline double roof(MeshBuilder& out, const Tier& t, int fins, double rf) {
  const double CN = surfaceTag("concrete"), MT = surfaceTag("metal");
  const double ys = t.ys, R = t.R, rc = t.rc;
  const double yRim = ys + FASCIA;
  soffit(out, t, CN);
  column_ts::lathe(out, 0, 0, {{R, ys}, {R + 0.06, yRim}, {R - 0.12, yRim + 0.04}, {R - 0.2, over(t, R - 0.2) - 0.04}}, SIDES, WHITE, CN);
  { LatheProfile pr; for (double r : radii(R - 0.2, rc)) pr.push_back({r, over(t, r) - 0.04}); column_ts::lathe(out, 0, 0, pr, SIDES, ROOF, MT); }
  const int n = fins * 3;
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    const bool middle = i % 3 == 0;
    bracket(out, t, a, rf - 0.2, R - 0.08, middle ? 1.05 : 0.8, 0.28, middle ? 0.22 : 0.17, CN);
    if (!middle) {
      const auto hxz = at(R * 0.6, a);
      const double d = 0.8 + (0.28 - 0.8) * (R * 0.6 - rf + 0.2) / (R - 0.08 - rf + 0.2);
      boxAlong(out, hxz[0], under(t, R * 0.6) - d - 0.15, hxz[1], 0.085, 0.2, 0.09, a, WHITE, CN);
    }
    const auto lxz = at(R + 0.02, a);
    boxAlong(out, lxz[0], ys + 0.24, lxz[1], middle ? 0.13 : 0.1, 0.34, 0.18, a, WHITE, CN);
  }
  for (int k = 0; k < fins; k++) {
    const double a = ((double)k / fins) * M_PI * 2;
    const auto cxz = at(rf, a);
    boxAlong(out, cxz[0], under(t, rf) - 0.33, cxz[1], rf * jsSin(M_PI * 2 / n) + 0.15, 0.35, 0.5, a, WHITE, CN);
  }
  return over(t, rc) - 0.04;
}

// :139
inline void fins(MeshBuilder& out, int n, double r, double y0, double y1, double across, double depth, double phase = 0) {
  const double CN = surfaceTag("concrete");
  for (int k = 0; k < n; k++) {
    const double a = ((k + phase) / n) * M_PI * 2;
    const auto xz = at(r, a);
    boxAlong(out, xz[0], (y0 + y1) / 2, xz[1], across / 2, (y1 - y0) / 2, depth / 2, a, WHITE, CN);
  }
}

// :148
inline void peacePagoda(MeshBuilder& out, const Fit&) {
  const double CN = surfaceTag("concrete"), ST = surfaceTag("granite");
  column_ts::lathe(out, 0, 0, {{7.4, 0}, {7.4, 0.25}, {6.9, 0.25}, {6.9, 0.5}, {6.4, 0.5}, {6.4, 0.75}, {0.01, 0.75}}, 8, PLINTH, ST);
  const Tier& g = TIERS[0];
  prism(out, 0, 0, 0.75, under(g, g.rc) + 0.05, g.rc, 24, CORE, CN, g.rc, false);
  fins(out, 12, R_FIN_0, 0.75, under(g, R_FIN_0) - 0.3, 0.42, 0.9);
  for (int k = 0; k < 4; k++) {
    const double a = (k + 0.5) * M_PI / 2;
    const auto xz = at(g.rc, a);
    boxAlong(out, xz[0], 0.75 + 1.2, xz[1], 0.55, 1.2, 0.04, a, {0.2, 0.19, 0.18}, CN);
  }
  double yTop = roof(out, g, 12, R_FIN_0);
  for (size_t t = 1; t < TIERS.size(); t++) {
    const Tier& tier = TIERS[t];
    prism(out, 0, 0, yTop - 0.3, under(tier, tier.rc) + 0.05, R_CORE, 24, CORE, CN, R_CORE, false);
    fins(out, 8, R_FIN, over(TIERS[t - 1], R_FIN) - 0.15, under(tier, R_FIN) - 0.3, 0.36, 1.0);
    yTop = roof(out, tier, 8, R_FIN);
  }
  const double MT = surfaceTag("metal");
  const double y0 = yTop;
  column_ts::lathe(out, 0, 0, {{1.0, y0 - 0.1}, {1.05, y0 + 0.35}, {0.95, y0 + 0.5}, {0.55, y0 + 0.55}}, 24, SORIN, MT);
  column_ts::lathe(out, 0, 0, {{0.55, y0 + 0.55}, {0.9, y0 + 0.75}, {0.95, y0 + 1.05}, {0.7, y0 + 1.25}, {0.3, y0 + 1.3}}, 24, SORIN, MT);
  const double yr0 = y0 + 1.3, yr1 = 27.4;
  prism(out, 0, 0, yr0, yr1, 0.3, 12, SORIN, MT, 0.26, false);
  for (int k = 0; k < 9; k++) {
    const double y = yr0 + 0.35 + k * ((yr1 - yr0 - 0.6) / 8);
    const double r = 0.9 - k * 0.025;
    column_ts::lathe(out, 0, 0, {{0.25, y - 0.2}, {r - 0.1, y - 0.12}, {r, y - 0.04}, {r, y + 0.06}}, 16, SORIN, MT);
    column_ts::lathe(out, 0, 0, {{r, y + 0.06}, {r - 0.08, y + 0.14}, {0.25, y + 0.18}}, 16, SORIN_EDGE, MT);
  }
  const double yc = yr1;
  column_ts::lathe(out, 0, 0, {{0.2, yc}, {0.42, yc + 0.25}, {0.5, yc + 0.9}, {0.36, yc + 1.3}, {0.12, yc + 1.5}}, 12, GILT, 0);
  for (int k = 0; k < 8; k++) {
    const double a = ((double)k / 8) * M_PI * 2;
    const auto xz = at(0.55, a);
    boxAlong(out, xz[0], yc + 1.05, xz[1], 0.12, 0.55, 0.04, a, GILT, 0);
  }
  column_ts::lathe(out, 0, 0, {{0.12, yc + 1.5}, {0.07, yc + 1.75}, {0.24, yc + 1.95}, {0.26, yc + 2.15}, {0.18, yc + 2.38}, {0.01, yc + 2.6}}, 12, GILT, 0);
}

}  // namespace sf_lmt17_pagoda_ts
}  // namespace geo
