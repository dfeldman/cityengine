// landmarks/paris/batch1/parks.ts — batch 1's park follies, line-by-line. `// batch1/parks.ts:N` tags on every block.
// File-local names live in geo::batch1_parks_ts. Side channels: none of these builders calls sign()/clocks/water.
// Ported so far: parkGate (PARK_GATES: the four Monceau gates), monceauPyramid, monceauArcade, monceauBridge.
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
#include "paris_palaces_common.hpp"
#include "../js_trig.hpp"

namespace geo {

namespace batch1_parks_ts {  // parks.ts file-local names
// parks.ts:15
inline const Rgb STONE = hex("#d9cfba");
inline const Rgb STONE_DK = shade(STONE, 0.82);
inline const Rgb IRON = hex("#1d2124");
inline const Rgb GILT = {0.84, 0.66, 0.24};
// parks.ts:16
inline const Rgb ROCK = hex("#9a9284");
inline const Rgb ROCK_DK = shade(ROCK, 0.72);
// parks.ts:17
inline const Rgb WATER = {0.3, 0.4, 0.42};
// parks.ts:18
inline const double ash = surfaceTag("ashlar");
// parks.ts:19
inline const std::array<V2, 4> UVQ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// parks.ts:20 — groundOf(fit): ground at a point, the model's groundAt or its grade
inline std::function<double(double, double)> groundOf(const Fit& fit) {
  return [&fit](double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); };
}
// parks.ts:21 — hash(a, b): the fract of a sine, V8-faithful
inline double hash(double a, double b) {
  const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return v - std::floor(v);
}
}  // namespace batch1_parks_ts

