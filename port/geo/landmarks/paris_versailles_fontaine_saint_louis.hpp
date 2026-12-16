// landmarks/paris/versailles/minor/fontaines-saint-louis.ts — versaillesFontaineSaintLouis (niche pavilion with canted wings). `// fontaines-saint-louis.ts:N` tags.
#pragma once
#include "paris_versailles_fontaines_common.hpp"

namespace geo {

namespace fontaine_saint_louis_ts {
// fontaines-saint-louis.ts:30 CFG.sl: middle bay width and depth, wing width and depth
constexpr double SL_MW = 3.4, SL_MD = 4.3, SL_WW = 1.85, SL_WD = 3.4;
// fontaines-saint-louis.ts:30 heights of the middle, wings and the roof's rise over the middle; plinth, cornice, overhang
constexpr double SL_H_MID = 4.5, SL_H_WING = 3.7, SL_RISE = 1.3, SL_PLINTH = 0.4, SL_CORNICE = 0.35, SL_OUT = 0.15;
// fontaines-saint-louis.ts:31 the niche: half-width, springing height, crown height, recess depth
constexpr double SL_NICHE_HW = 0.95, SL_NICHE_SPRING = 1.9, SL_NICHE_CROWN = 2.85, SL_NICHE_DEPTH = 0.55;
// fontaines-saint-louis.ts:31 the stone trough in the niche: half-width, depth, height
constexpr double SL_TROUGH_HW = 1.0, SL_TROUGH_D = 0.9, SL_TROUGH_H = 0.55;
}  // namespace fontaine_saint_louis_ts

// fontaines-saint-louis.ts:115-142 Fontaine Saint-Louis
inline void versaillesFontaineSaintLouis(MeshBuilder& out, const Fit& fit) {
  using namespace fontaine_saint_louis_ts;
  using namespace fontaines_saint_louis_ts;
  const double y = fit.grade.value_or(0);
  const double mhw = SL_MW / 2, back = SL_MD / 2, front = -SL_MD / 2;
  // fontaines-saint-louis.ts:118-120 the middle bay: plinth, arched wall, a stone trough in the niche
  ash(out, -mhw - 0.1, mhw + 0.1, front - 0.1, back, y - 0.3, y + SL_PLINTH, shade(STONE, 0.92));
  archedWall(out, -mhw, mhw, front, SL_MD, y + SL_PLINTH, y + SL_H_MID, {SL_NICHE_HW, y + SL_NICHE_SPRING, y + SL_NICHE_CROWN, SL_NICHE_DEPTH}, STONE, RECESS);
  ash(out, -SL_TROUGH_HW, SL_TROUGH_HW, front + SL_NICHE_DEPTH - 0.05, front + SL_NICHE_DEPTH - 0.05 + SL_TROUGH_D, y, y + SL_TROUGH_H, shade(STONE, 0.97));
  // fontaines-saint-louis.ts:122-130 the wings: a lower block either side, set back, with a carved panel
  for (const double sx : {-1.0, 1.0}) {
    const double x0 = sx > 0 ? mhw : -mhw - SL_WW, x1 = sx > 0 ? mhw + SL_WW : -mhw;
    const double wf = back - SL_WD;
    ash(out, x0, x1, wf, back, y - 0.3, y + SL_PLINTH, shade(STONE, 0.92));
    ash(out, x0, x1, wf, back, y + SL_PLINTH, y + SL_H_WING, STONE);
    ash(out, x0 - SL_OUT, x1 + SL_OUT, wf - SL_OUT, back, y + SL_H_WING, y + SL_H_WING + SL_CORNICE, shade(STONE, 1.04));
    const double px = (x0 + x1) / 2;
    block(out, px - 0.55, px + 0.55, wf - 0.06, wf, y + 1.2, y + 3.0, DARK);
  }
  // fontaines-saint-louis.ts:132-141 middle cornice, then the lead roof falling to the house (higher at the back)
  const double cy = y + SL_H_MID;
  ash(out, -mhw - SL_OUT, mhw + SL_OUT, front - SL_OUT, back, cy, cy + SL_CORNICE, shade(STONE, 1.04));
  const double r0 = cy + SL_CORNICE, r1 = r0 + SL_RISE, zf = front - SL_OUT * 0.5, zb = back;
  const double xl = -mhw - SL_OUT * 0.5, xr = mhw + SL_OUT * 0.5;
  out.quad({{{xl, r0, zf}, {xr, r0, zf}, {xr, r1, zb}, {xl, r1, zb}}}, {0, 0.75, -0.66}, UVQ, LEAD, 0);
  out.quad({{{xl, r0, zb}, {xl, r0, zf}, {xl, r0, zf}, {xl, r1, zb}}}, {-1, 0, 0}, UVQ, shade(LEAD, 0.85), 0);
  out.quad({{{xr, r0, zf}, {xr, r0, zb}, {xr, r1, zb}, {xr, r0, zf}}}, {1, 0, 0}, UVQ, shade(LEAD, 0.85), 0);
}

}  // namespace geo
