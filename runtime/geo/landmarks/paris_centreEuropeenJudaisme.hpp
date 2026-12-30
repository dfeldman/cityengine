// landmarks/paris/worship.ts — centreEuropeenJudaisme (Centre europeen du judaisme: white concrete block with gilded
// brass slit ranks, corner brass door under a canopy, lower rear annex). Line-by-line; `// worship.ts:N`.
// block2 is the file-local box helper (worship.ts:190); prism/box/pane/roof/shade/hex come from kit.hpp and models.hpp.
#pragma once
#include <cmath>
#include "kit.hpp"

namespace geo {
namespace centreEuropeenJudaisme_ts {

// worship.ts:16-25 — constants
constexpr double CEJ_H = 14.5;           // parapet height of the main block
constexpr double CEJ_ANNEX_H = 9.7;      // the lower rear volume
constexpr double CEJ_INSET = 0.6;        // wall inset from the fitted footprint
constexpr double CEJ_SLAT_Y0 = 5.2;      // where the gilded slit ranks start
constexpr double CEJ_SLAT_PITCH = 1.55;  // slit spacing along a wall
constexpr double CEJ_SLAT_W = 0.62;      // slit width
constexpr double CEJ_PARAPET = 1.0;      // blank parapet above the slits
constexpr double CEJ_FRONT_FRAC = 0.62;  // share of the depth the tall block takes at the front
constexpr double CEJ_DOOR_W = 3.2;       // the brass entrance door
constexpr double CEJ_CANOPY = 1.6;       // canopy projection

// worship.ts:190-192 block2 (file-local): a box from its two corners, tagged
inline void block2(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour,
                   double tag) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}

}  // namespace centreEuropeenJudaisme_ts

