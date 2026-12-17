// lmT19: sully-court.ts sullyCourt, saint-denys-portico.ts saintDenysPortico, expo/fountainExpo.ts fountainExpo, saint-louis-spire.ts saintLouisSpire. Line-by-line.
#pragma once
#include <algorithm>
#include <cmath>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "column.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt19 {
// sully-court.ts:9
inline void sullyCourt(MeshBuilder& out, const Fit& fit) {
  const Rgb stone = hex("#cdbfa4"), trim = hex("#d9ccb2"), dark = hex("#2e2d2b");
  const double eaves = fit.height + 0.5;
  block(out, -fit.hx, fit.hx, -fit.hz, fit.hz, 0, 0.56, hex("#c9bfae"));
  courtWalls(out, fit, [&](MeshBuilder& q, double len, CourtWall which) {
    CourtFacadeOpts o; o.stone = stone; o.trim = trim; o.dark = dark; o.reliefs = which != CourtWall::near; o.lucarnes = true; o.passage = which == CourtWall::near;
    courtFacade(q, len, eaves, o);
  });
}
// saint-denys-portico.ts:7
inline void saintDenysPortico(MeshBuilder& out, const Fit& fit) {
  const Rgb stone = hex("#e0d8c6");
  const Rgb trim = shade(stone, 1.06), slate = hex("#555b61");
  const double hx = jsMin(fit.hx, 13);
  const double zf = -fit.hz;
  block(out, -hx, hx, zf + 5, fit.hz, 0, 17, stone);
  roof(out, -hx - 0.3, hx + 0.3, zf + 5, fit.hz, 17, 5, hx + 0.3, 0, slate);
  for (int k = 0; k < 4; k++) block(out, -9 + k * 0.3, 9 - k * 0.3, zf - 1 + k * 0.5, zf + 5, 0, 0.3 * (k + 1), shade(stone, 0.95));
  for (double x : {-6.3, -2.1, 2.1, 6.3}) column(out, x, zf + 1, 1.2, 12.5, 0.7, trim);
  block(out, -8, 8, zf, zf + 5, 12.5, 14.3, trim);
  pediment(out, -8.4, 8.4, zf - 0.2, 14.3, 3.8, 5.2, trim);
  archedPane(out, zf + 4.98, 0, 1.2, 3, 6.5, hex("#2c2b29"));
}
// fountainExpo.ts:6
inline void fountainExpo(MeshBuilder& out, const Fit&) {
  const double R = 9, RIM_W = 0.8, RIM_H = 0.7, WATER_Y = 0.5, JET_H = 9, JET_R = 0.22, RING_R = 5, RING_H = 3.2, SPRAY_R = 1.6;
  const int RING_N = 10, SIDES = 20;
  const Rgb stone = hex("#b9b5aa"), water = hex("#5d94a8"), spray = hex("#f2f7f8");
  prism(out, 0, 0, 0, RIM_H, R + RIM_W, SIDES, stone);
  prism(out, 0, 0, RIM_H, RIM_H + 0.01, R, SIDES, water);
  prism(out, 0, 0, WATER_Y, WATER_Y + JET_H, JET_R * 2.2, 6, spray, FIXED, JET_R);
  prism(out, 0, 0, WATER_Y + JET_H - 0.2, WATER_Y + JET_H + 1.2, SPRAY_R * 0.3, 8, spray, FIXED, SPRAY_R);
  for (int i = 0; i < RING_N; i++) {
    const double a = ((double)i / RING_N) * M_PI * 2, x = jsSin(a) * RING_R, z = jsCos(a) * RING_R;
    prism(out, x, z, WATER_Y, WATER_Y + RING_H, 0.3, 5, spray, FIXED, 0.1);
    prism(out, x * 0.8, z * 0.8, WATER_Y + RING_H - 0.6, WATER_Y + RING_H + 0.1, 0.12, 4, spray);
  }
}
// saint-louis-spire.ts:12
inline void saintLouisSpire(MeshBuilder& out, const Fit&) {
  const Rgb iron = hex("#55595c"), stone = hex("#d8cfbc"), gold = hex("#c9a646");
  block(out, -1.6, 1.6, -1.6, 1.6, 0, 3, stone);
  block(out, -1.8, 1.8, -1.8, 1.8, 3, 3.4, shade(stone, 1.05));
  const double H = 17;
  auto w = [&](double y) -> double { return 1.1 * (1 - y / (H + 1.5)); };
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) beam(out, {sx * w(0), 3.4, sz * w(0)}, {sx * w(H), 3.4 + H, sz * w(H)}, 0.08, iron);
  for (double y = 2.4; y < H; y += 2.4) {
    const double r = w(y);
    const double ab[4][4] = {{-r, -r, r, -r}, {r, -r, r, r}, {r, r, -r, r}, {-r, r, -r, -r}};
    for (const auto& s : ab) beam(out, {s[0], 3.4 + y, s[1]}, {s[2], 3.4 + y, s[3]}, 0.04, iron);
    beam(out, {-r, 3.4 + y - 2.4, -r}, {r, 3.4 + y, -r}, 0.03, iron);
    beam(out, {r, 3.4 + y - 2.4, -r}, {-r, 3.4 + y, -r}, 0.03, iron);
  }
  prism(out, 0, 0, 3.4 + H, 3.4 + H + 2, 0.12, 6, iron, FIXED, 0.03);
  prism(out, 0, 0, 3.4 + H + 2, 3.4 + H + 2.4, 0.18, 8, gold);
  const double y = -14, zc = -9;
  beam(out, {0, y + 1.4, -1}, {0, y + 1.4, zc + 0.3}, 0.12, iron);
  beam(out, {0, y - 1.2, -1}, {0, y + 1.1, zc + 0.6}, 0.08, iron);
  prism(out, 0, zc, y - 1.1, y + 1.1, 0.05, 4, iron);
  for (double s : {-1.0, 1.0}) {
    for (int i = 0; i < 20; i += 2) {
      auto at = [&](double k) -> V3 { return {s * 0.16, y + jsSin((k / 20) * M_PI * 2) * 1.05, zc + jsCos((k / 20) * M_PI * 2) * 1.05}; };
      out.quad({{{s * 0.16, y, zc}, at(i), at(i + 1), at(i + 2)}}, {s, 0, 0}, UVQ, hex("#f2eee4"), FIXED);
    }
    box(out, s * 0.18, y + 0.4, zc, 0.01, 0.45, 0.04, iron, FIXED);
    box(out, s * 0.18, y, zc + 0.3, 0.01, 0.04, 0.32, iron, FIXED);
  }
  for (int i = 0; i < 20; i++) {
    const double a0 = ((double)i / 20) * M_PI * 2, a1 = ((double)(i + 1) / 20) * M_PI * 2;
    beam(out, {0, y + jsSin(a0) * 1.12, zc + jsCos(a0) * 1.12}, {0, y + jsSin(a1) * 1.12, zc + jsCos(a1) * 1.12}, 0.1, iron, 0.2);
  }
}
}  // namespace lmt19
}  // namespace geo
