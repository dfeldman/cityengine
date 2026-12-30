// landmarks/paris/monuments/plaza-statues.ts — statueLiberte, monumentMoncey, monumentPasteur, washingtonIena. `// plaza-statues.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace plaza_statues_ts {
using namespace plaza_common_ts;
inline const Rgb LIB_COPPER = hex("#5f9c86");   // plaza-statues.ts:17
inline const Rgb LIB_DARK = hex("#477a68");
inline const Rgb LIB_STONE = hex("#c9c4b6");
inline const Rgb LIB_GILT = hex("#d9ae38");
inline const Rgb MON_STONE = hex("#b6b1a4");   // plaza-statues.ts:83
inline const Rgb MON_PALE = hex("#c7c2b4");
const double MON_STRETCH = 8.5 / 6.75;   // plaza-statues.ts:89
inline const Rgb PAS_MARBLE = hex("#dcd9d0");   // plaza-statues.ts:133
inline const Rgb PAS_PALE = hex("#ece9e0");
inline const Rgb PAS_STONE = hex("#b9b3a4");
inline const Rgb PAS_GRASS = hex("#3d5f2e");
inline const Rgb WA_STONE = hex("#c9c3b3");   // plaza-statues.ts:197
inline const Rgb WA_BRONZE = hex("#3f4a3f");
const double WA_TOP = G + 5.15;   // plaza-statues.ts:201

// plaza-statues.ts:27
inline void liberty(MeshBuilder& q) {
  block(q, -3.8, 3.8, -3.8, 3.8, 0, G + 0.5, shade(LIB_STONE, 0.9));   // plaza-statues.ts:29
  block(q, -2.9, 2.9, -2.9, 2.9, G + 0.5, G + 1.5, shade(LIB_STONE, 0.96));
  block(q, -2.0, 2.0, -2.0, 2.0, G + 1.5, G + 8.2, LIB_STONE);
  block(q, -2.25, 2.25, -2.25, 2.25, G + 8.2, G + 8.55, LIB_STONE);
  block(q, -2.45, 2.45, -2.45, 2.45, G + 8.55, G + 8.8, shade(LIB_STONE, 1.05));
  const double y0 = G + 8.8;   // plaza-statues.ts:34
  block(q, -1.5, 1.5, -1.5, 1.5, y0, y0 + 0.2, LIB_DARK);   // plaza-statues.ts:35
  const double H = 11.5 * 0.82;   // plaza-statues.ts:36
  const double b = y0 + 0.2;   // plaza-statues.ts:37
  column_ts::lathe(q, 0, 0, {{1.25, b}, {1.2, b + 0.06 * H}, {1.02, b + 0.28 * H}, {0.9, b + 0.5 * H}, {0.98, b + 0.68 * H}, {0.86, b + 0.78 * H}, {0.56, b + 0.82 * H}, {0.26, b + 0.85 * H}}, 14, LIB_COPPER);   // plaza-statues.ts:39
  for (int i = 0; i < 9; i++) {   // plaza-statues.ts:40
    const double a = ((i + 0.5) / 9) * PI * 2;
    const double sx = jsSin(a);
    const double cz = jsCos(a);
    beam(q, {sx * 1.2, b + 0.05, cz * 1.2}, {sx * 0.86, b + 0.42 * H, cz * 0.86}, 0.09, i % 2 ? LIB_DARK : LIB_COPPER);   // plaza-statues.ts:45
  }
  beam(q, {0.62, b + 0.74 * H, -0.62}, {-0.72, b + 0.3 * H, -0.78}, 0.1, LIB_DARK, 0.46);   // plaza-statues.ts:48
  beam(q, {0.75, b + 0.76 * H, 0.2}, {-0.85, b + 0.32 * H, 0.46}, 0.1, LIB_DARK, 0.46);   // plaza-statues.ts:49
  blob(q, -0.86, b + 0.6 * H, -0.1, 0.36, 1.25, 0.42, LIB_COPPER, 7, 4);   // plaza-statues.ts:50
  column_ts::lathe(q, 0, 0, {{0.28, b + 0.82 * H}, {0.22, b + 0.87 * H}}, 8, LIB_COPPER);   // plaza-statues.ts:52
  column_ts::lathe(q, 0, -0.04, {{0.22, b + 0.85 * H}, {0.34, b + 0.88 * H}, {0.37, b + 0.92 * H}, {0.38, b + 0.98 * H}}, 10, LIB_COPPER);   // plaza-statues.ts:53
  column_ts::lathe(q, 0, -0.02, {{0.4, b + 0.965 * H}, {0.45, b + 1.0 * H}, {0.3, b + 1.04 * H}}, 10, LIB_DARK);   // plaza-statues.ts:55
  for (int i = -3; i <= 3; i++) {   // plaza-statues.ts:56
    const double a = (double(i) / 3) * 1.55;
    const double sx = jsSin(a);
    const double cz = -jsCos(a);
    beam(q, {sx * 0.38, b + 1.01 * H, cz * 0.38 - 0.02}, {sx * 0.98, b + 1.01 * H + 0.72, cz * 0.98 - 0.02}, 0.06, LIB_DARK);   // plaza-statues.ts:60
  }
  const V3 sh = {-0.74, b + 0.76 * H, 0};   // plaza-statues.ts:63
  const V3 hand = {-1.06, b + 1.08 * H, -0.08};   // plaza-statues.ts:64
  beam(q, sh, {-0.95, b + 0.94 * H, -0.04}, 0.26, LIB_COPPER, 0.26);   // plaza-statues.ts:65
  beam(q, {-0.95, b + 0.94 * H, -0.04}, hand, 0.2, LIB_COPPER, 0.2);   // plaza-statues.ts:66
  beam(q, {hand[0], hand[1] - 0.45, hand[2]}, {hand[0], hand[1] + 0.7, hand[2]}, 0.11, LIB_DARK);   // plaza-statues.ts:67
  column_ts::lathe(q, hand[0], hand[2], {{0.12, hand[1] + 0.7}, {0.48, hand[1] + 0.82}, {0.48, hand[1] + 0.92}, {0.28, hand[1] + 1.0}}, 10, LIB_DARK);   // plaza-statues.ts:68
  column_ts::lathe(q, hand[0], hand[2], {{0.26, hand[1] + 0.98}, {0.2, hand[1] + 1.22}, {0.03, hand[1] + 1.5}}, 7, LIB_GILT);   // plaza-statues.ts:69
  beam(q, {0.78, b + 0.72 * H, 0}, {1.02, b + 0.5 * H, -0.3}, 0.2, LIB_COPPER);   // plaza-statues.ts:71
  const double ty = b + 0.46 * H;   // plaza-statues.ts:72
  auto tab = [&](double z, double n, const Rgb& c, double x0, double x1, double yy0, double yy1) {   // plaza-statues.ts:73
    q.quad({{{x0, ty + yy0, z}, {x1, ty + yy0, z}, {x1, ty + yy1, z + 0.12}, {x0, ty + yy1, z + 0.12}}}, {0, 0.1, n}, UVQ, c, FIXED);
  };
  tab(-0.72, -1, LIB_DARK, 0.68, 1.52, -0.25, 1.15);   // plaza-statues.ts:75
  tab(-0.68, 1, LIB_DARK, 0.68, 1.52, -0.25, 1.15);   // plaza-statues.ts:76
  for (const double y : {0.15, 0.62}) tab(-0.74, -1, LIB_GILT, 0.78, 1.42, y, y + 0.16);   // plaza-statues.ts:77
}

