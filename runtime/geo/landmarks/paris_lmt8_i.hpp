// landmarks/paris/monuments/minor/: monument-memorial-algerie, monument-mission-marchand, monument-morts-afrique-du-nord, monument-morts-parisiens-ww1.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "models.hpp"

namespace geo {

// ---- monument-memorial-algerie.ts
namespace monument_memorial_algerie_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 9.15, HZ = 5.35;
constexpr double COL_H = 5.85, COL_W = 0.8, COL_D = 0.42, SPACING = 2.75, SCREEN_L = 31, BAR_H = 6.6, BAR_PITCH = 0.3, BAR_W = 0.08, BAR_D = 0.06, BAR_SINK = 0.3;
constexpr int RED_END = -1;
constexpr double PAVE_HX = 9.15, PAVE_HZ = 4.5, PAVE_H = 0.04;
inline void tblock(MeshBuilder& q, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c, double tag) {
  box(q, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, tag);
}
inline void draw(MeshBuilder& q) {  // :32
  const Rgb STONE = hex("#c9c6bd");
  const Rgb FLAG[3] = {hex("#d8262c"), hex("#eeeeea"), hex("#1f3fb8")};
  const double CONCRETE = surfaceTag("stucco"), METAL = surfaceTag("metal");
  auto y = [](double v) { return G + v; };
  block(q, -PAVE_HX, PAVE_HX, -PAVE_HZ, PAVE_HZ, y(0), y(PAVE_H), hex("#cfcbc0"));
  std::vector<double> cols;
  for (int i = 0; i < 3; i++) {
    const double cx = (i - 1) * SPACING;
    cols.push_back(cx);
    tblock(q, cx - COL_W / 2, cx + COL_W / 2, -COL_D / 2, COL_D / 2, y(0), y(COL_H), STONE, CONCRETE);
    tblock(q, cx - COL_W / 2 - 0.004, cx + COL_W / 2 + 0.004, -COL_D / 2 - 0.004, COL_D / 2 + 0.004, y(COL_H - 0.05), y(COL_H), shade(STONE, 0.9), CONCRETE);
  }
  const int n = int(jsRound(SCREEN_L / BAR_PITCH));
  for (int k = 0; k <= n; k++) {
    const double x = -SCREEN_L / 2 + k * BAR_PITCH;
    bool skip = false;
    for (double c : cols) if (std::fabs(x - c) < COL_W / 2 + BAR_W) { skip = true; break; }
    if (skip) continue;
    const int third = int(jsMin(2.0, std::floor((RED_END < 0 ? double(k) : double(n - k)) / (n + 1) * 3)));
    tblock(q, x - BAR_W / 2, x + BAR_W / 2, -BAR_D / 2, BAR_D / 2, y(-BAR_SINK), y(BAR_H), FLAG[third], METAL);
  }
}
}  // namespace
inline void monumentMemorialAlgerie(MeshBuilder& out, const Fit& fit) { using namespace monument_memorial_algerie_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-mission-marchand.ts
namespace monument_mission_marchand_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 6.235, HZ = 0.97;
constexpr double STEP1_H = 0.3, STEP2_H = 0.3, STEP2_IN = 0.2, WALL_T = 0.9, WALL_H = 2.3, WALL_END_IN = 0.45, PIER_X0 = 3.3, PIER_OUT = 0.08;
constexpr double SHIELD_X = 4.5, SHIELD_Y = 1.15, SHIELD_R = 0.85;
constexpr int SHIELD_ROWS = 14, FIG_N = 12;
constexpr double FIG_X0 = -5.2, FIG_PITCH = 0.66, FIG_H = 1.55, FIG_OUT = 0.13, FIG_Y0 = 0.35, MAP_Y0 = 0.25, MAP_Y1 = 1.95;
inline void figure(MeshBuilder& q, const Rgb& STONE, double x, double y0, double z0, int i) {  // :20
  const bool french = i % 2 == 0;
  const Rgb col = shade(STONE, french ? 0.9 : 0.8);
  const double h = FIG_H * (french ? 1 : 0.96);
  const double z1 = z0 - FIG_OUT;
  block(q, x - 0.17, x - 0.03, z1, z0, y0, y0 + h * 0.5, col);
  block(q, x + 0.0, x + 0.16, z1, z0, y0, y0 + h * 0.5, shade(col, 0.95));
  block(q, x - 0.17, x + 0.17, z1 - 0.02, z0, y0 + h * 0.5, y0 + h * 0.84, french ? col : shade(col, 1.05));
  block(q, x - 0.08, x + 0.1, z1 - 0.03, z0, y0 + h * 0.84, y0 + h * 0.97, shade(col, 1.08));
  if (french && i % 4 == 0) block(q, x - 0.12, x + 0.14, z1 - 0.05, z0, y0 + h * 0.95, y0 + h * 1.02, shade(col, 0.85));
  if (!french && i % 3 == 1) block(q, x - 0.3, x + 0.25, z1 - 0.07, z0, y0 + h * 0.95, y0 + h * 1.12, shade(col, 0.82));
  block(q, x + 0.17, x + 0.2, z1 + 0.02, z0, y0 + 0.1, y0 + h * 1.08, shade(col, 0.75));
}
inline void draw(MeshBuilder& q) {  // :34
  const Rgb STONE = hex("#d3ccba"), BRONZE = hex("#4e6359"), LETTER = hex("#c9d3c6");
  auto y = [](double v) { return G + v; };
  const double fz = -WALL_T / 2;
  block(q, -HX, HX, -HZ, HZ, y(0), y(STEP1_H), shade(STONE, 0.88));
  block(q, -HX + STEP2_IN, HX - STEP2_IN, -HZ + STEP2_IN, HZ - STEP2_IN, y(STEP1_H), y(STEP1_H + STEP2_H), shade(STONE, 0.93));
  const double b = STEP1_H + STEP2_H;
  block(q, -HX + WALL_END_IN, HX - WALL_END_IN, fz, WALL_T / 2, y(b), y(b + WALL_H), STONE);
  block(q, -HX + WALL_END_IN - 0.05, HX - WALL_END_IN + 0.05, fz - 0.08, WALL_T / 2 + 0.08, y(b + WALL_H - 0.18), y(b + WALL_H), shade(STONE, 1.04));
  block(q, -HX + WALL_END_IN, HX - WALL_END_IN, fz - 0.01, fz, y(b + WALL_H - 0.4), y(b + WALL_H - 0.3), shade(STONE, 0.86));
  const double mx0 = FIG_X0 - 0.5, mx1 = PIER_X0 - 0.2;
  block(q, mx0, mx1, fz - 0.03, fz, y(b + MAP_Y0), y(b + MAP_Y1), shade(STONE, 1.05));
  for (int k = 0; k < 9; k++) {
    const double xx = mx0 + 0.4 + k * ((mx1 - mx0 - 0.8) / 8);
    block(q, xx - 0.05, xx + 0.05, fz - 0.045, fz - 0.03, y(b + 1.75 + (k % 3) * 0.04), y(b + 1.85 + (k % 3) * 0.04), shade(STONE, 0.7));
  }
  for (int i = 0; i < FIG_N; i++) figure(q, STONE, FIG_X0 + i * FIG_PITCH, y(b + FIG_Y0), fz - 0.03, i);
  block(q, PIER_X0, HX - WALL_END_IN, fz - PIER_OUT, fz, y(b), y(b + WALL_H - 0.18), shade(STONE, 1.02));
  const double sz1 = fz - PIER_OUT - 0.02, sz0 = fz - PIER_OUT;
  for (int r = 0; r < SHIELD_ROWS; r++) {
    const double v0 = -1 + (2.0 * r) / SHIELD_ROWS, v1 = -1 + (2.0 * (r + 1)) / SHIELD_ROWS;
    const double w = std::sqrt(1 - std::pow(jsMin(std::fabs(v0), std::fabs(v1)), 2)) * SHIELD_R;
    block(q, SHIELD_X - w, SHIELD_X + w, sz1 - 0.04, sz0, y(b + SHIELD_Y + v0 * SHIELD_R), y(b + SHIELD_Y + v1 * SHIELD_R), BRONZE);
  }
  { PlaqueO p; p.x = SHIELD_X; p.z = sz1 - 0.04; p.y0 = y(b + SHIELD_Y - 0.5); p.w = 1.0; p.h = 1.0; p.panel = shade(BRONZE, 1.06); p.letters = LETTER; p.lines = {0.4, 0.7, 0.55, 0.9, 0.9, 0.9, 0.8, 0.9, 0.5}; plaque(q, p); }
  { PlaqueO p; p.x = -2.2; p.z = fz; p.y0 = y(b + WALL_H - 0.38); p.w = 2.8; p.h = 0.2; p.panel = shade(STONE, 0.97); p.letters = shade(STONE, 0.55); p.lines = {0.9}; plaque(q, p); }
  { PlaqueO p; p.x = SHIELD_X; p.z = -HZ; p.y0 = y(0.05); p.w = 4.5; p.h = 0.2; p.panel = shade(STONE, 0.95); p.letters = shade(STONE, 0.55); p.lines = {0.95}; plaque(q, p); }
}
}  // namespace
inline void monumentMissionMarchand(MeshBuilder& out, const Fit& fit) { using namespace monument_mission_marchand_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-morts-afrique-du-nord.ts
namespace monument_morts_afrique_du_nord_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.0, HZ = 2.6;
constexpr double COURT_HW = 3.7, COURT_Z0 = -2.3, COURT_Z1 = 2.3, STEP_H = 0.1, STEP_D = 0.35;
constexpr double WALL_HW = 3.2, WALL_Z = 1.9, WALL_T = 0.32, WALL_H = 0.95, GAP_H = 0.1;
constexpr double BAND_Z_OUT = 0.1, BAND_BASE = 0.14, BAND_PANEL = 0.5, BAND_COPE = 0.14;
constexpr int PANELS = 7, WING_STEPS = 8;
constexpr double WING_X0 = 3.2, WING_X1 = 3.7, WING_Z0 = -1.6;
constexpr double STELE_HW = 0.55, STELE_T = 0.11, STELE_H = 2.3, STELE_Z = 1.1, LEDGER_HW = 0.65, LEDGER_Z0 = 0.35, LEDGER_Z1 = 1.35, LEDGER_H = 0.28;
inline void draw(MeshBuilder& q) {  // :19
  const Rgb STONE = hex("#8e9690"), PAVE = hex("#7f8782"), DARK = hex("#3a3d3b");
  auto y = [](double v) { return G + v; };
  block(q, -COURT_HW, COURT_HW, COURT_Z0 + 2 * STEP_D, COURT_Z1, y(0), y(2 * STEP_H), PAVE);
  block(q, -COURT_HW, COURT_HW, COURT_Z0, COURT_Z0 + STEP_D, y(0), y(STEP_H), shade(PAVE, 0.92));
  block(q, -COURT_HW, COURT_HW, COURT_Z0 + STEP_D, COURT_Z0 + 2 * STEP_D, y(0), y(STEP_H * 1.5), shade(PAVE, 0.96));
  const double f = 2 * STEP_H;
  block(q, -WALL_HW, WALL_HW, WALL_Z - WALL_T / 2, WALL_Z + WALL_T / 2, y(f), y(f + WALL_H), STONE);
  const double bz0 = WALL_Z - WALL_T / 2 - BAND_Z_OUT, bz1 = WALL_Z + WALL_T / 2;
  const double b0 = f + WALL_H;
  block(q, -WALL_HW, WALL_HW, WALL_Z - WALL_T / 2 + 0.05, bz1, y(b0), y(b0 + GAP_H), DARK);
  const double y1 = b0 + GAP_H;
  block(q, -WALL_HW, WALL_HW, bz0, bz1, y(y1), y(y1 + BAND_BASE), shade(STONE, 1.06));
  const double pw = (2 * WALL_HW) / PANELS;
  for (int i = 0; i < PANELS; i++) {
    const double x0 = -WALL_HW + i * pw;
    block(q, x0 + 0.02, x0 + pw - 0.02, bz0 + 0.03, bz1, y(y1 + BAND_BASE), y(y1 + BAND_BASE + BAND_PANEL), i % 2 ? shade(STONE, 0.94) : shade(STONE, 1.0));
    PlaqueO p; p.x = x0 + pw / 2; p.z = bz0 + 0.03; p.y0 = y(y1 + BAND_BASE + 0.05); p.w = pw * 0.62; p.h = BAND_PANEL - 0.1; p.panel = shade(STONE, 0.9); p.letters = shade(STONE, 0.62);
    p.lines = {0.8, 0.7, 0.8, 0.75, 0.8, 0.7, 0.8, 0.6, 0.8, 0.7}; plaque(q, p);
  }
  block(q, -WALL_HW, WALL_HW, bz0, bz1, y(y1 + BAND_BASE + BAND_PANEL), y(y1 + BAND_BASE + BAND_PANEL + BAND_COPE), shade(STONE, 1.08));
  for (int s : {-1, 1}) {
    const double xa = jsMin(s * WING_X0, s * WING_X1), xb = jsMax(s * WING_X0, s * WING_X1);
    const double len = WALL_Z - WING_Z0;
    for (int i = 0; i < WING_STEPS; i++) {
      const double z0 = WING_Z0 + (len * i) / WING_STEPS, z1 = WING_Z0 + (len * (i + 1)) / WING_STEPS;
      block(q, xa, xb, z0, z1, y(f), y(f + (WALL_H * 1.05 * (i + 1)) / WING_STEPS), shade(STONE, 1.02 + 0.02 * (i % 2)));
    }
  }
  block(q, -LEDGER_HW, LEDGER_HW, LEDGER_Z0, LEDGER_Z1, y(f), y(f + LEDGER_H), shade(STONE, 0.85));
  block(q, -STELE_HW, STELE_HW, STELE_Z - STELE_T, STELE_Z + STELE_T, y(f), y(f + STELE_H), shade(STONE, 0.97));
  { PlaqueO p; p.x = 0; p.z = STELE_Z - STELE_T - 0.001; p.y0 = y(f + 1.3); p.w = 0.8; p.h = 0.65; p.panel = shade(STONE, 0.94); p.letters = hex("#b89a4a"); p.lines = {0.5, 0.8, 0.85, 0.8, 0.7, 0.3}; plaque(q, p); }
}
}  // namespace
inline void monumentMortsAfriqueDuNord(MeshBuilder& out, const Fit& fit) { using namespace monument_morts_afrique_du_nord_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-morts-parisiens-ww1.ts
namespace monument_morts_parisiens_ww1_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 140, HZ = 0.6;
constexpr double WALL_H = 1.3, WALL_T = 0.14, PITCH = 2.8, GAP = 0.02, FOOT_H = 0.08, FOOT_OUT = 0.06;
constexpr int NAME_ROWS = 6;
constexpr double ROW0 = 0.16, ROW_STEP = 0.17, ROW_H = 0.045, TITLE_W = 4.2, SKIRT = 0.5;
constexpr double RISE[6][2] = {{0, 0}, {72, 2.27}, {133, 2.84}, {192, 2.97}, {268, 3.87}, {280, 3.9}};
inline double rise(double x) {  // :18
  const double s = jsMax(0.0, jsMin(2 * HX, HX - x));
  for (int i = 1; i < 6; i++) if (s <= RISE[i][0]) return RISE[i - 1][1] + (RISE[i][1] - RISE[i - 1][1]) * (s - RISE[i - 1][0]) / (RISE[i][0] - RISE[i - 1][0]);
  return RISE[5][1];
}
inline double rnd(double i) { const double s = jsSin(i * 12.9898 + 78.233) * 43758.5453; return s - std::floor(s); }
inline void draw(MeshBuilder& q) {  // :24
  const Rgb STEEL = hex("#23344f"), LETTERS = hex("#9aa6b8");
  auto y = [](double v) { return G + v; };
  const double h = WALL_T / 2;
  const int n = int(jsRound((2 * HX) / PITCH));
  const double w = (2 * HX) / n;
  for (int i = 0; i < n; i++) {
    const double x0 = -HX + i * w + GAP / 2, x1 = -HX + (i + 1) * w - GAP / 2;
    const double g = rise((x0 + x1) / 2);
    block(q, x0 - 0.2, x1 + 0.2, -h - FOOT_OUT, h + FOOT_OUT, y(g - SKIRT), y(g + FOOT_H), shade(STEEL, 0.6));
    block(q, x0, x1, -h, h, y(g + FOOT_H), y(g + WALL_H), shade(STEEL, 0.94 + 0.12 * rnd(i * 3.1)));
    block(q, x0 - 0.01, x1 + 0.01, -h - 0.02, h + 0.02, y(g + WALL_H), y(g + WALL_H + 0.03), shade(STEEL, 0.7));
    for (int r = 0; r < NAME_ROWS; r++) {
      const double yy = y(g + FOOT_H + ROW0 + r * ROW_STEP);
      const double cut = x0 + (x1 - x0) * (0.42 + 0.3 * rnd(i * 17 + r));
      const double a = x0 + 0.12, b = x1 - 0.12;
      block(q, a, cut - 0.05, -h - 0.012, -h, yy, yy + ROW_H, LETTERS);
      if (rnd(i * 5 + r * 11) > 0.15) block(q, cut + 0.05, b, -h - 0.012, -h, yy, yy + ROW_H, shade(LETTERS, 0.92));
    }
  }
  for (int r = 0; r < 3; r++) {
    const double yy = y(rise(-HX + 0.4) + FOOT_H + 0.8 + r * 0.14);
    block(q, -HX + 0.4, -HX + 0.4 + TITLE_W * (1 - 0.2 * r), -h - 0.02, -h - 0.008, yy, yy + 0.07, shade(LETTERS, 1.2));
  }
}
}  // namespace
inline void monumentMortsParisiensWw1(MeshBuilder& out, const Fit& fit) { using namespace monument_morts_parisiens_ww1_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
