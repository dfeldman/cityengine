// landmarks/paris/versailles/colonnade.ts — the Bosquet de la Colonnade at Versailles (classicalColumn, boxAlong,
// prism, disc, shade, hex, surfaceTag). `// colonnade.ts:N` tags. File-local constants live in geo::colonnade_ts.
// The basin's jet goes to MeshBuilder.water.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "kit.hpp"
#include "parts.hpp"

namespace geo {

namespace colonnade_ts {
// colonnade.ts:15
constexpr double PI = 3.141592653589793;
// colonnade.ts:17 arches round the ring (the columns are twice this, paired at the piers)
constexpr int arches = 32;
// colonnade.ts:19 radius to the column centres, metres
constexpr double radius = 15.4;
// colonnade.ts:21
constexpr double base = 0.35, shaft = 3.3, col = 0.27, pair = 0.42;
// colonnade.ts:23
constexpr double pier = 0.72, wall = 0.4, frieze = 0.5, cornice = 0.28, jut = 0.45;
// colonnade.ts:25
constexpr double crown = 0.45;
constexpr int slices = 8;
constexpr double urn = 0.95;
// colonnade.ts:27 basins
constexpr double basinIn = 1.5, basinFoot = 0.32, basinRim = 0.95, basinH = 0.45, jet = 3.2;
// colonnade.ts:29
constexpr double stepR = 2.8, stepH = 0.3;
constexpr double plinthR = 1.9, plinthH = 1.7;
// colonnade.ts:31 marbles, cycled round the piers
const char* const marbles[3] = {"#9c4538", "#6c7b8c", "#e6e2d8"};
const char* const stone = "#d8d0bc";
const char* const white = "#ece9e0";
const char* const waterHex = "#6f9bb0";
}  // namespace colonnade_ts

// colonnade.ts:34
inline void versaillesColonnade(MeshBuilder& out, const Fit& fit) {
  using namespace colonnade_ts;
  const double y = std::max(0.0, fit.grade.value_or(0.0));
  const int N = arches;
  const double R = radius;
  const Rgb STONE = hex(stone), WHITE = hex(white), WATER = hex(waterHex);
  Rgb MARBLE[3] = {hex(marbles[0]), hex(marbles[1]), hex(marbles[2])};
  const double tag = surfaceTag("ashlar");
  // colonnade.ts:38
  const double step = (2 * PI) / N;
  const double chord = 2 * R * jsSin(step / 2);
  const double mid = R * jsCos(step / 2);
  // colonnade.ts:39
  const double open = chord / 2 - pier;
  const double ySpr = y + base + shaft;
  // colonnade.ts:40
  const double yWall = ySpr + open + crown;
  const double yEnt = yWall + frieze;
  // colonnade.ts:41 local x along the tangent at angle a
  auto heading = [](double a) { return jsAtan2(jsCos(a), -jsSin(a)); };
  // colonnade.ts:42
  auto at = [](double a, double r, double u) -> std::array<double, 2> {
    return {jsCos(a) * r - jsSin(a) * u, jsSin(a) * r + jsCos(a) * u};
  };

  for (int i = 0; i < N; i++) {
    // colonnade.ts:44-45
    const double a = i * step, h = heading(a);
    // colonnade.ts:46-47 the stylobate under the bay and the wall's slices over the arch
    const auto b = at(a, mid, 0);
    boxAlong(out, b[0], y + base / 2, b[1], chord / 2, base / 2, 0.9, h, shade(STONE, 0.9), tag);
    // colonnade.ts:49
    const int K = slices;
    const double sw = chord / K;
    for (int k = 0; k < K; k++) {
      // colonnade.ts:51-54
      const double u = -chord / 2 + (k + 0.5) * sw;
      const double yb = std::fabs(u) < open ? ySpr + std::sqrt(open * open - u * u) : ySpr;
      const auto s = at(a, mid, u);
      boxAlong(out, s[0], (yb + yWall) / 2, s[1], sw / 2 + 0.01, (yWall - yb) / 2, wall, h, STONE, tag);
    }
    // colonnade.ts:56-60 the keystone, a little proud on the outer face and the inner
    for (double sg : {-1.0, 1.0}) {
      const auto k = at(a, mid + sg * (wall + 0.04), 0);
      boxAlong(out, k[0], ySpr + open - 0.1, k[1], 0.2, 0.3, 0.08, h, shade(STONE, 1.08), tag);
    }
    // colonnade.ts:61-64 entablature: a frieze and a cornice that juts both ways
    const auto e = at(a, mid, 0);
    boxAlong(out, e[0], yWall + frieze / 2, e[1], chord / 2 + 0.02, frieze / 2, wall + 0.05, h, shade(STONE, 0.96), tag);
    boxAlong(out, e[0], yEnt + cornice / 2, e[1], chord / 2 + 0.05, cornice / 2, wall + jut, h, shade(STONE, 1.06), tag);
    // colonnade.ts:65-71 the basin on the inside, white marble; its water and jet go to out.water
    const auto p = at(a, R - basinIn, 0);
    const double yb0 = y;
    prism(out, p[0], p[1], yb0, yb0 + basinH * 0.7, basinFoot, 8, WHITE, tag);
    prism(out, p[0], p[1], yb0 + basinH * 0.7, yb0 + basinH, basinFoot * 1.5, 10, WHITE, tag, basinRim, false);
    disc(out, p[0], yb0 + basinH - 0.04, p[1], basinRim * 0.88, WATER, tag, 10);
    out.water.push_back(water::jetF({p[0], yb0 + basinH - 0.04, p[1]}, {0, jet, 0}, 0.05));  // :71

    // colonnade.ts:73-76 the pier half a step on: a pair of Ionic columns on a plinth, an impost over them
    const double ap = a + step / 2, hp = heading(ap);
    const auto q = at(ap, R, 0);
    boxAlong(out, q[0], ySpr + 0.15, q[1], pier, 0.15, wall + 0.12, hp, shade(STONE, 1.05), tag);
    // colonnade.ts:77-82
    for (double sg : {-1.0, 1.0}) {
      const auto cc = at(ap, R, sg * pair);
      // colonnade.ts:79-80 inner and outer columns alternate marbles round the ring
      const Rgb colour = MARBLE[(i * 2 + (sg > 0 ? 1 : 0)) % 3];
      ColumnOpts co;
      co.order = ColumnOrder::ionic;
      co.tier = ColumnTier::mid;
      co.heading = PI / 2 - ap;
      co.trim = shade(WHITE, 0.98);
      co.tag = tag;
      classicalColumn(out, cc[0], cc[1], y + base, ySpr, col, colour, co);
    }
    // colonnade.ts:83-85 impost cap, then the urn on the cornice
    boxAlong(out, q[0], yEnt + cornice + 0.1, q[1], 0.35, 0.1, 0.35, hp, shade(STONE, 1.06), tag);
    prism(out, q[0], q[1], yEnt + cornice + 0.2, yEnt + cornice + urn * 0.5, 0.22, 8, STONE, tag, 0.3, false);
    prism(out, q[0], q[1], yEnt + cornice + urn * 0.5, yEnt + cornice + urn, 0.3, 8, STONE, tag, 0.16);
  }
  // colonnade.ts:87-89 the plinth for the Rape of Proserpine (its group is a GLB)
  prism(out, 0, 0, y, y + stepH, stepR, 20, shade(STONE, 0.95), tag);
  prism(out, 0, 0, y + stepH, y + plinthH, plinthR, 16, shade(STONE, 1.02), tag, plinthR * 0.92);
}

}  // namespace geo