namespace batch1_parks {
using namespace batch1_parks_ts;

// parks.ts:29 — parkGate(out, fit): the gilded gates of the Parc Monceau (Davioud, 1861)
inline void parkGate(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const double W = std::max(6.0, fit.hx - 8);  // half the opening, then 8 m of screen each side
  for (double s : {-1.0, 1.0}) {
    block(out, s * W - 0.65, s * W + 0.65, -0.65, 0.65, y, y + 4.6, STONE);
    block(out, s * W - 0.8, s * W + 0.8, -0.8, 0.8, y + 4.6, y + 4.95, shade(STONE, 1.06));
    // the lantern on its pier
    prism(out, s * W, 0, y + 4.95, y + 5.5, 0.12, 6, IRON, 0);
    prism(out, s * W, 0, y + 5.5, y + 6.2, 0.3, 6, {0.85, 0.82, 0.68}, surfaceTag("glass"), 0.38);
    prism(out, s * W, 0, y + 6.2, y + 6.5, 0.42, 6, GILT, surfaceTag("metal"), 0.05);
    // the side screen, out from the pier, with its gilded spears
    for (int k = 0; k <= 22; k++) {
      const double x = s * (W + 0.75 + (k * 7.25) / 22);
      const bool tall = k % 4 == 0;
      block(out, x - 0.035, x + 0.035, -0.035, 0.035, y + 0.45, y + (tall ? 3.8 : 3.3), IRON);
      if (tall) block(out, x - 0.05, x + 0.05, -0.05, 0.05, y + 3.8, y + 4.05, GILT);
      else block(out, x - 0.035, x + 0.035, -0.035, 0.035, y + 3.3, y + 3.48, GILT);
    }
    block(out, s * W, s * (W + 8), -0.3, 0.3, y, y + 0.45, STONE_DK);
    block(out, std::min(s * (W + 0.7), s * (W + 8)), std::max(s * (W + 0.7), s * (W + 8)), -0.05, 0.05, y + 2.9, y + 3.02, GILT);
    block(out, std::min(s * (W + 0.7), s * (W + 8)), std::max(s * (W + 0.7), s * (W + 8)), -0.05, 0.05, y + 0.65, y + 0.75, IRON);
    // the leaf, folded back on the avenue side at right angles
    for (int k = 0; k <= 10; k++) {
      const double z = -0.7 - (k * 2.6) / 10;
      block(out, s * W - 0.03, s * W + 0.03, z - 0.03, z + 0.03, y + 0.15, y + 3.6, IRON);
      block(out, s * W - 0.04, s * W + 0.04, z - 0.04, z + 0.04, y + 3.6, y + 3.82, GILT);
    }
    block(out, s * W - 0.04, s * W + 0.04, -3.3, -0.7, y + 3.0, y + 3.12, GILT);
  }
}

// parks.ts:63 — monceauPyramid: the little Egyptian pyramid of the Duc de Chartres's folie
inline void monceauPyramid(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const double hx = std::min(fit.hx, 3.6), hz = std::min(fit.hz, 3.6);
  block(out, -hx, hx, -hz, hz, y - 0.4, y + 0.3, STONE_DK);
  roof(out, -hx + 0.25, hx - 0.25, -hz + 0.25, hz - 0.25, y + 0.3, 6.6, hx - 0.25, hz - 0.25, hex("#bfb6a3"));
  block(out, -0.55, 0.55, -hz + 0.05, -hz + 0.5, y + 0.3, y + 2.1, hex("#2a2926"));
  block(out, -0.8, 0.8, -hz - 0.02, -hz + 0.5, y + 2.1, y + 2.4, STONE);
}

// parks.ts:75 — monceauArcade: one Renaissance bay, both faces
inline void monceauArcade(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  MeshBuilder q;
  palaces::arcade(q, -0.5, -4.2, 4.2, y, y + 7.2, {0}, 4.6, 5.7, 0.5, STONE, STONE_DK, std::nullopt);
  palaces::archRing(q, -0.5, 0, y + 3.4, 2.3, 2.75, 0.18, shade(STONE, 1.05));
  for (double x : {-3.5, 3.5}) {
    block(q, x - 0.5, x + 0.5, -0.8, -0.5, y, y + 0.9, STONE_DK);
    block(q, x - 0.36, x + 0.36, -0.75, -0.5, y + 0.9, y + 6.4, shade(STONE, 1.03));
    block(q, x - 0.5, x + 0.5, -0.85, -0.5, y + 6.1, y + 6.5, shade(STONE, 1.06));
  }
  block(q, -4.5, 4.5, -0.9, -0.5, y + 6.5, y + 7.2, shade(STONE, 1.06));
  rotated(out, q, 0);
  rotated(out, q, M_PI);
  block(out, -4.2, 4.2, -0.5, 0.5, y + 7.2, y + 7.5, STONE);
  // (the pediment, broken over the arch: two raking lengths and a gilded urn)
  for (double s : {-1.0, 1.0}) strut(out, V3{s * 4.2, y + 7.65, 0}, V3{s * 1.1, y + 8.9, 0}, 0.5, 0.3, shade(STONE, 1.04), ash);
  prism(out, 0, 0, y + 7.5, y + 9.2, 0.3, 8, STONE, ash, 0.14);
}

// parks.ts:95 — monceauBridge: the humped stone bridge over the Petite Riviere
inline void monceauBridge(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), L = 8, W = 1.6;
  auto at = [&](double t) { return std::array<double, 2>{t * L, y + 1.5 * (1 - t * t)}; };
  const int n = 10;
  for (int i = 0; i < n; i++) {
    const auto a = at((static_cast<double>(i) / n) * 2 - 1), b = at((static_cast<double>(i + 1) / n) * 2 - 1);
    const double x0 = a[0], y0 = a[1], x1 = b[0], y1 = b[1];
    const V3 nn{-(y1 - y0), x1 - x0, 0};
    out.quad({V3{x0, y0, W}, V3{x1, y1, W}, V3{x1, y1, -W}, V3{x0, y0, -W}}, nn, batch1_parks_ts::UVQ, hex("#b9b0a0"), ash);
    for (double s : {-1.0, 1.0}) {
      // the spandrel down to the water, and the parapet on it
      out.quad({V3{x0, y - 0.4, s * W}, V3{x1, y - 0.4, s * W}, V3{x1, y1, s * W}, V3{x0, y0, s * W}}, V3{0, 0, s}, batch1_parks_ts::UVQ, STONE_DK, ash);
      strut(out, V3{x0, y0 + 0.75, s * W}, V3{x1, y1 + 0.75, s * W}, 0.3, 0.16, STONE, ash);
      block(out, x0 - 0.1, x0 + 0.1, s * W - 0.1, s * W + 0.1, y0, y0 + 0.7, STONE);
    }
  }
  // the arch's dark eye under it
  prism(out, 0, 0, y - 0.3, y + 0.05, 0.1, 4, STONE_DK, ash);
  for (double s : {-1.0, 1.0}) {
    for (int k = 0; k < 8; k++) {
      const double a0 = (static_cast<double>(k) / 8) * M_PI, a1 = (static_cast<double>(k + 1) / 8) * M_PI;
      out.quad({V3{jsCos(a0) * 3.1, y - 0.35 + jsSin(a0) * 1.15, s * (W + 0.03)}, V3{jsCos(a1) * 3.1, y - 0.35 + jsSin(a1) * 1.15, s * (W + 0.03)},
                V3{jsCos(a1) * 3.1, y - 0.35, s * (W + 0.03)}, V3{jsCos(a0) * 3.1, y - 0.35, s * (W + 0.03)}},
               V3{0, 0, s}, batch1_parks_ts::UVQ, hex("#23282a"), 0);
    }
  }
}

