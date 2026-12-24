// lmT14: paris/venues/buttes-bridges.ts (buttesSuspensionBridge, buttesSuicidesBridge). `// buttes-bridges.ts:N` tags. Names in geo::lmt14.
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
#include "paris_venues_bowl.hpp"
#include "../rocks.hpp"

namespace geo {
namespace lmt14 {
namespace buttes_ts {
using bowl_ts::quadN;
// buttes-bridges.ts:27
inline const Rgb ROCK{0.38, 0.35, 0.30}, RAIL_RED{0.5, 0.16, 0.12}, DECK{0.58, 0.56, 0.52};
inline double groundOr(const Fit& fit, double x, double z, double d) { return fit.groundAt ? fit.groundAt(x, z) : d; }
// buttes-bridges.ts:32 a red mesh railing panel along a line, its posts and steel rail
inline void meshRail(MeshBuilder& out, const V3& a, const V3& b, double h, double side) {
  const double met = surfaceTag("metal");
  quadN(out, {{a, b, {b[0], b[1] + h, b[2]}, {a[0], a[1] + h, a[2]}}}, {0, 0, side}, RAIL_RED, met);
  quadN(out, {{a, {a[0], a[1] + h, a[2]}, {b[0], b[1] + h, b[2]}, b}}, {0, 0, -side}, RAIL_RED, met);
  strut(out, {a[0], a[1] + h + 0.05, a[2]}, {b[0], b[1] + h + 0.05, b[2]}, 0.12, 0.08, {0.82, 0.84, 0.86}, met, false);
}
// buttes-bridges.ts:40 a faux-rock pylon
inline void rockPylon(MeshBuilder& out, double x, double z, double y0, double h, double seed) {
  const double rk = surfaceTag("rock");
  // (port) G9: one worn, bedded pillar with smooth normals instead of five stacked prisms
  rocks::sheet(out, 11, 9, rk, false, [&](double u, double v, V3& p, V3& c) {
    const double a = u * 6.283185307179586, k = v * 5, bed = 0.10 * jsSin(k * 6.1 + seed), side = 0.16 * jsSin(a * 2 + seed + k * 0.5) + 0.10 * jsSin(a * 3 + seed * 2 - k), top = v > 0.88 ? std::sqrt(jsMax(0, 1 - std::pow((v - 0.88) / 0.12, 2))) : 1;
    const double r = (1.5 - 0.5 * v + 0.2 * jsSin(seed + k * 1.7) + bed + side) * top; p = {x + 0.15 * jsSin(seed * 3 + k) + r * jsCos(a), y0 + h * v, z + 0.15 * jsCos(seed * 2 + k) + r * jsSin(a)};
    const double t = 0.92 + 0.12 * v + bed * 0.6; for (int q = 0; q < 3; q++) c[q] = ROCK[q] * t; });
}
}  // namespace buttes_ts

// buttes-bridges.ts:52
inline void buttesSuspensionBridge(MeshBuilder& out, const Fit& fit) {
  using namespace buttes_ts;
  const double met = surfaceTag("metal");
  const double half = 31;
  const double W = 1.6;
  const double yI = groundOr(fit, -half, 0, 0.5) + 0.2;
  const double yS = groundOr(fit, half, 0, 0.5) + 0.2;
  auto deckY = [&](double x) -> double { const double q = x / half; return yI + ((x + half) / (2 * half)) * (yS - yI) - 0.6 * (1 - (q * q)); };
  const int n = 16;  // buttes-bridges.ts:60
  for (int i = 0; i < n; i++) {
    const double x0 = -half + (2 * half * i) / n, x1 = -half + (2 * half * (i + 1)) / n;
    const double y0 = deckY(x0), y1 = deckY(x1);
    quadN(out, {{{x0, y0, -W}, {x1, y1, -W}, {x1, y1, W}, {x0, y0, W}}}, {0, 1, 0}, DECK, surfaceTag("planks"));
    quadN(out, {{{x0, y0 - 0.45, -W}, {x1, y1 - 0.45, -W}, {x1, y1 - 0.45, W}, {x0, y0 - 0.45, W}}}, {0, -1, 0}, {0.3, 0.3, 0.3}, met);
    for (double s : {-1.0, 1.0}) {
      quadN(out, {{{x0, y0, s * W}, {x1, y1, s * W}, {x1, y1 - 0.45, s * W}, {x0, y0 - 0.45, s * W}}}, {0, 0, s}, {0.32, 0.3, 0.28}, met);
      meshRail(out, {x0, y0, s * (W - 0.05)}, {x1, y1, s * (W - 0.05)}, 1.1, s);
    }
  }
  const double ph = 6.2;  // buttes-bridges.ts:73
  for (double s : {-1.0, 1.0}) {
    std::vector<V3> heads;
    for (double e : {-1.0, 1.0}) {
      const double x = e * (half + 1.2);
      const double gy = groundOr(fit, e * (half + 1.2), s * (W + 1.4), 0.5);
      rockPylon(out, x, s * (W + 1.4), gy - 0.5, ph + 0.5 + (e < 0 ? yI : yS) - gy, s * 2 + e);
      heads.push_back({x, (e < 0 ? yI : yS) + ph - 0.3, s * (W + 0.3)});
    }
    const int m = 20;
    V3 prev = heads[0];
    for (int i = 1; i <= m; i++) {
      const double f = (double)i / m;
      const double x = heads[0][0] + (heads[1][0] - heads[0][0]) * f;
      const double ylin = heads[0][1] + (heads[1][1] - heads[0][1]) * f;
      const V3 p{x, ylin - 5.0 * 4 * f * (1 - f), s * (W + 0.15)};
      strut(out, prev, p, 0.07, 0.3, {0.42, 0.44, 0.46}, met, false);
      if (i < m && std::fabs(x) < half) strut(out, p, {x, deckY(x) + 1.1, s * (W + 0.05)}, 0.04, 0.04, {0.42, 0.44, 0.46}, met, false);
      prev = p;
    }
    for (double e : {-1.0, 1.0}) {  // buttes-bridges.ts:94
      const V3 h = heads[e < 0 ? 0 : 1];
      const double gy = groundOr(fit, e * (half + 6), s * (W + 0.5), 0.5);
      strut(out, h, {e * (half + 6), gy, s * (W + 0.5)}, 0.07, 0.25, {0.42, 0.44, 0.46}, met, false);
    }
  }
}

// buttes-bridges.ts:101
inline void buttesSuicidesBridge(MeshBuilder& out, const Fit& fit) {
  using namespace buttes_ts;
  const double brick = surfaceTag("brick");
  const double ash = surfaceTag("ashlar");
  const double half = 11;
  const double W = 2.2;
  const double yS = groundOr(fit, -half, 0, 0.5) + 0.15;
  const double yN = groundOr(fit, half, 0, 0.5) + 0.15;
  auto deck = [&](double x) -> double { return yS + ((x + half) / (2 * half)) * (yN - yS); };
  const Rgb BRICK{0.72, 0.6, 0.45}, VOUS{0.8, 0.76, 0.68};
  const double span = 6.5, rise = 8;
  const double spring = jsMin(yS, yN) - 1.2 - rise;
  const int seg = 14;
  for (int k = 0; k < seg; k++) {  // buttes-bridges.ts:116
    const double a0 = M_PI - ((double)k / seg) * M_PI, a1 = M_PI - ((double)(k + 1) / seg) * M_PI;
    const double p0[2] = {jsCos(a0) * span, spring + jsSin(a0) * rise}, p1[2] = {jsCos(a1) * span, spring + jsSin(a1) * rise};
    quadN(out, {{{p0[0], p0[1], -W}, {p1[0], p1[1], -W}, {p1[0], p1[1], W}, {p0[0], p0[1], W}}}, {-(p0[0] + p1[0]) / 2, -1, 0}, BRICK, brick);
    for (double s : {-1.0, 1.0}) {
      quadN(out, {{{p0[0], p0[1], s * W}, {p1[0], p1[1], s * W}, {p1[0], deck(p1[0]) - 0.6, s * W}, {p0[0], deck(p0[0]) - 0.6, s * W}}}, {0, 0, s}, BRICK, brick);
      const double q0[2] = {jsCos(a0) * (span + 0.7), spring + jsSin(a0) * (rise + 0.7)}, q1[2] = {jsCos(a1) * (span + 0.7), spring + jsSin(a1) * (rise + 0.7)};
      quadN(out, {{{p0[0], p0[1], s * (W + 0.06)}, {p1[0], p1[1], s * (W + 0.06)}, {q1[0], q1[1], s * (W + 0.06)}, {q0[0], q0[1], s * (W + 0.06)}}}, {0, 0, s}, VOUS, ash);
    }
  }
  for (double e : {-1.0, 1.0}) {  // buttes-bridges.ts:129
    const double foot = jsMin(spring - 3, groundOr(fit, e * span, 0, spring - 3) - 0.5);
    const double top = jsMin(deck(e * span), deck(e * half)) - 0.6;
    box(out, e * (span + (half - span) / 2 + 0.3), (foot + top) / 2, 0, (half - span) / 2 + 0.3, (top - foot) / 2, W, BRICK, brick);
  }
  const double x0 = -half - 0.6, x1 = half + 0.6, w = W + 0.25;  // buttes-bridges.ts:135
  quadN(out, {{{x0, deck(x0), -w}, {x1, deck(x1), -w}, {x1, deck(x1), w}, {x0, deck(x0), w}}}, {0, 1, 0}, VOUS, ash);
  quadN(out, {{{x0, deck(x0) - 0.6, w}, {x1, deck(x1) - 0.6, w}, {x1, deck(x1) - 0.6, -w}, {x0, deck(x0) - 0.6, -w}}}, {0, -1, 0}, VOUS, ash);
  for (double s : {-1.0, 1.0}) {
    quadN(out, {{{x0, deck(x0), s * w}, {x1, deck(x1), s * w}, {x1, deck(x1) - 0.6, s * w}, {x0, deck(x0) - 0.6, s * w}}}, {0, 0, s}, VOUS, ash);
    for (double x : {-half, -half / 2, 0.0, half / 2, half}) box(out, x, deck(x) + 0.55, s * (W + 0.05), 0.25, 0.55, 0.25, VOUS, ash);
    meshRail(out, {-half, deck(-half) + 0.2, s * (W + 0.05)}, {half, deck(half) + 0.2, s * (W + 0.05)}, 0.85, s);
    for (double x = -half; x < half - 0.1; x += 1.1) {
      strut(out, {x, deck(x) + 0.25, s * (W + 0.08)}, {x + 1.1, deck(x + 1.1) + 1.0, s * (W + 0.08)}, 0.05, 0.05, RAIL_RED, surfaceTag("metal"), false);
      strut(out, {x + 1.1, deck(x + 1.1) + 0.25, s * (W + 0.08)}, {x, deck(x) + 1.0, s * (W + 0.08)}, 0.05, 0.05, RAIL_RED, surfaceTag("metal"), false);
    }
  }
}

inline bool buttesHas(const std::string& k) { return k == "buttesSuspensionBridge" || k == "buttesSuicidesBridge"; }
inline bool buttesBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "buttesSuspensionBridge") buttesSuspensionBridge(out, fit);
  else if (k == "buttesSuicidesBridge") buttesSuicidesBridge(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
