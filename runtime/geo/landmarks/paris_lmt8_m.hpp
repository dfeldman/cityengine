// landmarks/paris/monuments/minor/: monument-volontaires-americains, obelisque-aguesseau, stele-genocide-tutsi.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "models.hpp"

namespace geo {

// ---- monument-volontaires-americains.ts
namespace monument_volontaires_americains_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.85, HZ = 1.75;
constexpr double STEP1_HW = 3.9, STEP1_OUT = 1.15, STEP1_H = 0.16, STEP2_HW = 3.5, STEP2_OUT = 0.8, STEP2_H = 0.16, LEDGE_HW = 2.55, LEDGE_OUT = 0.5, LEDGE_H = 0.26;
constexpr double BASE_H = 0.5, BASE_OUT = 0.06, BLOCK_H = 2.75, CORNICE_H = 0.22, CORNICE_OUT = 0.1, ATTIC_HW = 0.75, ATTIC_HD = 0.65, ATTIC_H = 0.3;
constexpr double WING_Y = 1.75, WING_H = 0.62, WING_FROM = 0.55, WING_TO = 2.55;
constexpr int WING_ROWS = 4;
constexpr double TOP_Y = STEP1_H + STEP2_H + BLOCK_H + CORNICE_H;
inline void draw(MeshBuilder& q) {  // :19
  const Rgb STONE = hex("#d6d0c0"), DARK = hex("#3a3b3a"), WEATHER = hex("#bcb5a3");
  auto y = [](double v) { return G + v; };
  block(q, -STEP1_HW, STEP1_HW, -HZ - STEP1_OUT, HZ + 0.4, y(0), y(STEP1_H), shade(STONE, 0.9));
  block(q, -STEP2_HW, STEP2_HW, -HZ - STEP2_OUT, HZ + 0.3, y(STEP1_H), y(STEP1_H + STEP2_H), shade(STONE, 0.94));
  const double y2 = STEP1_H + STEP2_H;
  block(q, -LEDGE_HW, LEDGE_HW, -HZ - LEDGE_OUT, HZ, y(y2), y(y2 + LEDGE_H), shade(STONE, 0.97));
  block(q, -HX - BASE_OUT, HX + BASE_OUT, -HZ - BASE_OUT, HZ + BASE_OUT, y(y2), y(y2 + BASE_H), shade(STONE, 0.95));
  block(q, -HX, HX, -HZ, HZ, y(y2 + BASE_H), y(y2 + BLOCK_H), STONE);
  block(q, -HX - 0.015, HX + 0.015, -HZ - 0.015, HZ + 0.015, y(y2 + BLOCK_H - 0.3), y(y2 + BLOCK_H - 0.2), WEATHER);
  block(q, -HX - CORNICE_OUT, HX + CORNICE_OUT, -HZ - CORNICE_OUT, HZ + CORNICE_OUT, y(y2 + BLOCK_H), y(TOP_Y), shade(STONE, 1.03));
  block(q, -ATTIC_HW, ATTIC_HW, -ATTIC_HD, ATTIC_HD, y(TOP_Y), y(TOP_Y + ATTIC_H), shade(STONE, 0.97));
  block(q, -0.5, 0.5, -0.45, 0.45, y(TOP_Y + ATTIC_H), y(TOP_Y + ATTIC_H + 0.04), DARK);
  for (int s : {-1, 1}) {
    for (int r = 0; r < WING_ROWS; r++) {
      const double yy = y2 + WING_Y + r * (WING_H / WING_ROWS);
      const double a = WING_FROM + r * 0.08, b = WING_TO - r * 0.12;
      block(q, s > 0 ? a : -b, s > 0 ? b : -a, -HZ - 0.035, -HZ, y(yy), y(yy + WING_H / WING_ROWS * 0.62), shade(STONE, 0.9 - r * 0.015));
    }
  }
  { PlaqueO p; p.x = 0; p.z = -HZ - 0.001; p.y0 = y(y2 + BASE_H + 0.1); p.w = 1.5; p.h = 0.45; p.panel = shade(STONE, 1.04); p.letters = shade(STONE, 0.5); p.lines = {0.8, 0.6}; plaque(q, p); }
}
}  // namespace
inline void monumentVolontairesAmericains(MeshBuilder& out, const Fit& fit) { using namespace monument_volontaires_americains_ts; fitted(out, fit, HX, HZ, draw); }

