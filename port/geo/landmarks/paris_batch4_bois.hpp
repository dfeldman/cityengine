// landmarks/paris/batch4/bois.ts — the Bois's structures: grandeCascade, petiteCascade, chaletDesIles, kiosqueEmpereur, daumesnilTemple,
// tourAuxFigures, rothschildChateau, rothschildRocks (grandRocher is a re-export of vincennes/grand-rocher.ts, not here). `// bois.ts:N` tags.
// File-local names in geo::bois_ts. `out.water.push(...)` goes to MeshBuilder.water (sheets, splashes).
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_batch3_parks.hpp"

namespace geo {
namespace bois_ts {
using palaces::rectOn; using palaces::archOn; using palaces::slabOn; using palaces::palette;

// bois.ts:15
inline double hash(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }
inline const std::array<V2, 4> UV{{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}};
inline const Rgb SAND = hex("#665e50"), DARK = hex("#2a2722");  // bois.ts:18
using Rock = std::array<double, 6>;
// bois.ts:20 — block with a surface tag (batch2/tag.ts)
inline void block(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tag = 0) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}
// bois.ts:21
inline void pile(MeshBuilder& out, double y, const std::vector<Rock>& rocks, const Rgb& c = SAND) {
  for (size_t i = 0; i < rocks.size(); i++) {
    const Rock& r = rocks[i];
    batch3_parks::crag(out, r[0], y + r[1], r[2], r[3], r[4], r[5], (double)i * 1.37 + 0.4, shade(c, 0.9 + hash((double)i, 4) * 0.2));
  }
}

// bois.ts:154 — Dubuffet's Hourloupe: which colour a patch of skin is
inline Rgb hourloupe(double u, double v, double seed) {
  const Rgb WHITE = hex("#c8c6bd"), BLACK = hex("#17181a"), BLUE = hex("#1e4d8f"), RED = hex("#a12e2a");
  const double cu = std::floor(u / 3), cv = std::floor(v / 3);
  const double f = hash(cu + seed, cv);
  const double fu = u / 3 - cu, fv = v / 3 - cv;
  if (fu < 0.14 + hash(cv, cu) * 0.1 || fv < 0.14 + hash(cu, cv) * 0.1) return BLACK;
  if (f > 0.72) return std::fmod(std::floor((u + v) * 1.7), 2) != 0 ? BLUE : WHITE;
  if (f > 0.6) return std::fmod(std::floor((u - v) * 1.7), 2) != 0 ? RED : WHITE;
  return WHITE;
}
}  // namespace bois_ts

