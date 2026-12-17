// landmarks/paris/venues/racecourses.ts — longchampGrandstand, auteuilStand (keys auteuilStandA..D). Line-by-line; `// racecourses.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {

// racecourses.ts:26 — Longchamp, Perrault 2018
inline void longchampGrandstand(MeshBuilder& out, const Fit& fit) {
  using bowl_ts::quadN;
  const double met = surfaceTag("metal");
  const double gl = surfaceTag("glass");
  const double con = surfaceTag("concrete");
  const double hx = jsMin(jsMax(fit.hx, 50), 82);
  const double hz = jsMin(jsMax(fit.hz, 10), 17);
  const double g = fit.grade.value_or(0.5);
  const Rgb WHITE = {0.86, 0.86, 0.84};
  const Rgb BRONZE = {0.62, 0.48, 0.3};
  const Rgb YELLOW = {0.86, 0.72, 0.28};
  const Rgb GLASS = {0.32, 0.4, 0.44};
  const Rgb SEAT = {0.72, 0.4, 0.26};
  // racecourses.ts:38 — the glazed body behind the trays
  const double zb0 = -hz + 9, zb1 = hz;
  box(out, 0, g + 10, (zb0 + zb1) / 2, hx - 6, 10, (zb1 - zb0) / 2, GLASS, gl);
  // racecourses.ts:41 — the back to the Route des Tribunes
  for (double x = -hx + 6; x <= hx - 6 + 0.01; x += 1.5) box(out, x, g + 10, hz + 0.15, 0.08, 10, 0.15, BRONZE, met);
  // racecourses.ts:43 — the low rake of seats in front
  const double r0 = -hz, r1 = zb0;
  const int rows = 14;
  for (int i = 0; i < rows; i++) {
    const double z0 = r0 + ((r1 - r0) * i) / rows, z1 = r0 + ((r1 - r0) * (i + 1)) / rows;
    const double y = g + 0.6 + 0.42 * i;
    box(out, 0, (g - 0.3 + y + 0.21) / 2, (z0 + z1) / 2, hx - 10, (y + 0.21 - g + 0.3) / 2, (z1 - z0) / 2, Rgb{0.7, 0.7, 0.68}, con);
    box(out, 0, y + 0.3, z0 + 0.25, hx - 10.1, 0.12, 0.2, SEAT, 0);
  }
  // racecourses.ts:52 — the trays
  const double trays[4][4] = {
    {g + 7.4, -hz + 2.5, -hx + 4, hx - 2},
    {g + 11.2, -hz + 0.5, -hx + 2, hx},
    {g + 15.0, -hz - 2.0, -hx + 1, hx + 2},
    {g + 19.0, -hz - 4.5, -hx * 0.55, hx + 6},
  };
  for (const auto& t : trays) {
    const double y = t[0], zf = t[1], x0 = t[2], x1 = t[3];
    box(out, (x0 + x1) / 2, y, (zf + zb1) / 2, (x1 - x0) / 2, 0.35, (zb1 - zf) / 2, WHITE, con);
    quadN(out, {{V3{x0, y - 0.36, zf}, V3{x1, y - 0.36, zf}, V3{x1, y - 0.36, zb0}, V3{x0, y - 0.36, zb0}}}, V3{0, -1, 0}, BRONZE, met);
    quadN(out, {{V3{x0, y + 0.36, zf + 0.05}, V3{x1, y + 0.36, zf + 0.05}, V3{x1, y + 1.4, zf + 0.05}, V3{x0, y + 1.4, zf + 0.05}}}, V3{0, 0, -1}, Rgb{0.55, 0.65, 0.68}, gl);
    strut(out, V3{x0, y + 1.4, zf + 0.05}, V3{x1, y + 1.4, zf + 0.05}, 0.08, 0.08, Rgb{0.75, 0.75, 0.75}, met, false);
    // racecourses.ts:68 — the glazed floor behind each lip
    box(out, (x0 + x1) / 2, y + 2, (zf + 4 + zb0) / 2 + 1, (x1 - x0) / 2 - 1, 1.6, jsMax(0.5, (zb0 - zf - 4) / 2), GLASS, gl);
  }
  // racecourses.ts:71 — the yellow stair cores
  for (double x : {-hx * 0.62, -hx * 0.12, hx * 0.38}) box(out, x, g + 10.5, zb0 + 2.5, 3.2, 10.5, 2.6, YELLOW, con);
  // racecourses.ts:73 — the panoramic box on top
  const double bx0 = -hx * 0.45, bx1 = hx + 14;
  const double by = g + 19.4, bt = g + 24.6;
  box(out, (bx0 + bx1) / 2, (by + bt) / 2, (-hz - 3 + zb1) / 2, (bx1 - bx0) / 2 - 0.5, (bt - by) / 2, (zb1 + hz + 3) / 2 - 0.5, GLASS, gl);
  box(out, (bx0 + bx1) / 2, bt + 0.4, (-hz - 6 + zb1 + 1) / 2, (bx1 - bx0) / 2 + 1, 0.4, (zb1 + 1 + hz + 6) / 2, WHITE, con);
  quadN(out, {{V3{bx0 - 1, bt - 0.01, -hz - 6}, V3{bx1 + 1, bt - 0.01, -hz - 6}, V3{bx1 + 1, bt - 0.01, zb1 + 1}, V3{bx0 - 1, bt - 0.01, zb1 + 1}}}, V3{0, -1, 0}, BRONZE, met);
  // racecourses.ts:78 — the underside of the cantilever
  quadN(out, {{V3{hx - 6, g + 19.0 - 0.36, -hz - 4.5}, V3{bx1, by, -hz - 3}, V3{bx1, by, zb1}, V3{hx - 6, g + 19.0 - 0.36, zb1}}}, V3{0, -1, 0}, BRONZE, met);
  for (double x = bx0 + 2; x <= bx1 - 1; x += 4) strut(out, V3{x, by, -hz - 2.6}, V3{x + 2, bt, -hz - 2.6}, 0.12, 0.12, Rgb{0.25, 0.25, 0.25}, met, false);
}