// plaza-statues.ts:97
inline void moncey(MeshBuilder& q) {
  column_ts::lathe(q, 0, 0, {{3.65, 0}, {3.65, G + 0.3}, {3.2, G + 0.5}, {3.1, G + 1.05}, {2.8, G + 1.25}}, 24, MON_STONE);   // plaza-statues.ts:98
  column_ts::lathe(q, 0, 0, {{2.8, G + 1.25}, {2.62, G + 1.4}, {2.62, G + 2.5}, {2.3, G + 2.7}}, 24, MON_PALE);   // plaza-statues.ts:99
  for (int k = 0; k < 4; k++) {   // plaza-statues.ts:101
    const double a = (double(k) / 4) * PI * 2 + PI / 4;
    const double sx = jsSin(a);
    const double cz = jsCos(a);
    const double tx = cz;
    const double tz = -sx;
    set(q, sx * 2.64, G + 1.85, cz * 2.64, a, 1, [](MeshBuilder& m) {   // plaza-statues.ts:108
      blob(m, 0, 0, 0.05, 0.17, 0.3, 0.1, MON_PALE, 6, 3);
      for (const double w : {-1.0, 1.0}) m.quad({{{0, -0.05, 0.03}, {w * 0.8, 0.28, 0.03}, {w * 0.8, 0.5, 0.03}, {0, 0.2, 0.03}}}, {0, 0, 1}, UVQ, MON_PALE, FIXED);
    });
    const double R = 2.3;   // plaza-statues.ts:112
    auto P = [&](double u, double y, double d) -> V3 { return {sx * (R + d) + tx * u, y, cz * (R + d) + tz * u}; };   // plaza-statues.ts:113
    q.quad({{P(-0.75, G + 2.95, 0.06), P(0.75, G + 2.95, 0.06), P(0.75, G + 5.0, 0.06), P(-0.75, G + 5.0, 0.06)}}, {sx, 0, cz}, UVQ, shade(MON_STONE, 0.92), FIXED);   // plaza-statues.ts:114
  }
  column_ts::lathe(q, 0, 0, {{2.3, G + 2.7}, {2.2, G + 2.8}, {2.2, G + 5.25}, {2.42, G + 5.55}, {2.62, G + 5.75}, {2.62, G + 5.98}, {2.2, G + 6.2}, {1.95, G + 6.75}}, 24, MON_STONE);   // plaza-statues.ts:117
}