// bois.ts:30 — LA GRANDE CASCADE (Alphand, 1856)
inline void grandeCascade(MeshBuilder& out, const Fit& fit) {
  using namespace bois_ts;
  const double y = fit.grade.value_or(0);
  std::vector<Rock> rocks;
  // bois.ts:34 — courses of upright stones, wide at the foot, each overlapping the one under it
  for (int c = 0; c < 6; c++) {
    const double span = 17.5 - c * 1.7;
    const double n = jsRound(span / 1.1);
    for (int i = 0; i <= n; i++) {
      const double x = -span + (i + (c % 2) * 0.5) * ((2 * span) / n), u = std::abs(x) / 17.5;
      // bois.ts:38 — the rock stands tallest round the fall, in the middle, and low at the wings
      const double drop = std::pow(u, 1.5) * 4.5;
      if (std::abs(x) < 2.1 && c < 5) continue;
      if (c < 2 && std::abs(std::abs(x) - 6) < 1.9) continue;
      rocks.push_back({x, jsMax(-0.6, -0.4 + c * 1.5 - drop), 1 + c * 0.75 + hash(i, c) * 0.6, 1.9 + hash(i, c + 3) * 0.7, 2.6 + hash(c, i) * 0.8, 1.7 + hash(i + 2, c) * 0.5});
    }
  }
  // bois.ts:45 — the crown over the lip, and the great boulders standing out in the water at the foot
  rocks.push_back({-3.4, 7.4, 7.2, 2.2, 2.2, 2.2}); rocks.push_back({3.4, 7.6, 7.2, 2.2, 2.2, 2.2}); rocks.push_back({-7, 6, 8.2, 2.6, 2.2, 2.2});
  rocks.push_back({7, 5.8, 8.2, 2.6, 2.2, 2.2}); rocks.push_back({-3.4, -0.2, -0.8, 1.5, 1.6, 1.4}); rocks.push_back({3.2, -0.2, -0.6, 1.4, 1.4, 1.3});
  rocks.push_back({-6.8, -0.3, 0, 1.2, 1.1, 1.1}); rocks.push_back({6.6, -0.3, -0.2, 1.1, 1.1, 1});
  // bois.ts:47 — the rock's dark mass behind, and the grotto's mouths, set first, so the stones frame them
  bois_ts::block(out, -11, 11, 5, 10, y - 1, y + 6.4, shade(SAND, 0.5), surfaceTag("rock"));
  for (double s : {-1.0, 1.0}) archOn(out, Face::mz, 4.98, s * 6, y - 0.5, 3.2, 4.2, hex("#0d0c0a"), 0.02);
  bois_ts::block(out, -2.1, 2.1, 2.2, 5, y - 0.6, y + 8, DARK);
  pile(out, y, rocks);
  // bois.ts:50 — the lip, and the fall, a broad sheet and two thin ones either side of the boulder in its way
  bois_ts::block(out, -2.3, 2.3, 2.1, 7, y + 8.2, y + 8.5, shade(SAND, 0.6));
  out.water.push_back(water::sheetF({-2, y + 8.5, 2.1}, {2, y + 8.5, 2.1}, 0.35, 9.5));
  out.water.push_back(water::sheetF({-3.2, y + 4.2, 0.6}, {-2.4, y + 4.2, 0.6}, 0.2, 5));
  out.water.push_back(water::sheetF({2.4, y + 4.6, 0.6}, {3.2, y + 4.6, 0.6}, 0.2, 5.4));
  out.water.push_back(water::splashF({0, y - 0.4, 0.8}, 2.2));
}

// bois.ts:62 — LA PETITE CASCADE
inline void petiteCascade(MeshBuilder& out, const Fit& fit) {
  using namespace bois_ts;
  const double y = fit.grade.value_or(0);
  pile(out, y, {
    {-7, -0.4, 1, 2, 1.1, 1.5}, {-4.4, -0.2, 1.3, 2, 1.5, 1.7}, {-2.2, 0.4, 1.6, 1.6, 1.8, 1.5}, {2.2, 0.4, 1.6, 1.7, 1.9, 1.5}, {4.5, -0.2, 1.3, 2, 1.5, 1.7}, {7.2, -0.4, 0.9, 2.1, 1.1, 1.5},
    {-1.7, 2, 2.9, 1.3, 1.1, 1.2}, {1.7, 2.1, 2.9, 1.3, 1.1, 1.2}, {-2.8, -0.4, -0.8, 1.1, 0.7, 1}, {2.6, -0.4, -1, 1, 0.6, 0.9},
  });
  bois_ts::block(out, -0.85, 0.85, 1.4, 3.4, y + 2.1, y + 2.3, shade(SAND, 0.6));
  out.water.push_back(water::sheetF({-0.8, y + 2.3, 1.4}, {0.8, y + 2.3, 1.4}, 0.25, 3.5));  // :65
  out.water.push_back(water::splashF({0, y - 0.5, 0.6}, 1.2));
}