// ---- obelisque-aguesseau.ts
namespace obelisque_aguesseau_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.4, HZ = 3.4;
constexpr double STEP_HW = 1.35, STEP_H = 0.22, FOOT_HW = 1.12, FOOT_H = 0.75, DIE_HW = 0.92, DIE_H = 2.25, CORN_HW = 1.08, CORN_H = 0.32;
constexpr double SHOULDER[2][2] = {{0.78, 0.5}, {0.66, 0.38}};
constexpr double OBE_H = 6.9, OBE_W0 = 0.86, OBE_W1 = 0.46, OBE_TIP = 0.42, CROSS_H = 0.75, CROSS_ARM = 0.38, CROSS_T = 0.05, RAIL_HW = 3.2, RAIL_H = 0.95, RAIL_PITCH = 0.14;
inline void draw(MeshBuilder& q) {  // :17
  const Rgb STONE = hex("#d3cdbf"), MARBLE = hex("#a9786c"), IRON = hex("#2e2d2b");
  double y = G;
  block(q, -STEP_HW, STEP_HW, -STEP_HW, STEP_HW, y, y + STEP_H, shade(STONE, 0.86)); y += STEP_H;
  block(q, -FOOT_HW, FOOT_HW, -FOOT_HW, FOOT_HW, y, y + FOOT_H, shade(STONE, 0.94));
  block(q, -FOOT_HW + 0.06, FOOT_HW - 0.06, -FOOT_HW + 0.06, FOOT_HW - 0.06, y + FOOT_H, y + FOOT_H + 0.12, shade(STONE, 0.98));
  y += FOOT_H + 0.12;
  block(q, -DIE_HW, DIE_HW, -DIE_HW, DIE_HW, y, y + DIE_H, STONE);
  const double pz = DIE_HW + 0.001;
  const int FACES[4][3] = {{0, -1, 0}, {0, 1, 0}, {-1, 0, 1}, {1, 0, 1}};
  for (const auto& fc : FACES) {
    const double sx = fc[0], sz = fc[1]; const int rot = fc[2];
    if (rot) block(q, sx * pz - 0.02, sx * pz + 0.02, -0.66, 0.66, y + 0.3, y + DIE_H - 0.25, shade(STONE, 0.9));
    else block(q, -0.66, 0.66, sz * pz - 0.02, sz * pz + 0.02, y + 0.3, y + DIE_H - 0.25, shade(STONE, 0.9));
  }
  { PlaqueO p; p.x = 0; p.z = -DIE_HW - 0.025; p.y0 = y + 0.38; p.w = 1.16; p.h = DIE_H - 0.75; p.panel = shade(STONE, 1.04); p.letters = shade(STONE, 0.5); p.lines = {0.7, 0.5, 0.3, 0.6, 0.4, 0.5}; plaque(q, p); }
  y += DIE_H;
  block(q, -CORN_HW, CORN_HW, -CORN_HW, CORN_HW, y, y + CORN_H, shade(STONE, 1.04)); y += CORN_H;
  for (const auto& sh : SHOULDER) { const double hw = sh[0], h = sh[1]; block(q, -hw, hw, -hw, hw, y, y + h, shade(STONE, 0.97)); y += h; }
  { ObeliskO o; o.w0 = OBE_W0; o.w1 = OBE_W1; o.c = MARBLE; o.tip = OBE_TIP; o.tipC = shade(MARBLE, 1.05); obelisk(q, 0, 0, y, y + OBE_H, o); }
  const double t = y + OBE_H + OBE_TIP - 0.05;
  block(q, -CROSS_T, CROSS_T, -CROSS_T, CROSS_T, t, t + CROSS_H, IRON);
  block(q, -CROSS_ARM / 2, CROSS_ARM / 2, -CROSS_T, CROSS_T, t + CROSS_H * 0.62, t + CROSS_H * 0.62 + CROSS_T * 2, IRON);
  for (int s : {-1, 1}) {
    beam(q, {-RAIL_HW, G + RAIL_H, s * RAIL_HW}, {RAIL_HW, G + RAIL_H, s * RAIL_HW}, 0.025, IRON);
    beam(q, {s * RAIL_HW, G + RAIL_H, -RAIL_HW}, {s * RAIL_HW, G + RAIL_H, RAIL_HW}, 0.025, IRON);
    for (double a = -RAIL_HW; a <= RAIL_HW + 1e-6; a += RAIL_PITCH) {
      block(q, a - 0.01, a + 0.01, s * RAIL_HW - 0.01, s * RAIL_HW + 0.01, G, G + RAIL_H, IRON);
      block(q, s * RAIL_HW - 0.01, s * RAIL_HW + 0.01, a - 0.01, a + 0.01, G, G + RAIL_H, IRON);
    }
  }
}
}  // namespace
inline void obelisqueAguesseau(MeshBuilder& out, const Fit& fit) { using namespace obelisque_aguesseau_ts; fitted(out, fit, HX, HZ, draw); }

