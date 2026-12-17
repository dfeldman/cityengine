// lmF4 (o): paris/venues/parc-des-princes.ts. Line-by-line; `// parc-des-princes.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_venues_bowl.hpp"
#include "paris_lmt30_charlety.hpp"

namespace geo {
namespace lmf4 {
namespace parcprinces_ts {
using namespace bowl_ts;
using lmt30::charlety_ts::fin;
using lmt30::charlety_ts::evenly;
using lmt30::charlety_ts::footballPitch;
using lmt30::charlety_ts::Section;
inline const Rgb CONC = {0.74, 0.73, 0.7};  // :7
inline const Rgb CONC_DK = {0.55, 0.55, 0.53};
inline const Rgb GLASS = {0.16, 0.19, 0.22};
inline const Rgb ROOF = {0.7, 0.71, 0.72};
inline const Rgb SOFFIT = {0.5, 0.51, 0.52};
inline const Rgb BLUE = {0.1, 0.18, 0.42};
inline const Rgb BLUE2 = {0.13, 0.22, 0.5};
inline const Rgb RED = {0.62, 0.1, 0.12};
inline const Rgb WHITE = {0.88, 0.88, 0.88};

// parc-des-princes.ts:17
inline void parcDesPrinces(MeshBuilder& out, const Fit& fit) {
  const double conc = surfaceTag("concrete");
  const double A = std::min(std::max(fit.hx, 60.0), 125.0);
  const double B = std::min(std::max(fit.hz, 45.0), 95.0);
  const double kx = A / 119;
  const double kz = B / 88;
  auto S = [&](double a, double b, double n) -> Sup { return {a * kx, b * kz, n}; };
  const Sup outer = S(119, 88, 2.1);
  const Sup voidS = S(82.5, 56, 3);
  const double g = groundMid(fit);
  auto K = [](const Rgb& c) { return [c](int, double) { return c; }; };
  auto opt = [&](int segs, double tag = FIXED) { BandOpts o; o.segs = segs; o.tag = tag; return o; };

  footballPitch(out, g + 0.6, 105 * std::min(kx, 1.0), 68 * std::min(kz, 1.0), &voidS);

  const Sup low0 = S(82.5, 56, 3);
  const Sup low1 = S(100, 72, 2.6);
  const Sup up0 = S(101.5, 73.5, 2.5);
  const Sup up1 = S(113, 83, 2.2);
  const double yL0 = g + 1.8;
  const double yL1 = g + 12;
  const double yU0 = g + 15;
  const double yU1 = g + 29;
  band(out, S(82.3, 55.8, 3), g + 0.5, S(82.3, 55.8, 3), yL0, IN, K(CONC_DK), opt(96, conc));
  auto seat = [](int tier, int row) {
    return [tier, row](int, double th) -> Rgb {
      const bool paris = jsSin(th) < -0.55;
      if (paris && tier == 1) return row % 2 ? RED : WHITE;
      if (row == 0) return RED;
      return row % 2 ? BLUE : BLUE2;
    };
  };
  const int rows = 6;
  auto lerpS = [](const Sup& s0, const Sup& s1, double f) -> Sup { return {s0.a + (s1.a - s0.a) * f, s0.b + (s1.b - s0.b) * f, s0.n + (s1.n - s0.n) * f}; };
  for (int r = 0; r < rows; r++) {
    band(out, lerpS(low0, low1, (double)r / rows), yL0 + ((yL1 - yL0) * r) / rows, lerpS(low0, low1, (double)(r + 1) / rows), yL0 + ((yL1 - yL0) * (r + 1)) / rows, IN, seat(0, r), opt(96));
    band(out, lerpS(up0, up1, (double)r / rows), yU0 + ((yU1 - yU0) * r) / rows, lerpS(up0, up1, (double)(r + 1) / rows), yU0 + ((yU1 - yU0) * (r + 1)) / rows, IN, seat(1, r), opt(96));
  }
  band(out, low1, yL1, up0, yL1, UP, K(CONC), opt(96, conc));
  band(out, up0, yL1, up0, yU0, IN, K(GLASS), opt(96));
  band(out, up1, g, up1, yU1 + 1.2, OUT, K(CONC_DK), opt(100, conc));
  const double yy[3][2] = {{9, 10.6}, {17, 18.6}, {24.5, 26}};
  for (const auto& y01 : yy) band(out, S(113.1, 83.1, 2.2), g + y01[0], S(113.1, 83.1, 2.2), g + y01[1], OUT, K(GLASS), opt(100));
  band(out, up1, yU1 + 1.2, S(112, 82, 2.2), yU1 + 1.2, UP, K(CONC), opt(100, conc));
  band(out, S(115, 85, 2.15), g - 0.5, S(115, 85, 2.15), g + 5, OUT, K(GLASS), opt(100));
  band(out, S(115.2, 85.2, 2.15), g + 5, S(115.2, 85.2, 2.15), g + 6.2, OUT, K(CONC), opt(100, conc));
  band(out, S(113, 83, 2.2), g + 6.2, S(115.2, 85.2, 2.15), g + 6.2, UP, K(CONC), opt(100, conc));

  const Sup roofIn = S(84.5, 58, 3);
  const double yr = g + 33;
  auto arm = [&](double th) { return supR(outer, th) - supR(roofIn, th); };
  const double armMin = 26 * std::min(kx, kz);
  const double armMax = 37 * std::max(kx, kz);
  auto crest = [&](double th) { return g + 37 + 11 * std::min(1.0, std::max(0.0, (arm(th) - armMin) / std::max(1.0, armMax - armMin))); };
  const std::vector<double> ths = evenly(outer, 50, 0.5);
  for (const double th : ths) {
    const double R = supR(outer, th);
    const double Ri = supR(roofIn, th);
    const double L = R - Ri;
    const double yc = crest(th);
    const double ym = (yc + yr) / 2;
    const std::vector<Section> sec = {
      {{{R - 4.2, g - 0.5}, {R - 1.4, g - 0.5}}},
      {{{R - 4.6, g + 0.3 * (yc - g)}, {R - 0.7, g + 0.3 * (yc - g)}}},
      {{{R - 5.4, g + 0.6 * (yc - g)}, {R - 0.2, g + 0.62 * (yc - g)}}},
      {{{R - 6.2, g + 0.8 * (yc - g)}, {R, g + 0.85 * (yc - g)}}},
      {{{R - 6.8, yc - 4.2}, {R - 1.2, yc}}},
      {{{R - 0.28 * L, yc - 4}, {R - 0.28 * L, yc - 0.7}}},
      {{{R - 0.62 * L, ym - 2.1}, {R - 0.62 * L, ym + 0.1}}},
      {{{Ri - 0.4, yr - 1.3}, {Ri - 0.4, yr + 0.4}}},
    };
    fin(out, sec, jsCos(th), jsSin(th), 1.3, CONC, conc);
  }
  const Sup roofOut = S(115, 84.6, 2.15);
  auto yRoofOut = [&](double th) { return crest(th) - 3.6; };
  band(out, roofOut, YH(yRoofOut), roofIn, yr - 1.2, IN, K(ROOF), opt(150));
  band(out, roofOut, YH([&](double th) { return yRoofOut(th) - 0.5; }), roofIn, yr - 1.7, DOWN, K(SOFFIT), opt(150));
  band(out, S(84.4, 57.9, 3), yr - 2.6, S(84.4, 57.9, 3), yr - 1.0, IN, K(CONC), opt(150, conc));
  band(out, S(84.4, 57.9, 3), yr - 2.6, S(85.4, 58.9, 3), yr - 2.6, DOWN, K(CONC_DK), opt(150, conc));
  band(out, S(113.4, 83.4, 2.2), yU1 + 1.2, roofOut, YH([&](double th) { return yRoofOut(th) - 0.5; }), OUT, K(CONC_DK), opt(100, conc));
  for (int i = 0; i < 120; i++) {
    const double th = ((double)i / 120) * M_PI * 2;
    const V3 p = supAt(S(85, 58.5, 3), th, yr - 2.75);
    box(out, p[0], p[1], p[2], 0.5, 0.12, 0.5, {1, 0.97, 0.86}, EMIT);
  }
}
}  // namespace parcprinces_ts
}  // namespace lmf4
}  // namespace geo
