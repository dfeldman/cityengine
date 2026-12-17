// landmarks/paris/monuments/minor/: memorial-af447, memorial-charm-el-cheikh, monument-1870-fontenoy, monument-alphand, monument-assistance-publique.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "column.hpp"
#include "avatarkit/jsmath.hpp"

namespace geo {

// ---- memorial-af447.ts
namespace memorial_af447_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.6, HZ = 1.6;
constexpr double BASE_HW = 2.1, BASE_D = 0.8, BASE_H = 0.5, FRONT_H = 0.28, PANE_HW = 1.95, PANE_T = 0.06, PANE_H = 1.5, PANE_Z = 0.15;
constexpr int SLAB_N = 4;
constexpr double SLAB_W = 1.0, SLAB_D = 0.55, SLAB_GAP = 0.04, SLAB_Z = -1.15, SLAB_H = 0.03;
inline void draw(MeshBuilder& q) {  // memorial-af447.ts:19
  const Rgb BLACK = hex("#1c1d1f"), GLASS = hex("#7d8b88"), PAVE = hex("#8e8c85"), ETCH = hex("#c4cdc9");
  auto y = [](double v) { return G + v; };
  block(q, -BASE_HW, BASE_HW, -BASE_D / 2, BASE_D / 2, y(0), y(BASE_H), BLACK);
  block(q, -BASE_HW, BASE_HW, -BASE_D / 2 - 0.12, -BASE_D / 2, y(0), y(FRONT_H), shade(BLACK, 1.1));
  { PlaqueO p; p.x = 0; p.z = -BASE_D / 2 - 0.12; p.y0 = y(0.06); p.w = BASE_HW * 1.9; p.h = FRONT_H - 0.1; p.panel = shade(BLACK, 1.25); p.letters = ETCH; p.lines = {0.9, 0.9, 0.9, 0.9, 0.9}; plaque(q, p); }
  block(q, -PANE_HW, PANE_HW, PANE_Z - PANE_T / 2, PANE_Z + PANE_T / 2, y(BASE_H), y(BASE_H + PANE_H), GLASS);
  static const double YW[4][2] = {{0.35, 0.8}, {0.62, 0.55}, {0.95, 0.7}, {1.2, 0.3}};
  for (const auto& e : YW) {
    const double yy = e[0], w = e[1];
    block(q, -PANE_HW * w, PANE_HW * w, PANE_Z - PANE_T / 2 - 0.01, PANE_Z - PANE_T / 2, y(BASE_H + yy), y(BASE_H + yy + 0.02), ETCH);
  }
  for (int i = 0; i < SLAB_N; i++) {
    const double x0 = (i - SLAB_N / 2.0) * (SLAB_W + SLAB_GAP);
    block(q, x0, x0 + SLAB_W, SLAB_Z - SLAB_D / 2, SLAB_Z + SLAB_D / 2, y(0), y(SLAB_H), PAVE);
  }
}
}  // namespace
inline void memorialAf447(MeshBuilder& out, const Fit& fit) { using namespace memorial_af447_ts; fitted(out, fit, HX, HZ, draw); }