// bois.ts:77 — LE CHALET DES ILES: stone ground floor, timber first floor, galleries, broad shingled gables
inline void chaletDesIles(MeshBuilder& out, const Fit& fit) {
  using namespace bois_ts;
  const double y = fit.grade.value_or(0), HX = jsMin(11, fit.hx), HZ = jsMin(9, fit.hz);
  const Rgb STONE = hex("#9d9078"), WOOD = hex("#5e4029"), DEEP = hex("#3b2819"), ROOF = hex("#6b6459"), CREAM = hex("#b8ab8c"), GLASS{0.13, 0.15, 0.16};
  const double wood = surfaceTag("planks"), stone = surfaceTag("rock");
  bois_ts::block(out, -HX, HX, -HZ, HZ, y, y + 3.4, STONE, stone);
  bois_ts::block(out, -HX, HX, -HZ, HZ, y + 3.4, y + 6.6, WOOD, wood);
  for (double s : {-1.0, 1.0}) {
    const double z = s * HZ;
    const Face f = s < 0 ? Face::mz : Face::pz;
    for (double x = -HX + 1.6; x < HX - 1; x += 3.2) {
      rectOn(out, f, z, x - 0.8, x + 0.8, y + 0.7, y + 2.8, GLASS, 0.05);
      rectOn(out, f, z, x - 1, x + 1, y + 2.8, y + 3.05, CREAM, 0.08);
      rectOn(out, f, z, x - 0.6, x + 0.6, y + 4, y + 6, GLASS, 0.05);
      rectOn(out, f, z, x - 1.05, x - 0.6, y + 4, y + 6, hex("#7f8b63"), 0.07);
      rectOn(out, f, z, x + 0.6, x + 1.05, y + 4, y + 6, hex("#7f8b63"), 0.07);
    }
    // bois.ts:92 — the gallery on its brackets, posts and rail
    bois_ts::block(out, -HX - 1.2, HX + 1.2, jsMin(z, z + s * 1.3), jsMax(z, z + s * 1.3), y + 3.4, y + 3.6, DEEP, wood);
    for (double x = -HX - 1; x <= HX + 1; x += 1.05) bois_ts::block(out, x - 0.05, x + 0.05, z + s * 1.2 - 0.05, z + s * 1.2 + 0.05, y + 3.6, y + 4.5, CREAM, wood);
    bois_ts::block(out, -HX - 1.2, HX + 1.2, z + s * 1.2 - 0.07, z + s * 1.2 + 0.07, y + 4.45, y + 4.6, WOOD, wood);
    for (double x = -HX - 1; x <= HX + 1; x += 4.2) bois_ts::block(out, x - 0.1, x + 0.1, z + s * 1.2 - 0.1, z + s * 1.2 + 0.1, y + 3.6, y + 6.7, DEEP, wood);
  }
  // bois.ts:98 — the long roof, ridge along x, eaves far out, its gables in timber, and a cross-gable to the landing
  roof(out, -HX - 1.8, HX + 1.8, -HZ - 2.2, HZ + 2.2, y + 6.6, 5, 0, HZ + 2.2, ROOF);
  for (double s : {-1.0, 1.0}) {
    const double x = s * (HX + 1.4), dz = HZ + 1.5;
    const Face f = s < 0 ? Face::mx : Face::px;
    for (int k = 0; k < 6; k++) {
      const double t0 = (double)k / 6, t1 = (double)(k + 1) / 6;
      slabOn(out, f, x, -dz * (1 - t0), dz * (1 - t0), y + 6.6 + t0 * 4.6, y + 6.6 + t1 * 4.6, 0.04, k % 2 ? WOOD : shade(WOOD, 0.8));
    }
    rectOn(out, f, x, -1.2, 1.2, y + 7.2, y + 9, GLASS, 0.1);
    bois_ts::block(out, jsMin(x, s * HX), jsMax(x, s * HX), -HZ, HZ, y + 3.4, y + 6.6, WOOD, wood);
  }
  roof(out, -3.4, 3.4, -HZ - 1.6, 0, y + 6.6, 4, 3.4, 0, shade(ROOF, 0.95));
  rectOn(out, Face::mz, -HZ - 1.45, -1.7, 1.7, y + 6.8, y + 8.2, GLASS, 0.03);
}

