// landmarks/paris/palaces/cigale.ts — La Cigale, 120 Boulevard de Rochechouart (Starck, 1987): the white wall with its wave head and
// portholes, the red banner on its mast, the lit entrance gable, the white tower with its bowed bays and loggia. Line-by-line;
// `// cigale.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace cigale_ts {

// cigale.ts:5-6 — the design footprint
constexpr double FIXED = 0;
constexpr double HX = 21.05;
constexpr double HZ = 22.6;
// cigale.ts:7-10
const Rgb WHITE = hex("#e9e8e2");
const Rgb NEON = hex("#d6301f");
const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// cigale.ts:12 — OSM's plan (way 77807777) in this frame
inline const std::vector<Ring>& PLAN() {
  static const std::vector<Ring> plan = {palaces::pts({-21.1, 3.1, -14.8, -3.4, -16.5, -13.5, 10.2, -13.5, 12.3, -9.3, 21, 13.6, -3.8, 22.5, -5.5, 17.8})};
  return plan;
}

// cigale.ts:35 — the wave along the wall's head at x: a hump at the left end, a valley in the middle, rising to the tower
inline double wave(double x) {
  const double t = (x + 19.3) / 20.3;
  const double hump = 15.4 - 3.4 * std::pow(jsMin(1, std::fabs(t - 0.2) / 0.42), 2);
  const double rise = t > 0.62 ? (t - 0.62) * 9 : 0;
  const double left = t < 0.2 ? -6 * (0.2 - t) * (0.2 - t) * 25 : 0;
  return hump + rise * rise * 0.35 + rise * 0.25 + left;
}

// cigale.ts:112-127 — a bowed bay: its projecting body, flat-curved in three facets, two windows, the band under and over it
inline void bow(MeshBuilder& out, double x, double z, double y0, double y1) {
  const double hw = 2.7;
  const double d = 1.15;
  const Rgb f = hex("#3f4247");
  const std::array<std::array<double, 2>, 4> pts3 = {{{-hw, 0}, {-hw + 0.9, d}, {hw - 0.9, d}, {hw, 0}}};
  for (int i = 0; i < 3; i++) {
    const double a = pts3[i][0];
    const double ad = pts3[i][1];
    const double b = pts3[i + 1][0];
    const double bd = pts3[i + 1][1];
    const double L = jsOr1(jsHypot({b - a, bd - ad}));
    const V3 n = {(bd - ad) / L * -1, 0, -(b - a) / L};
    out.quad({V3{x + a, y0 - 0.45, z - ad}, V3{x + b, y0 - 0.45, z - bd}, V3{x + b, y1 + 0.45, z - bd}, V3{x + a, y1 + 0.45, z - ad}}, n, UV, WHITE, FIXED);
  }
  palaces::rectOn(out, palaces::F::mz, z - d, x - 1.7, x - 0.15, y0 + 0.3, y1 - 0.2, f, 0.03);
  palaces::rectOn(out, palaces::F::mz, z - d, x + 0.15, x + 1.7, y0 + 0.3, y1 - 0.2, f, 0.03);
  for (const double y : {y0 - 0.5, y1 + 0.45}) block(out, x - hw + 0.75, x + hw - 0.75, z - d - 0.18, z, y - 0.09, y + 0.09, shade(WHITE, 1.04));
}

