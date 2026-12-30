// landmarks/paris/palaces/bataclan.ts — bataclan (le Bataclan: the painted storey, the pagoda tiers, the cafe and the entrance).
// Line-by-line; `// bataclan.ts:N`.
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
namespace bataclan_ts {

// bataclan.ts:6-17
constexpr double FIXED_ = 0;
constexpr double HX = 22.15;
constexpr double HZ = 23.1;
inline const Rgb RED = hex("#c7303a");
inline const Rgb WINE = hex("#7a1f33");
inline const Rgb YELLOW = hex("#e3c92f");
inline const Rgb TEAL = hex("#54b09c");
inline const Rgb CREAM = hex("#ece6d4");
inline const Rgb TILE = hex("#4a3a33");
inline Ring PLAN() { return palaces::pts({22.1, 11.9, 0.2, 23.1, -18, -14, 9.3, -14}); }
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// bataclan.ts:112 Rows of red chevrons in a bay's spandrel, downward from y.
inline void chevrons(MeshBuilder& out, double z, double x, double y, double hw, int rows) {
  for (int r = 0; r < rows; r++) {
    const double yy = y - r * 0.5;
    for (const double s : {-1.0, 1.0}) {
      out.quad({{{x, yy - 0.34, z - 0.06}, {x + s * hw, yy - 0.05, z - 0.06}, {x + s * hw, yy + 0.08, z - 0.06}, {x, yy - 0.2, z - 0.06}}}, {0, 0, -1}, UV, RED, FIXED_);
    }
  }
}

// bataclan.ts:122 The grinning face in its ring: a wine rim, a pale disc, the teal of the mouth and the two eyes.
inline void roundel(MeshBuilder& out, double z, double x, double y) {
  palaces::discFront(out, x, y, z - 0.07, 0.72, hex("#b22d3f"));
  palaces::discFront(out, x, y, z - 0.09, 0.55, hex("#ebe2cc"));
  palaces::discFront(out, x, y - 0.14, z - 0.1, 0.34, TEAL, FIXED_, 10);
  for (const double s : {-1.0, 1.0}) palaces::discFront(out, x + s * 0.18, y + 0.2, z - 0.11, 0.08, hex("#222"), FIXED_, 6);
}

// bataclan.ts:178 A flared roof over a rectangle: a wide shallow skirt, a steeper top.
inline void flare(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double h) {
  const double e = 1.1;
  const double skirt = h * 0.35;
  roof(out, x0 - e, x1 + e, z0 - e, z1 + e, y, skirt, e + 0.7, e + 0.7, TILE);
  roof(out, x0 + 0.7, x1 - 0.7, z0 + 0.7, z1 - 0.7, y + skirt, h - skirt, jsMin(2.4, (x1 - x0) / 2 - 1), jsMin(2.4, (z1 - z0) / 2 - 1), shade(TILE, 0.92));
}

// bataclan.ts:130 The old pagoda's tiers, on the middle of the front.
inline void tiers(MeshBuilder& out, const palaces::Pal& p, double cx, double z) {
  using palaces::rectOn;
  const Face MZ = Face::mz;
  (void)p;
  // bataclan.ts:132-150 the first: cream, yellow pilasters, the great ring window
  const double hw1 = 9.4;
  const double d1 = z + 2;
  const double zb = -8;
  block(out, cx - hw1, cx + hw1, d1, zb, 14.8, 20.2, CREAM);
  for (const double t : {-8.8, -3.4, 3.4, 8.8}) rectOn(out, MZ, d1, cx + t - 0.34, cx + t + 0.34, 14.8, 20.2, YELLOW, 0.05);
  rectOn(out, MZ, d1, cx - hw1, cx + hw1, 19.8, 20.2, YELLOW, 0.06);
  for (const double t : {-6.1, 6.1}) {
    rectOn(out, MZ, d1, cx + t - 1.15, cx + t + 1.15, 16, 18.6, hex("#ded8c3"), 0.03);
    rectOn(out, MZ, d1, cx + t - 1.0, cx + t + 1.0, 16.2, 18.4, WINE, 0.05);
    rectOn(out, MZ, d1, cx + t - 0.03, cx + t + 0.03, 16.2, 18.4, CREAM, 0.07);
  }
  palaces::discFront(out, cx, 17.4, d1 - 0.05, 2.25, RED, FIXED_, 18);
  palaces::discFront(out, cx, 17.4, d1 - 0.08, 1.85, hex("#59636a"), FIXED_, 18);
  rectOn(out, MZ, d1, cx - 1.05, cx + 1.05, 16.5, 18.3, WINE, 0.1);
  rectOn(out, MZ, d1, cx - 1.05, cx + 1.05, 17.5, 17.56, CREAM, 0.12);
  flare(out, cx - hw1, cx + hw1, d1, zb, 20.2, 1.8);
  // bataclan.ts:151-168 the second: dormers in teal and a central pediment
  const double hw2 = 6.8;
  const double d2 = d1 + 3;
  block(out, cx - hw2, cx + hw2, d2, zb - 1, 21.6, 24.6, CREAM);
  for (const double t : {-5.0, -2.6, 2.6, 5.0}) {
    rectOn(out, MZ, d2, cx + t - 0.85, cx + t + 0.85, 22.2, 24.2, TEAL, 0.03);
    rectOn(out, MZ, d2, cx + t - 0.58, cx + t + 0.58, 22.5, 24, WINE, 0.05);
    block(out, cx + t - 1.1, cx + t + 1.1, d2 - 0.9, d2, 24.2, 24.5, TEAL);
  }
  const double nx = 0;
  out.quad({{{cx - 1.7, 22.2, d2 - 0.1}, {cx + 1.7, 22.2, d2 - 0.1}, {cx + 1.7, 23.7, d2 - 0.1}, {cx - 1.7, 23.7, d2 - 0.1}}}, {nx, 0, -1}, UV, CREAM, FIXED_);
  out.quad({{{cx - 2, 23.7, d2 - 0.1}, {cx + 2, 23.7, d2 - 0.1}, {cx, 24.9, d2 - 0.1}, {cx, 24.9, d2 - 0.1}}}, {nx, 0, -1}, UV, TEAL, FIXED_);
  palaces::discFront(out, cx, 23.2, d2 - 0.14, 0.44, RED);
  palaces::discFront(out, cx, 23.2, d2 - 0.16, 0.3, hex("#59636a"));
  // bataclan.ts:169-176 the third, a lantern framed in red with its hat
  const double hw3 = 5.1;
  const double d3 = d2 + 1.2;
  block(out, cx - hw3, cx + hw3, d3, zb - 2, 24.6, 28, CREAM);
  for (const double t : {-3.0, 0.0, 3.0}) {
    rectOn(out, MZ, d3, cx + t - 0.72, cx + t + 0.72, 25.2, 27.3, hex("#59636a"), 0.04);
    rectOn(out, MZ, d3, cx + t - 0.03, cx + t + 0.03, 25.2, 27.3, CREAM, 0.06);
  }
  for (const double t : {-1.6, 1.6}) rectOn(out, MZ, d3, cx + t - 0.3, cx + t + 0.3, 24.6, 28, RED, 0.05);
  rectOn(out, MZ, d3, cx - 1.9, cx + 1.9, 27.6, 28, RED, 0.06);
  flare(out, cx - hw3, cx + hw3, d3, zb - 2, 28, 1.3);
  block(out, cx - 0.5, cx + 0.5, d3 + 2, zb - 4, 29.3, 30.6, shade(CREAM, 0.9));
}

// bataclan.ts:34 draw
inline void draw(MeshBuilder& out) {
  using palaces::rectOn;
  using palaces::archOn;
  using palaces::litOn;
  using palaces::lettersOn;
  const Face MZ = Face::mz;
  const palaces::Pal p = palaces::palette("#ece6d4", "#585e62");
  palaces::ExtrudeOpts eo;
  eo.eaves = 13.5;
  eo.bay = 9;
  eo.rise = 1.2;
  eo.inset = 1;
  eo.dormers = false;
  palaces::extrude(out, std::vector<Ring>{PLAN()}, p, eo);
  const double z = -23.2;
  const double X0 = -22;
  const double X1 = 4.8;
  const double cx = -8.6;
  block(out, X0, X1, z, -14, 0, 14.6, CREAM);
  // bataclan.ts:42-69 the painted storey
  const double yA = 5.9;
  const double yB = 14;
  rectOn(out, MZ, z, X0, X1, yA, yB, hex("#e7d9a6"), 0.03);
  const int n = 9;
  const double step = (X1 - X0) / n;
  for (int i = 0; i < n; i++) {
    const double x = X0 + step * (i + 0.5);
    rectOn(out, MZ, z, x - step / 2 + 0.05, x - step / 2 + 0.5, yA, yB, YELLOW, 0.06);
    if (i % 2 == 0) {
      rectOn(out, MZ, z, x - 1.08, x + 1.08, yA, yB - 0.1, TEAL, 0.04);
      chevrons(out, z, x, yB - 0.3, 1.0, 3);
      archOn(out, MZ, z, x, yA + 0.1, 2.3, 5.3, RED, 0.06);
      archOn(out, MZ, z, x, yA + 0.15, 1.82, 5, WINE, 0.08);
      rectOn(out, MZ, z, x - 0.03, x + 0.03, yA + 0.15, yA + 4.9, shade(WINE, 1.6), 0.09);
      rectOn(out, MZ, z, x - 0.9, x + 0.9, yA + 3.3, yA + 3.36, shade(WINE, 1.6), 0.09);
    } else {
      rectOn(out, MZ, z, x - 0.72, x + 0.72, yA + 0.05, yA + 5.2, RED, 0.05);
      rectOn(out, MZ, z, x - 0.5, x + 0.5, yA + 0.3, yA + 4.95, WINE, 0.08);
      rectOn(out, MZ, z, x - 0.55, x + 0.55, yA + 5.2, yB - 0.1, TEAL, 0.04);
      roundel(out, z, x, yB - 1.35);
    }
  }
  // bataclan.ts:70-75 the balcony: iron, and its slab
  block(out, X0, X1, z - 0.7, z, yA - 0.2, yA, shade(CREAM, 1.03));
  block(out, X0, X1, z - 0.72, z - 0.68, yA + 1, yA + 1.08, p.dark);
  for (double x = X0; x <= X1; x += 0.5) block(out, x - 0.02, x + 0.02, z - 0.72, z - 0.68, yA, yA + 1.04, p.dark);
  // bataclan.ts:76-79 the fat red cornice, its brackets
  block(out, X0 - 0.1, X1 + 0.1, z - 0.35, -14, 14, 14.4, RED);
  block(out, X0 - 0.25, X1 + 0.25, z - 0.6, -14, 14.4, 14.85, shade(RED, 1.05));
  for (double x = X0 + 0.4; x < X1; x += 1.3) block(out, x - 0.1, x + 0.1, z - 0.3, z, 13.65, 14, RED);
  // bataclan.ts:80-81 the tiers
  tiers(out, p, cx, z);
  // bataclan.ts:82-103 the street: the cafe on the left, the entrance on the right
  const double eX0 = -0.9;
  rectOn(out, MZ, z, X0, eX0, 0, 3.1, shade(p.dark, 1.2), 0.05);
  for (double x = X0 + 0.8; x < eX0; x += 2) rectOn(out, MZ, z, x - 0.07, x + 0.07, 0, 3.1, shade(p.dark, 0.7), 0.08);
  block(out, X0, eX0, z - 0.2, z, 4.4, 5.7, hex("#17171a"));
  lettersOn(out, MZ, z - 0.2, (X0 + eX0) / 2, 4.75, "BA-TA-CLAN CAFE", palaces::LetterOpts{0.56, YELLOW, 0.6, 0.08, 0.09, EMIT, 0.02});
  const double az0 = z - 2.3;
  const int stripes = 28;
  for (int i = 0; i < stripes; i++) {
    const double a = X0 + ((eX0 - X0) * i) / stripes;
    const double b = X0 + ((eX0 - X0) * (i + 1)) / stripes;
    out.quad({{{a, 3.5, az0}, {b, 3.5, az0}, {b, 4.4, z}, {a, 4.4, z}}}, {0, 0.85, -0.5}, UV, i % 2 ? hex("#ece5c3") : hex("#ddb724"), FIXED_);
  }
  rectOn(out, MZ, az0, X0, eX0, 3.1, 3.5, hex("#ddb724"), 0.01);
  rectOn(out, MZ, z, eX0, X1, 0, 5.8, hex("#e0d8c2"), 0.03);
  rectOn(out, MZ, z, eX0 + 0.7, X1 - 0.7, 0, 2.9, hex("#201f22"), 0.06);
  litOn(out, MZ, z, eX0 + 1.5, X1 - 1.5, 0.3, 2.5, hex("#4f5a5c"), 0.07);
  block(out, eX0 + 0.5, X1 - 0.5, z - 0.9, z, 2.9, 3.25, hex("#1a1a1c"));
  lettersOn(out, MZ, z, (eX0 + X1) / 2, 3.95, "BATACLAN", palaces::LetterOpts{0.95, hex("#c5232a"), 0.56, 0.16, 0.11, EMIT, 0.05});
}

}  // namespace bataclan_ts

// bataclan.ts:30 bataclan
inline void bataclan(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, bataclan_ts::HX, bataclan_ts::HZ, [](MeshBuilder& q) { bataclan_ts::draw(q); });
}

}  // namespace geo