// parks.ts:19 — UVQ (the file's own quad UVs; the same values as geo's, but a file-local name here)
inline const std::array<V2, 4> UVQ = batch1_parks_ts::UVQ;

// parks.ts:124 — rock(out, cx, cz, y0, h, r, seed, c = ROCK): a lump with 7 corners and three bands
inline void rock(MeshBuilder& out, double cx, double cz, double y0, double h, double r, double seed, const Rgb& c = ROCK) {
  const int n = 7;
  const std::array<double, 4> bands = {0, 0.4, 0.8, 1};
  const double tag = surfaceTag("rock");
  auto R = [&](int k, int b) -> V3 {
    const double a = (static_cast<double>(k % n) / n) * M_PI * 2 + seed;
    const double m = (1 - bands[b] * 0.72) * (0.74 + hash(seed + (k % n), b + seed) * 0.5);
    return V3{cx + jsCos(a) * r * m, y0 + bands[b] * h, cz + jsSin(a) * r * m};
  };
  for (int b = 0; b + 1 < 4; b++) {
    for (int k = 0; k < n; k++) {
      const V3 a = R(k, b), d = R(k + 1, b), e = R(k + 1, b + 1), f = R(k, b + 1);
      const double nx = jsCos(((k + 0.5) / n) * M_PI * 2 + seed), nz = jsSin(((k + 0.5) / n) * M_PI * 2 + seed);
      out.quad({d, a, f, e}, V3{nx, 0.45, nz}, UVQ, shade(c, 0.86 + hash(k, b + seed) * 0.26), tag);
    }
  }
  std::vector<V3> tops;
  for (int k = 0; k < n; k++) tops.push_back(R(k, 3));
  for (int k = 1; k + 1 < n; k++) out.quad({tops[0], tops[k + 1], tops[k], tops[k]}, V3{0, 1, 0}, UVQ, shade(c, 1.02), tag);
}

// parks.ts:143 — fall(out, x0, x1, z, y0, y1): a waterfall. The water sheet and splash go to MeshBuilder.water.
inline void fall(MeshBuilder& out, double x0, double x1, double z, double y0, double y1) {
  out.water.push_back(water::sheetF({x0, y1, z}, {x1, y1, z}, 0.35, y1 - y0));  // parks.ts:144
  out.water.push_back(water::splashF({(x0 + x1) / 2, y0, z - 0.6}, jsMax(1.4, (x1 - x0) * 0.5)));  // :145
}
// parks.ts:176,187 — a ten-point oval pool, the grotto's and the cascade's: centre (0, cz), radii rx, rz
inline water::Feature ovalPool(double rx, double cz, double rz, double y) {
  std::vector<P2> r;
  for (int k = 0; k < 10; k++) r.push_back({jsCos((k / 10.0) * M_PI * 2) * rx, cz + jsSin((k / 10.0) * M_PI * 2) * rz});
  return water::poolF(r, y, {0.3, 0.4, 0.42});  // WATER
}

// parks.ts:153 — buttesGrotto(out, fit): the GROTTE of the Buttes-Chaumont. Its pool goes to MeshBuilder.water.
inline void buttesGrotto(MeshBuilder& out, const Fit& fit) {
  // bedded at the LOWEST ground under its 26x14 footprint, not one grade (owner, 2026-11-05)
  const auto g = groundOf(fit);
  const double SINK = 4;
  double gmin = INFINITY;
  for (double ix = -13; ix <= 13; ix += 2.6) for (double iz = -7; iz <= 7; iz += 2.8) gmin = std::min(gmin, g(ix, iz));
  const double y = (std::isfinite(gmin) ? gmin : fit.grade.value_or(0)) - 0.5;
  const Rgb D = hex("#191c1c");
  // the dark back of the cave
  block(out, -6, 6, 1.5, 3, y, y + 11, D);
  // the rock either side and over the mouth, in lumps
  for (int i = 0; i < 14; i++) {
    const double a = (static_cast<double>(i) / 13) * M_PI;
    const double x = jsCos(a) * 9.5, h = 4 + jsSin(a) * 9;
    rock(out, x, -1 + hash(i, 1) * 2, y - SINK + jsSin(a) * 6.5, h + SINK, 3.4 + hash(i, 2) * 1.8, i * 1.7);
    rock(out, x * 1.2, 4 + hash(i, 3) * 3, y - SINK, 8 + SINK + jsSin(a) * 9, 5 + hash(i, 4) * 2, i * 2.3, ROCK_DK);
  }
  // the stalactites in the mouth's head
  for (int i = 0; i < 9; i++) {
    const double x = -4.6 + (i * 9.2) / 8;
    prism(out, x, 0.5 + hash(i, 5) * 1.2, y + 7.8 + jsCos(x * 0.3) * 2 - 1.8 - hash(i, 6) * 1.5, y + 7.8 + jsCos(x * 0.3) * 2, 0.06, 5, ROCK,
          surfaceTag("rock"), 0.45);
  }
  // the fall, inside the mouth (side channel, no-op), and its pool (side channel, omitted)
  fall(out, -1.8, 1.8, 1.2, y + 0.3, y + 10);
  out.water.push_back(ovalPool(5, 0.5, 3, y + 0.32));  // :176
}