// bois.ts:116 — LE KIOSQUE DE L'EMPEREUR: eight rustic posts under a bell of a roof
inline void kiosqueEmpereur(MeshBuilder& out, const Fit& fit) {
  using namespace bois_ts;
  const double y = fit.grade.value_or(0), r = 3.2;
  const Rgb W = hex("#4f3a28"), ROOF = hex("#5d6668"), S = hex("#9c9280");
  const double planks = surfaceTag("planks"), metal = surfaceTag("metal");
  prism(out, 0, 0, y - 0.3, y + 0.5, r + 0.5, 8, S, surfaceTag("rock"));
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2, x = jsCos(a) * r, z = jsSin(a) * r;
    prism(out, x, z, y + 0.5, y + 3.3, 0.13, 6, W, planks);
    const double b = ((double)(i + 1) / 8) * M_PI * 2, x1 = jsCos(b) * r, z1 = jsSin(b) * r;
    strut(out, V3{x, y + 3.3, z}, V3{x1, y + 3.3, z1}, 0.16, 0.22, W, planks, false);
    strut(out, V3{x, y + 1.3, z}, V3{x1, y + 1.3, z1}, 0.05, 0.05, W, planks, false);
    strut(out, V3{x, y + 2.7, z}, V3{(x + x1) / 2, y + 3.25, (z + z1) / 2}, 0.05, 0.05, W, planks, false);
    strut(out, V3{x1, y + 2.7, z1}, V3{(x + x1) / 2, y + 3.25, (z + z1) / 2}, 0.05, 0.05, W, planks, false);
  }
  prism(out, 0, 0, y + 3.45, y + 4.5, r + 0.7, 8, ROOF, metal, 1.8);
  prism(out, 0, 0, y + 4.5, y + 5.4, 1.8, 8, shade(ROOF, 0.94), metal, 0.5);
  prism(out, 0, 0, y + 5.4, y + 6.2, 0.1, 5, hex("#a98b3a"), metal, 0.03);
}

// bois.ts:138 — the TEMPLE AND THE GROTTO OF THE ILE DE REUILLY: a round temple of eight Doric columns under a low dome, on a crag
inline void daumesnilTemple(MeshBuilder& out, const Fit& fit) {
  using namespace bois_ts;
  const double y = fit.grade.value_or(0), top = y + 6.4;
  const Rgb S = hex("#b6ad98"), T = shade(S, 1.05), LEAD = hex("#5e686c");
  std::vector<Rock> rocks;
  for (int c = 0; c < 4; c++) {
    const double R = 8.4 - c * 1.7;
    const int n = 11 - c * 2;
    for (int i = 0; i < n; i++) {
      const double a = ((double)i / n) * M_PI * 2 + c * 0.4, x = jsCos(a) * R, z = jsSin(a) * R;
      // bois.ts:144 — a gap for the grotto's mouth, on -z
      if (c < 2 && z < -R * 0.7 && std::abs(x) < 2.8) continue;
      rocks.push_back({x, -0.4 + c * 1.7, z, 2.3 - c * 0.15, 1.8, 2.1 - c * 0.15});
    }
  }
  bois_ts::block(out, -3.2, 3.2, -6.6, 0, y - 0.6, y + 3.6, DARK);
  archOn(out, Face::mz, -6.65, 0, y - 0.6, 4, 4, hex("#0b0a09"), 0.02);
  pile(out, y, rocks, hex("#847a68"));
  prism(out, 0, 0, y + 2, top, 4.4, 14, shade(SAND, 0.82), surfaceTag("rock"), 3.9);
  // bois.ts:152 — the steps, round the back, are hidden; the temple
  const double r = 3.1;
  prism(out, 0, 0, top, top + 0.3, r + 0.8, 16, shade(S, 0.92), surfaceTag("ashlar"));
  prism(out, 0, 0, top + 0.3, top + 0.6, r + 0.5, 16, S, surfaceTag("ashlar"));
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2, x = jsCos(a) * r, z = jsSin(a) * r;
    prism(out, x, z, top + 0.6, top + 4.3, 0.3, 8, S, surfaceTag("ashlar"), 0.24);
    prism(out, x, z, top + 4.3, top + 4.5, 0.38, 8, T, surfaceTag("ashlar"));
  }
  prism(out, 0, 0, top + 4.5, top + 5.3, r + 0.5, 16, T, surfaceTag("ashlar"));
  prism(out, 0, 0, top + 5.3, top + 5.5, r + 0.7, 16, shade(T, 1.03), surfaceTag("ashlar"));
  const Rgb ribs = shade(LEAD, 0.85);
  dome(out, 0, 0, top + 5.5, r + 0.3, 2, LEAD, 12, &ribs);
  prism(out, 0, 0, top + 7.4, top + 8, 0.4, 8, S, surfaceTag("ashlar"), 0.1);
  out.water.push_back(water::sheetF({-1.4, y + 3.6, -6.6}, {1.4, y + 3.6, -6.6}, 0.2, 4.6));  // :165 the water out of the grotto
  out.water.push_back(water::splashF({0, y - 0.8, -7.6}, 1.6));
}

