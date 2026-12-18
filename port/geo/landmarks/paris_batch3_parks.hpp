// landmarks/paris/batch3/parks.ts — batch 3's park structures, line-by-line. `// batch3/parks.ts:N` tags on every block.
// File-local names live in geo::batch3_parks_ts. out.water (sheets, splashes, jets) goes to MeshBuilder.water.
// Ported so far: crag (shared boulder), rochersDansLeCiel, templeKiosk, templeRocher, legallObelisk, chapeauEve, lambertJet, eoleCourts.
#pragma once
#include <algorithm>
#include <array>
#include <functional>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {

namespace batch3_parks_ts {  // parks.ts file-local names
// parks.ts:9 — Math.PI, the same double as V8's
inline constexpr double kPi = 3.141592653589793;
// parks.ts:10
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// parks.ts:11 — hash(a, b): the fract of a sine, V8-faithful
inline double hash(double a, double b) {
  const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return v - std::floor(v);
}
// parks.ts:12 — groundOf(fit): ground at a point, the model's groundAt or its grade
inline std::function<double(double, double)> groundOf(const Fit& fit) {
  return [&fit](double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); };
}
// parks.ts:13
inline const Rgb ROCK = hex("#6f6a5f");
inline const Rgb MOSS = hex("#4e5a38");
inline const Rgb IRON = hex("#1d2124");
inline const Rgb STONE = hex("#b8ae98");
// parks.ts:14
inline const double rockTag = surfaceTag("rock");
}  // namespace batch3_parks_ts

namespace batch3_parks {
using namespace batch3_parks_ts;

// parks.ts:17 — crag(out, cx, y0, cz, rx, ry, rz, seed, c): a boulder, 8 × 5 facets with jittered corners and true normals
inline void crag(MeshBuilder& out, double cx, double y0, double cz, double rx, double ry, double rz, double seed, const Rgb& c = ROCK) {
  const int lon = 8, lat = 5;
  auto P = [&](int i, int j) -> V3 {
    const double a = ((double)(i % lon) / lon) * kPi * 2 + seed;
    const double b = -0.25 + ((double)j / lat) * (kPi / 2 + 0.25);
    const double m = j == lat ? 0.45 : 0.72 + hash(seed + (i % lon), j) * 0.5;
    const double step = 0.86 + hash(seed, j) * 0.3;
    return {cx + jsCos(a) * jsCos(b) * rx * m * step, y0 + jsSin(b) * ry * (0.9 + hash(j, seed) * 0.2), cz + jsSin(a) * jsCos(b) * rz * m * step};
  };
  for (int j = 0; j < lat; j++) {
    for (int i = 0; i < lon; i++) {
      const V3 a = P(i, j), b = P(i + 1, j), d = P(i + 1, j + 1), f = P(i, j + 1);
      const double ux = d[0] - a[0], uy = d[1] - a[1], uz = d[2] - a[2], vx = f[0] - b[0], vy = f[1] - b[1], vz = f[2] - b[2];
      V3 n = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
      const double mx = (a[0] + d[0]) / 2 - cx, mz = (a[2] + d[2]) / 2 - cz;
      if (n[0] * mx + n[2] * mz < 0) n = {-n[0], -n[1], -n[2]};
      const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
      const double up = n[1] / l;
      const double strata = 0.82 + ((j + toInt32(seed)) % 2) * 0.13 + hash(i + seed, j) * 0.2;
      const Rgb col = up > 0.72 && hash(i, j + seed) > 0.4 ? shade(MOSS, 0.9 + hash(j, i) * 0.3) : shade(c, strata);
      out.quad({{a, b, d, f}}, n, UV, col, rockTag);
    }
  }
}

// parks.ts:47 — rochersDansLeCiel: five boulders held up on thin steel legs, over the path
inline void rochersDansLeCiel(MeshBuilder& out, const Fit& fit) {
  const auto G = groundOf(fit);
  const double M = 111320, K = 73270;
  const std::array<std::array<double, 2>, 5> at = {{{48.81903, 2.35759}, {48.81914, 2.35763}, {48.81916, 2.35752}, {48.81924, 2.35741}, {48.81931, 2.35735}}};
  for (int i = 0; i < 5; i++) {
    const double la = at[i][0], lo = at[i][1];
    const double x = (lo - 2.35750) * K, z = (la - 48.81917) * M;
    const double y = G(x, z) + 5 + hash(i, 3) * 3;
    for (int k = 0; k < 3; k++) {
      const double a = ((double)k / 3) * kPi * 2 + i, r = 1.8;
      strut(out, {x + jsCos(a) * r, G(x, z), z + jsSin(a) * r}, {x + jsCos(a) * 0.4, y + 0.2, z + jsSin(a) * 0.4}, 0.09, 0.09, hex("#55595c"), surfaceTag("metal"), false);
    }
    crag(out, x, y, z, 1.5 + hash(i, 1) * 0.8, 1.9 + hash(i, 2) * 0.9, 1.4 + hash(i, 5) * 0.8, i * 2.3, hex("#7a766b"));
  }
}

// parks.ts:66 — templeKiosk: Davioud's bandstand of the Square du Temple, eight iron columns and a zinc bell
inline void templeKiosk(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), r = 5;
  const Rgb T = hex("#5c7b83"), GREEN = hex("#223a33");
  prism(out, 0, 0, y - 0.3, y + 1, r + 0.2, 8, STONE, surfaceTag("ashlar"));
  prism(out, 0, 0, y + 1, y + 1.12, r + 0.4, 8, shade(STONE, 1.05), 0);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * kPi * 2, x = jsCos(a) * (r - 0.3), z = jsSin(a) * (r - 0.3);
    prism(out, x, z, y + 1.1, y + 5, 0.1, 6, GREEN, 0);
    const double b = ((double)(i + 1) / 8) * kPi * 2, x1 = jsCos(b) * (r - 0.3), z1 = jsSin(b) * (r - 0.3);
    strut(out, {x, y + 5, z}, {x1, y + 5, z1}, 0.18, 0.28, GREEN, 0, false);
    strut(out, {x, y + 4.2, z}, {(x + x1) / 2, y + 4.95, (z + z1) / 2}, 0.05, 0.05, GREEN, 0, false);
    strut(out, {x1, y + 4.2, z1}, {(x + x1) / 2, y + 4.95, (z + z1) / 2}, 0.05, 0.05, GREEN, 0, false);
    strut(out, {x, y + 2.05, z}, {x1, y + 2.05, z1}, 0.05, 0.05, GREEN, 0, false);
  }
  // the bell of the roof, three falls
  prism(out, 0, 0, y + 5.15, y + 6.3, r + 0.55, 8, T, surfaceTag("metal"), r - 1.3);
  prism(out, 0, 0, y + 6.3, y + 7.6, r - 1.3, 8, shade(T, 0.94), surfaceTag("metal"), 1.2);
  prism(out, 0, 0, y + 7.6, y + 8.1, 1.2, 8, GREEN, 0, 0.5);
  prism(out, 0, 0, y + 8.1, y + 9, 0.14, 6, hex("#a98b3a"), surfaceTag("metal"), 0.04);
}

