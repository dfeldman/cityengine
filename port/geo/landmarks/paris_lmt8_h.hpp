// landmarks/paris/monuments/minor/: monument-henrion-bertier, monument-jeanne-arc-saint-augustin, monument-jeanne-arc-saint-marcel,
// monument-jeunes-resistants, monument-komitas, monument-lamarck, monument-leclerc-boulogne.
#pragma once
#include "paris_lmt4_kit.hpp"

namespace geo {

// ---- monument-henrion-bertier.ts
namespace monument_henrion_bertier_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.7, HZ = 1.2;
constexpr double SARC_HX = 0.95, SARC_Z0 = -0.5, SARC_Z1 = 0.4, SARC_X = -0.15, SARC_H = 0.55, LID_H = 0.18;
constexpr double PIL_X = 0.4, PIL_Z = 0.3, PIL_HW = 0.26, PIL_H = 2.0, PIL_BASE_H = 0.4, CAP_H = 0.12;
constexpr double POST_HW = 0.15, POST_H = 0.8, POST_X = 1.4, POST_Z = 0.1, KERB_H = 0.25, KERB_W = 0.2;
constexpr double LID_TOP = SARC_H + LID_H;
inline void draw(MeshBuilder& q) {  // :22
  const Rgb STONE = hex("#cfcabb"), DARK = hex("#a8a498"), CAPST = hex("#bdb8aa"), CROSS = hex("#8e8a7e");
  auto y = [](double v) { return G + v; };
  const double sx0 = SARC_X - SARC_HX, sx1 = SARC_X + SARC_HX;
  block(q, sx0, sx1, SARC_Z0, SARC_Z1, y(0), y(SARC_H), STONE);
  block(q, sx0 + 0.05, sx1 - 0.05, SARC_Z0 + 0.05, SARC_Z1 - 0.05, y(SARC_H), y(SARC_H + LID_H * 0.5), shade(STONE, 0.96));
  block(q, sx0 + 0.12, sx1 - 0.12, SARC_Z0 + 0.12, SARC_Z1 - 0.12, y(SARC_H + LID_H * 0.5), y(LID_TOP), shade(STONE, 0.92));
  const double cx = SARC_X - 0.1;
  block(q, cx - 0.025, cx + 0.025, SARC_Z0 - 0.01, SARC_Z0, y(0.12), y(SARC_H - 0.08), CROSS);
  block(q, cx - 0.11, cx + 0.11, SARC_Z0 - 0.01, SARC_Z0, y(SARC_H - 0.24), y(SARC_H - 0.19), CROSS);
  block(q, PIL_X - PIL_HW - 0.06, PIL_X + PIL_HW + 0.06, PIL_Z - PIL_HW - 0.06, PIL_Z + PIL_HW + 0.06, y(0), y(PIL_BASE_H), DARK);
  block(q, PIL_X - PIL_HW, PIL_X + PIL_HW, PIL_Z - PIL_HW, PIL_Z + PIL_HW, y(PIL_BASE_H), y(PIL_H), STONE);
  block(q, PIL_X - PIL_HW - 0.04, PIL_X + PIL_HW + 0.04, PIL_Z - PIL_HW - 0.04, PIL_Z + PIL_HW + 0.04, y(PIL_H), y(PIL_H + CAP_H), CAPST);
  for (int s : {-1, 1}) {
    const double px = s * POST_X;
    block(q, px - POST_HW, px + POST_HW, POST_Z - POST_HW, POST_Z + POST_HW, y(0), y(POST_H - 0.2), STONE);
    block(q, px - POST_HW - 0.03, px + POST_HW + 0.03, POST_Z - POST_HW - 0.03, POST_Z + POST_HW + 0.03, y(POST_H - 0.2), y(POST_H - 0.12), CAPST);
    block(q, px - 0.11, px + 0.11, POST_Z - 0.11, POST_Z + 0.11, y(POST_H - 0.12), y(POST_H), CAPST);
  }
  block(q, -HX, HX, -HZ, -HZ + KERB_W, y(0), y(KERB_H), shade(STONE, 0.9));
  block(q, -HX, -HX + KERB_W, -HZ, HZ, y(0), y(KERB_H), shade(STONE, 0.9));
  block(q, HX - KERB_W, HX, -HZ, HZ, y(0), y(KERB_H), shade(STONE, 0.9));
}
}  // namespace
inline void monumentHenrionBertier(MeshBuilder& out, const Fit& fit) { using namespace monument_henrion_bertier_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-jeanne-arc-saint-augustin.ts
namespace monument_jeanne_arc_saint_augustin_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.6, HZ = 1.6;
constexpr double SOCLE[2][2] = {{0.18, 0.2}, {0.1, 0.2}};
constexpr double BASE_HW = 1.55, BASE_HD = 0.78, BASE_H = 0.35, DIE_HW = 1.4, DIE_HD = 0.65, DIE_H = 1.75;
constexpr double COR[3][2] = {{0.06, 0.1}, {0.14, 0.14}, {0.24, 0.14}};
constexpr double CAP_H = 0.12;
inline void draw(MeshBuilder& q) {  // :24
  const Rgb STONE = hex("#cfc8b6");
  double y = G;
  for (int i = 0; i < 2; i++) {
    const double o = SOCLE[i][0], h = SOCLE[i][1];
    block(q, -BASE_HW - o - 0.1, BASE_HW + o + 0.1, -BASE_HD - o - 0.1, BASE_HD + o + 0.1, y, y + h, shade(STONE, 0.9 - 0.02 * (2 - 1 - i)));
    y += h;
  }
  block(q, -BASE_HW, BASE_HW, -BASE_HD, BASE_HD, y, y + BASE_H, shade(STONE, 0.95));
  block(q, -BASE_HW + 0.08, BASE_HW - 0.08, -BASE_HD + 0.08, BASE_HD - 0.08, y + BASE_H * 0.6, y + BASE_H, shade(STONE, 1.03));
  y += BASE_H;
  block(q, -DIE_HW, DIE_HW, -DIE_HD, DIE_HD, y, y + DIE_H, STONE);
  { PlaqueO p; p.x = 0; p.z = -DIE_HD; p.y0 = y + DIE_H * 0.5; p.w = 1.5; p.h = 0.55; p.panel = shade(STONE, 1.04); p.letters = shade(STONE, 0.5); p.lines = {0.9, 0.55}; plaque(q, p); }
  y += DIE_H;
  for (int i = 0; i < 3; i++) {
    const double o = COR[i][0], h = COR[i][1];
    block(q, -DIE_HW - o, DIE_HW + o, -DIE_HD - o, DIE_HD + o, y, y + h, shade(STONE, 1.02 - 0.03 * (3 - 1 - i)));
    y += h;
  }
  const double o = COR[2][0] - 0.1;
  block(q, -DIE_HW - o, DIE_HW + o, -DIE_HD - o, DIE_HD + o, y, y + CAP_H, shade(STONE, 0.92));
}
}  // namespace
inline void monumentJeanneArcSaintAugustin(MeshBuilder& out, const Fit& fit) { using namespace monument_jeanne_arc_saint_augustin_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-jeanne-arc-saint-marcel.ts
namespace monument_jeanne_arc_saint_marcel_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.5, HZ = 1.5;
constexpr int SIDES = 14;
constexpr double ISLAND_R = 1.45, ISLAND_H = 0.12;
constexpr double FOOT[2][2] = {{1.12, 0.2}, {0.98, 0.3}};
constexpr double PLINTH_R0 = 0.84, PLINTH_R1 = 0.7, PLINTH_H = 0.32, SHAFT_R0 = 0.56, SHAFT_R1 = 0.5, SHAFT_H = 1.8;
constexpr double COR[3][3] = {{0.5, 0.64, 0.2}, {0.64, 0.64, 0.1}, {0.58, 0.58, 0.12}};
constexpr double CART_W = 0.42, CART_H = 0.5, CART_Y = 0.55;
inline void draw(MeshBuilder& q) {  // :21
  const Rgb STONE = hex("#cdc4ad"), SETT = hex("#8d8a84");
  double y = G;
  prism(q, 0, 0, y, y + ISLAND_H, ISLAND_R, 24, SETT, FIXED, ISLAND_R, true);
  y += ISLAND_H;
  for (int i = 0; i < 2; i++) {
    const double r = FOOT[i][0], h = FOOT[i][1];
    prism(q, 0, 0, y, y + h, r, SIDES, shade(STONE, 0.9 + 0.03 * i), FIXED, r, true);
    y += h;
  }
  prism(q, 0, 0, y, y + PLINTH_H, PLINTH_R0, SIDES, shade(STONE, 0.97), FIXED, PLINTH_R1, true);
  y += PLINTH_H;
  const double y0 = y;
  prism(q, 0, 0, y, y + SHAFT_H, SHAFT_R0, SIDES, STONE, FIXED, SHAFT_R1, true);
  auto rAt = [](double v) { return SHAFT_R0 + (SHAFT_R1 - SHAFT_R0) * (v / SHAFT_H); };
  const double cz = -(rAt(CART_Y + CART_H / 2) * jsCos(PI / SIDES)) + 0.01;
  { PlaqueO p; p.x = 0; p.z = cz; p.y0 = y0 + CART_Y; p.w = CART_W; p.h = CART_H; p.panel = shade(STONE, 1.06); p.frame = shade(STONE, 0.86); p.letters = shade(STONE, 0.5); p.lines = {0.9, 0.6, 0.8}; plaque(q, p); }
  y += SHAFT_H;
  for (int i = 0; i < 3; i++) {
    const double r0 = COR[i][0], r1 = COR[i][1], h = COR[i][2];
    prism(q, 0, 0, y, y + h, r0, SIDES, shade(STONE, 1.02 - 0.03 * i), FIXED, r1, true);
    y += h;
  }
  block(q, -0.4, 0.4, -0.4, 0.4, y, y + 0.01, shade(STONE, 0.7));
}
}  // namespace
inline void monumentJeanneArcSaintMarcel(MeshBuilder& out, const Fit& fit) { using namespace monument_jeanne_arc_saint_marcel_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-jeunes-resistants.ts
namespace monument_jeunes_resistants_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.0, HZ = 1.4;
constexpr double HW = 0.55, HL = 1.0, BASE_H = 0.32, BAND_H = 0.07, SLAB_H = 0.2, SLAB_OUT = 0.03;
constexpr double CROSS_T = 0.1, CROSS_LEN = 1.2, CROSS_Z0 = -0.7, ARM_HW = 0.6, ARM_Z = 0.66, CROSS_H = 0.06, PLAQ_W = 0.5, PLAQ_D = 0.14, PLAQ_Z = 0.72;
inline void draw(MeshBuilder& q) {  // :17
  const Rgb GRANITE = hex("#a9aaa8"), BAND = hex("#2e2f31"), CROSS = hex("#d9d6a6"), COPPER = hex("#b0603a"), STONE_HEAD = hex("#9a9b99");
  auto y = [](double v) { return G + v; };
  block(q, -HW, HW, -HL, HL, y(0), y(BASE_H), shade(GRANITE, 0.9));
  block(q, -HW - SLAB_OUT, HW + SLAB_OUT, -HL - SLAB_OUT, HL + SLAB_OUT, y(BASE_H), y(BASE_H + BAND_H), BAND);
  const double top = BASE_H + BAND_H + SLAB_H;
  block(q, -HW - SLAB_OUT, HW + SLAB_OUT, -HL - SLAB_OUT, HL + SLAB_OUT, y(BASE_H + BAND_H), y(top), GRANITE);
  block(q, -0.3, 0.3, HL - 0.2, HL, y(top), y(top + 0.2), STONE_HEAD);
  block(q, -PLAQ_W / 2, PLAQ_W / 2, PLAQ_Z - PLAQ_D / 2, PLAQ_Z + PLAQ_D / 2, y(top), y(top + 0.015), COPPER);
  block(q, -CROSS_T / 2, CROSS_T / 2, CROSS_Z0, CROSS_Z0 + CROSS_LEN, y(top), y(top + CROSS_H), CROSS);
  block(q, -ARM_HW, ARM_HW, CROSS_Z0 + ARM_Z - CROSS_T / 2, CROSS_Z0 + ARM_Z + CROSS_T / 2, y(top), y(top + CROSS_H), CROSS);
}
}  // namespace
inline void monumentJeunesResistants(MeshBuilder& out, const Fit& fit) { using namespace monument_jeunes_resistants_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-komitas.ts
namespace monument_komitas_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.6, HZ = 1.4;
constexpr double PED_HW = 0.8, PED_HD = 0.7, PED_H = 1.5, SOCLE_H = 0.12, SOCLE_OUT = 0.1, PLATE_H = 0.08, PLATE_HW = 0.62, PLATE_HD = 0.55;
inline void draw(MeshBuilder& q) {  // :15
  const Rgb STONE = hex("#c9c2b0"), DARK = hex("#3a3b3a");
  auto y = [](double v) { return G + v; };
  block(q, -PED_HW - SOCLE_OUT, PED_HW + SOCLE_OUT, -PED_HD - SOCLE_OUT, PED_HD + SOCLE_OUT, y(0), y(SOCLE_H), shade(STONE, 0.92));
  block(q, -PED_HW, PED_HW, -PED_HD, PED_HD, y(SOCLE_H), y(SOCLE_H + PED_H), STONE);
  block(q, -PED_HW - 0.02, PED_HW + 0.02, -PED_HD - 0.02, PED_HD + 0.02, y(SOCLE_H + PED_H - 0.1), y(SOCLE_H + PED_H), shade(STONE, 0.88));
  block(q, -PLATE_HW, PLATE_HW, -PLATE_HD, PLATE_HD, y(SOCLE_H + PED_H), y(SOCLE_H + PED_H + PLATE_H), DARK);
  { PlaqueO p; p.x = 0; p.z = -PED_HD - 0.001; p.y0 = y(SOCLE_H + 0.45); p.w = 1.1; p.h = 0.7; p.panel = shade(STONE, 1.03); p.letters = shade(STONE, 0.5); p.lines = {0.5, 0.4, 0.85, 0.3, 0.5, 0.6, 0.8}; plaque(q, p); }
}
}  // namespace
inline void monumentKomitas(MeshBuilder& out, const Fit& fit) { using namespace monument_komitas_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-lamarck.ts
namespace monument_lamarck_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.6, HZ = 1.6;
constexpr double STEP_HW = 1.55, STEP_H = 0.4, PLINTH_HW = 1.1, PLINTH_H = 0.75, SHAFT_HW = 0.88, SHAFT_H = 1.55, CORN_HW = 1.0, CORN_H = 0.38, CAP_HW = 0.82, CAP_H = 0.12;
constexpr double MOULD = 0.06, PANEL_IN = 0.14, PANEL_DEPTH = 0.03;
inline void square(MeshBuilder& q, double hw, double y0, double y1, const Rgb& c) { block(q, -hw, hw, -hw, hw, y0, y1, c); }
inline void draw(MeshBuilder& q) {  // :22
  const Rgb STONE = hex("#d5ccb6"), RELIEF = hex("#c4baa2"), BRONZE = hex("#4e6656");
  double y = G;
  square(q, STEP_HW, y, y + STEP_H, shade(STONE, 0.9)); y += STEP_H;
  square(q, PLINTH_HW + MOULD, y, y + 0.14, shade(STONE, 0.95));
  square(q, PLINTH_HW, y, y + PLINTH_H, STONE);
  square(q, PLINTH_HW + MOULD * 0.6, y + PLINTH_H - 0.1, y + PLINTH_H, shade(STONE, 0.94)); y += PLINTH_H;
  const double s0 = y;
  square(q, SHAFT_HW, y, y + SHAFT_H, STONE);
  const double pw = SHAFT_HW - PANEL_IN, p0 = s0 + 0.18, p1 = s0 + SHAFT_H - 0.14;
  for (int f : {-1, 1}) {
    block(q, -pw, pw, f * SHAFT_HW - (f < 0 ? PANEL_DEPTH : 0), f * SHAFT_HW + (f > 0 ? PANEL_DEPTH : 0), p0, p1, RELIEF);
    block(q, f * SHAFT_HW - (f < 0 ? PANEL_DEPTH : 0), f * SHAFT_HW + (f > 0 ? PANEL_DEPTH : 0), -pw, pw, p0, p1, RELIEF);
  }
  y += SHAFT_H;
  square(q, SHAFT_HW + MOULD, y - 0.08, y, shade(STONE, 0.93));
  square(q, CORN_HW, y, y + CORN_H, shade(STONE, 0.97));
  square(q, CORN_HW + MOULD, y + CORN_H - 0.12, y + CORN_H, shade(STONE, 0.92)); y += CORN_H;
  square(q, CAP_HW, y, y + CAP_H, BRONZE);
  { PlaqueO p; p.x = 0; p.z = -SHAFT_HW - PANEL_DEPTH - 0.002; p.y0 = s0 + 0.3; p.w = 1.0; p.h = 0.5; p.panel = RELIEF; p.letters = shade(STONE, 0.45); p.lines = {0.6, 0.85, 0.7, 0.4}; plaque(q, p); }
  { PlaqueO p; p.x = 0; p.z = -PLINTH_HW - 0.002; p.y0 = G + STEP_H + 0.28; p.w = 1.2; p.h = 0.22; p.panel = STONE; p.letters = shade(STONE, 0.45); p.lines = {0.6}; plaque(q, p); }
}
}  // namespace
inline void monumentLamarck(MeshBuilder& out, const Fit& fit) { using namespace monument_lamarck_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-leclerc-boulogne.ts
namespace monument_leclerc_boulogne_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.6, HZ = 0.5;
constexpr double STELE_HW = 0.62, STELE_HD = 0.3, STELE_H = 3.0, BAND_IN = 0.1, BAND_D = 0.03;
constexpr double WALL_X0 = STELE_HW, WALL_X1 = 1.6, WALL_H = 2.6, WALL_HD = 0.22, MED_Y = 2.35, MED_R = 0.24;
inline void disc(MeshBuilder& q, double x, double z, double yc, double r, double d, const Rgb& c) {  // :16
  const int N = 12;
  for (int i = 0; i < N; i++) {
    const double t0 = -1 + (2.0 * i) / N, t1 = -1 + (2.0 * (i + 1)) / N, tm = (t0 + t1) / 2;
    const double w = r * std::sqrt(jsMax(0.0, 1 - tm * tm));
    block(q, x - w, x + w, z - d, z, yc + t0 * r, yc + t1 * r, c);
  }
}
inline void draw(MeshBuilder& q) {  // :25
  const Rgb STONE = hex("#c6a58e"), BRONZE = hex("#4a4a3c");
  auto y = [](double v) { return G + v; };
  block(q, -STELE_HW - 0.06, STELE_HW + 0.06, -STELE_HD - 0.06, STELE_HD + 0.06, y(0), y(0.15), shade(STONE, 0.85));
  block(q, -STELE_HW, STELE_HW, -STELE_HD, STELE_HD, y(0.15), y(STELE_H), STONE);
  block(q, -STELE_HW + BAND_IN, STELE_HW - BAND_IN, -STELE_HD - BAND_D, -STELE_HD, y(0.4), y(STELE_H - 0.15), shade(STONE, 1.05));
  block(q, -STELE_HW - 0.03, STELE_HW + 0.03, -STELE_HD - 0.03, STELE_HD + 0.03, y(STELE_H - 0.1), y(STELE_H), shade(STONE, 0.9));
  block(q, WALL_X0, WALL_X1, -WALL_HD, WALL_HD, y(0), y(WALL_H), shade(STONE, 0.93));
  disc(q, 0, -STELE_HD - BAND_D, y(MED_Y), MED_R + 0.03, 0.02, shade(BRONZE, 0.8));
  disc(q, 0, -STELE_HD - BAND_D - 0.02, y(MED_Y), MED_R, 0.03, BRONZE);
  { PlaqueO p; p.x = 0; p.z = -STELE_HD - BAND_D - 0.002; p.y0 = y(1.0); p.w = 0.8; p.h = 0.7; p.panel = shade(STONE, 1.05); p.letters = shade(STONE, 0.45); p.lines = {0.7, 0.9, 0.5, 0.8, 0.6}; plaque(q, p); }
}
}  // namespace
inline void monumentLeclercBoulogne(MeshBuilder& out, const Fit& fit) { using namespace monument_leclerc_boulogne_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