// bois.ts:179 — LA TOUR AUX FIGURES (Dubuffet): a stack of bulging lobes painted in the Hourloupe's cells
inline void tourAuxFigures(MeshBuilder& out, const Fit& fit) {
  using namespace bois_ts;
  const double y = fit.grade.value_or(0), tag = 0;
  auto lobe = [&](double cx, double cz, double y0, double y1, double r, double seed) {
    const int lon = 14, lat = 10;
    auto P = [&](int i, int j) -> V3 {
      const double a = ((double)(i % lon) / lon) * M_PI * 2, t = (double)j / lat;
      // bois.ts:184 — a bulging shape, flattened at its foot, pinched at its waist
      const double prof = std::pow(jsSin(jsMin(0.97, t * 0.94 + 0.03) * M_PI), 0.55);
      const double m = prof * (1 + (hash(i % lon, j + seed) - 0.5) * 0.14);
      return V3{cx + jsCos(a) * r * m, y0 + t * (y1 - y0), cz + jsSin(a) * r * m};
    };
    for (int j = 0; j < lat; j++) {
      for (int i = 0; i < lon; i++) {
        const V3 a = P(i, j), b = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1);
        const double ang = (((double)i + 0.5) / lon) * M_PI * 2;
        const double ny = (r * (jsHypot({a[0] - cx, a[2] - cz}) - jsHypot({d[0] - cx, d[2] - cz}))) / jsMax(1, (y1 - y0) / lat * r);
        const double u = (((double)i + 0.5) / lon) * M_PI * 2 * r, v = y0 + ((double)j + 0.5) / lat * (y1 - y0);
        out.quad({{a, d, c, b}}, V3{jsCos(ang), jsMax(-0.5, jsMin(1, ny * 0.4)), jsSin(ang)}, UV, hourloupe(u, v, seed), tag);
      }
    }
  };
  lobe(0, 0, y, y + 15, 7, 1);
  lobe(3.6, 2.6, y + 3, y + 13, 4.8, 2);
  lobe(-3.8, 1.8, y + 1, y + 12, 4.6, 3);
  lobe(-1, -3.8, y + 2, y + 14, 4.8, 4);
  lobe(0.6, 0.2, y + 12, y + 21, 4.6, 5);
  lobe(-1.8, -0.8, y + 15, y + 24, 2.8, 6);
  lobe(2.2, 1, y + 16, y + 22.5, 2.5, 7);
}