// parks.ts:89 — templeRocher: the rockwork of Alphand's pond (the water sheet and splash go to out.water)
inline void templeRocher(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const std::array<std::array<double, 6>, 13> rocks = {{
      {-5.5, -0.2, 1.4, 2.4, 1.6, 1.6}, {-3.2, 0, 1.4, 2.2, 2, 2}, {-0.9, 0.4, 2.6, 2.2, 2.6, 1.8}, {1.8, 0.3, 2.4, 2.2, 2.4, 2}, {4.1, 0, 1.2, 2.4, 1.8, 1.6}, {6.1, -0.2, 0.7, 1.7, 1.2, 1.5},
      {-2.3, 0.5, -0.8, 1.9, 1.8, 1.7}, {2.6, 0.6, -0.8, 2, 1.6, 1.6}, {-1.4, 2.6, 1.2, 1.6, 1.4, 1.5}, {1.3, 2.6, 1.2, 1.5, 1.4, 1.4}, {0, 3.4, 2.4, 1.5, 1.3, 1.3}, {-6.8, -0.3, -0.6, 1.3, 0.9, 1}, {6.3, -0.3, -1, 1.2, 0.8, 1},
  }};
  for (int i = 0; i < 13; i++) {
    const auto& q = rocks[i];
    crag(out, q[0], y + q[1], q[2], q[3], q[4], q[5], i * 1.73);
  }
  // the lip and the fall
  block(out, -0.75, 0.75, 0.1, 1.1, y + 3.5, y + 3.72, shade(ROCK, 0.72));
  out.water.push_back(water::sheetF({-0.6, y + 3.72, 0.1}, {0.6, y + 3.72, 0.1}, 0.3, 3.5));  // :97
  out.water.push_back(water::splashF({0, y + 0.2, -0.8}, 1.1));  // :98
}

