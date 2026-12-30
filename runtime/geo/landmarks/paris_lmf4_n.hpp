// lmF4 (n): paris/venues/jean-bouin.ts. Line-by-line; `// jean-bouin.ts:N`.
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

namespace geo {
namespace lmf4 {
namespace jeanbouin_ts {
using namespace bowl_ts;
inline const Rgb SKIN = {0.86, 0.85, 0.81};  // :7
inline const Rgb HOLE = {0.24, 0.25, 0.26};
inline const Rgb SEAT = {0.2, 0.24, 0.32};
inline const Rgb SEAT2 = {0.24, 0.28, 0.36};
inline const Rgb CONC = {0.66, 0.66, 0.64};
inline const Rgb GLASS = {0.15, 0.18, 0.2};
inline double hash(double i, double j) { const double s = jsSin(i * 127.1 + j * 311.7) * 43758.5453; return s - std::floor(s); }  // :14

// jean-bouin.ts:19
inline void jeanBouin(MeshBuilder& out, const Fit& fit) {
  const double conc = surfaceTag("concrete");
  const double A = std::min(std::max(fit.hx, 50.0), 100.0);
  const double B = std::min(std::max(fit.hz, 40.0), 90.0);
  const double kx = A / 95.7;
  const double kz = B / 82.8;
  auto S = [&](double a, double b, double n) -> Sup { return {a * kx, b * kz, n}; };
  const double g = groundMid(fit);
  const double y = g + 0.5;

  const Sup voidS = S(65.5, 42.5, 7);
  disc(out, voidS, y - 0.02, {0.24, 0.45, 0.2}, 64);
  const double L = 50 * std::min(1.0, kx);
  const double W = 35 * std::min(1.0, kz);
  for (int i = 0; i < 10; i++) {
    const double x0 = -L + (2 * L * i) / 10;
    const double x1 = -L + (2 * L * (i + 1)) / 10;
    quadN(out, {{{x0, y + 0.03, -W}, {x1, y + 0.03, -W}, {x1, y + 0.03, W}, {x0, y + 0.03, W}}}, {0, 1, 0}, i % 2 ? Rgb{0.26, 0.49, 0.22} : Rgb{0.3, 0.53, 0.25});
  }
  double lift = 0;
  auto line = [&](double x0, double z0, double x1, double z1) {
    lift += 0.004;
    box(out, (x0 + x1) / 2, y + 0.06 + lift, (z0 + z1) / 2, std::max(0.07, std::fabs(x1 - x0) / 2), 0.01, std::max(0.07, std::fabs(z1 - z0) / 2), LINE, 0);
  };
  const double G = L + 8 * std::min(1.0, kx);
  line(-G, -W, G, -W); line(-G, W, G, W); line(-G, -W, -G, W); line(G, -W, G, W);
  for (const double x : {-L, -L + 22, 0.0, L - 22, L}) line(x, -W, x, W);
  for (const double s : {-1.0, 1.0}) {
    for (const double zp : {-2.8, 2.8}) box(out, s * L, y + 6, zp, 0.1, 6, 0.1, LINE, 0);
    box(out, s * L, y + 3, 0, 0.08, 0.08, 2.8, LINE, 0);
  }

  const Sup t0 = S(66, 43, 7);
  const Sup t1 = S(88, 74, 3.4);
  const int rows = 7;
  for (int r = 0; r < rows; r++) {
    const double f0 = (double)r / rows;
    const double f1 = (double)(r + 1) / rows;
    auto lerp = [&](double f) -> Sup { return {t0.a + (t1.a - t0.a) * f, t0.b + (t1.b - t0.b) * f, t0.n + (t1.n - t0.n) * f}; };
    BandOpts bo; bo.segs = 96;
    band(out, lerp(f0), g + 2 + 16 * f0, lerp(f1), g + 2 + 16 * f1, IN, [&](int, double) { return r % 2 ? SEAT : SEAT2; }, bo);
  }
  {
    BandOpts bo; bo.segs = 96; bo.tag = conc;
    band(out, S(65.8, 42.8, 7), y - 0.4, S(65.8, 42.8, 7), g + 2, IN, [&](int, double) { return CONC; }, bo);
  }

  const Sup outer = S(95.7, 82.8, 2.8);
  const Sup crest = S(93, 79.5, 3);
  const Sup edge = S(70, 47, 5);
  const double yE = g + 19;
  const double yC = g + 24;
  const double yI = g + 21.5;
  {
    BandOpts bo; bo.segs = 120;
    band(out, S(94.6, 81.6, 2.8), g - 0.5, S(94.6, 81.6, 2.8), g + 4, OUT, [&](int, double) { return GLASS; }, bo);
  }
  const std::vector<std::pair<Sup, double>> st = {{outer, g + 4}, {outer, g + 11}, {outer, yE}, {S(95, 82, 2.9), yE + 2.8}, {crest, yC}, {S(84, 66, 3.6), yC - 0.5}, {S(77, 57, 4.2), yI + 0.7}, {edge, yI}};
  const int segs = 120;
  for (size_t k = 0; k + 1 < st.size(); k++) {
    const Sup s0 = st[k].first;
    const double y0 = st[k].second;
    const Sup s1 = st[k + 1].first;
    const double y1 = st[k + 1].second;
    const bowl_ts::Face face = k < 3 ? OUT : IN;
    {
      BandOpts bo; bo.segs = segs; bo.tag = conc;
      band(out, s0, y0, s1, y1, face, [&](int, double) { return SKIN; }, bo);
    }
    if (k >= 4) {
      BandOpts bo; bo.segs = 80; bo.tag = conc;
      band(out, s0, y0 - 0.6, s1, y1 - 0.6, DOWN, [&](int, double) { return CONC; }, bo);
    }
    for (int i = 0; i < segs; i++) {
      const double h = hash(i, (double)k);
      if (h < 0.18) continue;
      const double ta = ((i + 0.5 - 0.3 - 0.15 * h) / segs) * M_PI * 2;
      const double tb = ((i + 0.5 + 0.3 + 0.15 * h) / segs) * M_PI * 2;
      const double tm = ((i + 0.5) / segs) * M_PI * 2;
      const double fy = 0.22 + 0.25 * h;
      auto at = [&](double th, double f) -> V3 {
        const double r0 = supR(s0, th);
        const double r1 = supR(s1, th);
        const double r = r0 + (r1 - r0) * f;
        const double off = face == OUT ? 0.08 : 0.06;
        return {jsCos(th) * (r + (face == OUT ? off : 0)), y0 + (y1 - y0) * f + (face == IN ? off : 0), jsSin(th) * (r + (face == OUT ? off : 0))};
      };
      const std::array<V3, 4> p = {at(tm, 0.5 - fy), at(tb, 0.5), at(tm, 0.5 + fy), at(ta, 0.5)};
      const double rx = jsCos(tm);
      const double rz = jsSin(tm);
      quadN(out, p, face == OUT ? V3{rx, 0, rz} : V3{-rx * 0.3, 1, -rz * 0.3}, HOLE);
    }
  }
  {
    BandOpts bo; bo.segs = 96; bo.tag = conc;
    band(out, edge, yI - 1.4, edge, yI, IN, [&](int, double) { return SKIN; }, bo);
  }
  for (int i = 0; i < 72; i++) {
    const V3 p = supAt(S(70.6, 47.6, 5), ((double)i / 72) * M_PI * 2, yI - 1.55);
    box(out, p[0], p[1], p[2], 0.4, 0.1, 0.4, {1, 0.97, 0.86}, 0.5);
  }
}
}  // namespace jeanbouin_ts
}  // namespace lmf4
}  // namespace geo