// plaza-statues.ts:149
inline void pasteur(MeshBuilder& q) {
  column_ts::lathe(q, 0, 0, {{29, 0}, {29, G + 0.2}, {28.5, G + 0.2}}, 40, PAS_STONE);   // plaza-statues.ts:151
  column_ts::lathe(q, 0, 0, {{28.5, G + 0.14}, {14, G + 0.3}, {9.5, G + 0.6}, {7.8, G + 0.72}, {0.01, G + 0.72}}, 40, PAS_GRASS);   // plaza-statues.ts:152
  column_ts::lathe(q, 0, 0, {{9.6, G + 0.62}, {8.0, G + 0.75}}, 32, hex("#7c4f60"));   // plaza-statues.ts:153
  const double b = G + 0.7;   // plaza-statues.ts:155
  block(q, -7, 7, -7, 7, b, b + 0.4, PAS_STONE);   // plaza-statues.ts:156
  block(q, -6.1, 6.1, -6.1, 6.1, b + 0.4, b + 1.0, shade(PAS_STONE, 1.1));   // plaza-statues.ts:157
  block(q, -4.4, 4.4, -4.4, 4.4, b + 1.0, b + 1.6, PAS_MARBLE);   // plaza-statues.ts:158
  const double py = b + 1.6;   // plaza-statues.ts:160
  block(q, -2.4, 2.4, -2.4, 2.4, py, py + 5.2, PAS_MARBLE);   // plaza-statues.ts:161
  block(q, -2.7, 2.7, -2.7, 2.7, py + 5.2, py + 5.5, PAS_PALE);   // plaza-statues.ts:162
  block(q, -2.95, 2.95, -2.95, 2.95, py + 5.5, py + 5.8, PAS_MARBLE);   // plaza-statues.ts:163
  block(q, -2.05, 2.05, -2.05, 2.05, py + 5.8, py + 6.25, PAS_PALE);   // plaza-statues.ts:164
  const double y = py + 6.25;   // plaza-statues.ts:166
  set(q, 0, y, 0.15, PI, 3.3, [](MeshBuilder& m) { seated(m, PAS_PALE, PAS_MARBLE); });   // plaza-statues.ts:167
  const double g = py;   // plaza-statues.ts:169
  const double ox = -3.0;   // plaza-statues.ts:170
  beam(q, {ox, g + 1.25, -3.95}, {ox, g + 1.45, -1.2}, 0.72, PAS_PALE, 0.72);   // plaza-statues.ts:171
  blob(q, ox, g + 1.75, -4.3, 0.5, 0.62, 0.8, PAS_PALE, 6, 4);   // plaza-statues.ts:172
  beam(q, {ox + 0.35, g + 2.25, -4.4}, {ox + 0.72, g + 2.7, -4.35}, 0.06, PAS_PALE);   // plaza-statues.ts:173
  beam(q, {ox - 0.35, g + 2.25, -4.4}, {ox - 0.72, g + 2.7, -4.35}, 0.06, PAS_PALE);   // plaza-statues.ts:174
  for (const std::array<double, 2>& l : {std::array<double, 2>{0.42, -3.6}, std::array<double, 2>{-0.42, -3.6}, std::array<double, 2>{0.42, -1.5}, std::array<double, 2>{-0.42, -1.5}}) beam(q, {ox + l[0], g + 0.8, l[1]}, {ox + l[0], g, l[1]}, 0.16, PAS_PALE);   // plaza-statues.ts:175
  blob(q, -0.95, g + 0.55, -3.65, 0.8, 0.55, 0.5, PAS_PALE, 6, 3);   // plaza-statues.ts:176
  blob(q, -1.0, g + 1.25, -3.3, 0.5, 0.85, 0.45, PAS_MARBLE, 6, 3);   // plaza-statues.ts:177
  blob(q, -1.0, g + 2.25, -3.25, 0.22, 0.27, 0.22, PAS_MARBLE, 6, 3);   // plaza-statues.ts:178
  blob(q, 1.75, g + 1.2, -3.1, 0.75, 1.3, 0.62, PAS_PALE, 7, 4);   // plaza-statues.ts:180
  blob(q, 1.75, g + 2.8, -3.0, 0.28, 0.33, 0.28, PAS_PALE, 6, 3);   // plaza-statues.ts:181
  blob(q, 2.25, g + 1.7, -3.55, 0.36, 0.48, 0.32, PAS_MARBLE, 6, 3);   // plaza-statues.ts:182
  blob(q, 0.55, g + 2.25, -2.75, 0.55, 2.0, 0.34, PAS_MARBLE, 7, 4);   // plaza-statues.ts:183
  blob(q, 0.55, g + 4.45, -2.7, 0.24, 0.3, 0.24, PAS_MARBLE, 6, 3);   // plaza-statues.ts:184
  set(q, 3.1, g, 0.3, PI / 2, 2.6, [](MeshBuilder& m) { seated(m, PAS_PALE, PAS_MARBLE); });   // plaza-statues.ts:186
  set(q, -3.1, g, 0.3, -PI / 2, 2.6, [](MeshBuilder& m) { seated(m, PAS_PALE, PAS_MARBLE); });   // plaza-statues.ts:187
  set(q, 0, g, 3.1, 0, 2.6, [](MeshBuilder& m) { seated(m, PAS_PALE, PAS_MARBLE); });   // plaza-statues.ts:188
  q.quad({{{1.3, py + 2.8, -2.42}, {-1.3, py + 2.8, -2.42}, {-1.3, py + 4.6, -2.42}, {1.3, py + 4.6, -2.42}}}, {0, 0, -1}, UVQ, shade(PAS_MARBLE, 0.9), FIXED);   // plaza-statues.ts:190
}