// parks.ts:180 — montsourisCascade(out, fit): the cascade at the head of the Parc Montsouris's lake
inline void montsourisCascade(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0) - 0.3;
  for (int i = 0; i < 9; i++) {
    const double x = -6 + (i * 12) / 8.0;
    rock(out, x, 1.5 + hash(i, 1) * 2, y, 3 + hash(i, 2) * 3.5 - std::fabs(x) * 0.2, 2.6 + hash(i, 3), i * 1.3);
  }
  fall(out, -1.2, 1.2, 0.3, y + 0.25, y + 4.6);
  out.water.push_back(ovalPool(3.8, -1.5, 2.4, y + 0.28));  // :187
}

// parks.ts:191 — mireDuSud(out, fit): Cassini's meridian stele
inline void mireDuSud(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  block(out, -0.85, 0.85, -0.85, 0.85, y - 0.2, y + 0.35, STONE_DK);
  block(out, -0.6, 0.6, -0.6, 0.6, y + 0.35, y + 0.8, STONE);
  block(out, -0.32, 0.32, -0.32, 0.32, y + 0.8, y + 4.2, STONE);
  block(out, -0.42, 0.42, -0.42, 0.42, y + 4.2, y + 4.4, shade(STONE, 1.05));
  block(out, -0.3, 0.3, -0.3, 0.3, y + 4.4, y + 4.8, STONE);
  block(out, -0.1, 0.1, -0.34, -0.3, y + 3.4, y + 4.1, hex("#2b2c2b"));
  roof(out, -0.3, 0.3, -0.3, 0.3, y + 4.8, 0.45, 0.3, 0.3, STONE_DK);
}
// parks.ts:208 — citroenBallon(out, fit): only the pad stands still; the balloon goes up and down on its cable (render/paris/balloons.ts)
inline void citroenBallon(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  prism(out, 0, 0, y, y + 0.25, 11, 28, hex("#b7b2a6"), surfaceTag("concrete"));
}

// parks.ts:215 — citroenBallonFloat(out): the balloon, its net and the ring gondola, the gondola's floor at local y = 0
inline void citroenBallonFloat(MeshBuilder& out) {
  const double y = -0.3;
  const double R = 11, c = y + 15.5;
  const Rgb BAL = hex("#efece2");
  const int N = 14;
  std::vector<std::pair<double, double>> prof;
  for (int k = 0; k <= N; k++) {
    const double a = -M_PI / 2 + (static_cast<double>(k) / N) * M_PI;
    prof.push_back({std::max(0.02, jsCos(a) * R), c + jsSin(a) * R});
  }
  column_ts::lathe(out, 0, 0, prof, 22, BAL, 0);  // kit.ts re-exports column.ts lathe
  for (int i = 0; i < 12; i++) {
    const double a = (static_cast<double>(i) / 12) * M_PI * 2;
    for (int k = 2; k < N - 1; k += 2) {
      const auto [r0, y0] = prof[k];
      const auto [r1, y1] = prof[k + 2 > N ? N : k + 2];
      beam(out, V3{jsSin(a) * (r0 + 0.04), y0, jsCos(a) * (r0 + 0.04)}, V3{jsSin(a) * (r1 + 0.04), y1, jsCos(a) * (r1 + 0.04)}, 0.04, hex("#55595c"));
    }
  }
  prism(out, 0, 0, y + 0.3, y + 1.1, 3.1, 16, hex("#3a4a55"), surfaceTag("metal"));
  prism(out, 0, 0, y + 1.1, y + 2.1, 3.1, 16, hex("#6f7d86"), surfaceTag("glass"), 3.1, false);
  for (int i = 0; i < 8; i++) {
    const double a = (static_cast<double>(i) / 8) * M_PI * 2;
    beam(out, V3{jsSin(a) * 3, y + 2.1, jsCos(a) * 3}, V3{jsSin(a) * 2.2, c - R + 0.4, jsCos(a) * 2.2}, 0.03, IRON);
  }
}

