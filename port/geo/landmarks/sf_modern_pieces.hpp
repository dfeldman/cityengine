// landmarks/sf/minor/sf-modern-pieces.ts — diSuveroPaxJerusalemme, stahlyFourSeasons, goldsworthyDrawnStone, goldsworthyWoodLine,
// hepworthPiercedMonolith, pepperIronColumns, zhanWangArtificialRock. Line-by-line; `// sf-modern-pieces.ts:N` tags.
// stahlyFourSeasons' pool and jets go to MeshBuilder.water. File-local names in geo::sf_modern_pieces_ts.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "../models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_modern_pieces_ts {

inline std::function<double(double, double)> ground(const Fit& fit) {  // :20
  return [&fit](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.5; };
}

// sf-modern-pieces.ts:23 ibeam
inline void ibeam(MeshBuilder& out, const V3& a, const V3& b, double d, double w, const Rgb& c) {
  const double m = surfaceTag("metal");
  const double dx = b[0] - a[0], dz = b[2] - a[2], L = jsOr1(jsHypot({dx, dz}));
  const double nx = L > 1e-3 ? -dz / L : 1, nz = L > 1e-3 ? dx / L : 0;
  for (int s : {-1, 1}) strut(out, {a[0] + nx * s * d / 2, a[1], a[2] + nz * s * d / 2}, {b[0] + nx * s * d / 2, b[1], b[2] + nz * s * d / 2}, w, 0.04, c, m);
  strut(out, a, b, 0.03, w * 0.9, c, m);
}

// sf-modern-pieces.ts:37 PAX / :43 diSuveroPaxJerusalemme
inline void diSuveroPaxJerusalemme(MeshBuilder& out, const Fit& fit) {
  const Rgb colour{0.72, 0.14, 0.1};
  const double d = 0.45, w = 0.3, hang = 3.2;
  const double feet[3][2] = {{-4.2, -2.4}, {3.6, -3.0}, {0.4, 4.4}};
  const V3 apex{0.6, 10.5, -0.4};
  const V3 cross0{-5.5, 8.2, 1.8}, cross1{6.4, 12.4, -2.6};
  const auto g = ground(fit);
  for (const auto& f : feet) {
    const double x = f[0], z = f[1];
    const double y = g(x, z);
    ibeam(out, {x, y - 0.3, z}, apex, d, w, colour);
    box(out, x, y + 0.05, z, 0.5, 0.1, 0.5, {0.3, 0.3, 0.3}, surfaceTag("metal"));
  }
  ibeam(out, cross0, cross1, d, w, colour);
  const V3 e = cross1;
  strut(out, e, {e[0], e[1] - hang * 0.4, e[2]}, 0.05, 0.05, {0.2, 0.2, 0.2}, surfaceTag("metal"));
  ibeam(out, {e[0] - 1.2, e[1] - hang * 0.4, e[2] + 0.5}, {e[0] + 0.8, e[1] - hang, e[2] - 0.3}, d * 0.8, w, colour);
}

// sf-modern-pieces.ts:53 STAHLY / :57 stahlyFourSeasons
inline void stahlyFourSeasons(MeshBuilder& out, const Fit& fit) {
  const double pool = 6.5, rim = 0.45, rimT = 0.45, colH = 5.5, colR = 0.55;
  const double cols[4][2] = {{-2.0, -1.6}, {1.8, -2.2}, {2.2, 1.7}, {-1.6, 2.1}};
  const int blocks = 14;
  const double blockH0 = 0.3, blockH1 = 0.9;
  const Rgb bronze{0.24, 0.2, 0.14};
  const auto g = ground(fit);
  const double y0 = g(0, 0), gr = surfaceTag("granite");
  const Rgb GR{0.6, 0.58, 0.55};
  const double rimBoxes[4][4] = {{0, pool, pool + rimT, rimT / 2}, {0, -pool, pool + rimT, rimT / 2}, {pool, 0, rimT / 2, pool}, {-pool, 0, rimT / 2, pool}};
  for (const auto& r : rimBoxes) box(out, r[0], y0 + rim / 2 - 0.25, r[1], r[2], rim / 2 + 0.25, r[3], GR, gr);  // :61
  box(out, 0, y0 - 0.3, 0, pool, 0.2, pool, {0.3, 0.32, 0.32}, gr);
  out.water.push_back(water::poolF({{-pool, -pool}, {pool, -pool}, {pool, pool}, {-pool, pool}}, y0 + rim * 0.6, {0.24, 0.34, 0.36}));  // :65
  for (int k = 0; k < blocks; k++) {  // :69
    const double u = std::fmod(k * 0.618, 1) * 2 - 1, v = std::fmod(k * 0.414 + 0.3, 1) * 2 - 1;
    const double h = blockH0 + std::fmod(k * 0.29, 1) * (blockH1 - blockH0);
    box(out, u * (pool - 1), y0 + h / 2, v * (pool - 1), 0.4 + (k % 3) * 0.3, h / 2 + 0.3, 0.4 + ((k + 1) % 3) * 0.25, GR, gr);
  }
  for (int i = 0; i < 4; i++) {  // :75
    const double x = cols[i][0], z = cols[i][1];
    LatheProfile prof;
    const int n = 7;
    for (int k = 0; k <= n * 2; k++) {
      const double t = (double)k / (n * 2), lobe = k % 2 == 0 ? 0.65 : 1 + 0.25 * jsSin(i + k);
      prof.push_back({jsMax(0.05, colR * lobe * (1 - 0.3 * t)), y0 + t * colH});
    }
    prof.push_back({0.02, y0 + colH + 0.15});
    LatheOpts o; o.phase = i;
    lathe(out, x, z, prof, 10, bronze, surfaceTag("metal"), o);
    auto sgn = [](double v) { return v > 0 ? 1.0 : v < 0 ? -1.0 : v; };  // Math.sign
    out.water.push_back(water::jetF({x, y0 + colH * 0.8, z}, {0.6 * sgn(-x), 0.4, 0.6 * sgn(-z)}, 0.1, 0.3));  // :81
  }
}

