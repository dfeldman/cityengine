// landmarks/paris/versailles/minor/bassin-apollon.ts — the Bassin d'Apollon (curb, island pool floor, rock masses) and the Bassin du Miroir (curb).
// Complete line-by-line port; `// bassin-apollon.ts:N` tags. Names live in geo::bassin_apollon_ts. `out.water.push` (the island's still-water pool,
// a side channel) is a documented no-op, as water is elsewhere; the stand-in chariot group is STANDIN=false in the TS but ported.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_monuments_common.hpp"
#include "paris_versailles_gilt_kit.hpp"

namespace geo {
namespace bassin_apollon_ts {

using R2 = std::vector<std::array<double, 2>>;

// bassin-apollon.ts:19-21 rings about each entry's centre
inline const R2 APOLLON_RING = {{-1.52, 42.93}, {-9.68, 46.28}, {-14.27, 34.04}, {-16.88, 33.84}, {-20.73, 32.90}, {-23.68, 31.15}, {-26.74, 28.67}, {-29.02, 26.39}, {-31.67, 23.23}, {-33.58, 20.27}, {-35.45, 16.64}, {-36.91, 12.81}, {-38.04, 8.83}, {-38.77, 5.15}, {-39.14, 0.74}, {-38.98, -3.08}, {-38.26, -6.82}, {-36.59, -10.74}, {-35.19, -12.82}, {-33.61, -14.70}, {-38.57, -26.79}, {-30.81, -29.78}, {-31.90, -32.59}, {-32.65, -35.62}, {-32.84, -38.46}, {-32.51, -41.82}, {-31.75, -45.02}, {-30.23, -47.91}, {-28.23, -50.42}, {-26.01, -52.41}, {-23.39, -53.97}, {-20.60, -55.09}, {-17.51, -55.76}, {-14.85, -55.82}, {-11.77, -55.46}, {-8.55, -54.50}, {-5.90, -53.14}, {-3.51, -51.35}, {-1.45, -49.03}, {0.21, -46.44}, {1.67, -42.87}, {9.44, -46.12}, {14.31, -33.77}, {17.57, -33.41}, {20.88, -32.31}, {23.94, -30.75}, {26.19, -29.06}, {28.45, -26.81}, {30.64, -24.25}, {33.06, -20.87}, {35.26, -17.06}, {36.82, -13.78}, {37.98, -10.17}, {38.70, -7.12}, {39.00, -3.37}, {39.14, 0.67}, {38.79, 4.78}, {38.21, 7.07}, {37.29, 9.58}, {36.21, 11.70}, {34.95, 13.38}, {33.88, 14.64}, {38.99, 26.69}, {30.72, 29.89}, {31.92, 32.42}, {32.62, 34.99}, {32.87, 37.21}, {32.83, 40.22}, {32.34, 42.72}, {31.62, 44.94}, {30.26, 47.57}, {28.77, 49.72}, {26.97, 51.49}, {24.91, 53.13}, {22.51, 54.36}, {20.02, 55.21}, {17.73, 55.65}, {15.09, 55.81}, {12.25, 55.60}, {10.61, 55.16}, {8.18, 54.32}, {5.90, 53.13}, {3.98, 51.67}, {2.64, 50.46}, {1.28, 48.80}, {0.22, 47.02}, {-0.69, 45.16}};
inline const R2 ISLAND_RING = {{-5.82, 4.56}, {-6.76, 3.06}, {-7.32, 1.37}, {-7.46, -0.40}, {-7.17, -2.15}, {-6.48, -3.78}, {-5.41, -5.20}, {-4.03, -6.32}, {-2.42, -7.07}, {-0.68, -7.43}, {1.10, -7.35}, {2.80, -6.85}, {4.34, -5.96}, {5.62, -4.74}, {6.56, -3.24}, {7.13, -1.55}, {7.27, 0.22}, {6.97, 1.97}, {6.28, 3.60}, {5.21, 5.01}, {3.83, 6.14}, {2.22, 6.89}, {0.48, 7.25}, {-1.29, 7.17}, {-3.00, 6.67}, {-4.53, 5.78}};
inline const R2 MIROIR_RING = {{15.42, 26.23}, {19.85, 24.07}, {25.27, 20.53}, {29.55, 16.20}, {33.14, 10.79}, {36.00, 4.35}, {37.13, -2.13}, {37.43, -9.12}, {36.88, -14.28}, {35.36, -19.15}, {31.91, -25.38}, {28.61, -29.91}, {25.32, -33.45}, {20.24, -36.74}, {15.03, -39.44}, {8.77, -41.02}, {1.98, -41.74}, {-4.00, -41.09}, {-11.00, -39.07}, {-1.21, 46.96}, {11.03, 41.71}, {17.69, 31.55}};

// bassin-apollon.ts:24-46 tunables
constexpr double CURB_OUT = 0.7, CURB_H = 0.3, CURB_DEPTH = 0.3;
constexpr double COPE_OVER = 0.06, COPE_H = 0.08;
constexpr double MITER_MAX = 2.2;
constexpr double ISLAND_DROP = -1.97;
constexpr double ISLAND_H = 0.05, DRUM_H = 0;
constexpr bool STANDIN = false;
constexpr double ROCK_R = 5.0, ROCK_H = 0.9;
constexpr double GROUP_FACING = 90;
constexpr double HORSE_L = 3.0, HORSE_SPREAD = 2.2;
inline const Rgb STONE = hex("#c9c3b2"), ROCK = hex("#4a443b");
constexpr double WATER_ABOVE_ISLAND = 0.05;
constexpr double ROCKS_AT[2] = {1.5, 0}, ROCK_LOW[2] = {4.5, 0.55};
constexpr double APOLLO_ROCK_AT[2] = {-3.5, 0}, APOLLO_ROCK[2] = {2.0, 1.0};
constexpr double ISLAND_FLOOR = 0.04;
inline const Rgb FOAM = hex("#3e4a46");
inline const Rgb WET = hex("#1b2f38");

// bassin-apollon.ts:51 APOLLON_STAND_AT
inline std::array<double, 3> APOLLON_STAND_AT() { return {-0.31, ISLAND_H + DRUM_H, 0.08}; }

// bassin-apollon.ts:54 offset a closed ring by d metres (outward for ccw), mitred at corners with a limit
inline Ring offset(const Ring& ring, double d) {
  const size_t n = ring.size();
  Ring r;
  for (size_t i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& a = ring[(i + n - 1) % n]; const P2& b = ring[(i + 1) % n];
    const double e1x = p.x - a.x, e1z = p.z - a.z, l1 = jsOr1(jsHypot({e1x, e1z}));
    const double e2x = b.x - p.x, e2z = b.z - p.z, l2 = jsOr1(jsHypot({e2x, e2z}));
    const double n1x = e1z / l1, n1z = -e1x / l1, n2x = e2z / l2, n2z = -e2x / l2;
    double mx = n1x + n2x, mz = n1z + n2z;
    const double ml = jsHypot({mx, mz});
    if (ml < 1e-6) { r.push_back({p.x + n1x * d, p.z + n1z * d}); continue; }
    mx /= ml; mz /= ml;
    const double k = std::min(MITER_MAX, 1 / jsMax(0.01, mx * n1x + mz * n1z));
    r.push_back({p.x + mx * d * k, p.z + mz * d * k});
  }
  return r;
}

// bassin-apollon.ts:68
inline void wall(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, bool inward) {
  const size_t n = ring.size();
  for (size_t i = 0; i < n; i++) {
    const P2& a = ring[i]; const P2& b = ring[(i + 1) % n];
    const double dx = b.x - a.x, dz = b.z - a.z, l = jsOr1(jsHypot({dx, dz}));
    const double s = inward ? -1 : 1;
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {(dz / l) * s, 0, (-dx / l) * s}, UVQ, c, FIXED);
  }
}

inline Ring toRing(const R2& r) { Ring o; for (const auto& p : r) o.push_back({p[0], p[1]}); return o; }

// bassin-apollon.ts:78 stone curb round a water ring
inline Ring curbed(MeshBuilder& out, double y, const R2& ring) {
  const Ring water = monuments::ccw(toRing(ring));
  const Ring outer = offset(water, CURB_OUT), cope = offset(water, CURB_OUT + COPE_OVER);
  wall(out, outer, y, y + CURB_H, STONE, false);
  wall(out, cope, y + CURB_H - COPE_H, y + CURB_H, shade(STONE, 1.05), false);
  const Ring wrev(water.rbegin(), water.rend());
  capPolygonWithHoles(out, {cope, wrev}, y + CURB_H, shade(STONE, 1.08), FIXED);
  wall(out, water, y - CURB_DEPTH, y + CURB_H, shade(STONE, 0.82), true);
  return water;
}

// bassin-apollon.ts:89 a stand-in for Tuby's group about (cx, y0, cz)
inline void chariotGroup(MeshBuilder& out, double cx, double y0, double cz) {
  using gilt_kit_ts::GILT; using gilt_kit_ts::giltTag; using gilt_kit_ts::ell; using gilt_kit_ts::rockPile;
  const double rot = ((90 - GROUP_FACING) * M_PI) / 180, cs = jsCos(rot), sn = jsSin(rot);
  auto W = [&](double x, double h, double z) -> V3 { return {cx + x * cs - z * sn, y0 + h, cz + x * sn + z * cs}; };
  auto E = [&](const V3& a, const V3& b, double r, double rv = NAN, const Rgb& c = GILT, int n = 6) {
    if (std::isnan(rv)) rv = r;
    ell(out, W(a[0], a[1], a[2]), W(b[0], b[1], b[2]), r, c, rv, giltTag, n);
  };
  const double rx = W(0, 0, 0)[0], rz = W(0, 0, 0)[2];
  rockPile(out, rx, y0, rz, ROCK_R, ROCK_H, ROCK, 4, 14);
  const double t = ROCK_H * 0.9;
  E({-4.6, t + 0.9, 0}, {-2.2, t + 0.8, 0}, 0.95, 0.5, GILT, 8);
  E({-2.4, t + 0.9, 0}, {-2.1, t + 1.9, 0}, 0.9, 0.2, GILT, 8);
  E({-4.8, t + 0.9, 0}, {-4.6, t + 1.7, 0}, 0.7, 0.2, GILT, 8);
  for (const double s : {-1.0, 1.0}) E({-3.6, t + 0.7, s * 1.15}, {-3.6, t + 0.7, s * 1.4}, 0.7, 0.7, GILT, 10);
  E({-2.2, t + 1.1, 0}, {-0.4, t + 1.9, 0}, 0.15, 0.15);
  E({-3.5, t + 1.0, 0}, {-3.5, t + 2.4, 0}, 0.4, 0.35, GILT, 8);
  E({-3.5, t + 2.3, 0}, {-3.4, t + 3.1, 0}, 0.32, 0.25, GILT, 8);
  E({-3.4, t + 3.05, 0}, {-3.4, t + 3.55, 0}, 0.17, 0.17, GILT, 6);
  E({-3.4, t + 3.5, 0}, {-3.4, t + 3.8, 0}, 0.32, 0.03, GILT, 8);
  E({-3.4, t + 2.9, -0.2}, {-3.0, t + 3.9, -0.8}, 0.09);
  E({-3.4, t + 2.8, 0.2}, {-2.6, t + 2.5, 0.6}, 0.09);
  for (int i = 0; i < 4; i++) {
    const double z = (i - 1.5) * HORSE_SPREAD, k = HORSE_L / 2.6, lo = i == 1 || i == 2 ? 0 : 0.25;
    const double x0 = -0.2 + (i % 2) * 0.3;
    E({x0, t + 1.2 * k, z}, {x0 + 1.7 * k, t + (2.5 - lo) * k, z}, 0.68 * k, 0.62 * k, GILT, 8);
    E({x0 + 1.5 * k, t + (2.3 - lo) * k, z}, {x0 + 2.2 * k, t + (3.4 - lo) * k, z}, 0.4 * k, 0.36 * k, GILT, 7);
    E({x0 + 2.0 * k, t + (3.4 - lo) * k, z}, {x0 + 2.9 * k, t + (3.15 - lo) * k, z}, 0.28 * k, 0.24 * k, GILT, 7);
    E({x0 + 1.55 * k, t + (3.35 - lo) * k, z}, {x0 + 2.1 * k, t + (3.55 - lo) * k, z}, 0.12 * k, 0.35 * k);
    for (const double s : {-1.0, 1.0}) {
      E({x0 + 1.5 * k, t + (2.2 - lo) * k, z + s * 0.22}, {x0 + 2.4 * k, t + (2.75 - lo) * k, z + s * 0.28}, 0.2 * k);
      E({x0 + 2.4 * k, t + (2.75 - lo) * k, z + s * 0.28}, {x0 + 2.8 * k, t + (2.3 - lo) * k, z + s * 0.3}, 0.14 * k);
      E({x0 - 0.2 * k, t + 1.3 * k, z + s * 0.2}, {x0 - 0.5 * k, t + 0.5 * k, z + s * 0.24}, 0.28 * k, 0.24 * k);
      E({x0 - 0.5 * k, t + 0.5 * k, z + s * 0.24}, {x0 - 0.4 * k, t + 0.0, z + s * 0.26}, 0.13 * k);
    }
    E({x0 - 0.3 * k, t + 1.35 * k, z}, {x0 - 1.1 * k, t + 0.7 * k, z}, 0.15 * k, 0.2 * k);
  }
  for (const double s : {-1.0, 1.0}) {
    const double z = s * 5.1;
    E({-0.6, t + 0.0, z}, {-1.4, t + 0.5, z + s * 0.5}, 0.45, 0.4, GILT);
    E({-0.6, t + 0.0, z}, {0.3, t + 1.1, z}, 0.5, 0.45, GILT);
    E({0.3, t + 1.0, z}, {0.4, t + 2.1, z}, 0.45, 0.4, GILT, 8);
    E({0.4, t + 2.1, z}, {0.45, t + 2.6, z}, 0.28, 0.28);
    E({0.5, t + 2.0, z + s * 0.2}, {1.2, t + 2.7, z - s * 0.1}, 0.15);
    E({1.0, t + 2.55, z - s * 0.1}, {1.7, t + 3.0, z - s * 0.3}, 0.18, 0.14, GILT, 5);
    E({3.0, t + 0.4, z * 0.55}, {4.3, t + 0.9, z * 0.5}, 0.5, 0.45);
    E({4.2, t + 0.85, z * 0.5}, {4.9, t + 0.7, z * 0.46}, 0.25, 0.2);
    E({3.0, t + 0.4, z * 0.55}, {2.2, t + 0.2, z * 0.6}, 0.22, 0.16);
  }
}

// bassin-apollon.ts:140
inline void apollon(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  curbed(out, y, APOLLON_RING);
  const Ring isl = monuments::ccw(toRing(ISLAND_RING));
  const double wlv = y + ISLAND_DROP + ISLAND_H;
  capPolygonWithHoles(out, {isl}, wlv - ISLAND_FLOOR, WET, FIXED);
  // bassin-apollon.ts:147 out.water.push({ kind: 'pool', ... }) — water side channel, a documented no-op
  const auto st = APOLLON_STAND_AT();
  const double sx = st[0], sz = st[2];
  const double wl = y + ISLAND_DROP + WATER_ABOVE_ISLAND;
  gilt_kit_ts::rockPile(out, sx + ROCKS_AT[0], wl - 0.5, sz, ROCK_LOW[0], ROCK_LOW[1], FOAM, 4, 16);
  gilt_kit_ts::rockPile(out, sx + APOLLO_ROCK_AT[0], wl - 0.5, sz + APOLLO_ROCK_AT[1], APOLLO_ROCK[0], APOLLO_ROCK[1], FOAM, 7, 9);
  if (STANDIN) chariotGroup(out, sx, y + ISLAND_DROP + ISLAND_H + DRUM_H, sz);
}

}  // namespace bassin_apollon_ts

// bassin-apollon.ts:156-157
inline void versaillesBassinApollon(MeshBuilder& out, const Fit& fit) { bassin_apollon_ts::apollon(out, fit); }
inline void versaillesBassinMiroir(MeshBuilder& out, const Fit& fit) { bassin_apollon_ts::curbed(out, fit.grade.value_or(0), bassin_apollon_ts::MIROIR_RING); }

}  // namespace geo