// parks.ts:242 — citroenJets(out, fit): the esplanade's grid of jets. The jets go to MeshBuilder.water.
inline void citroenJets(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), hx = 24, hz = 15;
  auto G = [&](double x) { return y + 0.1 + ((x + hx) / (2 * hx)) * 0.7; };
  const Rgb P = hex("#d6d0c1");
  out.quad({V3{-hx, G(-hx), -hz}, V3{hx, G(hx), -hz}, V3{hx, G(hx), hz}, V3{-hx, G(-hx), hz}}, V3{0, 1, 0}, UVQ, P, surfaceTag("concrete"));
  for (double s : {-1.0, 1.0}) {
    out.quad({V3{-hx, G(-hx), s * hz}, V3{hx, G(hx), s * hz}, V3{hx, y - 0.2, s * hz}, V3{-hx, y - 0.2, s * hz}}, V3{0, 0, s}, UVQ, shade(P, 0.86), surfaceTag("concrete"));
  }
  out.quad({V3{hx, G(hx), -hz}, V3{hx, G(hx), hz}, V3{hx, y - 0.2, hz}, V3{hx, y - 0.2, -hz}}, V3{1, 0, 0}, UVQ, shade(P, 0.86), surfaceTag("concrete"));
  for (int i = 0; i < 9; i++) {
    for (int j = 0; j < 6; j++) {
      const double x = -20 + (i * 40.0) / 8, z = -12 + (j * 24.0) / 5;
      const double h = 1.8 + ((i * 3 + j * 5) % 7) * 0.55;  // :254
      out.water.push_back(water::jetF({x, G(x) + 0.02, z}, {0, std::sqrt(2 * 9.81 * h), 0}, 0.09, 0.2));  // :255
      block(out, x - 0.16, x + 0.16, z - 0.16, z + 0.16, G(x), G(x) + 0.03, hex("#51565a"));
    }
  }
}

// parks.ts:268 — BERCY_LANES: the wine lanes' rails, lines in x east, z north about the entry's point
inline const std::vector<std::vector<std::array<double, 2>>> BERCY_LANES = {
  {{-49, 37}, {-67, 54}, {-85, 70}, {-104, 86}, {-123, 101}, {-146, 128}, {-154, 138}},
  {{-94, 177}, {-76, 158}, {-66, 148}, {-58, 140}, {-32, 113}, {2, 79}, {35, 43}},
  {{-170, 158}, {-136, 190}, {-117, 209}, {-102, 222}, {-74, 250}},
};

// parks.ts:273 — bercyRails(out, fit): the rail pair of the wine lanes
inline void bercyRails(MeshBuilder& out, const Fit& fit) {
  auto G = groundOf(fit);
  const Rgb RAIL = hex("#5b5046");
  const double met = surfaceTag("metal");
  // (the entry stands at (-60, 140) of tools/gardens/paris-parks.ts's origin; these are about that origin)
  const std::array<double, 2> O = {-60, 140};
  for (const auto& lane : BERCY_LANES) {
    for (size_t i = 0; i + 1 < lane.size(); i++) {
      const double ax = lane[i][0], az = lane[i][1], bx = lane[i + 1][0], bz = lane[i + 1][1];
      const double L = std::hypot(bx - ax, bz - az);
      const int n = std::max(1, static_cast<int>(std::ceil(L / 6)));
      const double ux = (bx - ax) / L, uz = (bz - az) / L;
      for (int k = 0; k < n; k++) {
        const double x0 = ax + (ux * L * k) / n - O[0], z0 = az + (uz * L * k) / n - O[1];
        const double x1 = ax + (ux * L * (k + 1)) / n - O[0], z1 = az + (uz * L * (k + 1)) / n - O[1];
        for (double s : {-0.72, 0.72}) {
          const V3 a{x0 - uz * s, G(x0, z0) + 0.2, z0 + ux * s}, b{x1 - uz * s, G(x1, z1) + 0.2, z1 + ux * s};
          strut(out, a, b, 0.09, 0.05, RAIL, met);
        }
      }
    }
  }
}
// parks.ts:300 — brassensBelfry(out, fit): the beffroi of the Vaugirard horse market (1897)
inline void brassensBelfry(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const Rgb BR = hex("#a65a3e"), SL = hex("#454c52"), GL = hex("#26292b");
  const double brick = surfaceTag("brick");
  // the auction hall
  auto q = [&](double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c, double t) {
    box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, t);
  };
  q(-9, 9, -5.5, 5.5, y, y + 5.5, BR, brick);
  block(out, -9.25, 9.25, -5.75, 5.75, y + 5.3, y + 5.7, STONE);
  roof(out, -9.3, 9.3, -5.8, 5.8, y + 5.7, 2.6, 5.8, 5.8, SL);
  for (double x : {-6.6, -2.2, 2.2, 6.6}) {
    for (double s : {-1.0, 1.0}) {
      block(out, x - 0.95, x + 0.95, s * 5.5 - 0.05, s * 5.5 + 0.05, y + 1.1, y + 4.2, shade(STONE, 1.03));
      block(out, x - 0.7, x + 0.7, s * 5.5 - 0.08, s * 5.5 + 0.08, y + 1.3, y + 4.0, GL);
    }
  }
  // the tower
  const double R = 2.3, T = y + 17;
  q(-R, R, -R, R, y, T, BR, brick);
  for (double h : {5.8, 10.5, T - y - 0.3}) block(out, -R - 0.14, R + 0.14, -R - 0.14, R + 0.14, y + h - 0.2, y + h + 0.2, STONE);
  for (auto [sx, sz] : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {-1, 1}, {1, 1}})
    block(out, sx * R - 0.22, sx * R + 0.22, sz * R - 0.22, sz * R + 0.22, y, T, STONE);
  for (int f = 0; f < 4; f++) {
    const double a = (static_cast<double>(f) / 4) * M_PI * 2, sn = jsSin(a), cs = jsCos(a);
    auto P = [&](double u, double h, double d = 0.06) { return V3{sn * (R + d) + cs * u, y + h, cs * (R + d) - sn * u}; };
    out.quad({P(-0.55, 11.3), P(0.55, 11.3), P(0.55, 13.6), P(-0.55, 13.6)}, V3{sn, 0, cs}, UVQ, GL, 0);
    // the clock
    for (int k = 0; k < 14; k++) {
      const double t0 = (static_cast<double>(k) / 14) * M_PI * 2, t1 = (static_cast<double>(k + 1) / 14) * M_PI * 2;
      out.quad({P(0, 15.1), P(jsCos(t0) * 1.2, 15.1 + jsSin(t0) * 1.2), P(jsCos(t1) * 1.2, 15.1 + jsSin(t1) * 1.2), P(0, 15.1)}, V3{sn, 0, cs}, UVQ,
               V3{0.93, 0.91, 0.84}, 0);
    }
    auto H = [&](double h0, double h1, double u) {
      out.quad({P(-0.05 + u, h0, 0.1), P(0.05 + u, h0, 0.1), P(0.05 + u, h1, 0.1), P(-0.05 + u, h1, 0.1)}, V3{sn, 0, cs}, UVQ, IRON, 0);
    };
    H(15.1, 15.95, 0);
    H(14.5, 15.1, 0.08);
  }
  roof(out, -R - 0.3, R + 0.3, -R - 0.3, R + 0.3, T, 4.8, R + 0.3, R + 0.3, SL);
  prism(out, 0, 0, T + 4.6, T + 6.2, 0.05, 6, IRON, 0);
}