// ---- memorial-charm-el-cheikh.ts
namespace memorial_charm_el_cheikh_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.4, HZ = 1.3;
constexpr double DISC_R = 1.25, DISC_H = 0.14;
constexpr int DISC_SIDES = 28;
constexpr double BLACK_W = 0.66, BLACK_H = 1.85, BLACK_T = 0.1, BLACK_Z = 0.15;
constexpr double FLANK_W = 0.62, FLANK_H = 2.05, FLANK_T = 0.12, FLANK_X = 0.68, FLANK_Z = 0.12, FLANK_TURN = 0.17;
constexpr double STUMP_X = -0.9, STUMP_Z = -0.45, STUMP_R = 0.12, STUMP_H = 0.6, PLATE_W = 0.62, PLATE_D = 0.34, PLATE_Z = -0.85;
inline void slab(MeshBuilder& q, double tx, double tz, double turn, double w, double h, double t, double y0, const Rgb& body, const std::function<void(MeshBuilder&)>& face) {  // :17
  MeshBuilder p;
  block(p, -w / 2, w / 2, 0, t, y0, y0 + h, body);
  face(p);
  placed(q, p, turn, tx, tz);
}
inline void draw(MeshBuilder& q) {  // :26
  const Rgb GRANITE = hex("#aaa9a5"), DISC_C = hex("#b9b8b3"), BLACK = hex("#161719"), WHITE = hex("#e4e2da"), NAMES = hex("#6b6a68");
  const double y0 = G + DISC_H;
  prism(q, 0, 0, G, y0, DISC_R, DISC_SIDES, DISC_C);
  block(q, -PLATE_W / 2, PLATE_W / 2, PLATE_Z - PLATE_D / 2, PLATE_Z + PLATE_D / 2, y0, y0 + 0.012, hex("#2d2e30"));
  prism(q, STUMP_X, STUMP_Z, y0, y0 + STUMP_H, STUMP_R, 12, shade(GRANITE, 1.05));
  slab(q, 0, BLACK_Z, 0, BLACK_W, BLACK_H, BLACK_T, y0, BLACK, [&](MeshBuilder& p) {
    { PlaqueO o; o.x = 0; o.z = 0; o.y0 = y0 + BLACK_H * 0.82; o.w = BLACK_W * 0.8; o.h = 0.2; o.panel = BLACK; o.letters = WHITE; o.lines = {0.7, 0.55, 0.45}; plaque(p, o); }
    block(p, -0.2, 0.13, -0.012, 0, y0 + BLACK_H * 0.5, y0 + BLACK_H * 0.78, shade(WHITE, 0.85));
    block(p, -0.1, 0.2, -0.012, 0, y0 + BLACK_H * 0.58, y0 + BLACK_H * 0.7, shade(WHITE, 0.85));
    { PlaqueO o; o.x = 0; o.z = 0; o.y0 = y0 + 0.12; o.w = BLACK_W * 0.78; o.h = BLACK_H * 0.36; o.panel = BLACK; o.letters = WHITE; o.lines = {0.7, 0.8, 0.8, 0.7, 0.8, 0.7, 0.8, 0.75, 0.8, 0.7, 0.8, 0.5}; plaque(p, o); }
  });
  for (int s : {-1, 1}) {
    slab(q, s * FLANK_X, FLANK_Z, s * FLANK_TURN, FLANK_W, FLANK_H, FLANK_T, y0, GRANITE, [&](MeshBuilder& p) {
      std::vector<double> rows;
      for (int i = 0; i < 22; i++) rows.push_back(0.55 + 0.35 * ((i * 7) % 5) / 5);
      PlaqueO o; o.x = 0; o.z = 0; o.y0 = y0 + 0.15; o.w = FLANK_W * 0.78; o.h = FLANK_H * 0.82; o.panel = shade(GRANITE, 1.04); o.letters = NAMES; o.lines = rows; plaque(p, o);
    });
  }
}
}  // namespace
inline void memorialCharmElCheikh(MeshBuilder& out, const Fit& fit) { using namespace memorial_charm_el_cheikh_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-1870-fontenoy.ts
namespace monument_1870_fontenoy_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.4, HZ = 2.35;
constexpr double STEP_H = 0.18;
constexpr int STEPS = 2;
constexpr double STEP_IN = 0.3, DIE_HW = 1.05, DIE_H = 1.5, SHAFT_HW0 = 0.62, SHAFT_HW1 = 0.34, SHAFT_H = 5.2, TIP_H = 0.55;
inline void draw(MeshBuilder& q) {  // :17
  const Rgb STONE = hex("#c4bfb2");
  auto y = [](double v) { return G + v; };
  double h = 0;
  for (int i = 0; i < STEPS; i++) {
    const double hw = HX - 0.1 - i * STEP_IN;
    block(q, -hw, hw, -hw, hw, y(h), y(h + STEP_H), shade(STONE, 0.95 - i * 0.02));
    h += STEP_H;
  }
  block(q, -DIE_HW, DIE_HW, -DIE_HW, DIE_HW, y(h), y(h + DIE_H), STONE);
  block(q, -DIE_HW - 0.08, DIE_HW + 0.08, -DIE_HW - 0.08, DIE_HW + 0.08, y(h + DIE_H), y(h + DIE_H + 0.16), shade(STONE, 0.92));
  h += DIE_H + 0.16;
  const double s = std::sqrt(2.0);
  prism(q, 0, 0, y(h), y(h + SHAFT_H), SHAFT_HW0 * s, 4, STONE, FIXED, SHAFT_HW1 * s, true, PI / 4);
  h += SHAFT_H;
  prism(q, 0, 0, y(h), y(h + TIP_H), SHAFT_HW1 * s, 4, shade(STONE, 0.96), FIXED, 0.02, true, PI / 4);
}
}  // namespace
inline void monument1870Fontenoy(MeshBuilder& out, const Fit& fit) { using namespace monument_1870_fontenoy_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-alphand.ts
namespace monument_alphand_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 6.0, HZ = 3.6;
constexpr double R_IN = 8.0, WALL_T = 0.5, WALL_H = 2.1, HALF_CHORD = 4.35, WALL_Z = 0.9, PLINTH_H = 0.5, PANEL_Y0 = 0.7, COPE_H = 0.25;
constexpr double PIER_W = 0.72, PIER_H = 2.55, PIER_FOOT = 1.15, PIER_FOOT_H = 0.55, STEP1_H = 0.17, STEP2_H = 0.17, PED_Z = 0.8;
constexpr double RIGHT_AT[3] = {0.98, G + STEP1_H + STEP2_H + 0.95, -0.05};
inline const double thetaM = avatarkit::jsAsin(HALF_CHORD / (R_IN + WALL_T / 2));
inline double arcZ(double r, double th) { return WALL_Z - R_IN + r * jsCos(th); }
inline double arcX(double r, double th) { return r * jsSin(th); }
inline void arcSlab(MeshBuilder& q, double r0, double r1, double a, double b, double y0, double y1, const Rgb& c) {  // :23
  const double n = jsMax(2.0, std::ceil(std::fabs(b - a) / 0.07));
  Ring plan;
  for (int i = 0; i <= n; i++) { const double t = a + ((b - a) * i) / n; plan.push_back({arcX(r1, t), arcZ(r1, t)}); }
  for (int i = int(n); i >= 0; i--) { const double t = a + ((b - a) * i) / n; plan.push_back({arcX(r0, t), arcZ(r0, t)}); }
  const Rgb lid = shade(c, 1.05);
  walls(q, plan, y0, y1, c, &lid);
}
inline void draw(MeshBuilder& q) {  // :31
  const Rgb STONE = hex("#d9d6cb");
  const Rgb DARK = shade(STONE, 0.8), FIELD = shade(STONE, 0.9), FIG = shade(STONE, 1.03);
  auto y = [](double v) { return G + v; };
  block(q, -5.5, 5.5, -2.2, 2.4, y(0), y(STEP1_H), shade(STONE, 0.88));
  block(q, -5.2, 5.2, -1.6, 2.2, y(STEP1_H), y(STEP1_H + STEP2_H), shade(STONE, 0.92));
  const double f = y(STEP1_H + STEP2_H);
  const double rm = R_IN + WALL_T / 2, a0 = -thetaM, a1 = thetaM;
  arcSlab(q, R_IN, R_IN + WALL_T, a0, a1, f, f + PLINTH_H, STONE);
  arcSlab(q, R_IN + 0.02, R_IN + WALL_T, a0, a1, f + PLINTH_H, f + WALL_H - COPE_H, FIELD);
  arcSlab(q, R_IN - 0.06, R_IN + WALL_T + 0.04, a0, a1, f + WALL_H - COPE_H, f + WALL_H, STONE);
  for (int side : {-1, 1}) {
    for (int k = 0; k < 7; k++) {
      const double x = side * (1.55 + k * 0.38);
      const double th = avatarkit::jsAsin(x / R_IN) * 1;
      const double h = 0.7 + 0.22 * ((k * 5) % 3) / 2;
      const double z = arcZ(R_IN, th);
      block(q, x - 0.09, x + 0.09, z - 0.12, z, f + PANEL_Y0 + 0.1, f + PANEL_Y0 + 0.1 + h, FIG);
    }
  }
  for (int side : {-1, 1}) {
    MeshBuilder part;
    const double x0 = 0, z0 = 0;
    block(part, x0 - PIER_FOOT / 2, x0 + PIER_FOOT / 2, z0 - PIER_FOOT / 2 - 0.05, z0 + PIER_FOOT / 2 + 0.05, 0, PIER_FOOT_H, shade(STONE, 0.94));
    block(part, x0 - PIER_W / 2, x0 + PIER_W / 2, z0 - PIER_W / 2, z0 + PIER_W / 2, PIER_FOOT_H, PIER_H - 0.35, STONE);
    block(part, x0 - PIER_W / 2 - 0.08, x0 + PIER_W / 2 + 0.08, z0 - PIER_W / 2 - 0.08, z0 + PIER_W / 2 + 0.08, PIER_H - 0.35, PIER_H - 0.1, shade(STONE, 1.03));
    block(part, x0 - PIER_W / 2 - 0.02, x0 + PIER_W / 2 + 0.02, z0 - PIER_W / 2 - 0.02, z0 + PIER_W / 2 + 0.02, PIER_H - 0.1, PIER_H, shade(STONE, 0.95));
    block(part, x0 - 0.2, x0 + 0.2, z0 - PIER_W / 2 - 0.13, z0 - PIER_W / 2, PIER_H - 0.78, PIER_H - 0.4, DARK);
    block(part, x0 - 0.05, x0 + 0.05, z0 - PIER_W / 2 - 0.1, z0 - PIER_W / 2, PIER_H - 1.5, PIER_H - 0.78, DARK);
    block(part, x0 + side * (PIER_FOOT / 2 + 0.05), x0 + side * (PIER_FOOT / 2 + 0.75), z0 - 0.3, z0 + 0.3, 0, 0.32, shade(STONE, 0.9));
    block(part, x0 + side * (PIER_FOOT / 2 + 0.05), x0 + side * (PIER_FOOT / 2 + 0.3), z0 - 0.3, z0 + 0.3, 0.32, 0.62, shade(STONE, 1.0));
    placed(q, part, -side * thetaM * 0, arcX(rm, side * thetaM), arcZ(rm, side * thetaM));
  }
  {
    const double rx = RIGHT_AT[0], ry = RIGHT_AT[1] - G, rz = RIGHT_AT[2];
    const Rgb c = shade(STONE, 0.97);
    block(q, rx - 0.22, rx + 0.02, rz - 0.14, rz + 0.12, y(ry), y(ry + 0.85), shade(c, 0.9));
    block(q, rx - 0.26, rx + 0.08, rz - 0.18, rz + 0.16, y(ry + 0.85), y(ry + 1.35), c);
    block(q, rx - 0.2, rx + 0.12, rz - 0.3, rz + 0.1, y(ry + 1.3), y(ry + 1.6), c);
    block(q, rx - 0.14, rx + 0.1, rz - 0.4, rz - 0.18, y(ry + 1.45), y(ry + 1.75), c);
    block(q, rx - 0.4, rx - 0.05, rz - 0.55, rz - 0.15, y(ry + 1.12), y(ry + 1.17), shade(c, 1.05));
    block(q, rx + 0.2, rx + 0.42, rz + 0.05, rz + 0.3, y(ry), y(ry + 1.45), shade(c, 0.88));
    block(q, rx + 0.24, rx + 0.4, rz + 0.07, rz + 0.25, y(ry + 1.45), y(ry + 1.72), shade(c, 0.95));
  }
  auto px = [&](double hw, double y0, double y1, const Rgb& c, double hz = PED_Z) { block(q, -hw, hw, -hz, hz, f + y0, f + y1, c); };
  px(1.25, 0, 0.4, shade(STONE, 0.95), 0.95);
  px(1.1, 0.4, 0.95, STONE, 0.85);
  px(0.72, 0.95, 2.2, STONE);
  px(0.8, 2.2, 2.45, shade(STONE, 1.04), PED_Z + 0.08);
  px(0.55, 2.45, 2.55, STONE, 0.6);
  { PlaqueO p; p.x = 0; p.z = -PED_Z - 0.0; p.y0 = f + 1.35; p.w = 0.9; p.h = 0.65; p.panel = shade(STONE, 1.03); p.letters = shade(STONE, 0.45); p.lines = {0.55, 0.45, 0.8, 0.0, 0.65, 0.5}; plaque(q, p); }
  block(q, -0.2, 0.2, -0.85 - 0.12, -0.85, f + 0.45, f + 0.85, DARK);
  block(q, -0.45, -0.2, -0.85 - 0.07, -0.85, f + 0.5, f + 0.8, shade(STONE, 0.86));
  block(q, 0.2, 0.45, -0.85 - 0.07, -0.85, f + 0.5, f + 0.8, shade(STONE, 0.86));
}
}  // namespace
inline void monumentAlphand(MeshBuilder& out, const Fit& fit) { using namespace monument_alphand_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-assistance-publique.ts
namespace monument_assistance_publique_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HW = 1.7, D = 0.2, PYL_W = 0.3, PYL_H = 2.35, PYL_D = 0.22, WING_H = 1.55, PIL_HW = 0.45, PIL_D = 0.24, PIL_H = 2.95, PED_H = 0.3;
constexpr double BASE_H = 0.12, BASE_OUT = 0.12, BED_D = 1.2, BED_H = 0.14, KERB = 0.1, WREATH_R = 0.36, WREATH_W = 0.07, WREATH_Y = 1.15;
inline void draw(MeshBuilder& q, const Rgb& STONE, const Rgb& INSCR, const Rgb& RED, const Rgb& BRONZE, const Rgb& SOIL) {
  auto y = [](double v) { return G + v; };
  block(q, -HW - BASE_OUT, HW + BASE_OUT, -D - BASE_OUT, D, y(0), y(BASE_H), shade(STONE, 0.9));
  const double y0 = BASE_H;
  block(q, -HW, HW, -D, D, y(y0), y(y0 + WING_H), STONE);
  block(q, -HW, HW, -D - 0.04, D, y(y0 + WING_H), y(y0 + WING_H + 0.1), shade(STONE, 1.04));
  block(q, -HW, HW, -D - 0.02, D, y(y0 + 0.05), y(y0 + 0.28), shade(STONE, 0.95));
  for (int s : {-1, 1}) {
    const double xc = s * 1.08;
    PlaqueO p; p.x = xc; p.z = -D; p.y0 = y(y0 + 0.4); p.w = 1.1; p.h = 0.85; p.panel = shade(STONE, 0.93); p.letters = INSCR; p.lines = {0.8, 0.9, 0.7, 0.85, 0.9, 0.75, 0.8, 0.9, 0.7}; plaque(q, p);
  }
  for (int s : {-1, 1}) {
    const double x0 = s * (HW - PYL_W / 2);
    block(q, x0 - PYL_W / 2, x0 + PYL_W / 2, -PYL_D, PYL_D, y(y0), y(y0 + PYL_H), shade(STONE, 1.02));
    block(q, x0 - PYL_W / 2 - 0.02, x0 + PYL_W / 2 + 0.02, -PYL_D - 0.01, PYL_D + 0.01, y(y0 + PYL_H), y(y0 + PYL_H + 0.07), shade(STONE, 1.06));
    block(q, x0 - 0.025, x0 + 0.025, -PYL_D - 0.03, -PYL_D, y(y0 + 0.45), y(y0 + PYL_H - 0.3), INSCR);
    for (int i = 0; i < 6; i++) {
      const double yy = y0 + 0.7 + i * 0.22;
      block(q, x0 - 0.1, x0 + 0.1, -PYL_D - 0.025, -PYL_D, y(yy), y(yy + 0.05), INSCR);
    }
  }
  block(q, -PIL_HW - 0.05, PIL_HW + 0.05, -PIL_D - 0.04, PIL_D, y(y0), y(y0 + 0.5), shade(STONE, 0.95));
  block(q, -PIL_HW, PIL_HW, -PIL_D, PIL_D, y(y0 + 0.5), y(y0 + PIL_H), STONE);
  block(q, -PIL_HW - 0.03, PIL_HW + 0.03, -PIL_D - 0.02, PIL_D, y(y0 + PIL_H - 0.12), y(y0 + PIL_H), shade(STONE, 1.05));
  roof(q, -PIL_HW - 0.03, PIL_HW + 0.03, -PIL_D, PIL_D, y(y0 + PIL_H), PED_H, 0, PIL_D - 0.02, shade(STONE, 0.92));
  block(q, -0.17, 0.17, -PIL_D - 0.04, -PIL_D, y(y0 + PIL_H - 0.62), y(y0 + PIL_H - 0.28), shade(STONE, 0.86));
  block(q, -0.09, 0.09, -PIL_D - 0.055, -PIL_D - 0.04, y(y0 + PIL_H - 0.55), y(y0 + PIL_H - 0.35), INSCR);
  { PlaqueO p; p.x = 0; p.z = -PIL_D; p.y0 = y(y0 + 1.7); p.w = 0.7; p.h = 0.48; p.panel = shade(STONE, 0.95); p.letters = RED; p.lines = {0.8, 0.9, 0.7, 0.6}; plaque(q, p); }
  for (double r : {WREATH_R, WREATH_R * 0.86}) hoop(q, {0, y(y0 + WREATH_Y), -PIL_D - 0.06}, {0, 0, 1}, r, WREATH_W, BRONZE, 18);
  const double bx = HW + 0.15;
  block(q, -bx, bx, -D - BED_D, -D - BASE_OUT, y(0), y(BED_H - 0.02), SOIL);
  block(q, -bx, bx, -D - BED_D - KERB, -D - BED_D, y(0), y(BED_H), shade(STONE, 0.88));
  for (int s : {-1, 1}) block(q, jsMin(s * bx, s * (bx + KERB)), jsMax(s * bx, s * (bx + KERB)), -D - BED_D - KERB, -D - BASE_OUT, y(0), y(BED_H), shade(STONE, 0.88));
}
}  // namespace
inline void monumentAssistancePublique(MeshBuilder& out, const Fit& fit) {
  using namespace monument_assistance_publique_ts;
  const Rgb STONE = hex("#cfc9ba"), INSCR = hex("#8a857a"), RED = hex("#a8322a"), BRONZE = hex("#26231f"), SOIL = hex("#5b4a3a");
  palaces::fitted(out, fit, 2.0, 1.6, [&](MeshBuilder& q) { draw(q, STONE, INSCR, RED, BRONZE, SOIL); });
}

}  // namespace geo
