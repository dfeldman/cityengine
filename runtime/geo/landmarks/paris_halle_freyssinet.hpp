// landmarks/paris/palaces/halle-freyssinet.ts — halleFreyssinet (La Halle Freyssinet, Station F: the scalloped eaves and the two barrel shells).
// Line-by-line; `// halle-freyssinet.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace halle_freyssinet_ts {

// halle-freyssinet.ts:7-8
constexpr double FIXED_ = 0;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// halle-freyssinet.ts:10-20
constexpr double HX = 153.8;
constexpr double HZ = 36;
constexpr double BAY = 8.1;
constexpr double SPRING = 7.8;
constexpr double CROWN = 13.6;
constexpr double SIDE_SPRING = 6.5;
constexpr double SIDE_CROWN = 8.2;

// halle-freyssinet.ts:41 The -z edge of the plan: straight, then drawn in over the last 52 m (OSM).
inline double edge(double x) { return x < 101.5 ? -36 : -36 + ((x - 101.5) / 52.3) * 9.4; }

// halle-freyssinet.ts:103 A barrel shell along x, its section a segmental arc over zc +- hw, ribs at every bay.
inline void barrel(MeshBuilder& out, double x0, double x1, double zc, double hw, double y0, double rise, const Rgb& c, int segs, int bays, const Rgb& rib) {
  auto P = [&](double t) -> std::array<double, 2> {
    const double a = M_PI * t;
    return {zc - jsCos(a) * hw, y0 + jsSin(a) * rise};
  };
  // halle-freyssinet.ts:109-122
  for (int k = 0; k < segs; k++) {
    const auto za_ya = P((double)k / segs);
    const auto zb_yb = P((double)(k + 1) / segs);
    const double za = za_ya[0], ya = za_ya[1], zb = zb_yb[0], yb = zb_yb[1];
    const double ny = zb - za;
    const double nz = -(yb - ya);
    const double l = jsOr1(jsHypot({ny, nz}));
    const Rgb tone = shade(c, 0.96 + 0.05 * jsSin((M_PI * (k + 0.5)) / segs));
    out.quad({{{x0, ya, za}, {x1, ya, za}, {x1, yb, zb}, {x0, yb, zb}}}, {0, ny / l, nz / l}, UV, tone, FIXED_);
    for (int i = 0; i <= bays; i++) {
      const double x = x0 + ((x1 - x0) * i) / bays;
      out.quad({{{x - 0.14, ya + 0.04, za}, {x + 0.14, ya + 0.04, za}, {x + 0.14, yb + 0.04, zb}, {x - 0.14, yb + 0.04, zb}}}, {0, ny / l, nz / l}, UV, shade(rib, 2.6), FIXED_);
    }
  }
}

// halle-freyssinet.ts:127 One little vault of the eaves: over x0..x1, running from z0 at the shell's foot out to the edge z1.
inline void side(MeshBuilder& out, double x0, double x1, double z0, double z1, const Rgb& c, const Rgb& under) {
  const int segs = 5;
  const double hw = (x1 - x0) / 2;
  const double cx = (x0 + x1) / 2;
  const double nz = jsSign(z1 - z0);
  auto pt = [&](double t) -> std::array<double, 2> {
    const double a = M_PI * t;
    return {cx - jsCos(a) * hw, SIDE_SPRING + jsSin(a) * (SIDE_CROWN - SIDE_SPRING)};
  };
  // halle-freyssinet.ts:135-147
  for (int k = 0; k < segs; k++) {
    const auto a_ = pt((double)k / segs);
    const auto b_ = pt((double)(k + 1) / segs);
    const double xa = a_[0], ya = a_[1], xb = b_[0], yb = b_[1];
    const double l = jsOr1(jsHypot({ya - yb, xb - xa}));
    out.quad({{{xa, ya, z0}, {xb, yb, z0}, {xb, yb, z1}, {xa, ya, z1}}}, {(ya - yb) / l, (xb - xa) / l, 0}, UV, c, FIXED_);
    out.quad({{{xa, ya - 0.22, z0}, {xb, yb - 0.22, z0}, {xb, yb - 0.22, z1}, {xa, ya - 0.22, z1}}}, {(yb - ya) / l, (xa - xb) / l, 0}, UV, under, FIXED_);
    out.quad({{{xa, ya - 0.22, z1}, {xb, yb - 0.22, z1}, {xb, yb, z1}, {xa, ya, z1}}}, {0, 0, nz}, UV, shade(c, 1.06), FIXED_);
    out.quad({{{xa, SIDE_SPRING, z0}, {xb, SIDE_SPRING, z0}, {xb, yb, z0}, {xa, ya, z0}}}, {0, 0, nz}, UV, under, FIXED_);
  }
}

// halle-freyssinet.ts:152 A filled segmental arc on an end of the hall, as a fan.
inline void archFan(MeshBuilder& out, double x, palaces::F f, double zc, double hw, double y0, double rise, const Rgb& c) {
  const int n = 10;
  const double d = f == Face::mx ? -0.03 : 0.03;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI;
    const double a1 = ((double)(i + 1) / n) * M_PI;
    out.quad({{{x + d, y0, zc}, {x + d, y0 + jsSin(a0) * rise, zc + jsCos(a0) * hw}, {x + d, y0 + jsSin(a1) * rise, zc + jsCos(a1) * hw}, {x + d, y0, zc}}},
             {f == Face::mx ? -1.0 : 1.0, 0, 0}, UV, c, FIXED_);
  }
}