// racecourses.ts:83 — Auteuil, the 1924 stands
inline void auteuilStand(MeshBuilder& out, const Fit& fit) {
  using bowl_ts::quadN;
  const double con = surfaceTag("concrete");
  const double hx = jsMin(jsMax(fit.hx, 15), 55);
  const double hz = jsMin(jsMax(fit.hz, 5), 12);
  const double g = fit.grade.value_or(0.5);
  const Rgb CONC = {0.74, 0.7, 0.62};
  const Rgb DARK = {0.24, 0.24, 0.23};
  const Rgb SEAT = {0.6, 0.58, 0.54};
  const double ex = hx - 4;
  const double zf = -hz, zb = hz;
  // racecourses.ts:93 — the arcade storey
  box(out, 0, g + 3.5, (zf + 2 + zb) / 2, ex, 3.5, (zb - zf - 2) / 2, CONC, con);
  const int n = (int)jsMax(4, jsRound((2 * ex) / 4.2));
  for (int i = 0; i < n; i++) {
    const double x = -ex + ((i + 0.5) * 2 * ex) / n;
    box(out, x, g + 3.8, zf + 1.95, 1.3, 1.2, 0.05, DARK, 0);
    for (int k = 0; k < 5; k++) {
      const double a0 = -M_PI / 2 + ((double)k / 5) * M_PI, a1 = -M_PI / 2 + ((double)(k + 1) / 5) * M_PI;
      quadN(out, {{V3{x, g + 5, zf + 1.94}, V3{x + jsSin(a0) * 1.3, g + 5 + jsCos(a0) * 1.3, zf + 1.94}, V3{x + jsSin(a1) * 1.3, g + 5 + jsCos(a1) * 1.3, zf + 1.94}, V3{x, g + 5, zf + 1.94}}}, V3{0, 0, -1}, DARK);
    }
  }
  // racecourses.ts:106 — the lower tier
  const int rows = 6;
  for (int i = 0; i < rows; i++) {
    const double z0 = zf - 3 + (4.5 * i) / rows;
    const double top = g + 0.4 + 0.38 * i;
    box(out, 0, (g - 0.3 + top) / 2, z0 + 0.375, ex, (top - g + 0.3) / 2, 0.375, SEAT, con);
  }
  // racecourses.ts:113 — the upper deck
  const double uy = g + 7;
  box(out, 0, uy, (zf - 0.8 + zb) / 2, ex, 0.3, (zb - zf + 0.8) / 2, CONC, con);
  box(out, 0, uy + 0.75, zf - 0.75, ex, 0.45, 0.12, CONC, con);
  for (int i = 0; i < 7; i++) box(out, 0, uy + 0.6 + 0.5 * i, zf + 0.6 + i * 1.1, ex - 0.2, 0.3 + 0.0, 0.5, SEAT, con);
  box(out, 0, uy + 4.5, zb - 1.2, ex, 4.5, 1.2, CONC, con);
  for (int i = 0; i < n; i++) {
    const double x = -ex + ((i + 0.5) * 2 * ex) / n;
    box(out, x, uy + 5.6, zb - 2.45, 1.0, 1.3, 0.05, DARK, 0);
  }
  // racecourses.ts:121 — the back, to the road
  for (int i = 0; i < n; i++) {
    const double x = -ex + ((i + 0.5) * 2 * ex) / n;
    box(out, x - ex / n, (g + uy + 9) / 2, zb + 0.15, 0.3, (uy + 9 - g) / 2, 0.15, Rgb{0.66, 0.62, 0.55}, con);
    box(out, x, g + 2.2, zb + 0.04, 0.9, 1.4, 0.05, DARK, 0);
    box(out, x, g + 5.4, zb + 0.04, 0.8, 0.9, 0.05, DARK, 0);
    box(out, x, uy + 4.4, zb + 0.04, 0.8, 1.6, 0.05, DARK, 0);
  }
  box(out, 0, uy + 9.3, zb + 0.2, ex, 0.3, 0.3, Rgb{0.66, 0.62, 0.55}, con);
  // racecourses.ts:130 — the canopy
  const double cy = g + 14.6;
  for (int i = 0; i <= jsRound((double)n / 2); i++) {
    const double x = -ex + (i * 2 * ex) / jsRound((double)n / 2);
    box(out, x, (uy + cy) / 2, zb - 3.2, 0.35, (cy - uy) / 2, 0.35, CONC, con);
  }
  box(out, 0, cy + 0.25, (zf - 1.5 + zb) / 2, ex + 0.3, 0.25, (zb - zf + 1.5) / 2, CONC, con);
  box(out, 0, cy - 0.3, zf - 1.3, ex + 0.3, 0.35, 0.2, CONC, con);
  // racecourses.ts:136 — the end pavilions
  for (double s : {-1.0, 1.0}) {
    const double px = s * (ex + 2);
    box(out, px, g + 8.6, 0, 2.2, 8.6, hz + 0.3, CONC, con);
    box(out, px, g + 17.7, 0, 2.5, 0.5, hz + 0.6, Rgb{0.66, 0.62, 0.55}, con);
    box(out, px, g + 18.8, 0, 1.8, 0.6, hz - 1.5, CONC, con);
    for (double y : {g + 2.5, g + 7.5, g + 11.5}) box(out, px, y, zf - 0.32, 0.8, 1.4, 0.05, DARK, 0);
  }
}
// racecourses.ts:149 — one name per stand
inline void auteuilStandA(MeshBuilder& o, const Fit& f) { auteuilStand(o, f); }
inline void auteuilStandB(MeshBuilder& o, const Fit& f) { auteuilStand(o, f); }
inline void auteuilStandC(MeshBuilder& o, const Fit& f) { auteuilStand(o, f); }
inline void auteuilStandD(MeshBuilder& o, const Fit& f) { auteuilStand(o, f); }

}  // namespace geo
