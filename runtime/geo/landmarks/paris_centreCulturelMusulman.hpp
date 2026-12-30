// landmarks/paris/worship.ts — centreCulturelMusulman (Centre Culturel et Cultuel Musulman: stacked white ribbed boxes,
// tall four-level block set back, low corner block, glazed slot, ground glazing). Line-by-line; `// worship.ts:N`.
// block2 is the file-local box helper (worship.ts:190); prism/box/pane/shade/hex come from kit.hpp and models.hpp.
#pragma once
#include <algorithm>
#include <cmath>
#include "kit.hpp"
#include "jsnum.hpp"

namespace geo {
namespace centreCulturelMusulman_ts {

// worship.ts:408-417 — constants
constexpr double CCM_H = 13.4;          // the tall block's parapet (OSM height)
constexpr double CCM_LOW_H = 8.4;       // the street-corner block
constexpr double CCM_INSET = 0.3;       // wall inset from the fitted footprint
constexpr double CCM_LOW_FRAC = 0.42;   // share of the width the low block takes (left, street end)
constexpr double CCM_LOW_DEPTH = 0.62;  // share of the depth the low block takes
constexpr double CCM_SLOT_W = 2.4;      // the glazed slot between the volumes
constexpr double CCM_RIB_PITCH = 0.7;   // vertical rib spacing
constexpr double CCM_RIB_W = 0.16;      // rib width
constexpr double CCM_GLASS_H = 3.6;     // ground-floor glazing height
constexpr double CCM_PARAPET = 0.5;     // parapet cap over each roof

// worship.ts:190-192 block2 (file-local): a box from its two corners, tagged
inline void block2(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour,
                   double tag) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}

}  // namespace centreCulturelMusulman_ts

