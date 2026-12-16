// landmarks/paris/worship.ts — templeAmour (Temple de l'Amour, round garden rotunda with ten fluted Corinthian columns,
// ribbed lead dome, stepped base and statue pedestal). Line-by-line; `// worship.ts:N`.
// prism() and surfaceTag() are the models.ts ports (landmarks/models.hpp).
#pragma once
#include <algorithm>
#include <cmath>
#include "kit.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"

namespace geo {
namespace templeAmour_ts {

// worship.ts:3680-3690 — constants
constexpr double AMR_R_FILL = 0.96;     // temple radius as a fraction of the footprint's smaller half-extent
constexpr int AMR_COLS = 10;
constexpr double AMR_BASE_H = 1.3;      // stepped base height
constexpr int AMR_STEPS = 7;
constexpr double AMR_COL_H = 4.3;
constexpr double AMR_COL_R = 0.27;      // shaft base radius, metres
constexpr double AMR_COL_RING = 0.84;   // column circle radius / temple radius
constexpr double AMR_ENTAB = 0.75;
constexpr double AMR_DOME_H = 2.6;
constexpr int AMR_DOME_RINGS = 8;
constexpr double AMR_FINIAL_H = 0.9;

}  // namespace templeAmour_ts

// worship.ts:3692 templeAmour
inline void templeAmour(MeshBuilder& out, const Fit& fit) {
  using templeAmour_ts::AMR_R_FILL;
  using templeAmour_ts::AMR_COLS;
  using templeAmour_ts::AMR_BASE_H;
  using templeAmour_ts::AMR_STEPS;
  using templeAmour_ts::AMR_COL_H;
  using templeAmour_ts::AMR_COL_R;
  using templeAmour_ts::AMR_COL_RING;
  using templeAmour_ts::AMR_ENTAB;
  using templeAmour_ts::AMR_DOME_H;
  using templeAmour_ts::AMR_DOME_RINGS;
  using templeAmour_ts::AMR_FINIAL_H;

  // worship.ts:3693
  const Rgb stone = hex("#c9bfa8"), pale = hex("#d6cdb8"), lead = hex("#7d8794"), dark = hex("#4a4d52"), statue = hex("#ece8dc");
  // worship.ts:3694
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  // worship.ts:3695
  const double R = jsMin(fit.hx, fit.hz) * AMR_R_FILL;
  // worship.ts:3696
  const int seg = 28;
  // worship.ts:3697-3702 stepped base: concentric drums, widest at the bottom
  for (int s = 0; s < AMR_STEPS; s++) {
    // worship.ts:3699
    const double r = R * (0.9 + 0.1 * (AMR_STEPS - 1 - s) / (AMR_STEPS - 1));
    // worship.ts:3700
    const double y0 = AMR_BASE_H * s / AMR_STEPS, y1 = AMR_BASE_H * (s + 1) / AMR_STEPS;
    // worship.ts:3701
    prism(out, 0, 0, y0, y1, r, seg, stone, STU, r);
  }
  // worship.ts:3703
  const double y0 = AMR_BASE_H;
  // worship.ts:3704-3706 central statue pedestal
  prism(out, 0, 0, y0, y0 + 1.1, 0.35, 4, stone, STU, 0.3);
  prism(out, 0, 0, y0 + 1.1, y0 + 2.2, 0.2, 10, statue, STU, 0.14);
  // worship.ts:3707-3708 columns: fluted shafts (many-sided), plinth, capital
  // worship.ts:3708
  const double cr = R * AMR_COL_RING;
  // worship.ts:3709-3715
  for (int i = 0; i < AMR_COLS; i++) {
    // worship.ts:3710
    const double a = ((double)i / AMR_COLS) * M_PI * 2, cx = jsCos(a) * cr, cz = jsSin(a) * cr;
    // worship.ts:3711
    prism(out, cx, cz, y0, y0 + 0.35, AMR_COL_R * 1.5, 4, stone, STU, AMR_COL_R * 1.4);
    // worship.ts:3712
    prism(out, cx, cz, y0 + 0.35, y0 + AMR_COL_H - 0.35, AMR_COL_R, 12, pale, STU, AMR_COL_R * 0.84);
    // worship.ts:3713
    prism(out, cx, cz, y0 + AMR_COL_H - 0.35, y0 + AMR_COL_H, AMR_COL_R * 0.95, 8, pale, STU, AMR_COL_R * 1.35);
    // worship.ts:3714
    prism(out, cx, cz, y0 + AMR_COL_H, y0 + AMR_COL_H + 0.08, AMR_COL_R * 1.5, 4, pale, STU, AMR_COL_R * 1.5);
  }
  // worship.ts:3716-3717 entablature ring: architrave+frieze drum and a cornice
  const double ye = y0 + AMR_COL_H + 0.08;
  // worship.ts:3718
  prism(out, 0, 0, ye, ye + AMR_ENTAB, R * 0.95, seg, pale, STU, R * 0.95);
  // worship.ts:3719
  prism(out, 0, 0, ye + AMR_ENTAB, ye + AMR_ENTAB + 0.18, R * 1.04, seg, stone, STU, R * 1.04);
  // worship.ts:3720
  prism(out, 0, 0, ye + AMR_ENTAB + 0.18, ye + AMR_ENTAB + 0.3, R * 0.98, seg, dark, MET, R * 0.98);
  // worship.ts:3721-3722 ribbed lead dome, stacked rings on a quarter-ellipse profile with a finial
  const double yd = ye + AMR_ENTAB + 0.3;
  // worship.ts:3723-3727
  for (int k = 0; k < AMR_DOME_RINGS; k++) {
    // worship.ts:3724
    const double t0 = (double)k / AMR_DOME_RINGS, t1 = (double)(k + 1) / AMR_DOME_RINGS;
    // worship.ts:3725
    const double r0 = R * 0.98 * jsCos(t0 * M_PI / 2), r1 = R * 0.98 * jsCos(t1 * M_PI / 2);
    // worship.ts:3726
    prism(out, 0, 0, yd + AMR_DOME_H * jsSin(t0 * M_PI / 2), yd + AMR_DOME_H * jsSin(t1 * M_PI / 2), r0, 20, lead, MET,
          jsMax(r1, 0.12));
  }
  // worship.ts:3728-3730
  const double yt = yd + AMR_DOME_H;
  prism(out, 0, 0, yt, yt + 0.25, 0.28, 10, dark, MET, 0.18);
  prism(out, 0, 0, yt + 0.25, yt + AMR_FINIAL_H, 0.1, 8, dark, MET, 0.03);
}

}  // namespace geo
