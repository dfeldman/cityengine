// lmT29: paris/hotel-roquelaure.ts (hotelRoquelaure). `// hotel-roquelaure.ts:N` tags. Names in geo::lmt29::roq_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"

namespace geo {
namespace lmt29 {
namespace roq_ts {
using namespace hk;
using geo::block; using geo::hex; using geo::shade;
inline const double TURN = (132.7 * M_PI) / 180;  // hotel-roquelaure.ts:17
constexpr double AXIS_U = -3, FLOOR = 0.5;
constexpr double SCREEN_V = 23.5, SCREEN_HALF = 24, SCREEN_H = 5.4, SCREEN_T = 1.2, PORCH_HALF = 5.4, PORCH_H = 9.6, PORCH_T = 4, PED_RISE = 2.1, PASS_W = 3.8, PASS_TOP = 4.6;
constexpr double WING_IN = 17, WING_W = 6.2, WING_H = 8.2, COURT_BACK = 5;
constexpr double CORPS_HALF = 19, CORPS_DEPTH = 13, CORPS_EAVE = 10.6, BAL_H = 1.1, ROOF_TOP = 14.2;
constexpr int BAYS = 9;
constexpr double CENTRE_HALF = 5.2, CENTRE_OUT = 0.8, PED_C = 2.3, BASE_H = 5.0;
constexpr double FIRST[2] = {5.9, 9.4};
constexpr double GARDEN_V = -38, GARDEN_HALF = 36;
inline const Rgb STONE = hex("#d6c9a6");  // :56
inline const Rgb STONE_D = hex("#bdae8a");
inline const Rgb STONE_L = hex("#e6dcc0");
inline const Rgb SLATE = hex("#58606c");
inline const Rgb SLATE_HI = hex("#687484");
inline const Rgb GLASS = {0.2, 0.25, 0.3};
inline const Rgb IRON = {0.07, 0.07, 0.08};
inline const Rgb DOOR = hex("#3a4a40");
inline const Rgb COBBLE = hex("#8a8478");
inline const Rgb LAWN = hex("#6d8a55");

// hotel-roquelaure.ts:97
inline void balustrade(MeshBuilder& q, const Face& f, double s0, double s1, double y, double h, double d) {
  rect(q, f, s0, s1, y, y + h * 0.2, d, STONE_L);
  rect(q, f, s0, s1, y + h * 0.2, y + h * 0.8, d - 0.05, STONE_D);
  rect(q, f, s0, s1, y + h * 0.8, y + h, d, STONE_L);
  for (double s = s0 + 0.3; s < s1 - 0.2; s += 0.8) rect(q, f, s - 0.1, s + 0.1, y + h * 0.2, y + h * 0.8, d + 0.02, STONE_L);
}
// hotel-roquelaure.ts:104 A face along u at depth v looking toward +v (the boulevard) or -v.
inline Face along(double v, int toward, double u0) { return toward > 0 ? Face{{u0, v}, {1, 0}, {0, 1}} : Face{{u0, v}, {-1, 0}, {0, -1}}; }
// hotel-roquelaure.ts:106 A hipped slate roof on a rectangle.
inline void hip(MeshBuilder& q, double u0, double u1, double v0, double v1, double y0, double y1, double ridgeIn) {
  const V3 a[4] = {{u0, y0, v0}, {u1, y0, v0}, {u1, y0, v1}, {u0, y0, v1}};
  const V3 r[4] = {{u0 + ridgeIn, y1, v0 + ridgeIn}, {u1 - ridgeIn, y1, v0 + ridgeIn}, {u1 - ridgeIn, y1, v1 - ridgeIn}, {u0 + ridgeIn, y1, v1 - ridgeIn}};
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; sheet(q, {{a[i], a[j], r[j], r[i]}}, SLATE); }
  sheet(q, {{r[0], r[1], r[2], r[3]}}, SLATE_HI);
}
// hotel-roquelaure.ts:112 The screen
inline void screen(MeshBuilder& q) {
  const double U0 = AXIS_U - SCREEN_HALF, U1 = AXIS_U + SCREEN_HALF, V = SCREEN_V;
  block(q, U0, U1, V - SCREEN_T, V, 0, SCREEN_H, STONE);
  const Face f = along(V, 1, U0);
  const double W = U1 - U0;
  rect(q, f, 0, W, 0, 0.8, 0.1, STONE_D);
  for (double y = 1.3; y < SCREEN_H - 0.6; y += 0.62) rect(q, f, 0, W, y, y + 0.05, 0.04, STONE_D);
  rect(q, f, 0, W, SCREEN_H - 0.5, SCREEN_H, 0.3, STONE_L);
  const double mid = W / 2;
  const int nb = 6;
  for (int i = 0; i < nb; i++) for (double sg : {-1.0, 1.0}) {
    const double s = mid + sg * (PORCH_HALF + 2.6 + i * 3.4);
    if (std::abs(s - mid) > SCREEN_HALF - 1.6) continue;
    arch(q, f, s, 1.9, 0.9, 2.5, 3.5, 0.08, STONE_D);
    arch(q, f, s, 1.4, 1.0, 2.5, 3.3, 0.12, GLASS);
  }
  const double PH = PORCH_HALF, T = PORCH_T;  // hotel-roquelaure.ts:130
  block(q, AXIS_U - PH, AXIS_U + PH, V - T, V + 0.5, 0, PORCH_H, STONE);
  const Face pf = along(V + 0.5, 1, AXIS_U - PH);
  const double w = 2 * PH, c = PH;
  rect(q, pf, 0, w, 0, 0.6, 0.1, STONE_D);
  for (double y = 0.9; y < 5.4; y += 0.6) rect(q, pf, 0, w, y, y + 0.05, 0.05, STONE_D);
  for (double sg : {-1.0, 1.0}) {
    for (double y = 0.9; y < PORCH_H - 1.6; y += 0.9) rect(q, pf, sg < 0 ? 0 : w - 0.55, sg < 0 ? 0.55 : w, y, y + 0.4, 0.14, STONE_L);
  }
  arch(q, pf, c, PASS_W + 1.0, 0, PASS_TOP - 1.0, PASS_TOP + 0.9, 0.12, STONE_L);  // :139
  arch(q, pf, c, PASS_W, 0, PASS_TOP - 1.5, PASS_TOP, 0.2, DOOR);
  rect(q, pf, c - 0.1, c + 0.1, 0, PASS_TOP - 1.5, 0.24, IRON);
  rect(q, pf, c - 0.35, c + 0.35, PASS_TOP + 0.4, PASS_TOP + 1.3, 0.3, STONE_L);
  rect(q, pf, c - 2.0, c + 2.0, PASS_TOP + 1.0, PASS_TOP + 1.2, 0.3, STONE_L);
  arch(q, pf, c, 2.6, PASS_TOP + 1.4, PASS_TOP + 2.6, PASS_TOP + 3.9, 0.12, STONE_L);
  arch(q, pf, c, 2.0, PASS_TOP + 1.6, PASS_TOP + 2.6, PASS_TOP + 3.5, 0.18, GLASS);
  for (double sg : {-1.0, 1.0}) {  // :146
    const double s = c + sg * 3.55;
    arch(q, pf, s, 1.5, 0.9, 4.0, 5.0, 0.14, GLASS);
    rect(q, pf, s - 0.8, s + 0.8, 5.3, 6.2, 0.12, STONE_D);
    rect(q, pf, s - 0.55, s + 0.55, 6.4, 8.0, 0.14, GLASS);
  }
  rect(q, pf, -0.3, w + 0.3, PORCH_H - 0.9, PORCH_H, 0.45, STONE_L);  // :152
  rect(q, pf, -0.3, w + 0.3, PORCH_H - 1.15, PORCH_H - 0.9, 0.3, STONE_D);
  tri(q, pf, {-0.3, PORCH_H}, {w + 0.3, PORCH_H}, {c, PORCH_H + PED_RISE}, 0.45, STONE_L);
  tri(q, pf, {0.8, PORCH_H + 0.12}, {w - 0.8, PORCH_H + 0.12}, {c, PORCH_H + PED_RISE - 0.45}, 0.4, STONE_D);
  const double ridge = PORCH_H + PED_RISE;  // :157
  for (double sg : {-1.0, 1.0}) sheet(q, {{V3{AXIS_U + sg * PH, PORCH_H, V + 0.45}, V3{AXIS_U + sg * PH, PORCH_H, V - T}, V3{AXIS_U, ridge, V - T}, V3{AXIS_U, ridge, V + 0.45}}}, SLATE);
  balustrade(q, f, 0, mid - PH, SCREEN_H, 0.9, 0.2);
  balustrade(q, f, mid + PH, W, SCREEN_H, 0.9, 0.2);
  for (int k = 0; k < 3; k++) block(q, AXIS_U - 3.2 - k * 0.3, AXIS_U + 3.2 + k * 0.3, V + 0.5, V + 1.9 - k * 0.45, 0, (3 - k) * 0.12, STONE_L);
}
// hotel-roquelaure.ts:165 The two court wings
inline void wings(MeshBuilder& q) {
  const double V0 = SCREEN_V - SCREEN_T, V1 = COURT_BACK;
  for (double sg : {-1.0, 1.0}) {
    const double ua = AXIS_U + sg * WING_IN, ub = AXIS_U + sg * (WING_IN + WING_W);
    block(q, std::min(ua, ub), std::max(ua, ub), V1, V0, 0, WING_H, STONE);
    const Face f = sg < 0 ? Face{{ua, V1}, {0, 1}, {1, 0}} : Face{{ua, V0}, {0, -1}, {-1, 0}};
    const double L = V0 - V1, nb = std::max(1.0, jsRound(L / 3.6));
    rect(q, f, 0, L, 0, 0.7, 0.1, STONE_D);
    for (double y = 1.0; y < 5.2; y += 0.6) rect(q, f, 0, L, y, y + 0.05, 0.05, STONE_D);
    for (int i = 0; i < nb; i++) {
      const double s = (i + 0.5) * L / nb;
      arch(q, f, s, 2.0, 0.7, 4.0, 5.3, 0.06, STONE_L);
      arch(q, f, s, 1.6, 0.8, 4.0, 5.1, 0.1, GLASS);
      rect(q, f, s - 0.55, s + 0.55, 6.1, 7.4, 0.08, GLASS);
    }
    rect(q, f, 0, L, WING_H - 0.7, WING_H, 0.3, STONE_L);
    hip(q, std::min(ua, ub) - 0.1, std::max(ua, ub) + 0.1, V1 - 0.1, V0 + 0.1, WING_H, WING_H + 1.8, 1.8);
  }
}
// hotel-roquelaure.ts:188 The corps de logis
inline void corps(MeshBuilder& q) {
  const double V1 = COURT_BACK, V0 = V1 - CORPS_DEPTH, U0 = AXIS_U - CORPS_HALF, U1 = AXIS_U + CORPS_HALF;
  block(q, U0, U1, V0, V1, 0, CORPS_EAVE, STONE);
  const Face f = along(V1, 1, U0);
  const double W = U1 - U0, c = W / 2;
  rect(q, f, 0, W, 0, 0.8, 0.1, STONE_D);
  for (double y = 1.2; y < BASE_H; y += 0.6) rect(q, f, 0, W, y, y + 0.05, 0.05, STONE_D);
  rect(q, f, 0, W, BASE_H, BASE_H + 0.35, 0.18, STONE_L);
  rect(q, f, 0, W, CORPS_EAVE - 1.0, CORPS_EAVE, 0.4, STONE_L);
  rect(q, f, 0, W, CORPS_EAVE - 1.3, CORPS_EAVE - 1.0, 0.25, STONE_D);
  balustrade(q, f, 0, W, CORPS_EAVE, BAL_H, 0.3);
  const double bw = (W - 2 * 2.2) / (BAYS - 2);
  for (int i = 0; i < BAYS; i++) {  // :199
    const double s = i == 0 ? 1.5 : i == BAYS - 1 ? W - 1.5 : 2.2 + (i - 0.5) * bw;
    const bool ctr = std::abs(s - c) < CENTRE_HALF + 0.2;
    if (std::abs(s - c) < CENTRE_HALF) { rect(q, f, s - 0.85, s + 0.85, 0.5, 4.3, 0.1, GLASS); rect(q, f, s - 0.05, s + 0.05, 0.5, 4.3, 0.14, IRON); }
    else arch(q, f, s, 1.4, 0.9, 3.2, 4.2, 0.1, GLASS);
    rect(q, f, s - 0.95, s + 0.95, FIRST[0] - 0.1, FIRST[1] + 0.4, 0.06, STONE_L);
    rect(q, f, s - 0.75, s + 0.75, FIRST[0], FIRST[1], 0.1, GLASS);
    rect(q, f, s - 0.04, s + 0.04, FIRST[0], FIRST[1], 0.14, STONE_L);
    rect(q, f, s - 0.95, s + 0.95, FIRST[0] - 0.05, FIRST[0] + 0.85, 0.28, IRON);
    rect(q, f, s - 0.2, s + 0.2, FIRST[1] + 0.4, FIRST[1] + 0.8, 0.12, STONE_D);
    if (ctr) rect(q, f, s - 1.2, s + 1.2, FIRST[0] - 0.1, FIRST[0] - 0.02, 0.32, STONE_L);
  }
  rect(q, f, c - CENTRE_HALF - 0.9, c + CENTRE_HALF + 0.9, 0.1, CORPS_EAVE, 0.01 + CENTRE_OUT, STONE_D);  // :214
  for (double y = 1.2; y < BASE_H; y += 0.6) rect(q, f, c - CENTRE_HALF - 0.9, c + CENTRE_HALF + 0.9, y, y + 0.05, CENTRE_OUT + 0.05, STONE_L);
  tri(q, f, {c - CENTRE_HALF - 1.2, CORPS_EAVE + BAL_H}, {c + CENTRE_HALF + 1.2, CORPS_EAVE + BAL_H}, {c, CORPS_EAVE + BAL_H + PED_C}, 0.9, STONE_L);
  tri(q, f, {c - CENTRE_HALF, CORPS_EAVE + BAL_H + 0.15}, {c + CENTRE_HALF, CORPS_EAVE + BAL_H + 0.15}, {c, CORPS_EAVE + BAL_H + PED_C - 0.5}, 0.85, STONE_D);
  for (int k = 0; k < 4; k++) block(q, AXIS_U - 4.5 - k * 0.4, AXIS_U + 4.5 + k * 0.4, V1 + CENTRE_OUT, V1 + CENTRE_OUT + 0.4 + (4 - k) * 0.3, 0, (k + 1) * 0.18, STONE_L);
  const Face gf{{U1, V0}, {-1, 0}, {0, -1}};  // :220
  for (int i = 0; i < BAYS; i++) { const double s = (i + 0.5) * W / BAYS; rect(q, gf, s - 0.7, s + 0.7, 0.9, 4.6, 0.06, GLASS); rect(q, gf, s - 0.8, s + 0.8, FIRST[0], FIRST[1], 0.06, GLASS); }
  rect(q, gf, 0, W, CORPS_EAVE - 0.9, CORPS_EAVE, 0.3, STONE_L);
  balustrade(q, gf, 0, W, CORPS_EAVE, BAL_H, 0.25);
  hip(q, U0 + 1.0, U1 - 1.0, V0 + 1.0, V1 - 1.0, CORPS_EAVE + BAL_H * 0.5, ROOF_TOP, 4.6);
  for (double sg : {-1.0, 1.0}) { const double ch = AXIS_U + sg * 8; block(q, ch - 0.6, ch + 0.6, V0 + 4.5, V0 + 5.7, ROOF_TOP - 1.4, ROOF_TOP + 1.9, STONE_D); }
}
// hotel-roquelaure.ts:228 The cour d'honneur's paving, the garden lawn
inline void ground(MeshBuilder& q) {
  const double U0 = AXIS_U - SCREEN_HALF, U1 = AXIS_U + SCREEN_HALF;
  q.quad({{V3{AXIS_U - WING_IN, 0.05, SCREEN_V - SCREEN_T}, V3{AXIS_U + WING_IN, 0.05, SCREEN_V - SCREEN_T}, V3{AXIS_U + WING_IN, 0.05, COURT_BACK}, V3{AXIS_U - WING_IN, 0.05, COURT_BACK}}}, {0, 1, 0}, UV, COBBLE, FIXED);
  const double V0 = COURT_BACK - CORPS_DEPTH;
  q.quad({{V3{U0, 0.04, V0}, V3{U1, 0.04, V0}, V3{U1, 0.04, GARDEN_V}, V3{U0, 0.04, GARDEN_V}}}, {0, 1, 0}, UV, LAWN, FIXED);
}
}  // namespace roq_ts

// hotel-roquelaure.ts:236
inline void hotelRoquelaure(MeshBuilder& out, const Fit&) {
  using namespace roq_ts;
  const size_t first = out.positions.size() / 3;
  MeshBuilder q;
  ground(q);
  screen(q);
  wings(q);
  corps(q);
  const double c = jsCos(TURN), s = jsSin(TURN);
  louvre_palace_ts::into(out, q, {0, 0}, c, s);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
