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
inline void rondPointFountain(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 4.7, 4.7, champs_ts::drawFountain); }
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
