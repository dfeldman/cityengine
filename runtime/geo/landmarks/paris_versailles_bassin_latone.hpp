// landmarks/paris/versailles/minor/bassin-latone.ts — the Bassin de Latone (rim, four tiers, rock pedestal) and the Bassins des Lezards.
// Complete line-by-line port; `// bassin-latone.ts:N` tags. Names live in geo::bassin_latone_ts. Uses mk_ts (paris_lmt4_kit.hpp) roundBasin/circle and gilt_kit_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_monuments_common.hpp"
#include "paris_lmt4_kit.hpp"
#include "paris_versailles_gilt_kit.hpp"

namespace geo {
namespace bassin_latone_ts {

using monuments::ccw;
using monuments::walls;

// bassin-latone.ts:24-33 tunables
constexpr double POOL_W = 0.7, POOL_H = 0.45;
constexpr double TIER_R[4] = {9.6, 7.0, 4.7, 2.9}, TIER_DEPTH[4] = {1.1, 1.1, 1.05, 1.0}, TIER_RIM[4] = {0.55, 0.5, 0.45, 0.4}, TIER_SINK = 0.25;
constexpr double ROCK_R0 = 2.0, ROCK_R1 = 1.0, ROCK_H = 1.0;
constexpr bool FIGURE_ON = false;
constexpr double FIGURE_H = 2.9, FIGURE_KIDS = 0.9;
constexpr int ANIMALS_PER[4] = {14, 12, 10, 8};
constexpr double ANIMALS_R = 0.22;
constexpr bool ANIMALS_STANDIN = false;
constexpr double LEZ_RIM = 0.4, LEZ_H = 0.2, LEZ_ROCKR = 1.8, LEZ_ROCKH = 1.2, LEZ_SIZE = 1.0, LEZ_FIGURE = 1.6;
constexpr int LEZ_ONMOUND = 4, LEZ_RING = 8;
inline const Rgb LEZ_ROCK = hex("#3f3b35");
inline const Rgb STONE = hex("#d6d0c3"), MARBLE = hex("#cdc4b6"), WATER = hex("#7fa3ad"), ROCKC = hex("#9a9487"), GOLD = hex("#c9a13a"), BRONZE = hex("#5a5240");

// bassin-latone.ts:49
inline double hash(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }
// bassin-latone.ts:50
inline P2 centroid(const Ring& r) {
  double sx = 0, sz = 0;
  for (const P2& p : r) sx += p.x;
  for (const P2& p : r) sz += p.z;
  return {sx / r.size(), sz / r.size()};
}
// bassin-latone.ts:51
inline Ring scaled(const Ring& r, const P2& c, double k) { Ring o; for (const P2& p : r) o.push_back({c.x + (p.x - c.x) * k, c.z + (p.z - c.z) * k}); return o; }
// bassin-latone.ts:52
inline Ring ringOf(const Fit& fit, double r) {
  if (fit.ring && fit.ring->size() > 2) return *fit.ring;
  return mk_ts::circle(r, 32);
}

// bassin-latone.ts:55 a wall seen from inside the plan
inline void innerWalls(MeshBuilder& out, const Ring& plan, double y0, double y1, const Rgb& c) {
  const Ring r = ccw(plan);
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    if (e.L < 0.01) continue;
    out.quad({{{e.b.x, y0, e.b.z}, {e.a.x, y0, e.a.z}, {e.a.x, y1, e.a.z}, {e.b.x, y1, e.b.z}}}, {-e.nx, 0, -e.nz}, UVQ, c, FIXED);
  }
}

// bassin-latone.ts:65 a flat lump on a lip
inline void lump(MeshBuilder& q, double x, double y, double z, double r, const Rgb& c, double seed) {
  const double a = hash(seed, 1) * M_PI * 2;
  prism(q, x, z, y, y + r * 0.55, r, 6, c, FIXED, r * 0.55, true, a);
  prism(q, x + jsSin(a) * r * 0.95, z + jsCos(a) * r * 0.95, y, y + r * 0.4, r * 0.4, 5, c, FIXED, r * 0.2, true);
}

// bassin-latone.ts:71 a moulded round tier
inline double tier(MeshBuilder& q, double cx, double cz, double y0, int i, bool ring) {
  const double r = TIER_R[i];
  mk_ts::RoundBasinO ro; ro.rim = TIER_RIM[i]; ro.depth = TIER_DEPTH[i]; ro.lip = 0.07; ro.stone = MARBLE; ro.water = WATER; ro.sides = 40;
  const double top = mk_ts::roundBasin(q, cx, cz, y0, r, ro);
  prism(q, cx, cz, y0, y0 + 0.12, r + 0.12, 40, shade(MARBLE, 0.92), FIXED, r + 0.12, true);
  if (ring) {
    const int n = ANIMALS_PER[i];
    for (int k = 0; k < n; k++) {
      const double a = ((k + 0.5 * hash(i, k)) / n) * M_PI * 2;
      const double rr = r - TIER_RIM[i] * 0.45;
      lump(q, cx + jsSin(a) * rr, top + 0.07, cz + jsCos(a) * rr, ANIMALS_R * (0.8 + 0.4 * hash(k, i)), GOLD, i * 31 + k);
    }
  }
  return top + 0.07;
}

// bassin-latone.ts:85 Latona's stand-in
inline void standIn(MeshBuilder& q, double cx, double cz, double y) {
  const double h = FIGURE_H;
  column_ts::lathe(q, cx, cz, {{0.01, y}, {0.55, y}, {0.6, y + h * 0.1}, {0.4, y + h * 0.55}, {0.28, y + h * 0.7}, {0.3, y + h * 0.82}, {0.01, y + h * 0.82}}, 12, BRONZE);
  prism(q, cx, cz, y + h * 0.82, y + h, 0.2, 8, BRONZE, FIXED, 0.17, true);
  for (const double s : {-1.0, 1.0}) {
    const double x = cx + s * 0.9, z = cz + 0.35;
    column_ts::lathe(q, x, z, {{0.01, y}, {0.28, y}, {0.22, y + FIGURE_KIDS * 0.5}, {0.01, y + FIGURE_KIDS * 0.62}}, 8, BRONZE);
  }
}

// bassin-latone.ts:96
inline void bassinDeLatone(MeshBuilder& out, const Fit& fit) {
  MeshBuilder& q = out;
  const double y = fit.grade.value_or(0);
  const Ring outer = ringOf(fit, 17);
  const P2 c = centroid(outer);
  const Ring inner = scaled(outer, c, 1 - POOL_W / 17);
  walls(q, outer, y - 0.2, y + POOL_H, STONE);
  const Ring ci = ccw(inner);
  capPolygonWithHoles(q, {ccw(outer), Ring(ci.rbegin(), ci.rend())}, y + POOL_H, shade(STONE, 1.05), FIXED);
  innerWalls(q, inner, y - 0.2, y + POOL_H, shade(STONE, 0.85));
  double yb = y - 0.25;
  for (int i = 0; i < 4; i++) {
    tier(q, c.x, c.z, yb, i, ANIMALS_STANDIN);
    yb = yb + TIER_DEPTH[i] - TIER_SINK;
  }
  const double top = yb + TIER_SINK;
  column_ts::lathe(q, c.x, c.z, {{ROCK_R0, top - 0.2}, {ROCK_R0 * 0.9, top + ROCK_H * 0.25}, {ROCK_R0 * 0.65, top + ROCK_H * 0.55}, {ROCK_R1 * 1.1, top + ROCK_H * 0.85}, {ROCK_R1, top + ROCK_H}, {0.01, top + ROCK_H}}, 9, ROCKC);
  if (FIGURE_ON) standIn(q, c.x, c.z, top + ROCK_H - 0.05);
}

// bassin-latone.ts:121
inline void bassinDesLezards(MeshBuilder& out, const Fit& fit) {
  MeshBuilder& q = out;
  const double y = fit.grade.value_or(0);
  const Ring outer = ringOf(fit, 7.2);
  const P2 c = centroid(outer);
  double rs = 0;
  for (const P2& p : outer) rs += jsHypot({p.x - c.x, p.z - c.z});
  const double rMean = rs / outer.size();
  const Ring inner = scaled(outer, c, 1 - LEZ_RIM / rMean);
  walls(q, outer, y - 0.2, y + LEZ_H, STONE);
  const Ring ci = ccw(inner);
  capPolygonWithHoles(q, {ccw(outer), Ring(ci.rbegin(), ci.rend())}, y + LEZ_H, shade(STONE, 1.05), FIXED);
  innerWalls(q, inner, y - 0.2, y + LEZ_H, shade(STONE, 0.85));
  const double R = LEZ_ROCKR, H = LEZ_ROCKH;
  gilt_kit_ts::rockPile(q, c.x, y, c.z, R, H, LEZ_ROCK, 4);
  const double topY = y + H;
  gilt_kit_ts::upright(q, c.x, topY - 0.15, c.z, LEZ_FIGURE);
  for (int k = 0; k < LEZ_ONMOUND; k++) {
    const double a = ((double)k / LEZ_ONMOUND) * M_PI * 2 + 0.4, rr = R * 0.7;
    const double x = c.x + jsSin(a) * rr, z = c.z + jsCos(a) * rr, yaw = a + M_PI;
    if (k % 2) gilt_kit_ts::frog(q, x, y + H * 0.45, z, yaw, LEZ_SIZE); else gilt_kit_ts::lizard(q, x, y + H * 0.45, z, yaw, LEZ_SIZE);
  }
  const double rc = rMean - LEZ_RIM * 0.5;
  for (int k = 0; k < LEZ_RING; k++) {
    const double a = ((double)k / LEZ_RING) * M_PI * 2 + 0.2, x = c.x + jsSin(a) * rc, z = c.z + jsCos(a) * rc;
    if (k % 2) gilt_kit_ts::frog(q, x, y + LEZ_H, z, a + M_PI, LEZ_SIZE); else gilt_kit_ts::lizard(q, x, y + LEZ_H, z, a + M_PI, LEZ_SIZE * 1.2);
  }
}

}  // namespace bassin_latone_ts

inline void bassinDeLatone(MeshBuilder& out, const Fit& fit) { bassin_latone_ts::bassinDeLatone(out, fit); }
inline void bassinDesLezards(MeshBuilder& out, const Fit& fit) { bassin_latone_ts::bassinDesLezards(out, fit); }

}  // namespace geo
