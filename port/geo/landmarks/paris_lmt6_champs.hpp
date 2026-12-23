// lmT6: paris/audit/champs-fountains.ts (rondPointFountain, carreMarignyTimbres). `// champs-fountains.ts:N` tags. Names in geo::lmt6.
// roundBasin, spout and G are lmT4's mk_ts (monument-kit.ts / plaza-common.ts ports).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_lmt4_kit.hpp"

namespace geo {
namespace lmt6 {
namespace champs_ts {
// champs-fountains.ts:34
inline void drawFountain(MeshBuilder& q) {
  const double G = mk_ts::G;
  const double BASIN_R = 4.6, RIM_W = 0.4, WALL_H = 0.45, LIP_H = 0.06;  // champs-fountains.ts:15
  const double JET_CENTRE_H = 4.2, JET_CENTRE_R = 0.16;
  const double JET_RING_N = 6, JET_RING_R = 1.5, JET_RING_H = 2.0, JET_RING_SPREAD = 0.6;
  const double JET_OUTER_N = 12, JET_OUTER_R = 3.0, JET_OUTER_H = 0.9;
  const double SPLASH_R = 0.5;
  const Rgb STONE = hex("#c9c3b2"), WATER = hex("#7d9aa0"), JET = hex("#e3eef0");
  auto y = [&](double v) -> double { return G + v; };
  mk_ts::RoundBasinO rb; rb.rim = RIM_W; rb.depth = WALL_H; rb.lip = LIP_H; rb.stone = STONE; rb.water = WATER; rb.sides = 40;
  mk_ts::roundBasin(q, 0, 0, y(0), BASIN_R, rb);  // champs-fountains.ts:36
  const double wy = y(WALL_H - 0.12);
  prism(q, 0, 0, wy, y(JET_CENTRE_H), JET_CENTRE_R * 1.4, 8, JET, 0, JET_CENTRE_R * 0.5, true);  // champs-fountains.ts:39
  prism(q, 0, 0, wy, wy + 0.04, SPLASH_R, 12, shade(JET, 0.95), 0, SPLASH_R, true);
  for (int i = 0; i < (int)JET_RING_N; i++) {  // champs-fountains.ts:41
    const double a = (i / JET_RING_N) * M_PI * 2;
    const double sx = jsSin(a), sz = jsCos(a);
    mk_ts::spout(q, {sx * JET_RING_R, wy, sz * JET_RING_R}, {sx * (JET_RING_R + JET_RING_SPREAD), wy, sz * (JET_RING_R + JET_RING_SPREAD)}, JET_RING_H, 0.07, JET);
  }
  for (int i = 0; i < (int)JET_OUTER_N; i++) {  // champs-fountains.ts:46
    const double a = ((i + 0.5) / JET_OUTER_N) * M_PI * 2;
    const double sx = jsSin(a), sz = jsCos(a);
    mk_ts::spout(q, {sx * JET_OUTER_R, wy, sz * JET_OUTER_R}, {sx * (JET_OUTER_R + 0.7), wy, sz * (JET_OUTER_R + 0.7)}, JET_OUTER_H, 0.05, JET);
  }
}
// champs-fountains.ts:70
inline void drawMarket(MeshBuilder& q) {
  const double G = mk_ts::G;
  const double MARKET_HX = 17, MARKET_HZ = 7;  // champs-fountains.ts:56
  const int ROWS = 2, TABLES_PER_ROW = 9;
  const double ROW_GAP = 8, TABLE_PITCH = 3.4, TABLE_L = 2.0, TABLE_W = 0.8, TABLE_H = 0.78;
  const double PARASOL_R = 1.35, PARASOL_Y = 2.3;
  const std::array<Rgb, 5> PARASOLS = {hex("#e9e2cf"), hex("#2f5d7a"), hex("#9b3a2e"), hex("#e9e2cf"), hex("#3f6b4a")};
  const Rgb GRAVEL = hex("#b9ad92"), WOOD = hex("#8a6a45"), CLOTH = hex("#d8d4c8");
  const double y0 = G;
  block(q, -MARKET_HX, MARKET_HX, -MARKET_HZ, MARKET_HZ, y0, y0 + 0.02, GRAVEL);  // champs-fountains.ts:72
  int k = 0;
  for (int r = 0; r < ROWS; r++) {
    const double z = (r - (ROWS - 1.0) / 2) * ROW_GAP;
    for (int i = 0; i < TABLES_PER_ROW; i++) {
      const double x = (i - (TABLES_PER_ROW - 1.0) / 2) * TABLE_PITCH;
      block(q, x - TABLE_L / 2, x + TABLE_L / 2, z - TABLE_W / 2, z + TABLE_W / 2, y0 + TABLE_H - 0.04, y0 + TABLE_H, CLOTH);
      for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) {
        block(q, x + sx * (TABLE_L / 2 - 0.1) - 0.03, x + sx * (TABLE_L / 2 - 0.1) + 0.03, z + sz * (TABLE_W / 2 - 0.1) - 0.03, z + sz * (TABLE_W / 2 - 0.1) + 0.03, y0 + 0.02, y0 + TABLE_H - 0.04, WOOD);
      }
      if (i % 2 == 0) {  // champs-fountains.ts:85
        const Rgb c = PARASOLS[(k++) % PARASOLS.size()];
        prism(q, x, z + 0.5, y0 + 0.02, y0 + PARASOL_Y, 0.025, 6, WOOD, 0, 0.025, true);
        prism(q, x, z + 0.5, y0 + PARASOL_Y - 0.1, y0 + PARASOL_Y + 0.25, PARASOL_R, 10, c, 0, 0.06, true);
      }
    }
  }
}
}  // namespace champs_ts

// champs-fountains.ts:67
// PORT-ONLY. The basins of 2019 carry tall bronze masts whose lit arms turn slowly. That design is in copyright: this one is ours, in the same spirit (a turned mast, two crowns of straight bronze spokes with a rod of clear glass
// hanging from each, the crowns turning against each other, water falling from the mast's cup and rising in a low ring).
TUNE(double, MAST_H, 5.2); TUNE(double, MAST_RPM, 1.1);
inline void mastFountain(MeshBuilder& out) {
  const double y0 = mk_ts::G; const Rgb STONE = hex("#c9c3b2"), WATER = hex("#7d9aa0"); const turned::V BRONZE{0.36, 0.25, 0.13}, DARK{0.24, 0.17, 0.1}, GLASS{0.86, 0.93, 0.95}; const double MT = surfaceTag("metal"), GL = surfaceTag("glass");
  mk_ts::RoundBasinO rb; rb.rim = 0.42; rb.depth = 0.5; rb.stone = STONE; rb.water = WATER; rb.sides = 64; mk_ts::roundBasin(out, 0, 0, y0, 4.6, rb);
  const double w = y0 + 0.43, top = y0 + MAST_H, cup = y0 + MAST_H * 0.62;
  turned::lathe(out, 0, 0, {{0.95, w - 0.3}, {0.95, w + 0.06}, {0.8, w + 0.12}, {0.5, w + 0.17}, {0.3, w + 0.3}, {0.19, w + 0.55}, {0.13, w + 1.0}, {0.1, cup - 0.18}, {0.16, cup - 0.12}, {0.42, cup}, {0.46, cup + 0.05}, {0.4, cup + 0.05}, {0.1, cup - 0.02}, {0.085, cup + 0.3}, {0.06, top - 0.25}, {0.1, top - 0.2}, {0.1, top - 0.12}, {0.03, top - 0.05}, {0.015, top + 0.25}, {0, top + 0.26}}, 24, BRONZE, MT);
  for (int c = 0; c < 2; c++) {
    Rotor rot; MeshBuilder& q = *rot.mb; const double y = c ? cup + 0.55 : top - 0.32, R = c ? 1.75 : 1.15, L = c ? 1.0 : 1.35; const int n = c ? 7 : 5;
    turned::lathe(q, 0, 0, {{0.07, -0.07}, {0.13, -0.05}, {0.15, 0}, {0.13, 0.05}, {0.07, 0.07}}, 20, DARK, MT);
    for (int i = 0; i < n; i++) { const double a = i * 2 * M_PI / n, s = std::sin(a), t = std::cos(a); turned::rod(q, {{s * 0.1, 0, t * 0.1}, {s * R * 0.55, 0.1, t * R * 0.55}, {s * R, 0.02, t * R}}, 0.03, 0.016, 8, BRONZE, MT);
      turned::lathe(q, s * R, t * R, {{0.012, -L - 0.1}, {0.034, -L - 0.07}, {0.034, -L}}, 10, BRONZE, MT); turned::lathe(q, s * R, t * R, {{0.026, -L}, {0.026, -0.06}}, 10, GLASS, GL); turned::lathe(q, s * R, t * R, {{0.034, -0.06}, {0.034, 0.03}, {0.01, 0.07}}, 10, BRONZE, MT); }
    rot.x = 0; rot.y = y; rot.z = 0; rot.nx = 0; rot.ny = 1; rot.nz = 0; rot.rpm = c ? -MAST_RPM : MAST_RPM; out.rotors.push_back(rot);
  }
  for (int i = 0; i < 12; i++) { const double a = i * M_PI / 6; fkit::spray(out, {std::sin(a) * 0.45, cup + 0.05, std::cos(a) * 0.45}, {std::sin(a) * 1.7, w, std::cos(a) * 1.7}, 0.12, 0.022); }
  for (int i = 0; i < 18; i++) { const double a = (i + 0.5) * M_PI / 9; fkit::spray(out, {std::sin(a) * 3.5, w, std::cos(a) * 3.5}, {std::sin(a) * 2.3, w, std::cos(a) * 2.3}, 0.95, 0.02); }
  for (double r : {2.0, 1.2}) out.water.push_back(water::splashF({0, w + 0.012, 0}, r));
}
inline void rondPointFountain(MeshBuilder& out, const Fit& fit) { if (fkit::on()) return mastFountain(out); palaces::fitted(out, fit, 4.7, 4.7, champs_ts::drawFountain); }
// champs-fountains.ts:92
inline void carreMarignyTimbres(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 17, 7, champs_ts::drawMarket); }

inline bool champsHas(const std::string& k) { return k == "rondPointFountain" || k == "carreMarignyTimbres"; }
inline bool champsBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "rondPointFountain") rondPointFountain(out, fit); else if (k == "carreMarignyTimbres") carreMarignyTimbres(out, fit);
  else return false;
  return true;
}
}  // namespace lmt6
}  // namespace geo