// parks.ts:340 — bull(out, fit): Les Taureaux, the stand-in bronze bulls of the horse market's gate
inline void bull(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), P = y + 1.5;
  const Rgb BZ = hex("#3a4238");
  const double cop = surfaceTag("copper");
  block(out, -1.8, 1.8, -1, 1, y, y + 1.4, STONE);
  block(out, -1.95, 1.95, -1.15, 1.15, y + 1.4, y + 1.5, shade(STONE, 1.05));
  // the barrel, its hump, and its neck forward (local -x), legs under it
  auto seg = [&](V3 a, V3 b, double w, double h) { strut(out, a, b, w, h, BZ, cop); };
  seg(V3{-0.4, P + 1.25, 0}, V3{1.15, P + 1.15, 0}, 0.95, 1.05);
  seg(V3{-1, P + 1.5, 0}, V3{-0.2, P + 1.45, 0}, 0.95, 1.12);
  seg(V3{-1, P + 1.5, 0}, V3{-1.55, P + 1.15, 0}, 0.68, 0.72);
  box(out, -1.72, P + 1, 0, 0.26, 0.28, 0.24, BZ, cop);
  for (double s : {-1.0, 1.0}) {
    seg(V3{-1.6, P + 1.28, s * 0.22}, V3{-1.72, P + 1.5, s * 0.5}, 0.09, 0.09);
    seg(V3{-1.72, P + 1.5, s * 0.5}, V3{-1.92, P + 1.68, s * 0.38}, 0.06, 0.06);
    seg(V3{-0.8, P + 0.9, s * 0.32}, V3{-0.75, P, s * 0.32}, 0.19, 0.22);
    seg(V3{1, P + 0.75, s * 0.33}, V3{1.05, P, s * 0.33}, 0.2, 0.25);
  }
  seg(V3{1.55, P + 1.5, 0}, V3{1.75, P + 0.65, 0.05}, 0.06, 0.06);
}

