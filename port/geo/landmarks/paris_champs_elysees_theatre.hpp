// landmarks/paris/palaces/champs-elysees-theatre.ts — theatreChampsElysees (Perret's marble pavilion on the Avenue Montaigne).
// Line-by-line; `// champs-elysees-theatre.ts:N`.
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
namespace champs_elysees_theatre_ts {

// champs-elysees-theatre.ts:7-12
constexpr double FIXED_ = 0;
constexpr double HX = 22.3;
constexpr double HZ = 46.3;
inline const Rgb MARBLE = hex("#bdc0bd");
inline const Rgb GILT = hex("#caa548");
inline const Rgb GREEN = hex("#3e5548");
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// champs-elysees-theatre.ts:14-15
inline Ring PLAN() { return palaces::pts({-22.3, 44.8, -14.5, -45.9, 12, -46, 22.2, -38, 17.1, 24.8, 13.5, 28.6, 13.7, 31.5, 9.8, 32.3, 0.2, 32.8, -0.9, 46.3}); }

// champs-elysees-theatre.ts:128 A window in a gilt frame, centred at x: a stepped surround, the frame, the panes.
inline void gilt(MeshBuilder& out, double z, double x, double y0, double y1, double hw, const Rgb& glass, const Rgb& frame) {
  using palaces::rectOn;
  rectOn(out, Face::mz, z, x - hw - 0.16, x + hw + 0.16, y0 - 0.16, y1 + 0.16, shade(MARBLE, 0.8), 0.02);
  rectOn(out, Face::mz, z, x - hw, x + hw, y0, y1, frame, 0.04);
  rectOn(out, Face::mz, z, x - hw + 0.14, x + hw - 0.14, y0 + 0.14, y1 - 0.14, glass, 0.06);
  rectOn(out, Face::mz, z, x - 0.035, x + 0.035, y0 + 0.14, y1 - 0.14, frame, 0.08);
  rectOn(out, Face::mz, z, x - hw + 0.14, x + hw - 0.14, y0 + (y1 - y0) * 0.6, y0 + (y1 - y0) * 0.6 + 0.06, frame, 0.08);
}

// champs-elysees-theatre.ts:138 A pane on the drum, centred on angle `a` from its front.
inline void drumPane(MeshBuilder& out, double cx, double cz, double R, double a, double y0, double y1, double hw, const Rgb& c, const Rgb& frame) {
  const double sx = jsSin(a);
  const double sz = -jsCos(a);
  auto P = [&](double u, double y, double d) -> V3 { return {cx + sx * (R + d) + jsCos(a) * u, y, cz + sz * (R + d) + jsSin(a) * u}; };
  out.quad({{P(-hw - 0.1, y0 - 0.1, 0.02), P(hw + 0.1, y0 - 0.1, 0.02), P(hw + 0.1, y1 + 0.1, 0.02), P(-hw - 0.1, y1 + 0.1, 0.02)}}, {sx, 0, sz}, UV, frame, FIXED_);
  out.quad({{P(-hw, y0, 0.05), P(hw, y0, 0.05), P(hw, y1, 0.05), P(-hw, y1, 0.05)}}, {sx, 0, sz}, UV, c, FIXED_);
}

// champs-elysees-theatre.ts:151 The frieze's figures: pale bodies leaning into one another across the panel, drawn as tapering limbs.
inline void figures(MeshBuilder& out, double z, double x0, double x1, double y0, double y1, int k) {
  const Rgb pale = shade(MARBLE, 1.22);
  const double w = x1 - x0;
  const int n = k == 1 ? 5 : 4;
  const double lean = k == 0 ? 0.35 : k == 2 ? -0.35 : 0;
  // champs-elysees-theatre.ts:158-176
  for (int i = 0; i < n; i++) {
    const double t = (i + 0.5) / n;
    const double x = x0 + t * w;
    const double h = y1 - y0 - 0.4;
    const double up = (k == 1 && i == 2) ? 1 : 0.88 - (i % 2) * 0.16;
    const double by = y0 + 0.2;
    const double ty = by + h * up;
    const double tilt = lean * (i % 2 ? 1 : 0.5);
    const double hw = w / n / 3.6;
    out.quad({{{x - hw, by, z - 0.05}, {x + hw, by, z - 0.05}, {x + hw * 0.7 + tilt, ty - 0.45, z - 0.05}, {x - hw * 0.7 + tilt, ty - 0.45, z - 0.05}}}, {0, 0, -1}, UV, pale, FIXED_);
    out.quad({{{x - 0.17 + tilt, ty - 0.42, z - 0.05}, {x + 0.17 + tilt, ty - 0.42, z - 0.05}, {x + 0.17 + tilt, ty, z - 0.05}, {x - 0.17 + tilt, ty, z - 0.05}}}, {0, 0, -1}, UV, pale, FIXED_);
    const double s = i % 2 ? -1 : 1;
    out.quad({{{x, ty - 1.1, z - 0.05}, {x + s * hw * 1.9, ty - 0.75 + 0.12 * s, z - 0.05}, {x + s * hw * 1.9, ty - 0.55 + 0.12 * s, z - 0.05}, {x, ty - 0.8, z - 0.05}}}, {0, 0, -1}, UV, pale, FIXED_);
  }
}

// champs-elysees-theatre.ts:36 draw
inline void draw(MeshBuilder& out) {
  using palaces::rectOn;
  using palaces::slabOn;
  using palaces::lettersOn;
  using palaces::litOn;
  const Face MZ = Face::mz;
  // champs-elysees-theatre.ts:37-40 the body behind
  const palaces::Pal p = palaces::palette("#bdc0bd", "#737676");
  palaces::ExtrudeOpts eo;
  eo.eaves = 24;
  eo.bay = 4.4;
  eo.win = 1.6;
  eo.rise = 0.6;
  eo.inset = 0.3;
  eo.dormers = false;
  eo.storeys = {{6.5, 2.4}, {11, 3.2}, {16, 2.4}, {20.2, 2}};
  palaces::extrude(out, std::vector<Ring>{PLAN()}, p, eo);
  block(out, -14, 11, -14, 26, 24, 32, shade(MARBLE, 0.97));
  block(out, -14.3, 11.3, -14.3, 26.3, 31.6, 32.3, MARBLE);
  // champs-elysees-theatre.ts:43-49 the pavilion
  const double X0 = -14.5;
  const double X1 = 12;
  const double cx = (X0 + X1) / 2;
  const double z = -46.6;
  block(out, X0, X1, z, -40, 0, 27.4, MARBLE);
  // champs-elysees-theatre.ts:50-54 the deep flat cornice
  block(out, X0 - 1.0, X1 + 1.0, z - 1.5, -39.4, 27.0, 28, shade(MARBLE, 1.04));
  rectOn(out, MZ, z - 1.5, X0 - 1.0, X1 + 1.0, 27.0, 27.15, shade(MARBLE, 0.68), 0.01);
  block(out, X0 - 0.4, X1 + 0.4, z - 0.8, -39.4, 26.5, 27, shade(MARBLE, 0.97));
  // champs-elysees-theatre.ts:55-62 the corner piers
  for (const auto& ab : {std::array<double, 2>{X0, X0 + 3.9}, std::array<double, 2>{X1 - 3.9, X1}}) {
    const double a = ab[0], b = ab[1];
    slabOn(out, MZ, z, a, b, 4.8, 26.5, 0.22, shade(MARBLE, 1.02));
    rectOn(out, MZ, z - 0.22, a + 0.2, b - 0.2, 24.2, 24.34, shade(MARBLE, 0.74), 0.015);
    rectOn(out, MZ, z - 0.22, a + 0.2, a + 0.3, 8, 24.2, shade(MARBLE, 0.78), 0.015);
    rectOn(out, MZ, z - 0.22, b - 0.3, b - 0.2, 8, 24.2, shade(MARBLE, 0.78), 0.015);
    rectOn(out, MZ, z - 0.22, a + 0.9, b - 0.9, 21.2, 23.4, shade(MARBLE, 0.88), 0.015);
  }
  // champs-elysees-theatre.ts:63-72 the three bays between
  const double span = X1 - X0 - 7.8;
  const double bay = span / 3;
  const double first = X0 + 3.9;
  for (int k = 0; k <= 3; k++) {
    const double x = first + k * bay;
    if (k > 0 && k < 3) slabOn(out, MZ, z, x - 0.62, x + 0.62, 5.2, 18.2, 0.14, shade(MARBLE, 1.02));
    if (k > 0 && k < 3) for (const double t : {-0.28, 0.28}) rectOn(out, MZ, z - 0.14, x + t - 0.04, x + t + 0.04, 5.2, 18.2, shade(MARBLE, 0.74), 0.012);
  }
  // champs-elysees-theatre.ts:73-78
  for (int k = 0; k < 3; k++) {
    const double x = first + (k + 0.5) * bay;
    gilt(out, z, x, 10.0, 15.8, 1.45, p.glass, GILT);
    gilt(out, z, x, 6.9, 8.5, 1.0, p.glass, GILT);
    rectOn(out, MZ, z, x - 1.5, x + 1.5, 16.2, 17.6, shade(MARBLE, 0.9), 0.02);  // the spandrel
  }
  // champs-elysees-theatre.ts:79-81 the gilt line at the head of the pilasters
  for (const double x : {first + bay, first + 2 * bay, first - 0.1, first + 3 * bay + 0.1}) litOn(out, MZ, z - 0.15, x - 0.62, x + 0.62, 18.15, 18.3, GILT, 0.01);
  lettersOn(out, MZ, z, cx, 18.9, "THEATRE DES CHAMPS-ELYSEES", palaces::LetterOpts{0.62, GILT, 0.66, 0.075, 0.14, std::nullopt, 0.02});
  // champs-elysees-theatre.ts:82-90 Bourdelle's frieze
  const double fy0 = 20.6;
  const double fy1 = 24.6;
  const double fw = (span - 0.8) / 3;
  for (int k = 0; k < 3; k++) {
    const double x0 = first + 0.2 + k * (fw + 0.2);
    rectOn(out, MZ, z, x0, x0 + fw, fy0, fy1, shade(MARBLE, 0.6), 0.015);
    figures(out, z, x0, x0 + fw, fy0, fy1, k);
  }
  // champs-elysees-theatre.ts:91-104 the foot
  rectOn(out, MZ, z, X0 + 2, X1 - 2, 0, 3.6, hex("#3a3b37"), 0.05);
  for (int i = 0; i < 9; i++) {
    const double x = X0 + 3.3 + ((X1 - X0 - 6.6) * i) / 8;
    rectOn(out, MZ, z, x - 0.95, x + 0.95, 0.05, 3.2, i % 2 ? hex("#6a6f5a") : hex("#8a7c4a"), 0.08);
    rectOn(out, MZ, z, x - 0.7, x + 0.7, 0.3, 2.9, hex("#2b2e2d"), 0.1);
    rectOn(out, MZ, z, x - 0.04, x + 0.04, 0.3, 2.9, GILT, 0.12);
  }
  block(out, X0 + 0.3, X1 - 0.3, z - 2.3, z, 3.95, 4.5, shade(MARBLE, 1.03));
  block(out, X0 + 2.8, X1 - 2.8, z - 1.8, z, 4.5, 4.72, GREEN);
  lettersOn(out, MZ, z - 2.3, cx, 4.03, "THEATRE DES CHAMPS-ELYSEES", palaces::LetterOpts{0.4, GILT, 0.66, 0.06, 0.1, std::nullopt, 0.02});
  for (const double s : {-1.0, 1.0}) rectOn(out, MZ, z, cx + s * 11.6 - 0.65, cx + s * 11.6 + 0.65, 0.8, 2.9, hex("#2d3036"), 0.08);
  // champs-elysees-theatre.ts:105-122 the corner drum on the right
  const double dx = 16.2;
  const double dz = -40.2;
  const double R = 6;
  prism(out, dx, dz, 0, 22.3, R, 20, MARBLE, FIXED_, R, false);
  prism(out, dx, dz, 21.9, 22.7, R + 0.3, 20, shade(MARBLE, 1.04), FIXED_, R + 0.3);
  prism(out, dx, dz, 22.7, 24.0, R - 0.5, 20, shade(MARBLE, 0.97), FIXED_, R - 0.5);
  for (const double a : {-0.2, 0.35, 0.9, 1.45}) {
    drumPane(out, dx, dz, R, a, 11, 15, 0.8, p.glass, GILT);
    drumPane(out, dx, dz, R, a, 17.3, 19.4, 0.7, p.glass, GILT);
    drumPane(out, dx, dz, R, a, 7, 8.4, 0.6, p.glass, GILT);
    drumPane(out, dx, dz, R, a, 4.2, 6.2, 0.7, shade(MARBLE, 0.72), shade(MARBLE, 1.0));
    drumPane(out, dx, dz, R, a, 0, 3.2, 0.9, hex("#35352f"), GILT);
  }
}

}  // namespace champs_elysees_theatre_ts

// champs-elysees-theatre.ts:33 theatreChampsElysees
inline void theatreChampsElysees(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, champs_elysees_theatre_ts::HX, champs_elysees_theatre_ts::HZ, [](MeshBuilder& q) { champs_elysees_theatre_ts::draw(q); });
}

}  // namespace geo