// plaza-statues.ts:203
inline void washington(MeshBuilder& q) {
  column_ts::lathe(q, 0, 0, {{12, 0}, {12, G + 0.18}, {4.3, G + 0.2}}, 32, hex("#8c897e"));   // plaza-statues.ts:205
  column_ts::lathe(q, 0, 0, {{4.2, G + 0.18}, {4.2, G + 0.35}, {3.6, G + 0.5}, {2.9, G + 0.55}, {2.9, G + 0.42}, {0.01, G + 0.42}}, 28, WA_STONE);   // plaza-statues.ts:206
  block(q, -1.5, 1.5, -2.8, 2.8, G + 0.42, G + 4.4, WA_STONE);   // plaza-statues.ts:207
  block(q, -1.75, 1.75, -3.05, 3.05, G + 4.4, G + 4.75, shade(WA_STONE, 1.06));   // plaza-statues.ts:208
  block(q, -1.9, 1.9, -3.2, 3.2, G + 4.75, G + 5.0, WA_STONE);   // plaza-statues.ts:209
  block(q, -1.2, 1.2, -2.5, 2.5, G + 5.0, WA_TOP, WA_BRONZE);   // plaza-statues.ts:210
}
}  // namespace plaza_statues_ts

// plaza-statues.ts:25
inline void statueLiberte(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 3.8, 3.8, [](MeshBuilder& q) { plaza_statues_ts::liberty(q); }); }
// plaza-statues.ts:90
inline void monumentMoncey(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, 3.65, 3.65, [](MeshBuilder& q) {
    plaza_statues_ts::moncey(q);
    for (size_t i = 1; i < q.positions.size(); i += 3) if (q.positions[i] > plaza_common_ts::G) q.positions[i] = plaza_common_ts::G + (q.positions[i] - plaza_common_ts::G) * plaza_statues_ts::MON_STRETCH;   // plaza-statues.ts:93
  });
}
// plaza-statues.ts:139
inline void monumentPasteur(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 29, 29, [](MeshBuilder& q) { plaza_statues_ts::pasteur(q); }); }
// plaza-statues.ts:202
inline void washingtonIena(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 12, 12, [](MeshBuilder& q) { plaza_statues_ts::washington(q); }); }

}  // namespace geo