// parks.ts:365 — gloriette(out, fit): the Gloriette de Buffon, a little round iron-and-bronze temple
inline void gloriette(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), R = 2.15;
  const Rgb BRZ = hex("#3c4639");
  const double cop = surfaceTag("copper");
  prism(out, 0, 0, y - 0.3, y + 0.3, R + 0.8, 16, STONE_DK, ash);
  prism(out, 0, 0, y + 0.3, y + 0.6, R + 0.35, 16, STONE, ash);
  for (int i = 0; i < 8; i++) {
    const double a = (static_cast<double>(i) / 8) * M_PI * 2, x = jsSin(a) * R, z = jsCos(a) * R;
    prism(out, x, z, y + 0.6, y + 4.3, 0.09, 6, BRZ, cop, 0.07);
    prism(out, x, z, y + 3.95, y + 4.3, 0.09, 6, GILT, surfaceTag("metal"), 0.17);
    for (double h : {1.2})
      beam(out, V3{x, y + h, z}, V3{jsSin(a + M_PI / 4) * R, y + h, jsCos(a + M_PI / 4) * R}, 0.02, BRZ);
  }
  prism(out, 0, 0, y + 4.3, y + 4.75, R + 0.2, 16, BRZ, cop);
  dome(out, 0, 0, y + 4.75, R + 0.05, 1.9, BRZ);
  prism(out, 0, 0, y + 6.6, y + 7.05, 0.07, 6, IRON, 0);
  column_ts::lathe(out, 0, 0, {{0.02, y + 7}, {0.2, y + 7.08}, {0.28, y + 7.25}, {0.2, y + 7.42}, {0.02, y + 7.5}}, 10, GILT, surfaceTag("metal"));
}

// parks.ts:385 — ranelaghKiosk(out, fit): the Ranelagh's bandstand, Davioud's standard kiosk
inline void ranelaghKiosk(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), R = 3.7;
  const Rgb GR = hex("#2f4a3a"), ZN = hex("#8f989b");
  prism(out, 0, 0, y - 0.2, y + 1, R + 0.25, 8, STONE, ash);
  for (int i = 0; i < 8; i++) {
    const double a = (static_cast<double>(i) / 8) * M_PI * 2 + M_PI / 8, x = jsSin(a) * R, z = jsCos(a) * R;
    const double b = a + M_PI / 4, x2 = jsSin(b) * R, z2 = jsCos(b) * R;
    prism(out, x, z, y + 1, y + 4.2, 0.08, 6, GR, surfaceTag("metal"));
    beam(out, V3{x, y + 1.9, z}, V3{x2, y + 1.9, z2}, 0.03, GR);
    beam(out, V3{x, y + 4.15, z}, V3{x2, y + 4.15, z2}, 0.06, GR);
    for (int k = 1; k < 5; k++) {
      const double t = static_cast<double>(k) / 5;
      block(out, x + (x2 - x) * t - 0.02, x + (x2 - x) * t + 0.02, z + (z2 - z) * t - 0.02, z + (z2 - z) * t + 0.02, y + 1, y + 1.9, GR);
    }
  }
  prism(out, 0, 0, y + 4.2, y + 5.9, R + 0.6, 8, ZN, surfaceTag("metal"), 0.5);
  prism(out, 0, 0, y + 5.9, y + 6.7, 0.5, 8, ZN, surfaceTag("metal"), 0.04);
}

// parks.ts:407 — ranelaghManege(out, fit): the Ranelagh's hand-cranked carousel
inline void ranelaghManege(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), R = 3.8;
  const Rgb W = hex("#c79a5e"), RED = hex("#a23a30"), CR = hex("#ece4cf");
  const double pl = surfaceTag("planks");
  prism(out, 0, 0, y, y + 0.32, R + 0.2, 12, hex("#6b5a44"), pl);
  prism(out, 0, 0, y + 0.3, y + 3.8, 0.3, 8, CR, 0);
  const int n = 12;
  for (int i = 0; i < n; i++) {
    const double a0 = (static_cast<double>(i) / n) * M_PI * 2, a1 = (static_cast<double>(i + 1) / n) * M_PI * 2;
    const Rgb c = i % 2 ? RED : CR;
    auto P = [&](double a, double r, double h) { return V3{jsSin(a) * r, y + h, jsCos(a) * r}; };
    const double am = (a0 + a1) / 2;
    out.quad({P(a1, R + 0.4, 3.1), P(a0, R + 0.4, 3.1), P(a0, 0.1, 4.7), P(a1, 0.1, 4.7)}, V3{jsSin(am) * 0.4, 0.9, jsCos(am) * 0.4}, UVQ, c, 0);
    out.quad({P(a1, R + 0.4, 2.8), P(a0, R + 0.4, 2.8), P(a0, R + 0.4, 3.1), P(a1, R + 0.4, 3.1)}, V3{jsSin(am), 0, jsCos(am)}, UVQ, c, 0);
    const double x = jsSin(a0) * (R - 0.6), z = jsCos(a0) * (R - 0.6);
    if (i % 2 == 0) {
      prism(out, jsSin(a0) * R, jsCos(a0) * R, y + 0.3, y + 2.9, 0.05, 5, hex("#c8b89a"), 0);
      // a wooden horse on its pole, tangent to the ring
      const double tx = jsCos(a0), tz = -jsSin(a0);
      prism(out, x, z, y + 0.3, y + 2.9, 0.03, 4, GILT, surfaceTag("metal"));
      strut(out, V3{x - tx * 0.42, y + 1.1, z - tz * 0.42}, V3{x + tx * 0.42, y + 1.1, z + tz * 0.42}, 0.22, 0.3, W, pl);
      strut(out, V3{x + tx * 0.42, y + 1.2, z + tz * 0.42}, V3{x + tx * 0.6, y + 1.6, z + tz * 0.6}, 0.14, 0.14, W, pl);
      for (double s : {-0.35, 0.35})
        strut(out, V3{x + tx * s, y + 1, z + tz * s}, V3{x + tx * s, y + 0.6, z + tz * s}, 0.08, 0.08, shade(W, 0.8), pl);
    }
  }
  prism(out, 0, 0, y + 4.6, y + 5.1, 0.05, 5, GILT, surfaceTag("metal"));
}

