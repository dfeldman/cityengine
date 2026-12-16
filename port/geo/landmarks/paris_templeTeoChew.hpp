// landmarks/paris/worship.ts — templeTeoChew (Temple Teo Chew, Chinese temple front with green tile eaves and burners). Line-by-line; `// worship.ts:N`.
// block(), roof() and pane() are the shared kit.hpp ports (kit.ts:37, kit.ts:46, kit.ts:97).
#pragma once
#include <algorithm>
#include <cmath>
#include "kit.hpp"

namespace geo {
namespace templeTeoChew_ts {

// worship.ts:3104-3110 — constants
constexpr double TC_W = 8.0;            // frontage width
constexpr double TC_EAVE0_Y = 3.1;      // lower eave root
constexpr double TC_EAVE1_Y = 4.9;      // upper eave root
constexpr double TC_EAVE_RISE = 0.7;    // how much each eave tile slope rises
constexpr double TC_EAVE_OUT = 1.5;     // eave projection from the wall
constexpr double TC_BAND_H = 1.5;       // brown sign band between the tiers
constexpr double TC_BURNER_GAP = 2.6;   // burner offset from the frontage edge

}  // namespace templeTeoChew_ts

// worship.ts:3112 templeTeoChew
inline void templeTeoChew(MeshBuilder& out, const Fit& fit) {
  using templeTeoChew_ts::TC_W;
  using templeTeoChew_ts::TC_EAVE0_Y;
  using templeTeoChew_ts::TC_EAVE1_Y;
  using templeTeoChew_ts::TC_EAVE_RISE;
  using templeTeoChew_ts::TC_EAVE_OUT;
  using templeTeoChew_ts::TC_BAND_H;
  using templeTeoChew_ts::TC_BURNER_GAP;

  // worship.ts:3113
  const Rgb wall = hex("#e6dfd0"), brown = hex("#7a4a30"), green = hex("#2f8a78"), red = hex("#b02a20"), gold = hex("#d9b13c");
  // worship.ts:3114
  const Rgb glass = hex("#3a4a48"), frame = hex("#4a3320"), bronze = hex("#25262a"), paving = hex("#a6a29a");
  // worship.ts:3115 wall plane
  const double hw = std::min(fit.hx, TC_W / 2), zw = -fit.hz + TC_EAVE_OUT + 0.2;
  // worship.ts:3116
  block(out, -hw, hw, -fit.hz - 0.5, fit.hz, -0.1, 0.05, paving);
  // worship.ts:3117
  block(out, -hw, hw, zw, zw + 1.2, 0, TC_EAVE1_Y + TC_BAND_H + 0.5, wall);
  // worship.ts:3118 glazed shopfront: three door pairs of dark glass in timber frames, red lettering band over them
  // worship.ts:3119
  const double gw = (2 * hw - 1.0) / 6;
  // worship.ts:3120
  for (int i = 0; i < 6; i++) {
    // worship.ts:3121
    const double t = -hw + 0.5 + (i + 0.5) * gw;
    // worship.ts:3122
    pane(out, Face::mz, zw - 0.04, t, 0, gw - 0.12, TC_EAVE0_Y - 0.2, glass, 0.04);
    // worship.ts:3123
    pane(out, Face::mz, zw - 0.08, t, 0, 0.07, TC_EAVE0_Y - 0.2, frame, 0.04);
  }
  // worship.ts:3125
  pane(out, Face::mz, zw - 0.06, 0, TC_EAVE0_Y - 0.55, 2 * hw - 1, 0.5, red, 0.04);
  // worship.ts:3126 the sign band (brown, with a run of gold characters) between the two eave tiers
  // worship.ts:3127
  block(out, -hw, hw, zw - 0.15, zw, TC_EAVE0_Y, TC_EAVE1_Y + TC_BAND_H, brown);
  // worship.ts:3128
  for (int k = 0; k < 5; k++) pane(out, Face::mz, zw - 0.18, (k - 2) * 0.95, TC_EAVE1_Y + 0.35, 0.55, 0.8, gold, 0.05);
  // worship.ts:3129 the two eave tiers: green tile slope, red fascia, gilt bosses along the lip
  // worship.ts:3130
  auto eave = [&](double y0, double ext) {
    // worship.ts:3131
    roof(out, -hw - 0.3, hw + 0.3, zw - ext, zw + 0.1, y0, TC_EAVE_RISE, 0.05, ext - 0.15, green);
    // worship.ts:3132
    block(out, -hw - 0.3, hw + 0.3, zw - ext - 0.04, zw - ext + 0.08, y0 - 0.14, y0 + 0.02, red);
    // worship.ts:3133-3134
    for (int k = 0; k < 12; k++)
      block(out, -hw + 0.1 + k * ((2 * hw - 0.2) / 11) - 0.07, -hw + 0.1 + k * ((2 * hw - 0.2) / 11) + 0.07,
            zw - ext - 0.07, zw - ext, y0 - 0.06, y0 + 0.08, gold);
  };
  // worship.ts:3136
  eave(TC_EAVE0_Y, TC_EAVE_OUT);
  // worship.ts:3137
  eave(TC_EAVE1_Y + TC_BAND_H, TC_EAVE_OUT - 0.2);
  // worship.ts:3138 incense burners: legs, drum bowl, pagoda lid
  // worship.ts:3139
  for (double sx : {-1.0, 1.0}) {
    // worship.ts:3140
    const double bx = sx * (hw + TC_BURNER_GAP * 0.3), bz = zw - TC_EAVE_OUT - 0.5 + 0.0;
    // worship.ts:3141
    block(out, bx - 0.5, bx + 0.5, bz - 0.5, bz + 0.5, 0, 0.25, bronze);
    // worship.ts:3142
    block(out, bx - 0.6, bx + 0.6, bz - 0.6, bz + 0.6, 0.25, 1.15, bronze);
    // worship.ts:3143
    block(out, bx - 0.2, bx + 0.2, bz - 0.2, bz + 0.2, 1.15, 1.9, bronze);
    // worship.ts:3144
    roof(out, bx - 0.7, bx + 0.7, bz - 0.7, bz + 0.7, 1.9, 0.5, 0.45, 0.45, bronze);
    // worship.ts:3145
    block(out, bx - 0.04, bx + 0.04, bz - 0.04, bz + 0.04, 2.4, 2.8, gold);
  }
}

}  // namespace geo