// parks.ts:106 — legallObelisk: Jean-Charles Moreux's rustic obelisks, drums of rough stone with a crag cap
inline void legallObelisk(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const Rgb C = hex("#7c7768"), L = hex("#958f7d");
  prism(out, 0, 0, y - 0.3, y + 0.7, 1.5, 8, L, rockTag, 1.3);
  const int bands = 7;
  const double H = 5.4;
  for (int b = 0; b < bands; b++) {
    const double t0 = (double)b / bands, t1 = (double)(b + 1) / bands;
    prism(out, 0, 0, y + 0.7 + t0 * H, y + 0.7 + t1 * H, 1.15 * (1 - t0 * 0.84) + hash(b, 2) * 0.1, 8, shade(C, 0.88 + hash(b, 1) * 0.2), rockTag,
          1.15 * (1 - t1 * 0.84) + hash(b + 1, 2) * 0.05, false);
  }
  crag(out, 0, y + 0.7 + H, 0, 0.32, 0.3, 0.32, 7.3, L);
  for (int i = 0; i < 6; i++) {
    const double a = ((double)i / 6) * kPi * 2;
    crag(out, jsCos(a) * 1.55, y + 0.2, jsSin(a) * 1.55, 0.55, 0.5, 0.5, i * 1.1, C);
  }
}

// parks.ts:123 — chapeauEve: the Fountain of Eve on Léon Azéma's terrace (the water sheet goes to out.water)
inline void chapeauEve(MeshBuilder& out, const Fit& fit) {
  const auto G = groundOf(fit);
  const Rgb S = hex("#a39b87");
  const int n = 14;
  const double R = 16;
  const double yW = G(0, 9), yB = G(0, 0);
  // the crescent wall, standing back of OSM's basin; it faces down the park
  for (int i = 0; i < n; i++) {
    const double a0 = kPi * (0.12 + ((double)i / n) * 0.76), a1 = kPi * (0.12 + ((double)(i + 1) / n) * 0.76);
    auto P = [&](double a, double r, double yy) -> V3 { return {jsCos(a) * r, yy, 3 + jsSin(a) * r * 0.45}; };
    const double h = 3.6, low = std::min(yW, yB) - 0.6;
    const V3 nn = {-jsCos((a0 + a1) / 2), 0, -jsSin((a0 + a1) / 2)};
    out.quad({{P(a1, R, low), P(a0, R, low), P(a0, R, yW + h), P(a1, R, yW + h)}}, nn, UV, i % 3 == 1 ? shade(S, 0.92) : S, surfaceTag("ashlar"));
    out.quad({{P(a0, R + 0.9, yW + h), P(a1, R + 0.9, yW + h), P(a1, R - 0.1, yW + h), P(a0, R - 0.1, yW + h)}}, {0, 1, 0}, UV, shade(S, 1.08), 0);
    out.quad({{P(a0, R + 0.9, low), P(a1, R + 0.9, low), P(a1, R + 0.9, yW + h), P(a0, R + 0.9, yW + h)}}, {-nn[0], 0, -nn[2]}, UV, S, 0);
    // its balusters along the top
    const V3 m0 = P((a0 + a1) / 2, R + 0.4, yW + h);
    block(out, m0[0] - 0.12, m0[0] + 0.12, m0[2] - 0.12, m0[2] + 0.12, yW + h, yW + h + 0.95, S);
    strut(out, {P(a0, R + 0.4, 0)[0], yW + h + 0.95, P(a0, R + 0.4, 0)[2]}, {P(a1, R + 0.4, 0)[0], yW + h + 0.95, P(a1, R + 0.4, 0)[2]}, 0.28, 0.16, shade(S, 1.05), 0, false);
  }
  // the kerb round OSM's basin (way/1244550730, 24 × 11 m): a ring, so the water shows
  const int m = 24;
  auto on = [](double t, double rx, double rz, double y) -> V3 { return {jsCos(t) * rx, y, jsSin(t) * rz}; };
  for (int k = 0; k < m; k++) {
    const double t0 = ((double)k / m) * kPi * 2, t1 = ((double)(k + 1) / m) * kPi * 2, tm = (t0 + t1) / 2;
    const double low = yB - 0.3, top = yB + 0.55;
    out.quad({{on(t1, 12.6, 6.2, top), on(t0, 12.6, 6.2, top), on(t0, 12, 5.6, top), on(t1, 12, 5.6, top)}}, {0, 1, 0}, UV, shade(S, 1.08), 0);
    out.quad({{on(t0, 12.6, 6.2, low), on(t1, 12.6, 6.2, low), on(t1, 12.6, 6.2, top), on(t0, 12.6, 6.2, top)}}, {jsCos(tm), 0, jsSin(tm)}, UV, S, surfaceTag("ashlar"));
  }
  // the figure on her pier at the wall's foot, the water from it
  const Rgb B = hex("#3a4a43");
  const double z = 6.4, y = G(0, z);
  block(out, -1, 1, z - 1, z + 1, y - 0.5, y + 3.2, S);
  prism(out, 0, z, y + 3.2, y + 4.3, 0.42, 8, B, surfaceTag("metal"), 0.34);
  prism(out, 0, z, y + 4.3, y + 5.5, 0.34, 8, B, surfaceTag("metal"), 0.24);
  prism(out, 0, z, y + 5.5, y + 5.9, 0.16, 6, B, surfaceTag("metal"), 0.16);
  prism(out, 0, z, y + 5.9, y + 6.3, 0.17, 6, B, surfaceTag("metal"), 0.1);
  out.water.push_back(water::sheetF({-0.6, y + 2.9, z - 1.05}, {0.6, y + 2.9, z - 1.05}, 0.15, jsMax(0.6, y + 2.9 - yB)));  // :156
}