// sf-modern-pieces.ts:88 DRAWN / :89 goldsworthyDrawnStone
inline void goldsworthyDrawnStone(MeshBuilder& out, const Fit& fit) {
  const double len = 32, width = 2.4, crack = 0.05, wiggle = 0.35, stoneR = 0.75;
  const double stones[4] = {-11, -3, 6, 13};
  const auto g = ground(fit);
  const Rgb sand{0.72, 0.64, 0.5};
  const double tag = surfaceTag("granite");
  const int N = 32;
  const double seg = len / N;
  double z0 = 0;
  for (int i = 0; i < N; i++) {
    const double x = -len / 2 + (i + 0.5) * seg, y = g(x, 0);
    box(out, x, y - 0.15, 0, seg / 2 + 0.01, 0.2, width / 2, sand, tag);
    const double z1 = wiggle * jsSin(i * 1.7) * jsCos(i * 0.6);
    const double a = jsAtan2(z1 - z0, seg);
    boxAlong(out, x, y + 0.055, (z0 + z1) / 2, seg / 2 / jsCos(a) + 0.02, 0.005, crack, a, {0.12, 0.1, 0.09}, tag);
    z0 = z1;
  }
  for (double x : stones) {  // :102
    const double y = g(x, 0);
    for (int s : {-1, 1}) {
      LatheOpts o; o.phase = x;
      lathe(out, x, s * 0.12 + s * stoneR * 0.5, {{stoneR * 0.55, y - 0.2}, {stoneR * 0.6, y + 0.25}, {stoneR * 0.4, y + 0.5}, {0.05, y + 0.55}}, 7, {0.66, 0.6, 0.48}, surfaceTag("rock"), o);
    }
  }
}

// sf-modern-pieces.ts:111 WOODLINE / :112 goldsworthyWoodLine
inline void goldsworthyWoodLine(MeshBuilder& out, const Fit& fit) {
  const double len = 120, amp = 2.2, wave = 18, logR = 0.28, logL = 3.5;
  const Rgb colour{0.45, 0.4, 0.34};
  const auto g = ground(fit);
  const int N = (int)jsRound(len / logL);
  auto at = [&](double u) -> V3 { const double x = -len / 2 + u, z = amp * jsSin((u / wave) * M_PI * 2); return {x, g(x, z) + logR * 0.6, z}; };  // :114
  for (int i = 0; i < N; i++) {
    const V3 a = at(i * logL), b = at((i + 1) * logL - 0.05);
    strut(out, a, b, logR * 2, logR * 2, colour, surfaceTag("planks"));
  }
}

