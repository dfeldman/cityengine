// landmarks/paris/worship.ts — pagodeAsiatiqueRouge (open red-lacquer Chinese pavilion, Parc des Cinq Continents). Line-by-line; `// worship.ts:N`.
// block() and roof() are the shared kit.hpp ports (kit.ts:37 and kit.ts:46), so no new common header is needed.
#pragma once
#include <algorithm>
#include <cmath>
#include "kit.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace pagodeAsiatiqueRouge_ts {

// worship.ts:4004-4015 — constants
constexpr double PAR_INSET = 0.3;         // deck inset from the footprint
constexpr double PAR_PLINTH_H = 0.45;     // stone plinth
constexpr double PAR_COL_H = 3.3;         // column height above the deck
constexpr double PAR_COL_W = 0.32;        // column width
constexpr double PAR_COL_PITCH = 2.4;     // target column spacing along a side
constexpr double PAR_RAIL_Y = 0.9;        // low rail height above the deck
constexpr double PAR_BEAM_H = 0.55;       // eaves beam depth
constexpr double PAR_ROOF_OVER = 0.9;     // lower roof overhang beyond the columns
constexpr double PAR_ROOF_RISE = 1.1;     // lower tier rise
constexpr double PAR_TIER2_INSET = 0.34;  // upper tier base inset fraction of the half-extent
constexpr double PAR_TIER2_RISE = 1.3;    // upper tier rise
constexpr double PAR_CURL = 0.35;         // upturn of the eaves tips

}  // namespace pagodeAsiatiqueRouge_ts