// parks.ts:160 — lambertJet: the stepped pedestal of the Square Saint-Lambert basin (the water jets go to out.water)
inline void lambertJet(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0) + 0.3;
  const Rgb S = hex("#a59c88");
  prism(out, 0, 0, y - 0.3, y + 0.5, 2.4, 12, S, surfaceTag("ashlar"), 2.1);
  prism(out, 0, 0, y + 0.5, y + 1.3, 1, 10, S, surfaceTag("ashlar"), 0.8);
  prism(out, 0, 0, y + 1.3, y + 1.5, 1.4, 10, shade(S, 1.08), 0, 1.5);
  out.water.push_back(water::jetF({0, y + 1.5, 0}, {0, 8, 0}, 0.12, 0.3));  // :165
  for (int i = 0; i < 6; i++) {  // :166
    const double a = (i / 6.0) * M_PI * 2;
    out.water.push_back(water::jetF({jsCos(a) * 2.2, y + 0.4, jsSin(a) * 2.2}, {-jsCos(a) * 1, 4, -jsSin(a) * 1}, 0.05, 0.15));
  }
}

// parks.ts:177 — eoleCourts: four painted games courts in a line at the Rue d'Aubervilliers end
inline void eoleCourts(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0) + 0.06;
  struct Court { double z0; Rgb a, b, c; };
  const std::array<Court, 4> courts = {{
      {-47, hex("#5b6d9b"), hex("#b6a14a"), hex("#a24f62")},
      {-21, hex("#a94d6e"), hex("#c47948"), hex("#5a7fb1")},
      {5, hex("#4c9a86"), hex("#5b6ea8"), hex("#c4b250")},
      {31, hex("#3b6da6"), hex("#d05a54"), hex("#d2b842")},
  }};
  const V3 up = {0, 1, 0};
  for (const Court& ct : courts) {
    const double z0 = ct.z0;
    const double hw = 10, L = 23;
    out.quad({{{-hw, y, z0}, {hw, y, z0}, {hw, y, z0 + L}, {-hw, y, z0 + L}}}, up, UV, ct.a, 0);
    // a great band across and a circle: the painters' shapes
    out.quad({{{-hw, y + 0.05, z0 + 6}, {hw, y + 0.05, z0 + 3}, {hw, y + 0.05, z0 + 10}, {-hw, y + 0.05, z0 + 14}}}, up, UV, ct.b, 0);
    for (int i = 0; i < 12; i++) {
      const double t0 = ((double)i / 12) * kPi * 2, t1 = ((double)(i + 1) / 12) * kPi * 2;
      const double cz = z0 + 15;
      out.quad({{{0, y + 0.1, cz}, {jsCos(t0) * 5.5, y + 0.1, cz + jsSin(t0) * 5.5}, {jsCos(t1) * 5.5, y + 0.1, cz + jsSin(t1) * 5.5}, {0, y + 0.1, cz}}}, up, UV, ct.c, 0);
    }
    // the lines, the fence and hoop-posts at each end
    for (double x : {-hw + 0.6, hw - 0.6}) {
      out.quad({{{x - 0.05, y + 0.15, z0 + 0.6}, {x + 0.05, y + 0.15, z0 + 0.6}, {x + 0.05, y + 0.15, z0 + L - 0.6}, {x - 0.05, y + 0.15, z0 + L - 0.6}}}, up, UV,
               hex("#a8a8a0"), 0);
    }
    for (double z : {z0 + 1.2, z0 + L - 1.2}) {
      prism(out, 0, z, y, y + 3, 0.07, 6, IRON, 0);
      block(out, -0.7, 0.7, z - 0.02, z + 0.02, y + 2.7, y + 3.6, hex("#d2d2ca"));
    }
    for (double s : {-1.0, 1.0}) {
      for (double z = z0; z <= z0 + L; z += 4.6) prism(out, s * hw, z, y, y + 3, 0.04, 4, IRON, 0);
      strut(out, {s * hw, y + 3, z0}, {s * hw, y + 3, z0 + L}, 0.05, 0.05, IRON, 0, false);
    }
  }
}

}  // namespace batch3_parks
}  // namespace geo