// halle-freyssinet.ts:43 draw
inline void draw(MeshBuilder& out) {
  using palaces::F;
  // halle-freyssinet.ts:44-52
  const Rgb concrete = hex("#8f8d84");
  const Rgb under = shade(concrete, 0.62);
  const Rgb glass{0.2, 0.24, 0.27};
  const Rgb frame = hex("#2c2f31");
  const double X0 = -153.7;
  const double X1 = 153.7;
  const int n = (int)jsRound((X1 - X0) / BAY);
  const double bay = (X1 - X0) / n;
  // halle-freyssinet.ts:53-56 the hall's body under the shells, set back from the eaves
  const double wz = 30.5;
  block(out, X0 + 0.6, X1 - 0.6, -24, wz - 0.3, 0, SIDE_SPRING, shade(glass, 0.7));
  block(out, X0 + 0.6, X1 - 0.6, -24, 24, SIDE_SPRING, SPRING, shade(glass, 0.7));
  // halle-freyssinet.ts:57-58 the two great shells and their ribs
  for (const double zc : {-12.0, 12.0}) barrel(out, X0, X1, zc, 12, SPRING, CROWN - SPRING, concrete, 10, n, frame);
  // halle-freyssinet.ts:59-60 the valley between them
  block(out, X0, X1, -0.5, 0.5, SPRING - 0.2, SPRING + 0.35, shade(concrete, 0.8));
  // halle-freyssinet.ts:61-62 the high glass ribbon along each shell's outer foot
  for (const double s : {-1.0, 1.0}) block(out, X0 + 0.4, X1 - 0.4, s * 24 - 0.35, s * 24 + 0.35, SIDE_CROWN - 1.2, SPRING + 0.4, glass);
  // halle-freyssinet.ts:63-69 the eaves: one little vault to a bay, both sides
  for (int i = 0; i < n; i++) {
    const double x0 = X0 + bay * i;
    const double x1 = x0 + bay;
    side(out, x0, x1, -24, edge((x0 + x1) / 2), concrete, under);
    side(out, x0, x1, 24, 36, concrete, under);
  }
  // halle-freyssinet.ts:70-86 the glass wall under them
  for (const auto& zf : {std::pair<double, F>{-wz, Face::mz}, std::pair<double, F>{wz, Face::pz}}) {
    const double z = zf.first;
    const F f = zf.second;
    for (int i = 0; i < n; i++) {
      const double x = X0 + bay * (i + 0.5);
      const double zz = f == Face::mz ? jsMax(-wz, edge(x) + 3) : z;
      if (f == Face::mz && zz < -24) block(out, x - bay / 2, x + bay / 2, zz + 0.3, -24, 0, SIDE_SPRING, shade(glass, 0.7));
      palaces::rectOn(out, f, zz, x - bay / 2, x + bay / 2, 0, SIDE_SPRING, glass, 0.06);
      for (const double k : {-1.0, 0.0, 1.0}) palaces::rectOn(out, f, zz, x + (k * bay) / 3 - 0.05, x + (k * bay) / 3 + 0.05, 0, SIDE_SPRING, frame, 0.09);
      palaces::rectOn(out, f, zz, x - bay / 2, x + bay / 2, 2.9, 3.05, frame, 0.09);
      if ((i * 7) % 11 < 3) palaces::rectOn(out, f, zz, x - bay * 0.32, x + bay * 0.32, 0.3, 2.8, hex("#7f7464"), 0.075);
      block(out, x - bay / 2 - 0.22, x - bay / 2 + 0.22, zz - (f == Face::mz ? 2.6 : 0), zz + (f == Face::mz ? 0 : 2.6), 0, SIDE_SPRING, shade(concrete, 0.86));
    }
  }
  // halle-freyssinet.ts:87-102 the ends
  for (const auto& xf : {std::pair<double, F>{X0, Face::mx}, std::pair<double, F>{X1, Face::px}}) {
    const double x = xf.first;
    const F f = xf.second;
    const double z0 = f == Face::px ? edge(X1) + 3 : -wz;
    palaces::rectOn(out, f, x, z0, wz, 0, SPRING, glass, 0.02);
    for (const double zc : {-12.0, 12.0}) {
      archFan(out, x, f, zc, 11.6, SPRING, CROWN - SPRING - 0.25, glass);
      for (const double k : {-8.0, -4.0, 0.0, 4.0, 8.0}) palaces::rectOn(out, f, x, zc + k - 0.07, zc + k + 0.07, SPRING, SPRING + (CROWN - SPRING) * std::sqrt(1 - std::pow(k / 12, 2)) - 0.2, shade(concrete, 0.8), 0.05);
    }
    const Rgb mullion = shade(concrete, 0.8);
    for (double z = -28; z <= 28; z += 4) if (z > z0) palaces::rectOn(out, f, x, z - 0.06, z + 0.06, 0, SPRING, mullion, 0.04);
    palaces::rectOn(out, f, x, z0, wz, 4.2, 4.36, mullion, 0.04);
    palaces::rectOn(out, f, x, z0, wz, SPRING - 0.3, SPRING + 0.1, concrete, 0.05);
    palaces::archOn(out, f, x, 0, 0, 3.2, 3, shade(glass, 0.5), 0.06);
  }
  // halle-freyssinet.ts:103
  palaces::lettersOn(out, Face::mx, X0, 0, 5, "STATION F", palaces::LetterOpts{1.9, hex("#ece6d6"), 0.6, 0.24, 0.5, std::nullopt, 0.08});
}

}  // namespace halle_freyssinet_ts

// halle-freyssinet.ts:37 halleFreyssinet
inline void halleFreyssinet(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, halle_freyssinet_ts::HX, halle_freyssinet_ts::HZ, [](MeshBuilder& q) { halle_freyssinet_ts::draw(q); });
}

}  // namespace geo