// parks.ts:438 — villetteDragon(out, fit): the steel dragon of the Parc de la Villette, a serpent of hoops on legs
inline void villetteDragon(MeshBuilder& out, const Fit& fit) {
  auto G = groundOf(fit);
  const Rgb BK = hex("#22282c"), SL = hex("#b8bcbc");
  const double met = surfaceTag("metal");
  const double L = 32;
  auto at = [&](double t) -> V3 {
    const double x = -L + t * 2 * L;
    return V3{x, G(x, 0) + 2.6 + t * t * 8.5 + jsSin(t * M_PI * 3) * 1.2, jsSin(t * M_PI * 2.1) * 5};
  };
  const int n = 26;
  for (int i = 0; i < n; i++) {
    const V3 a = at(static_cast<double>(i) / n), b = at(static_cast<double>(i + 1) / n);
    const double r = 1.1 + jsSin((static_cast<double>(i) / n) * M_PI) * 1.5;
    strut(out, a, b, r * 1.8, r * 1.8, BK, met);
    // the fin on its back, the ribs of the belly, the legs at intervals
    const double mx = (a[0] + b[0]) / 2, my = (a[1] + b[1]) / 2, mz = (a[2] + b[2]) / 2;
    for (double d : {0.0, 0.02}) {
      if (d != 0)
        out.quad({V3{mx - 0.2, my + r + 2.2, mz}, V3{mx + 0.9, my + r + 2.2, mz}, V3{b[0], my + r * 0.75, b[2]}, V3{a[0], my + r * 0.75, a[2]}},
                 V3{0, 0, 1}, UVQ, shade(BK, 1.25), met);
      else
        out.quad({V3{a[0], my + r * 0.75, a[2]}, V3{b[0], my + r * 0.75, b[2]}, V3{mx + 0.9, my + r + 2.2, mz}, V3{mx - 0.2, my + r + 2.2, mz}},
                 V3{0, 0, -1}, UVQ, shade(BK, 1.25), met);
    }
    if (i % 4 == 1)
      for (double s : {-1.0, 1.0})
        strut(out, V3{mx, my - r * 0.5, mz + s * r * 0.5}, V3{mx + 0.6, G(mx, mz + s * 4), mz + s * 4}, 0.5, 0.5, SL, met);
  }
  // the head
  const V3 h = at(1);
  block(out, h[0] - 0.3, h[0] + 5, h[2] - 1.8, h[2] + 1.8, h[1] - 0.6, h[1] + 2.2, BK);
  block(out, h[0] + 5, h[0] + 8, h[2] - 1.3, h[2] + 1.3, h[1] - 0.8, h[1] + 0.8, shade(BK, 1.1));
  for (double s : {-1.0, 1.0}) {
    prism(out, h[0] + 1.4, h[2] + s * 1.1, h[1] + 2.2, h[1] + 5.2, 0.48, 5, SL, met, 0.05);
    block(out, h[0] + 4.3, h[0] + 4.9, h[2] + s * 1.75 - 0.1, h[2] + s * 1.75 + 0.1, h[1] + 1, h[1] + 1.7, Rgb{0.86, 0.3, 0.12});
  }
  // the slide's mouth at the tail
  const V3 t = at(0);
  out.quad({V3{t[0] - 9, G(t[0] - 9, 0) + 0.2, t[2] - 1}, V3{t[0], t[1], t[2] - 1}, V3{t[0], t[1], t[2] + 1}, V3{t[0] - 9, G(t[0] - 9, 0) + 0.2, t[2] + 1}},
           V3{-0.3, 0.95, 0}, UVQ, SL, met);
}

}  // namespace batch1_parks
}  // namespace geo