// bois.ts:211 — LE CHATEAU ROTHSCHILD: Louis XVI in pale stone, the wrecked shell, four corner pavilions
inline void rothschildChateau(MeshBuilder& out, const Fit& fit) {
  using namespace bois_ts;
  const double y = fit.grade.value_or(0), HX = jsMin(28.5, fit.hx), HZ = jsMin(13, fit.hz);
  const palaces::Pal p = palette("#b8ae98", "#a8a69e");
  const Rgb S = p.stone, T = p.trim;
  const double tag = surfaceTag("ashlar");
  const Rgb VOID{0.07, 0.07, 0.08};
  const double E = y + 14.5, P = 7;
  bois_ts::block(out, -HX - 2, HX + 2, -HZ - 2, HZ + 2, y - 1, y + 0.5, shade(S, 0.82), tag);
  bois_ts::block(out, -HX + P, HX - P, -HZ + 1, HZ - 1, y, E - 1, S, tag);
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) {
    const double x0 = sx < 0 ? -HX : HX - P, z0 = sz < 0 ? -HZ : HZ - 8;
    bois_ts::block(out, x0, x0 + P, z0, z0 + 8, y, E + 1, S, tag);
    bois_ts::block(out, x0 - 0.3, x0 + P + 0.3, z0 - 0.3, z0 + 8.3, E + 0.2, E + 1, T, tag);
    roof(out, x0, x0 + P, z0, z0 + 8, E + 1, 3, 2.2, 2.2, p.slate);
  }
  for (const Face f : {Face::mz, Face::pz}) {
    const double z = f == Face::mz ? -HZ + 1 : HZ - 1;
    const double zp = f == Face::mz ? -HZ : HZ;
    // bois.ts:228 — the long fronts: bays of tall French windows, arched on the ground floor
    for (double x = -HX + P + 2; x < HX - P - 1; x += 3.8) {
      archOn(out, f, z, x, y + 1, 1.9, 5.4, VOID, 0.06);
      rectOn(out, f, z, x - 1, x + 1, y + 7.6, y + 12, T, 0.04);
      rectOn(out, f, z, x - 0.8, x + 0.8, y + 7.8, y + 11.8, VOID, 0.07);
    }
    slabOn(out, f, z, -HX + P, HX - P, y + 6.7, y + 7.1, 0.2, T);
    slabOn(out, f, z, -HX + P, HX - P, E - 1, E - 0.3, 0.45, T);
    // bois.ts:236 — and the pavilions'
    for (double cx : {-HX + P / 2, HX - P / 2}) {
      for (double dx : {-1.7, 1.7}) {
        archOn(out, f, zp, cx + dx, y + 1, 1.7, 5, VOID, 0.06);
        rectOn(out, f, zp, cx + dx - 0.75, cx + dx + 0.75, y + 7.8, y + 11.8, VOID, 0.06);
      }
      slabOn(out, f, zp, cx - P / 2, cx + P / 2, y + 6.7, y + 7.1, 0.2, T);
      for (double dx : {-3.2, 3.2}) slabOn(out, f, zp, cx + dx - 0.3, cx + dx + 0.3, y + 0.5, E, 0.14, T);
    }
  }
  for (double s : {-1.0, 1.0}) for (double z = -HZ + 1.5; z < HZ - 1; z += 3.6) {
    const Face f = s < 0 ? Face::mx : Face::px;
    archOn(out, f, s * HX, z, y + 1, 1.7, 5, VOID, 0.06);
    rectOn(out, f, s * HX, z - 0.75, z + 0.75, y + 7.8, y + 11.8, VOID, 0.06);
  }
  // bois.ts:248 — the balustrade along the long fronts, and the protective roof
  for (double z : {-HZ + 1, HZ - 1}) {
    bois_ts::block(out, -HX + P, HX - P, z - 0.2, z + 0.2, E - 0.3, E + 0.6, T, tag);
    for (double x = -HX + P + 0.4; x < HX - P; x += 0.9) bois_ts::block(out, x - 0.08, x + 0.08, z - 0.08, z + 0.08, E + 0.6, E + 1.2, T, tag);
    bois_ts::block(out, -HX + P, HX - P, z - 0.22, z + 0.22, E + 1.2, E + 1.4, T, tag);
  }
  roof(out, -HX + P - 0.4, HX - P + 0.4, -HZ + 1, HZ - 1, E - 0.2, 3.6, 0, HZ - 1, hex("#a6a59e"));
}

// bois.ts:259 — THE ROCKS AT THE HEAD OF THE ROTHSCHILD LAKE
inline void rothschildRocks(MeshBuilder& out, const Fit& fit) {
  using namespace bois_ts;
  const double y = fit.grade.value_or(0);
  pile(out, y, {
    {-6, -0.3, 0.4, 2, 1.2, 1.6}, {-3.4, 0, 1, 2.2, 1.6, 1.8}, {-0.8, 0.5, 1.6, 2, 2, 1.8}, {2, 0.5, 1.5, 2, 2.1, 1.7}, {4.6, 0, 0.9, 2.2, 1.5, 1.7}, {7, -0.3, 0.3, 1.8, 1, 1.5},
    {-1.8, 2.6, 2.8, 1.5, 1.2, 1.4}, {1.4, 2.7, 2.8, 1.6, 1.3, 1.4}, {-4.6, -0.4, -1.1, 1.2, 0.7, 1}, {4, -0.4, -1.1, 1.3, 0.7, 1},
  }, hex("#6e6a5e"));
}

}  // namespace geo
