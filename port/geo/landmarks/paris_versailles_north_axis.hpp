// landmarks/paris/versailles/minor/north-axis.ts — the north axis of Versailles: Bassin de la Pyramide, Bain des Nymphes, Allee d'Eau (22 Marmousets
// basins) and Bassin du Dragon. Complete line-by-line port; `// north-axis.ts:N` tags. Names live in geo::north_axis_ts. Uses mk_ts (paris_lmt4_kit.hpp)
// for circle and fountainBowl.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_lmt3_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_lmt4_kit.hpp"

namespace geo {
namespace north_axis_ts {

using monuments::ccw;
using monuments::walls;
using lmt3::tblock;

inline const Rgb MARBLE = hex("#e4dfd2"), STONE = hex("#d6cdb6"), LEAD = hex("#4f5753"), BRONZE = hex("#4d4130"), GILT = hex("#a8893f"), WATER = hex("#7fa3ad");   // :25

// north-axis.ts:28-47 NA
struct Tier { double r, d, stem, sr; };
struct NAT {
  double pyr_r, pyr_rim, pyr_h, pyr_island, pyr_islandH; Tier tiers[4];
  double trR, trSec, trH, trFig, finialH;
  double nymHalf, nymRim, nymRimH, nymWallT, nymWallH, nymPanelW, nymPanelH, nymPanelY, nymFrame, nymHeading;
  double marmR, marmRim, marmH, marmDrum, marmDrumH, marmChild, marmRing;
  double dragR, dragRim, dragH, dragPlinthR, dragPlinthH, dragonH, dragRingR, dragGR, dragGH; int dragGroups;
};
inline const NAT NA = {10.2, 0.9, 0.45, 3.6, 0.5, {{3.7, 0.9, 0.9, 0.9}, {2.8, 0.75, 0.85, 0.5}, {2.0, 0.6, 0.8, 0.38}, {1.3, 0.5, 0.7, 0.28}},
                       2.6, 0.75, 0.7, 1.7, 1.0,
                       6.9, 0.7, 0.45, 1.0, 3.0, 8.6, 1.7, 0.9, 0.25, 21.7,
                       1.9, 0.3, 0.4, 0.65, 0.5, 0.95, 0.42,
                       20.4, 0.7, 0.4, 2.4, 1.1, 3.2, 8.5, 1.1, 0.8, 4};

// north-axis.ts:50 procedural stand-ins, all off
constexpr bool STANDIN_MARM = false, STANDIN_DRAGON = false, STANDIN_DAUPHIN = false, STANDIN_TRITON = false;

// north-axis.ts:53
inline double groundOf(const Fit& fit, double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); }

// north-axis.ts:57 A round stone rim
inline void ringRim(MeshBuilder& out, double cx, double cz, double y, double r, double w, double h, const Rgb& c, int sides = 48) {
  auto mv = [&](double rr) { Ring o = mk_ts::circle(rr, sides); for (P2& p : o) p = {p.x + cx, p.z + cz}; return o; };
  walls(out, mv(r), y - 0.35, y + h, c);
  const Ring inner = ccw(mv(r - w));
  capPolygonWithHoles(out, {ccw(mv(r)), Ring(inner.rbegin(), inner.rend())}, y + h, shade(c, 1.05), FIXED);
}

// north-axis.ts:64 A stand-in figure
inline void standIn(MeshBuilder& out, double x, double y, double z, double h, double r, const Rgb& c) {
  prism(out, x, z, y, y + h * 0.78, r, 8, c, FIXED, r * 0.55, true);
  prism(out, x, z, y + h * 0.78, y + h, r * 0.5, 8, shade(c, 1.1), FIXED, r * 0.3, true);
}

// north-axis.ts:73
inline void versaillesPyramide(MeshBuilder& out, const Fit& fit) {
  const NAT& P = NA;
  const double g = groundOf(fit, 0, 0);
  ringRim(out, 0, 0, g, P.pyr_r, P.pyr_rim, P.pyr_h, STONE);
  prism(out, 0, 0, g - 0.3, g + P.pyr_islandH * 0.55, P.pyr_island, 28, shade(STONE, 0.95), FIXED, P.pyr_island, true);
  prism(out, 0, 0, g + P.pyr_islandH * 0.55, g + P.pyr_islandH, P.pyr_island - 0.45, 28, STONE, FIXED, P.pyr_island - 0.45, true);
  double y = g + P.pyr_islandH;
  for (int i = 0; i < 4; i++) {
    const double a = (i + 0.5) * M_PI / 2, x = jsSin(a) * P.trR, z = jsCos(a) * P.trR;
    tblock(out, x - P.trSec / 2, x + P.trSec / 2, z - P.trSec / 2, z + P.trSec / 2, y, y + P.trH, shade(MARBLE, 0.95));
    if (STANDIN_TRITON) standIn(out, x, y + P.trH, z, P.trFig, 0.32, LEAD);
  }
  y += P.trFig * 0.85;
  for (int k = 0; k < 4; k++) {
    const Tier& t = P.tiers[k];
    prism(out, 0, 0, y - 0.05, y + (k == 0 ? 0.5 : 0.1), t.sr * 1.2, 20, MARBLE, FIXED, t.sr * 1.2, true);
    mk_ts::FountainBowlO fo; fo.depth = t.d; fo.stem = t.sr; fo.body = MARBLE; fo.water = WATER;
    const double top = mk_ts::fountainBowl(out, 0, 0, y, t.r, fo);
    if (k < 3) {
      const Tier& nx = P.tiers[k + 1];
      prism(out, 0, 0, top - t.d * 0.6, top + t.stem, nx.sr, 16, MARBLE, FIXED, nx.sr * 0.8, true);
      if (k >= 1) for (int i = 0; i < 4; i++) {
        const double a = i * M_PI / 2 + k * 0.5, rr = nx.r * 0.7;
        standIn(out, jsSin(a) * rr, top - 0.02, jsCos(a) * rr, t.stem * 0.9, 0.16, shade(LEAD, 1.05));
      }
      y = top + t.stem;
    } else {
      column_ts::lathe(out, 0, 0, {{0.1, top}, {0.35, top + 0.25}, {0.2, top + 0.55}, {0.3, top + 0.8}, {0.0, top + P.finialH}}, 14, MARBLE);
    }
  }
}

// north-axis.ts:118
inline void versaillesDragon(MeshBuilder& out, const Fit& fit) {
  const NAT& D = NA;
  const double g = groundOf(fit, 0, 0);
  ringRim(out, 0, 0, g, D.dragR, D.dragRim, D.dragH, STONE, 64);
  if (STANDIN_DRAGON) {
    prism(out, 0, 0, g - 0.3, g + D.dragPlinthH * 0.4, D.dragPlinthR + 0.7, 24, shade(STONE, 0.92), FIXED, D.dragPlinthR + 0.7, true);
    prism(out, 0, 0, g + D.dragPlinthH * 0.4, g + D.dragPlinthH, D.dragPlinthR, 20, STONE, FIXED, D.dragPlinthR * 0.8, true);
    for (int k = 0; k < 3; k++) prism(out, 0, 0, g + D.dragPlinthH + k * 0.55, g + D.dragPlinthH + (k + 1) * 0.55, 1.5 - k * 0.3, 14, GILT, FIXED, 1.3 - k * 0.3, true);
    standIn(out, 0.2, g + D.dragPlinthH + 1.6, 0, D.dragonH - 1.4, 0.45, GILT);
  }
  if (STANDIN_DAUPHIN) for (int i = 0; i < D.dragGroups; i++) {
    const double a = (i + 0.5) * 2 * M_PI / D.dragGroups, x = jsSin(a) * D.dragRingR, y = D.dragGH, z = jsCos(a) * D.dragRingR;
    prism(out, x, z, g - 0.3, g + y, D.dragGR, 12, shade(STONE, 0.9), FIXED, D.dragGR * 0.8, true);
    standIn(out, x, g + y, z, 1.6, 0.45, GILT);
  }
}

// north-axis.ts:140
inline P2 rot(double u, double w, double hd) { return {u * jsCos(hd) + w * jsSin(hd), -u * jsSin(hd) + w * jsCos(hd)}; }

// north-axis.ts:142
inline void versaillesNymphes(MeshBuilder& out, const Fit& fit) {
  const NAT& N = NA;
  const double hd = N.nymHeading * M_PI / 180, g = groundOf(fit, 0, 0), H = N.nymHalf;
  auto box = [&](double u, double w, double hu, double hw, double y0, double y1, const Rgb& c) {
    const P2 p = rot(u, w, hd);
    boxAlong(out, p.x, (y0 + y1) / 2, p.z, hu, (y1 - y0) / 2, hw, hd, c, FIXED);
  };
  for (const double s : {-1.0, 1.0}) {
    box(0, s * (H + N.nymRim / 2), H + N.nymRim, N.nymRim / 2, g - 0.35, g + N.nymRimH, STONE);
    box(s * (H + N.nymRim / 2), 0, N.nymRim / 2, H, g - 0.35, g + N.nymRimH, STONE);
  }
  const double w0 = H + N.nymRim, wc = w0 + N.nymWallT / 2, wl = H + N.nymRim + 1.4;
  box(0, wc, wl, N.nymWallT / 2, g - 0.35, g + N.nymWallH, shade(STONE, 0.98));
  box(0, w0 - 0.05, wl + 0.1, 0.1, g + N.nymWallH - 0.1, g + N.nymWallH + 0.25, shade(STONE, 1.06));
  box(0, wc, wl + 0.2, N.nymWallT / 2 + 0.2, g + N.nymWallH + 0.15, g + N.nymWallH + 0.4, shade(STONE, 1.08));
  const double py0 = g + N.nymPanelY, py1 = py0 + N.nymPanelH, f = N.nymFrame, pw = N.nymPanelW / 2;
  box(0, w0 - 0.04, pw + f, 0.05, py0 - f, py1 + f, shade(STONE, 1.05));
  box(0, w0 - 0.09, pw, 0.05, py0, py1, LEAD);
  for (int i = 0; i < 7; i++) {
    const double u = -pw + (i + 0.5) * (N.nymPanelW / 7), hh = N.nymPanelH * (0.55 + 0.25 * ((i * 5) % 3) / 2);
    box(u, w0 - 0.2, 0.28, 0.1, py0 + 0.1, py0 + 0.1 + hh, shade(LEAD, 1.2));
    box(u, w0 - 0.2, 0.17, 0.1, py0 + 0.1 + hh, py0 + 0.1 + hh + 0.25, shade(LEAD, 1.3));
  }
}

// north-axis.ts:171 MARM_UV and ALLEE
inline const std::array<std::array<double, 2>, 22> MARM_UV = {{
  {9.2, 4.8}, {9.2, -6.3}, {28.1, 4.8}, {28.1, -6.3}, {47, 4.8}, {47, -6.3}, {65.9, 4.8}, {65.9, -6.4}, {85, 4.9}, {85, -6.5},
  {103.9, 4.9}, {103.9, -6.6}, {122.7, 4.9}, {122.7, -6.6}, {124.4, 14.2}, {124.3, -14.2}, {133.2, 19.3}, {132.8, -20}, {144.7, 29.1}, {144.4, -31.3},
  {149.9, 34.6}, {149.1, -36.5}}};
constexpr double ALLEE_BEARING = 22.0547, ALLEE_MID = 80;

// north-axis.ts:182
inline std::vector<std::array<double, 2>> marmousetCentres() {
  const double b = ALLEE_BEARING * M_PI / 180, ux = jsSin(b), uz = jsCos(b);
  std::vector<std::array<double, 2>> r;
  for (const auto& uv : MARM_UV) { const double u = uv[0], v = uv[1]; r.push_back({(u - ALLEE_MID) * ux + v * uz, (u - ALLEE_MID) * uz - v * ux}); }
  return r;
}

// north-axis.ts:187
inline void versaillesAlleeEau(MeshBuilder& out, const Fit& fit) {
  const NAT& M = NA;
  for (const auto& xz : marmousetCentres()) {
    const double x = xz[0], z = xz[1];
    const double y = groundOf(fit, x, z);
    ringRim(out, x, z, y, M.marmR, M.marmRim, M.marmH, MARBLE, 28);
    prism(out, x, z, y + M.marmH - 0.1, y + M.marmH - 0.08, M.marmR - M.marmRim, 24, WATER, FIXED, M.marmR - M.marmRim, true);
    if (!STANDIN_MARM) continue;
    prism(out, x, z, y + M.marmH - 0.1, y + M.marmH - 0.1 + M.marmDrumH, M.marmDrum, 16, shade(MARBLE, 0.92), FIXED, M.marmDrum * 0.85, true);
    for (int k = 0; k < 3; k++) {
      const double a = k * 2 * M_PI / 3 + x * 0.37;
      standIn(out, x + jsSin(a) * M.marmRing, y + M.marmH - 0.1 + M.marmDrumH, z + jsCos(a) * M.marmRing, M.marmChild, 0.13, BRONZE);
    }
  }
}

}  // namespace north_axis_ts

inline void versaillesPyramide(MeshBuilder& out, const Fit& fit) { north_axis_ts::versaillesPyramide(out, fit); }
inline void versaillesNymphes(MeshBuilder& out, const Fit& fit) { north_axis_ts::versaillesNymphes(out, fit); }
inline void versaillesAlleeEau(MeshBuilder& out, const Fit& fit) { north_axis_ts::versaillesAlleeEau(out, fit); }
inline void versaillesDragon(MeshBuilder& out, const Fit& fit) { north_axis_ts::versaillesDragon(out, fit); }

}  // namespace geo