// worship.ts:4017 pagodeAsiatiqueRouge
inline void pagodeAsiatiqueRouge(MeshBuilder& out, const Fit& fit) {
  using pagodeAsiatiqueRouge_ts::PAR_INSET;
  using pagodeAsiatiqueRouge_ts::PAR_PLINTH_H;
  using pagodeAsiatiqueRouge_ts::PAR_COL_H;
  using pagodeAsiatiqueRouge_ts::PAR_COL_W;
  using pagodeAsiatiqueRouge_ts::PAR_COL_PITCH;
  using pagodeAsiatiqueRouge_ts::PAR_RAIL_Y;
  using pagodeAsiatiqueRouge_ts::PAR_BEAM_H;
  using pagodeAsiatiqueRouge_ts::PAR_ROOF_OVER;
  using pagodeAsiatiqueRouge_ts::PAR_ROOF_RISE;
  using pagodeAsiatiqueRouge_ts::PAR_TIER2_INSET;
  using pagodeAsiatiqueRouge_ts::PAR_TIER2_RISE;
  using pagodeAsiatiqueRouge_ts::PAR_CURL;

  // worship.ts:4018
  const Rgb red = hex("#b3201a"), redD = hex("#8a1713"), stone = hex("#a8a49a"), deck = hex("#7a5a3c"), tile = hex("#4a4f4a"), gold = hex("#c79b45");
  // worship.ts:4019
  const double x0 = -fit.hx + PAR_INSET, x1 = fit.hx - PAR_INSET, z0 = -fit.hz + PAR_INSET, z1 = fit.hz - PAR_INSET;
  // worship.ts:4020
  block(out, x0, x1, z0, z1, 0, PAR_PLINTH_H, stone);
  // worship.ts:4021
  block(out, x0 + 0.2, x1 - 0.2, z0 + 0.2, z1 - 0.2, PAR_PLINTH_H, PAR_PLINTH_H + 0.05, deck);
  // worship.ts:4022
  const double yb = PAR_PLINTH_H + 0.05, yt = yb + PAR_COL_H;
  // worship.ts:4023
  const double cx0 = x0 + 0.7, cx1 = x1 - 0.7, cz0 = z0 + 0.7, cz1 = z1 - 0.7;
  // worship.ts:4024
  const double nx = std::max(2.0, jsRound((cx1 - cx0) / PAR_COL_PITCH)), nz = std::max(1.0, jsRound((cz1 - cz0) / PAR_COL_PITCH));
  // worship.ts:4025
  auto col = [&](double x, double z) {
    block(out, x - PAR_COL_W / 2, x + PAR_COL_W / 2, z - PAR_COL_W / 2, z + PAR_COL_W / 2, yb, yt, red);
  };
  // worship.ts:4026
  for (int i = 0; i <= (int)nx; i++) {
    const double x = cx0 + ((cx1 - cx0) * i) / nx;
    col(x, cz0);
    col(x, cz1);
  }
  // worship.ts:4027
  for (int j = 1; j < (int)nz; j++) {
    const double z = cz0 + ((cz1 - cz0) * j) / nz;
    col(cx0, z);
    col(cx1, z);
  }
  // worship.ts:4028-4032 rails and eaves beams round the perimeter
  auto ring = [&](double ya, double yc, double t, const Rgb& c) {
    block(out, cx0 - t, cx1 + t, cz0 - t, cz0 + t, ya, yc, c);
    block(out, cx0 - t, cx1 + t, cz1 - t, cz1 + t, ya, yc, c);
    block(out, cx0 - t, cx0 + t, cz0, cz1, ya, yc, c);
    block(out, cx1 - t, cx1 + t, cz0, cz1, ya, yc, c);
  };
  // worship.ts:4033
  ring(yb + PAR_RAIL_Y, yb + PAR_RAIL_Y + 0.12, 0.08, redD);
  // worship.ts:4034
  ring(yt - PAR_BEAM_H, yt, 0.2, redD);
  // worship.ts:4035
  ring(yt - PAR_BEAM_H - 0.3, yt - PAR_BEAM_H - 0.12, 0.1, gold);
  // worship.ts:4036 two-tier hip roof, eaves curled up by a flared outer skirt
  // worship.ts:4037
  const double rx0 = cx0 - PAR_ROOF_OVER, rx1 = cx1 + PAR_ROOF_OVER, rz0 = cz0 - PAR_ROOF_OVER, rz1 = cz1 + PAR_ROOF_OVER;
  // worship.ts:4038
  block(out, rx0, rx1, rz0, rz1, yt, yt + 0.12, redD);
  // worship.ts:4039
  const double hx = (rx1 - rx0) / 2, hz = (rz1 - rz0) / 2;
  // worship.ts:4040
  roof(out, rx0 - PAR_CURL, rx1 + PAR_CURL, rz0 - PAR_CURL, rz1 + PAR_CURL, yt + 0.12 + PAR_CURL * 0.0, PAR_CURL, PAR_CURL, PAR_CURL, tile);
  // worship.ts:4041
  roof(out, rx0, rx1, rz0, rz1, yt + 0.12, PAR_ROOF_RISE, hx * PAR_TIER2_INSET * 2 - 0.2 > 0 ? hx * 0.4 : 0.4, hz * 0.4, tile);
  // worship.ts:4042
  const double ux0 = rx0 + hx * 0.4 + 0.2, ux1 = rx1 - hx * 0.4 - 0.2, uz0 = rz0 + hz * 0.4 + 0.2, uz1 = rz1 - hz * 0.4 - 0.2;
  // worship.ts:4043
  const double yu = yt + 0.12 + PAR_ROOF_RISE;
  // worship.ts:4044
  block(out, ux0, ux1, uz0, uz1, yu - 0.1, yu + 0.3, redD);
  // worship.ts:4045
  roof(out, ux0 - 0.35, ux1 + 0.35, uz0 - 0.35, uz1 + 0.35, yu + 0.2, PAR_TIER2_RISE, std::min((ux1 - ux0) / 2 - 0.1, 1.0) + 0.35, 0.35, tile);
  // worship.ts:4046
  block(out, (ux0 + ux1) / 2 - 0.08, (ux0 + ux1) / 2 + 0.08, -0.08, 0.08, yu + 0.2 + PAR_TIER2_RISE, yu + 0.2 + PAR_TIER2_RISE + 0.7, gold);
}

}  // namespace geo