// ---- stele-genocide-tutsi.ts
namespace stele_genocide_tutsi_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.2, HZ = 0.7;
constexpr double BASE_HW = 0.98, BASE_HD = 0.3, BASE_H = 0.12, BODY_HW = 0.8, BODY_HD = 0.15, BODY_H = 0.86, ARCH_RISE = 0.13;
constexpr int ARCH_SLICES = 14;
constexpr double SH_W = 0.17, SH_HD = 0.18, SH_H = 0.8, CAP_OVER = 0.04, CAP_H = 0.06, PLQ_W = 1.0, PLQ_H = 0.5, PLQ_Y = 0.25;
inline void draw(MeshBuilder& q) {  // :15
  const Rgb STONE = hex("#d9cfba"), BRONZE = hex("#c4ad7e");
  auto y = [](double v) { return G + v; };
  block(q, -BASE_HW, BASE_HW, -BASE_HD, BASE_HD, y(0), y(BASE_H), shade(STONE, 0.9));
  const double y0 = BASE_H;
  block(q, -BODY_HW, BODY_HW, -BODY_HD, BODY_HD, y(y0), y(y0 + BODY_H), STONE);
  for (int i = 0; i < ARCH_SLICES; i++) {
    const double xa = -BODY_HW + (2 * BODY_HW * i) / ARCH_SLICES, xb = -BODY_HW + (2 * BODY_HW * (i + 1)) / ARCH_SLICES;
    const double xm = (xa + xb) / 2 / BODY_HW;
    block(q, xa, xb, -BODY_HD, BODY_HD, y(y0 + BODY_H), y(y0 + BODY_H + ARCH_RISE * (1 - xm * xm)), STONE);
  }
  for (int s : {-1, 1}) {
    const double xa = s * (BODY_HW - 0.02), xb = s * (BODY_HW - 0.02 + SH_W);
    const double x0 = jsMin(xa, xb), x1 = jsMax(xa, xb);
    block(q, x0, x1, -SH_HD, SH_HD, y(y0), y(y0 + SH_H), shade(STONE, 0.97));
    block(q, x0 - (s < 0 ? CAP_OVER : 0), x1 + (s > 0 ? CAP_OVER : 0), -SH_HD - CAP_OVER, SH_HD + CAP_OVER, y(y0 + SH_H), y(y0 + SH_H + CAP_H), shade(STONE, 1.04));
  }
  { PlaqueO p; p.x = 0; p.z = -BODY_HD + 0.03; p.y0 = y(y0 + PLQ_Y); p.w = PLQ_W; p.h = PLQ_H; p.panel = BRONZE; p.letters = shade(BRONZE, 0.5); p.lines = {0.35, 0.5, 0.9, 0.5, 0.7, 0, 0.45, 0.35}; plaque(q, p); }
}
}  // namespace
inline void steleGenocideTutsi(MeshBuilder& out, const Fit& fit) { using namespace stele_genocide_tutsi_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