// cigale.ts:30 draw
inline void draw(MeshBuilder& out) {
  // cigale.ts:31
  const palaces::Pal p = palaces::palette("#e9e8e2", "#6c7276");
  // cigale.ts:32
  palaces::ExtrudeOpts eo;
  eo.eaves = 11.5;
  eo.bay = 9;
  eo.storeys = {};
  eo.rise = 1;
  eo.inset = 0.7;
  eo.dormers = false;
  palaces::extrude(out, PLAN(), p, eo);
  // cigale.ts:33-34
  const double z = -22;
  const double X0 = -19.3;
  const double X1 = 1;
  // cigale.ts:36-47 the wave: the wall a strip of quads, its head following the curve, thick enough to have a top
  const int m = 22;
  for (int i = 0; i < m; i++) {
    const double a = X0 + ((X1 - X0) * i) / m;
    const double b = X0 + ((X1 - X0) * (i + 1)) / m;
    out.quad({V3{a, 0, z}, V3{b, 0, z}, V3{b, wave(b), z}, V3{a, wave(a), z}}, V3{0, 0, -1}, UV, WHITE, FIXED);
    out.quad({V3{a, wave(a), z}, V3{b, wave(b), z}, V3{b, wave(b) - 0.5, z + 8}, V3{a, wave(a) - 0.5, z + 8}}, V3{0, 1, 0}, UV, shade(WHITE, 0.94), FIXED);
    out.quad({V3{a, 0, z + 8}, V3{b, 0, z + 8}, V3{b, wave(b) - 0.5, z + 8}, V3{a, wave(a) - 0.5, z + 8}}, V3{0, 0, 1}, UV, shade(WHITE, 0.9), FIXED);
    // the thin lip
    out.quad({V3{a, wave(a), z - 0.08}, V3{b, wave(b), z - 0.08}, V3{b, wave(b) - 0.22, z - 0.08}, V3{a, wave(a) - 0.22, z - 0.08}}, V3{0, 0, -1}, UV,
             shade(WHITE, 1.04), FIXED);
  }
  // cigale.ts:48 the end wall on the left, up to the wave
  out.quad({V3{X0, 0, z}, V3{X0, wave(X0), z}, V3{X0, wave(X0) - 0.5, z + 8}, V3{X0, 0, z + 8}}, V3{-1, 0, 0}, UV, shade(WHITE, 0.9), FIXED);
  // cigale.ts:49-51 the portholes, wandering
  for (const auto& xy : std::array<std::array<double, 2>, 7>{{{-16.9, 10.1}, {-13.8, 9.3}, {-10.7, 9}, {-7.7, 8.5}, {-4.8, 8.9}, {-2.2, 9.5}, {-0.4, 11.2}}}) {
    palaces::discFront(out, xy[0], xy[1], z - 0.03, 0.62, shade(WHITE, 0.72));
    palaces::discFront(out, xy[0], xy[1], z - 0.05, 0.5, hex("#3f4247"));
  }
  // cigale.ts:53-63 the tiles of the street storey, its doors, the entrance's lit gable
  palaces::rectOn(out, palaces::F::mz, z, X0, X1 + 8, 0, 3.6, shade(WHITE, 0.98), 0.03);
  for (double x = X0 + 0.5; x < X1 + 8; x += 0.5) palaces::rectOn(out, palaces::F::mz, z, x - 0.012, x + 0.012, 0, 3.6, shade(WHITE, 0.8), 0.04);
  for (double y = 0.5; y < 3.6; y += 0.5) palaces::rectOn(out, palaces::F::mz, z, X0, X1 + 8, y - 0.012, y + 0.012, shade(WHITE, 0.8), 0.04);
  for (const auto& ab : std::array<std::array<double, 2>, 4>{{{-18, -16.2}, {-13.5, -11.7}, {-4.6, -2.8}, {-1.6, 0.2}}})
    palaces::rectOn(out, palaces::F::mz, z, ab[0], ab[1], 0, 2.6, hex("#55524e"), 0.06);
  palaces::rectOn(out, palaces::F::mz, z, -10, -5.8, 0, 2.8, hex("#26292c"), 0.06);
  palaces::litOn(out, palaces::F::mz, z, -9.6, -6.2, 0.2, 2.5, hex("#a68c5e"), 0.07);
  for (const double x : {-8.7, -7.9, -7.1}) palaces::rectOn(out, palaces::F::mz, z, x - 0.03, x + 0.03, 0.2, 2.5, hex("#26292c"), 0.08);
  out.quad({V3{-10.2, 3, z - 0.4}, V3{-5.6, 3, z - 0.4}, V3{-7.9, 3.8, z - 0.4}, V3{-7.9, 3.8, z - 0.4}}, V3{0, 0, -1}, UV, shade(WHITE, 1.03), FIXED);
  block(out, -10.2, -5.6, z - 0.4, z, 2.9, 3, hex("#40403f"));
  palaces::lettersOn(out, palaces::F::mz, z, -7.9, 3.25, "LA CIGALE", palaces::LetterOpts{0.72, NEON, 0.72, 0.13, 0.14, EMIT, 0.5});
  // cigale.ts:65-72 the banner on its mast
  const double bx = -13.9;
  block(out, bx - 0.04, bx + 0.04, z - 0.42, z - 0.34, 4, 15.3, hex("#c6c6c0"));
  block(out, bx - 0.75, bx + 0.75, z - 0.45, z - 0.38, 4.4, 13.2, NEON);
  const std::string word = "LACIGALE";
  for (int i = 0; i < (int)word.size(); i++) {
    palaces::lettersOn(out, palaces::F::mz, z - 0.45, bx, 12.1 - i * 0.93, std::string(1, word[i]),
                       palaces::LetterOpts{0.76, hex("#f6efe2"), 0.9, 0.15, std::nullopt, EMIT, 0.02});
  }
  // cigale.ts:74-84 the tower on the right: three bows stacked, the plain side panels, the loggia
  const double T0 = 1;
  const double T1 = 9;
  block(out, T0, T1, z, z + 8, 0, 22, WHITE);
  for (const auto& yy : std::array<std::array<double, 2>, 3>{{{4.8, 7.5}, {9.9, 12.6}, {15, 17.7}}}) bow(out, (T0 + T1) / 2 + 0.2, z, yy[0], yy[1]);
  block(out, T0 + 1.1, T1 - 0.4, z + 0.6, z + 7.5, 22, 25.2, hex("#d3dadb"));
  for (double x = T0 + 1.3; x < T1 - 0.4; x += 0.7) palaces::rectOn(out, palaces::F::mz, z + 0.6, x - 0.03, x + 0.03, 22, 25.2, WHITE, 0.03);
  block(out, T0 + 0.8, T1 - 0.1, z + 0.3, z + 7.8, 25.2, 25.5, shade(WHITE, 1.02));
  block(out, T0, T1, z - 0.1, z + 8, 21.8, 22.1, shade(WHITE, 1.03));
  // cigale.ts:85 the rest of the plan, a plain white block up to the mass behind
  block(out, -10, 9, z + 8, z + 16, 0, 17, shade(WHITE, 0.96));
}

}  // namespace cigale_ts

// cigale.ts:24 cigale
inline void cigale(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, cigale_ts::HX, cigale_ts::HZ, [](MeshBuilder& q) { cigale_ts::draw(q); });
}

}  // namespace geo