// worship.ts:419 centreCulturelMusulman
inline void centreCulturelMusulman(MeshBuilder& out, const Fit& fit) {
  using centreCulturelMusulman_ts::block2;
  using centreCulturelMusulman_ts::CCM_H;
  using centreCulturelMusulman_ts::CCM_LOW_H;
  using centreCulturelMusulman_ts::CCM_INSET;
  using centreCulturelMusulman_ts::CCM_LOW_FRAC;
  using centreCulturelMusulman_ts::CCM_LOW_DEPTH;
  using centreCulturelMusulman_ts::CCM_SLOT_W;
  using centreCulturelMusulman_ts::CCM_RIB_PITCH;
  using centreCulturelMusulman_ts::CCM_RIB_W;
  using centreCulturelMusulman_ts::CCM_GLASS_H;
  using centreCulturelMusulman_ts::CCM_PARAPET;

  // worship.ts:420
  const Rgb white = hex("#e8e8e4"), rib = hex("#f4f4f0"), glass = hex("#4f6676"), frame = hex("#8c9296"), cap = hex("#d6d6d2"), plinth = hex("#bfbfbb");
  // worship.ts:421
  const double PAN = surfaceTag("panel"), CON = surfaceTag("concrete"), GLS = surfaceTag("glass");
  // worship.ts:422
  const double x0 = -fit.hx + CCM_INSET, x1 = fit.hx - CCM_INSET, z0 = -fit.hz + CCM_INSET, z1 = fit.hz - CCM_INSET;
  // worship.ts:423
  const double W = x1 - x0, D = z1 - z0;
  // worship.ts:424
  const double xl = x0 + W * CCM_LOW_FRAC, zl = z0 + D * CCM_LOW_DEPTH;
  // worship.ts:425 the slot, flush with the street face of the tall block
  const double xs0 = xl, xs1 = xl + CCM_SLOT_W;
  // worship.ts:426 tall block (right, full depth) set back behind a front reveal; low block (left, forward)
  // worship.ts:427
  const double zt = z0 + D * 0.18;
  // worship.ts:428
  block2(out, xs1, x1, zt, z1, 0, CCM_H, white, PAN);
  // worship.ts:429
  block2(out, x0, xl, z0, zl, 0, CCM_LOW_H, white, PAN);
  // worship.ts:430 rear-left volume, between the two heights
  block2(out, x0, xs1, zl, z1, 0, CCM_LOW_H + 2.2, shade(white, 0.97), PAN);
  // worship.ts:431-433 glazed slot: a full-height glass box in the re-entrant, its mullions
  // worship.ts:432
  block2(out, xs0, xs1, z0 + (zl - z0) * 0.55, zt + 0.6, 0, CCM_H - 1.0, glass, GLS);
  // worship.ts:433
  for (double y = 3.4; y < CCM_H - 1; y += 3.4) pane(out, Face::mz, zt + 0.55, (xs0 + xs1) / 2, y, CCM_SLOT_W, 0.18, frame, 0.04);
  // worship.ts:434-437 flat roofs: parapet caps
  block2(out, xs1 - 0.1, x1 + 0.1, zt - 0.1, z1 + 0.1, CCM_H, CCM_H + CCM_PARAPET, cap, CON);
  block2(out, x0 - 0.1, xl + 0.1, z0 - 0.1, zl + 0.1, CCM_LOW_H, CCM_LOW_H + CCM_PARAPET, cap, CON);
  block2(out, x0 - 0.1, xs1, zl, z1 + 0.1, CCM_LOW_H + 2.2, CCM_LOW_H + 2.2 + CCM_PARAPET, cap, CON);
  // worship.ts:438
  block2(out, x0 - 0.06, x1 + 0.06, z0 - 0.06, z1 + 0.06, 0, 0.35, plinth, CON);
  // worship.ts:439 vertical ribbing on every wall of both main volumes (thin proud fins)
  // worship.ts:440-443
  auto ribs = [&](Face face, double plane, double a, double b, double y0, double y1) {
    // worship.ts:441
    const double n = jsMax(1, std::floor((b - a) / CCM_RIB_PITCH));
    // worship.ts:442
    for (int i = 0; i < n; i++) pane(out, face, plane, a + (i + 0.5) * ((b - a) / n), y0, CCM_RIB_W, y1 - y0, rib, 0.07);
  };
  // worship.ts:444 low block street front, above glazing
  ribs(Face::mz, z0, x0 + 0.3, xl - 0.3, CCM_GLASS_H + 0.4, CCM_LOW_H - 0.2);
  // worship.ts:445 tall block street front
  ribs(Face::mz, zt, xs1 + 0.3, x1 - 0.3, 0.4, CCM_H - 0.2);
  // worship.ts:446
  ribs(Face::px, x1, zt + 0.3, z1 - 0.3, 0.4, CCM_H - 0.2);
  // worship.ts:447
  ribs(Face::pz, z1, x0 + 0.3, x1 - 0.3, 0.4, CCM_H - 0.2);
  // worship.ts:448
  ribs(Face::mx, x0, z0 + 0.3, z1 - 0.3, CCM_GLASS_H + 0.4, CCM_LOW_H - 0.2);
  // worship.ts:449 ground-floor glazing on the low block's street front and flank, and on the tall block's front
  // worship.ts:450-457
  auto bays = [&](Face face, double plane, double a, double b, double bay) {
    // worship.ts:451
    const double n = jsMax(1, std::floor((b - a) / bay)), st = (b - a) / n;
    // worship.ts:452
    for (int i = 0; i < n; i++) {
      // worship.ts:453
      const double t = a + (i + 0.5) * st;
      // worship.ts:454
      pane(out, face, plane, t, 0.4, st - 0.3, CCM_GLASS_H, glass, 0.09);
      // worship.ts:455
      pane(out, face, plane, t, 0.4 + CCM_GLASS_H, st - 0.3, 0.12, frame, 0.1);
    }
  };
  // worship.ts:458
  bays(Face::mz, z0, x0 + 0.5, xl - 0.5, 3.2);
  // worship.ts:459
  bays(Face::mx, x0, z0 + 0.5, zl - 0.5, 3.2);
  // worship.ts:460
  bays(Face::mz, zt, xs1 + 0.8, x1 - 0.8, 3.6);
  // worship.ts:461-462 upper-floor ribbon windows on the tall block's street face
  for (const double y : {5.4, 8.4, 11.0}) pane(out, Face::mz, zt, (xs1 + x1) / 2 + 1, y, (x1 - xs1) * 0.6, 1.2, glass, 0.1);
}

}  // namespace geo