// worship.ts:27 centreEuropeenJudaisme
inline void centreEuropeenJudaisme(MeshBuilder& out, const Fit& fit) {
  using centreEuropeenJudaisme_ts::block2;
  using centreEuropeenJudaisme_ts::CEJ_H;
  using centreEuropeenJudaisme_ts::CEJ_ANNEX_H;
  using centreEuropeenJudaisme_ts::CEJ_INSET;
  using centreEuropeenJudaisme_ts::CEJ_SLAT_Y0;
  using centreEuropeenJudaisme_ts::CEJ_SLAT_PITCH;
  using centreEuropeenJudaisme_ts::CEJ_SLAT_W;
  using centreEuropeenJudaisme_ts::CEJ_PARAPET;
  using centreEuropeenJudaisme_ts::CEJ_FRONT_FRAC;
  using centreEuropeenJudaisme_ts::CEJ_DOOR_W;
  using centreEuropeenJudaisme_ts::CEJ_CANOPY;

  // worship.ts:28
  const Rgb concrete = hex("#d4d2cb"), plinth = hex("#b9b7b0"), gold = hex("#c79b45"), glass = hex("#4a3d22"), brass = hex("#a8803a");
  // worship.ts:29
  const double CON = surfaceTag("concrete");
  // worship.ts:30
  const double x0 = -fit.hx + CEJ_INSET, x1 = fit.hx - CEJ_INSET, z0 = -fit.hz + CEJ_INSET, z1 = fit.hz - CEJ_INSET;
  // worship.ts:31 front block / rear annex split
  const double zs = z0 + CEJ_FRONT_FRAC * (z1 - z0);
  // worship.ts:32
  block2(out, x0, x1, z0, zs, 0, CEJ_H, concrete, CON);
  // worship.ts:33
  block2(out, x0 - 0.05, x1 + 0.05, z0 - 0.05, zs + 0.05, 0, 0.7, plinth, CON);
  // worship.ts:34
  block2(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, zs + 0.1, CEJ_H - CEJ_PARAPET, CEJ_H, shade(concrete, 0.95), CON);
  // worship.ts:35
  block2(out, x0, x1, zs, z1, 0, CEJ_ANNEX_H, shade(concrete, 0.97), CON);
  // worship.ts:36
  roof(out, x0, x1, zs, z1, CEJ_ANNEX_H, 0.3, 0.2, 0.2, plinth);

  // worship.ts:38
  const double top = CEJ_H - CEJ_PARAPET - 0.6;
  // worship.ts:39-43 slit: glass louvre with two gold rails
  auto slit = [&](Face face, double plane, double t, double y0, double y1) {
    // worship.ts:40
    pane(out, face, plane, t, y0, CEJ_SLAT_W, y1 - y0, glass, 0.04);
    // worship.ts:41
    pane(out, face, plane, t - CEJ_SLAT_W * 0.28, y0, CEJ_SLAT_W * 0.16, y1 - y0, gold, 0.1);
    // worship.ts:42
    pane(out, face, plane, t + CEJ_SLAT_W * 0.28, y0, CEJ_SLAT_W * 0.16, y1 - y0, gold, 0.1);
  };
  // worship.ts:44 slit ranks on the street front (leaving the corner entrance bay free) and on both flanks of the tall block
  // worship.ts:45
  const double doorX = x1 - 5.5;
  // worship.ts:46
  const double nf = std::floor((x1 - x0 - 2) / CEJ_SLAT_PITCH);
  // worship.ts:47-51
  for (int i = 0; i < nf; i++) {
    // worship.ts:48
    const double t = x0 + 1 + (i + 0.5) * ((x1 - x0 - 2) / nf);
    // worship.ts:49-50
    if (std::fabs(t - doorX) < CEJ_DOOR_W * 0.9) slit(Face::mz, z0 - 0.02, t, CEJ_H - 4.6, top);  // short slits over the door
    else slit(Face::mz, z0 - 0.02, t, CEJ_SLAT_Y0, top);
  }
  // worship.ts:52
  const double ns = std::floor((zs - z0 - 2) / CEJ_SLAT_PITCH);
  // worship.ts:53-57
  for (int i = 0; i < ns; i++) {
    // worship.ts:54
    const double t = z0 + 1 + (i + 0.5) * ((zs - z0 - 2) / ns);
    // worship.ts:55
    slit(Face::mx, x0 - 0.02, t, CEJ_SLAT_Y0, top);
    // worship.ts:56
    slit(Face::px, x1 + 0.02, t, CEJ_SLAT_Y0, top);
  }
  // worship.ts:58-63 the entrance: a dark recess, brass door, the deep canopy and its gilded name band
  // worship.ts:59
  block2(out, doorX - CEJ_DOOR_W * 0.75, doorX + CEJ_DOOR_W * 0.75, z0 - 0.06, z0 + 0.02, 0, 4.2, shade(concrete, 0.55), CON);
  // worship.ts:60
  pane(out, Face::mz, z0 - 0.1, doorX, 0, CEJ_DOOR_W, 3.2, brass, 0.05);
  // worship.ts:61
  for (int k = -3; k <= 3; k++) pane(out, Face::mz, z0 - 0.16, doorX + k * CEJ_DOOR_W / 8, 0, 0.06, 3.2, shade(brass, 0.7), 0.05);
  // worship.ts:62
  block2(out, doorX - CEJ_DOOR_W * 0.9, doorX + CEJ_DOOR_W * 0.9, z0 - CEJ_CANOPY, z0, 4.2, 4.9, concrete, CON);
  // worship.ts:63
  pane(out, Face::mz, z0 - CEJ_CANOPY - 0.02, doorX, 4.35, CEJ_DOOR_W * 1.6, 0.35, gold, 0.03);
  // worship.ts:64-65 low pale seat blocks on the forecourt
  for (const double t : {doorX - 4.5, doorX + 4.2}) block2(out, t - 1.1, t + 1.1, z0 - 3.2, z0 - 1.9, 0, 0.5, hex("#e2e0da"), CON);
}

}  // namespace geo