// sf-modern-pieces.ts:123 HEPWORTH / :124 hepworthPiercedMonolith
inline void hepworthPiercedMonolith(MeshBuilder& out, const Fit& fit) {
  const double h = 2.6, w = 1.0, t = 0.55, holeY = 1.75, holeR = 0.22, plinth = 0.2;
  const Rgb stone{0.82, 0.8, 0.74}, paint{0.25, 0.42, 0.7};
  const double y0 = ground(fit)(0, 0), st = surfaceTag("stucco");
  box(out, 0, y0 + plinth / 2 - 0.2, 0, w / 2 + 0.25, plinth / 2 + 0.2, t / 2 + 0.25, {0.5, 0.49, 0.47}, surfaceTag("concrete"));
  const double yb = y0 + plinth, hy = yb + holeY, r = holeR;
  box(out, 0, (yb + hy - r) / 2, 0, w / 2, (hy - r - yb) / 2, t / 2, stone, st);
  box(out, 0, (hy + r + yb + h - 0.2) / 2, 0, w / 2, (yb + h - 0.2 - hy - r) / 2, t / 2, stone, st);
  box(out, 0, yb + h - 0.1, 0, w / 2 - 0.12, 0.1, t / 2 - 0.04, stone, st);
  for (int s : {-1, 1}) box(out, s * (w / 4 + r / 2), hy, 0, (w / 2 - r) / 2, r, t / 2, stone, st);
  box(out, 0, hy, 0, r, r, t / 2 - 0.01, paint, surfaceTag("stucco"));
}

// sf-modern-pieces.ts:139 PEPPER / :140 pepperIronColumns
inline void pepperIronColumns(MeshBuilder& out, const Fit& fit) {
  const double cols[3][4] = {{-1.6, 0, 4.4, 0.06}, {0, 0.3, 5.4, -0.04}, {1.6, -0.1, 4.8, 0.05}};
  const double half = 0.32;
  const Rgb colour{0.27, 0.19, 0.14};
  const auto g = ground(fit);
  const double m = surfaceTag("metal");
  for (const auto& c : cols) {
    const double x = c[0], z = c[1], h = c[2], lean = c[3];
    const double y = g(x, z);
    strut(out, {x, y - 0.3, z}, {x + lean * h, y + h, z}, half * 2, half * 1.4, colour, m);
    strut(out, {x + lean * h - 0.2, y + h, z}, {x + lean * h + 0.25, y + h - 0.5, z}, half * 1.2, half * 1.4, colour, m);
  }
}

// sf-modern-pieces.ts:151 ZHAN / :152 zhanWangArtificialRock
inline void zhanWangArtificialRock(MeshBuilder& out, const Fit& fit) {
  const double H = 2.6, R = 0.75, overlap = 1.8, sway = 0.32;
  const int courses = 12;
  const double base0 = 1.3, base1 = 0.35;
  const Rgb steel{0.72, 0.74, 0.77};
  const double y0 = ground(fit)(0, 0), m = surfaceTag("metal");
  prism(out, 0, 0, y0 - 0.2, y0 + base1, base0 / 2, 8, {0.22, 0.22, 0.23}, surfaceTag("granite"));
  const double yb = y0 + base1, h = H / courses;
  for (int k = 0; k < courses; k++) {  // :158
    const double t = (double)k / courses, ox = sway * jsSin(k * 2.1), oz = sway * 0.8 * jsCos(k * 1.3 + 0.5);
    const double r = R * (0.5 + 0.5 * jsSin(M_PI * (t * 0.85 + 0.1))) * (0.7 + 0.6 * std::fmod(k * 0.618, 1));
    const double a = yb + k * h - h * (overlap - 1) / 2, b = a + h * overlap;
    LatheOpts o; o.phase = k * 0.7; o.capTop = true; o.capBottom = true;
    lathe(out, ox, oz, {{r * 0.35, a}, {r * 0.9, a + (b - a) * 0.3}, {r, a + (b - a) * 0.55}, {r * 0.6, a + (b - a) * 0.85}, {r * 0.15, b}}, 9, steel, m, o);
  }
  box(out, 0, yb, 0, 0.3, 0.05, 0.3, steel, m);
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "diSuveroPaxJerusalemme") diSuveroPaxJerusalemme(out, f);
  else if (k == "stahlyFourSeasons") stahlyFourSeasons(out, f);
  else if (k == "goldsworthyDrawnStone") goldsworthyDrawnStone(out, f);
  else if (k == "goldsworthyWoodLine") goldsworthyWoodLine(out, f);
  else if (k == "hepworthPiercedMonolith") hepworthPiercedMonolith(out, f);
  else if (k == "pepperIronColumns") pepperIronColumns(out, f);
  else if (k == "zhanWangArtificialRock") zhanWangArtificialRock(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) {
  return k == "diSuveroPaxJerusalemme" || k == "stahlyFourSeasons" || k == "goldsworthyDrawnStone" || k == "goldsworthyWoodLine" ||
         k == "hepworthPiercedMonolith" || k == "pepperIronColumns" || k == "zhanWangArtificialRock";
}

}  // namespace sf_modern_pieces_ts
}  // namespace geo
