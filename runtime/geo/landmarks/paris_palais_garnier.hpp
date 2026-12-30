// landmarks/paris/palais-garnier.ts — palaisGarnier (row 44 of docs/archive/runtime/LANDMARKS-50.md). Line-by-line port; `// palais-garnier.ts:N` tags.
// Side channels: the frieze words are real sign() calls (signage.hpp). TS `F` (the front plane) is `Fz` here: `F` is the Face alias.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <utility>
#include <vector>
#include "column.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_minor_sculpt.hpp"
#include "paris_palaces_common.hpp"
#include "signage.hpp"
#include "../js_trig.hpp"

namespace geo {

namespace palais_garnier_ts {
using namespace palaces;       // paris_palaces_common.hpp: Pal, palette, arcade, archRing, balustrade, range, rectOn, slabOn, fitted
using namespace minor_sculpt;  // paris_minor_sculpt.hpp: Relief, Pose, Skirt, figure, beast, BeastOpts
inline constexpr double PI = 3.141592653589793;
// palais-garnier.ts:18-33
inline constexpr double HX = 30;
inline constexpr double HZ = 66.5;
inline const Rgb STONE = hex("#c5bba5");
inline const Rgb TRIM = shade(STONE, 1.06);
inline const Rgb BAND = shade(STONE, 0.88);
inline const Rgb DEEP = shade(STONE, 0.66);
inline const Rgb ROSE = hex("#b99681");
inline const Rgb GOLD{0.72, 0.54, 0.17};
inline const Rgb COPPER = hex("#7fa78f");
inline const Rgb RIB = hex("#a5c2ad");
inline const Rgb VERD = hex("#5f8d7f");
inline const Rgb GLASS{0.13, 0.13, 0.14};
inline const Rgb LEAD = hex("#7c8588");
inline const std::array<std::array<double, 2>, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline const double copper = surfaceTag("copper");
inline const double plain = surfaceTag("stucco");
// palais-garnier.ts:34 const P: Pal = { ...palette(...), stone, trim, deep }
inline Pal makeP() {
  Pal p = palette("#c5bba5", "#5b6367");
  p.stone = STONE;
  p.trim = TRIM;
  p.deep = BAND;
  return p;
}
inline const Pal P = makeP();

// palais-garnier.ts:36-41
inline const double Fz = -HZ;        // the plane of the front
inline const double GROUND = 11;     // the ground floor's cornice
inline const double CAP = 23;        // the great columns' heads
inline const double FRIEZE = 24.8;
inline const double ATTIC = 32.3;
inline const double CREST = 33.7;

// palais-garnier.ts:44-46 the great pairs' axes and the seven bays
inline const std::vector<double> PAIRS = {-30.5, -21.9, -12.3, -4.1, 4.2, 12.4, 21.9, 30.4};
inline const std::vector<double> BAYS = {-26.2, -8.2, 0, 8.2, -17.1, 17.1, 26.2};

// palais-garnier.ts:48 A standing group of the gilded kind: a winged figure with its arms up, two more at her feet.
inline void gilded(MeshBuilder& q, double x, double y, double z, double side) {
  Relief r(q, x, y, z - 0.9, GOLD, 0.6);
  // a core, so that it has a back from the Rue Auber
  prism(q, x, z, y + 0.3, y + 5.6, 1.3, 8, shade(GOLD, 0.92), plain, 0.6);
  figure(r, Pose{.hip = V{0, 3.7, 0.5}, .chest = V{0.1, 5.05, 0.5}, .head = V{0.15, 6.15, 0.5},
                 .armL = std::array<V, 2>{V{-0.85, 6.1, 0.55}, V{-1.15, 7.6, 0.6}},
                 .armR = std::array<V, 2>{V{0.95, 6.2, 0.55}, V{1.1, 7.7, 0.6}}, .k = 0.52,
                 .skirt = Skirt{V{0.0, 0.5, 0.55}, 1.0}});
  for (const double s : {-1.0, 1.0}) r.wing(V{s * 0.55, 5.5, 0.2}, s > 0 ? 0.9 : 2.25, s > 0 ? 0.7 : 2.45, 2.9, 6);
  // the seated figures at her feet, the one on the outside taller, as the photograph has them
  figure(r, Pose{.hip = V{-side * 1.8, 1.3, 0.9}, .chest = V{-side * 1.9, 2.4, 0.9}, .head = V{-side * 1.95, 3.3, 0.9},
                 .armL = std::array<V, 2>{V{-side * 2.5, 2.2, 1}, V{-side * 2.2, 3.0, 1.1}},
                 .legL = std::array<V, 2>{V{-side * 1.3, 1.1, 1.3}, V{-side * 1.5, 0.05, 1.4}},
                 .legR = std::array<V, 2>{V{-side * 2.4, 1.1, 1.3}, V{-side * 2.5, 0.05, 1.4}}, .k = 0.42});
  figure(r, Pose{.hip = V{side * 1.8, 1.3, 0.9}, .chest = V{side * 1.85, 2.4, 0.9}, .head = V{side * 1.9, 3.3, 0.9},
                 .armR = std::array<V, 2>{V{side * 2.5, 2.2, 1}, V{side * 2.3, 1.4, 1.1}},
                 .legL = std::array<V, 2>{V{side * 1.3, 1.1, 1.3}, V{side * 1.5, 0.05, 1.4}},
                 .legR = std::array<V, 2>{V{side * 2.4, 1.1, 1.3}, V{side * 2.5, 0.05, 1.4}}, .k = 0.42});
}

// palais-garnier.ts:75 A group on a ground-floor pier (La Danse and its three fellows): massed, not read off its photograph.
inline void pierGroup(MeshBuilder& q, double x, int seed) {
  block(q, x - 1.9, x + 1.9, Fz - 2.2, Fz, 0, 2.2, TRIM);
  block(q, x - 2.1, x + 2.1, Fz - 2.4, Fz, 2.2, 2.55, BAND);
  Relief r(q, x, 2.55, Fz - 1.0, shade(STONE, 1.08), 1.2);
  const double a = seed % 2 ? 1 : -1;
  figure(r, Pose{.hip = V{0, 2.2, 0.5}, .chest = V{a * 0.2, 3.55, 0.55}, .head = V{a * 0.35, 4.65, 0.55},
                 .armL = std::array<V, 2>{V{-1.05, 3.5, 0.6}, V{-1.5, 4.5, 0.6}},
                 .armR = std::array<V, 2>{V{1.05, 3.55, 0.6}, V{1.5, 4.5, 0.6}},
                 .legL = std::array<V, 2>{V{-0.45, 1.1, 0.6}, V{-0.75, 0.05, 0.7}},
                 .legR = std::array<V, 2>{V{0.45, 1.1, 0.6}, V{0.8, 0.05, 0.7}}, .k = 0.78});
  for (const double s : {-1.0, 1.0}) {
    figure(r, Pose{.hip = V{s * 1.35, 1.7, 0.45}, .chest = V{s * 1.3, 2.75, 0.45}, .head = V{s * 1.3, 3.55, 0.45},
                   .armL = std::array<V, 2>{V{s * 0.85, 2.7, 0.6}, V{s * 0.55, 3.2, 0.7}},
                   .legL = std::array<V, 2>{V{s * 0.95, 0.85, 0.65}, V{s * 0.9, 0.05, 0.75}},
                   .legR = std::array<V, 2>{V{s * 1.35, 0.85, 0.65}, V{s * 1.5, 0.05, 0.75}}, .k = 0.62});
  }
}

// palais-garnier.ts:91 The front, with what stands on it.
inline void front(MeshBuilder& q) {
  // the steps, the width of the front (the aerial: 8 m of them), up to the ground floor
  for (int i = 0; i < 8; i++) block(q, -36, 36, Fz - 8.5 + i, Fz + 0.2, 0, 0.2 + i * 0.2, shade(STONE, 0.86 + i * 0.012));
  const double Y0 = 1.6;

  // the ground floor: the arcade, cut true, and the avant-corps a metre proud of it
  const double hArch = 8.4;
  const double w = 4.5;
  const std::vector<double> middle = {-16.4, -8.2, 0, 8.2, 16.4};
  arcade(q, Fz, -19.4, 19.4, Y0, GROUND, middle, w, hArch, 1.6, STONE, DEEP, GLASS);
  for (const double s : {-1.0, 1.0}) {
    const double x0 = s > 0 ? 19.4 : -33;
    const double x1 = s > 0 ? 33 : -19.4;
    arcade(q, Fz - 1, x0, x1, Y0, GROUND, {s * 26.2}, w, hArch, 2.6, STONE, DEEP, GLASS);
    // the returns
    q.quad({{{x0, Y0, Fz}, {x0, Y0, Fz - 1}, {x0, GROUND, Fz - 1}, {x0, GROUND, Fz}}}, V{s > 0 ? -1.0 : 1.0, 0, 0}, UV, shade(STONE, 0.94), FIXED);
    q.quad({{{x1, Y0, Fz}, {x1, Y0, Fz - 1}, {x1, GROUND, Fz - 1}, {x1, GROUND, Fz}}}, V{s, 0, 0}, UV, shade(STONE, 0.94), FIXED);
  }
  std::vector<double> archCentres = middle;
  archCentres.push_back(-26.2);
  archCentres.push_back(26.2);
  for (const double c : archCentres) {
    const double z = std::fabs(c) > 20 ? Fz - 1 : Fz;
    archRing(q, z, c, Y0 + hArch - w / 2, w / 2, w / 2 + 0.42, 0.2, TRIM, BAND);
    // the iron grilles in the arches' feet (the photograph's dark bars with a gold line)
    block(q, c - w / 2, c + w / 2, z + 0.25, z + 0.32, Y0, Y0 + 2.1, shade(GLASS, 1.6));
    block(q, c - w / 2, c + w / 2, z + 0.22, z + 0.34, Y0 + 2.1, Y0 + 2.2, GOLD);
  }
  // the rusticated piers' courses
  for (double y = Y0 + 0.9; y < GROUND - 3.6; y += 0.9) {
    for (const double c : {-12.3, -4.1, 4.1, 12.3}) block(q, c - 1.85, c + 1.85, Fz - 0.05, Fz, y - 0.04, y + 0.04, BAND);
  }
  // the roundels over the piers and the seated statues under them
  Relief rr(q, 0, 0, Fz - 0.02, TRIM, 0.4);
  for (const double c : {-12.3, -4.1, 4.1, 12.3}) {
    rr.disc(V{c, 8.5, 0.02}, 1.0, 0.28, 10);
    rr.lump(V{c, 8.5, 0.28}, 0.42, 0.5, 0.2, 4, true, 2);
    block(q, c - 0.8, c + 0.8, Fz - 1.3, Fz, Y0, Y0 + 1.4, TRIM);
    Relief fig(q, c, Y0 + 1.4, Fz - 0.8, shade(STONE, 1.05), 0.8);
    figure(fig, Pose{.hip = V{0, 0.95, 0.25}, .chest = V{0, 1.85, 0.25}, .head = V{0, 2.5, 0.25},
                     .armL = std::array<V, 2>{V{-0.45, 1.75, 0.3}, V{-0.3, 2.25, 0.35}},
                     .legL = std::array<V, 2>{V{-0.3, 0.5, 0.3}, V{-0.35, 0.03, 0.35}},
                     .legR = std::array<V, 2>{V{0.3, 0.5, 0.3}, V{0.35, 0.03, 0.35}}, .k = 0.48});
  }
  // the four groups
  pierGroup(q, -31, 0);
  pierGroup(q, -21.4, 1);
  pierGroup(q, 21.4, 2);
  pierGroup(q, 31, 3);

  // the ground floor's cornice
  block(q, -19.6, 19.6, Fz - 0.5, Fz + 0.4, GROUND - 0.3, GROUND + 0.2, TRIM);
  for (const double s : {-1.0, 1.0}) block(q, s > 0 ? 19.2 : -33.5, s > 0 ? 33.5 : -19.2, Fz - 1.5, Fz + 0.4, GROUND - 0.3, GROUND + 0.2, TRIM);

  // the loggia: the back wall, the windows, the balconies, the small columns and the oculi
  const double LZ = Fz + 2.6;
  block(q, -33, 33, LZ, LZ + 1, GROUND, CAP, BAND);
  block(q, -33.5, 33.5, Fz - 0.4, LZ, GROUND + 0.2, GROUND + 0.45, shade(STONE, 0.8));
  for (const double c : BAYS) {
    const bool isAvant = std::fabs(c) > 20;
    const double hw = isAvant ? 3.1 : 2.75;
    // the dark window between its small columns
    rectOn(q, Face::mz, LZ, c - hw * 0.72, c + hw * 0.72, GROUND + 0.5, 18.3, GLASS, 0.05);
    for (const double s : {-1.0, 0.0, 1.0}) block(q, c + s * hw * 0.3 - 0.05, c + s * hw * 0.3 + 0.05, LZ - 0.12, LZ - 0.04, GROUND + 0.5, 18.3, shade(GLASS, 2));
    block(q, c - hw * 0.72, c + hw * 0.72, LZ - 0.12, LZ - 0.04, 15.2, 15.32, shade(GLASS, 2));
    for (const double s : {-1.0, 1.0}) {
      classicalColumn(q, c + s * hw * 0.82, LZ - 0.6, GROUND + 0.5, 18.2, 0.27, ROSE, ColumnOpts{.order = ColumnOrder::ionic, .tier = ColumnTier::mid, .tag = plain, .trim = TRIM});
    }
    // their lintel, and the panel over it with the oculus and its gilt bust
    block(q, c - hw - 0.1, c + hw + 0.1, LZ - 0.8, LZ, 18.2, 18.75, TRIM);
    Relief R(q, c, 0, LZ - 0.02, TRIM, 0.4);
    R.disc(V{0, 20.8, 0}, 1.25, 0.34, 10);
    prism(q, c, LZ - 0.32, 20.8 - 0.75, 20.8 + 0.75, 0.75, 8, GLASS, FIXED);
    R.lump(V{0, 20.85, 0.5}, 0.33, 0.45, 0.25, 4, true, 2);
    Relief B(q, c, 0, LZ - 0.5, GOLD, 0.4);
    B.lump(V{0, 20.95, 0.2}, 0.3, 0.4, 0.22, 5, true, 2);
    B.lump(V{0, 20.35, 0.2}, 0.48, 0.28, 0.22, 4, true, 2);
    // the balcony, at the line of the great plinths, with its balusters
    const double bz = isAvant ? Fz - 0.6 : Fz + 0.4;
    SideOpts so;
    so.sides = std::vector<Face>{Face::mz};
    so.h = 1.15;
    balustrade(q, c - hw + 0.4, c + hw - 0.4, bz, bz + 0.2, GROUND + 0.45, P, so);
  }
  // the great columns, in pairs, on their plinths
  for (const double p : PAIRS) {
    const bool avant = std::fabs(p) > 20;
    const double z = (avant ? Fz - 1 : Fz) + 0.15;
    block(q, p - 1.62, p + 1.62, z - 0.75, z + 0.75, GROUND + 0.2, GROUND + 1.25, TRIM);
    for (const double s : {-1.0, 1.0})
      classicalColumn(q, p + s * 0.82, z, GROUND + 1.25, CAP, 0.55, shade(STONE, 1.1), ColumnOpts{.order = ColumnOrder::corinthian, .tier = ColumnTier::near, .tag = plain, .trim = TRIM});
  }

  // the entablature and the frieze: its marble band and its words
  block(q, -19.4, 19.4, Fz - 0.55, LZ, CAP, FRIEZE, TRIM);
  for (const double s : {-1.0, 1.0}) block(q, s > 0 ? 19.4 : -33.4, s > 0 ? 33.4 : -19.4, Fz - 1.55, LZ, CAP, FRIEZE, TRIM);
  block(q, -19.4, 19.4, Fz - 0.7, Fz, CAP + 0.25, CAP + 0.95, hex("#8c6a4a"));
  const auto word = [&](const char* text, double x, double wd, double z) {  // palais-garnier.ts:177
    SignSpec sp; sp.type = "flat"; sp.text = text; sp.h = 0.5; sp.w = wd; sp.face = "roman"; sp.colour = GOLD; sp.tracking = 0.2; sp.lit = "none";
    sign(q, sp, signPoint(x, CAP + 0.35, z, SIGN_PI));
  };
  word("ACAD\u00c9MIE NATIONALE DE MUSIQUE", 0, 22, Fz - 0.74);
  for (const double s : {-1.0, 1.0}) {
    block(q, s > 0 ? 21 : -32, s > 0 ? 32 : -21, Fz - 1.7, Fz, CAP + 0.25, CAP + 0.95, hex("#8c6a4a"));
    word(s < 0 ? "CHOR\u00c9GRAPHIE" : "PO\u00c9SIE LYRIQUE", s * 26.4, 8.4, Fz - 1.74);
  }
  block(q, -19.6, 19.6, Fz - 0.9, LZ, FRIEZE - 0.2, FRIEZE + 0.3, shade(STONE, 1.08));

  // the attic: the medallions and the high reliefs between them
  block(q, -19.4, 19.4, Fz, Fz + 16, FRIEZE + 0.3, ATTIC, STONE);
  Relief att(q, 0, 0, Fz - 0.02, TRIM, 0.6);
  for (int i = 0; i < 9; i++) {
    const double x = (i - 4) * 4.15;
    if (i % 2 == 0) {
      att.disc(V{x, 28.6, 0.02}, 1.5, 0.3, 12);
      att.disc(V{x, 28.6, 0.28}, 0.8, 0.22, 8);
    } else {
      block(q, x - 0.8, x + 0.8, Fz - 0.35, Fz, FRIEZE + 0.3, FRIEZE + 0.9, TRIM);
      figure(att, Pose{.hip = V{x, 28.2, 0.35}, .chest = V{x + 0.1, 29.45, 0.4}, .head = V{x + 0.1, 30.4, 0.4},
                       .armL = std::array<V, 2>{V{x - 0.7, 29.5, 0.45}, V{x - 0.6, 30.6, 0.45}},
                       .armR = std::array<V, 2>{V{x + 0.8, 29.3, 0.45}, V{x + 0.75, 28.4, 0.45}},
                       .k = 0.5, .skirt = Skirt{V{x, 25.9, 0.35}, 0.8}, .coarse = true});
    }
  }
  // the avant-corps' attics, a metre proud, and their segmental pediments on consoles
  for (const double s : {-1.0, 1.0}) {
    const double x0 = s > 0 ? 19.4 : -33;
    const double x1 = s > 0 ? 33 : -19.4;
    const double cx = s * 26.2;
    block(q, x0, x1, Fz - 1, Fz + 16, FRIEZE + 0.3, ATTIC, STONE);
    const double yb = FRIEZE + 0.9;
    const double span = (x1 - x0) / 2 - 0.3;
    const double rise = 3.6;
    const int n = 14;
    const Rgb tym = shade(STONE, 0.92);
    const Rgb mould = shade(STONE, 1.08);
    auto crown = [&](double u) -> double { return yb + rise * (1 - u * u); };
    for (int i = 0; i < n; i++) {
      const double u0 = -1 + (2 * i) / static_cast<double>(n), u1 = -1 + (2 * (i + 1)) / static_cast<double>(n);
      q.quad({{{cx + u0 * span, yb, Fz - 1.05}, {cx + u1 * span, yb, Fz - 1.05}, {cx + u1 * span, crown(u1), Fz - 1.05}, {cx + u0 * span, crown(u0), Fz - 1.05}}},
             V{0, 0, -1}, UV, tym, FIXED);
      // the moulding that runs round it, standing proud
      const V box0{cx + u0 * (span + 0.35), crown(u0) + 0.05, Fz - 1.6};
      const V box1{cx + u1 * (span + 0.35), crown(u1) + 0.05, Fz - 1.6};
      q.quad({{box0, box1, V{box1[0], box1[1] + 0.5, Fz - 1.6}, V{box0[0], box0[1] + 0.5, Fz - 1.6}}}, V{0, 0, -1}, UV, mould, FIXED);
      q.quad({{V{box0[0], box0[1] + 0.5, Fz - 1.6}, V{box1[0], box1[1] + 0.5, Fz - 1.6}, V{box1[0], box1[1] + 0.5, Fz - 1}, V{box0[0], box0[1] + 0.5, Fz - 1}}},
             V{0, 1, -0.1}, UV, mould, FIXED);
    }
    block(q, x0, x1, Fz - 1.65, Fz - 0.9, yb - 0.15, yb + 0.05, mould);
    // Petit's and Gruyere's reliefs: figures reclining away from a middle one
    Relief rel(q, cx, yb, Fz - 1.07, TRIM, 0.5);
    figure(rel, Pose{.hip = V{0, 0.7, 0.2}, .chest = V{0.05, 1.55, 0.24}, .head = V{0.05, 2.25, 0.25},
                     .armL = std::array<V, 2>{V{-0.5, 1.5, 0.3}, V{-0.65, 2.1, 0.3}},
                     .armR = std::array<V, 2>{V{0.55, 1.5, 0.3}, V{0.7, 2.1, 0.3}},
                     .k = 0.34, .skirt = Skirt{V{0, 0.05, 0.2}, 0.6}, .coarse = true});
    for (const double d : {-1.0, 1.0}) {
      figure(rel, Pose{.hip = V{d * 2.2, 0.55, 0.2}, .chest = V{d * 1.5, 1.05, 0.24}, .head = V{d * 1.05, 1.65, 0.25},
                       .armL = std::array<V, 2>{V{d * 2.1, 1.2, 0.3}, V{d * 2.6, 1.0, 0.3}},
                       .legL = std::array<V, 2>{V{d * 3.2, 0.5, 0.25}, V{d * 4, 0.1, 0.25}},
                       .legR = std::array<V, 2>{V{d * 3.1, 0.25, 0.25}, V{d * 3.7, 0.08, 0.25}}, .k = 0.3, .coarse = true});
    }
    block(q, cx - 0.55, cx + 0.55, Fz - 1.9, Fz - 1, crown(0) + 0.1, crown(0) + 0.95, mould);
  }

  // the crest: the cornice and its 53 gilded masks and palmettes along the top
  block(q, -33.6, 33.6, Fz - 1.8, Fz + 16.4, ATTIC - 0.2, ATTIC + 0.35, TRIM);
  block(q, -33.7, 33.7, Fz - 1.85, Fz - 1.5, ATTIC + 0.35, ATTIC + 0.6, GOLD);
  block(q, -33.7, 33.7, Fz - 1.5, Fz + 16.5, ATTIC + 0.35, ATTIC + 0.6, TRIM);
  Relief crest(q, 0, ATTIC + 0.6, Fz - 1.8, GOLD, 0.3);
  for (int i = 0; i < 53; i++) {
    const double x = -32.8 + (65.6 * i) / 52;
    crest.lump(V{x, 0.42, 0.1}, 0.52, 0.52, 0.16, 4, true, 2);
  }
  block(q, -33.3, 33.3, Fz - 1.4, Fz - 0.9, ATTIC + 0.6, CREST, shade(GOLD, 0.92));
  block(q, -33.3, 33.3, Fz - 0.9, Fz + 16.2, ATTIC + 0.6, CREST - 0.05, shade(STONE, 0.85));
  // the leads of the front block
  block(q, -33, 33, Fz - 1, Fz + 16, CREST - 0.05, CREST, LEAD);

  // Gumery's gilded Harmony and Poetry on their plinths at the avant-corps' tops
  for (const double s : {-1.0, 1.0}) {
    block(q, s * 26.2 - 4.5, s * 26.2 + 4.5, Fz - 0.6, Fz + 5.6, CREST, CREST + 0.5, TRIM);
    block(q, s * 26.2 - 3.6, s * 26.2 + 3.6, Fz, Fz + 5, CREST + 0.5, CREST + 1.6, STONE);
    gilded(q, s * 26.2, CREST + 1.6, Fz + 2.5, s);
  }
}

}  // namespace palais_garnier_ts

// palais-garnier.ts:~240 The front of the main block and the mass behind it, and the flanks, in the plan's frame.
inline void mass(MeshBuilder& q) {
  using namespace palais_garnier_ts;
  using namespace palaces;
  using namespace minor_sculpt;
  // the foyer's roof behind the front's crest, and the stair hall's: pale zinc, hipped, as the aerial has them
  roof(q, -25, 25, Fz + 13, -11, 31, 7, 13, 6, hex("#7f888b"));
  block(q, -29, 29, Fz + 16, -10, 0, 31, STONE);
  // the galleries down the flanks: two tiers of arches, a balustrade, a low slate roof
  const std::vector<palaces::Storey> storeys = {palaces::Storey{1.2, 7.2, true, 0.2}, palaces::Storey{13, 7.6, true, 0.6}};
  {
    RangeOpts o;
    o.eaves = 25;
    o.storeys = storeys;
    o.bay = 7.4;
    o.win = 3.1;
    o.faces = std::vector<Face>{Face::mx};
    o.courses = true;
    o.quoins = false;
    o.frames = true;
    o.cornice = 0.7;
    range(q, -30, -19, Fz + 16, HZ, P, o);
  }
  {
    RangeOpts o;
    o.eaves = 25;
    o.storeys = storeys;
    o.bay = 7.4;
    o.win = 3.1;
    o.faces = std::vector<Face>{Face::px};
    o.courses = true;
    o.quoins = false;
    o.frames = true;
    o.cornice = 0.7;
    range(q, 19, 30, Fz + 16, HZ, P, o);
  }
  for (const double s : {-1.0, 1.0}) {
    const double x0 = s > 0 ? 19 : -30;
    const double x1 = s > 0 ? 30 : -19;
    SideOpts so;
    so.sides = std::vector<Face>{s > 0 ? Face::px : Face::mx};
    so.h = 1;
    balustrade(q, x0, x1, Fz + 16, HZ, 25, P, so);
    roof(q, x0 + 0.4, x1 - 0.4, Fz + 16, HZ, 25, 5, (x1 - x0) / 2 - 0.4, 0.01, P.slate);
  }
  // the returns of the attic down the flanks of the front block
  for (const double s : {-1.0, 1.0}) {
    const double pl = s * 33;
    const Face fc = s > 0 ? Face::px : Face::mx;
    for (int i = 0; i < 2; i++) {
      const double zc = Fz + 3.5 + i * 7.5;
      rectOn(q, fc, pl, zc - 1.6, zc + 1.6, 12.5, 21, GLASS, 0.05);
      rectOn(q, fc, pl, zc - 1.8, zc + 1.8, 1.8, 8, GLASS, 0.05);
    }
    block(q, std::min(pl, s * 29), std::max(pl, s * 29), Fz + 2.6, Fz + 16, 0, CREST - 1.4, STONE);
  }

  // the auditorium's drum and its copper dome: 17 m in radius off the aerial, at z = 5
  const double dz = 5.2;
  const double R = 17.4;
  prism(q, 0, dz, 25, 44, R + 0.5, 32, STONE, FIXED);
  for (int i = 0; i < 16; i++) {
    const double a = (static_cast<double>(i) / 16) * PI * 2;
    box(q, jsSin(a) * (R + 0.6), 38, dz + jsCos(a) * (R + 0.6), 0.5, 5.8, 0.5, TRIM, FIXED);
  }
  prism(q, 0, dz, 43.4, 44.6, R + 1.4, 32, TRIM, FIXED);
  // the dome's skirt and the dome, low, as OSM's parts and the photograph have it
  LatheProfile prof;
  for (int i = 0; i <= 10; i++) {
    const double t = (static_cast<double>(i) / 10) * PI * 0.5;
    prof.push_back({jsCos(t) * R + 0.4, 44.6 + jsSin(t) * 7.6});
  }
  column_ts::lathe(q, 0, dz, prof, 32, COPPER, copper);
  // its ribs, 24 of them, proud and paler
  for (int i = 0; i < 24; i++) {
    const double a = (static_cast<double>(i) / 24) * PI * 2;
    const double d = 0.022;
    for (int k = 0; k < 9; k++) {
      const double t0 = (static_cast<double>(k) / 9) * PI * 0.46, t1 = (static_cast<double>(k + 1) / 9) * PI * 0.46;
      const double r0 = jsCos(t0) * R + 0.5, r1 = jsCos(t1) * R + 0.5;
      const double y0 = 44.6 + jsSin(t0) * 7.6, y1 = 44.6 + jsSin(t1) * 7.6;
      q.quad({{{jsSin(a - d) * r0, y0, dz + jsCos(a - d) * r0}, {jsSin(a + d) * r0, y0, dz + jsCos(a + d) * r0},
               {jsSin(a + d * 1.4) * r1, y1, dz + jsCos(a + d * 1.4) * r1}, {jsSin(a - d * 1.4) * r1, y1, dz + jsCos(a - d * 1.4) * r1}}},
             V{jsSin(a) * jsCos(t0), jsSin(t0), jsCos(a) * jsCos(t0)}, UV, RIB, copper);
    }
  }
  // the stone lucarnes round its foot, each with its gilt-edged oval
  for (int i = 0; i < 16; i++) {
    const double a = ((i + 0.5) / 16) * PI * 2;
    const double x = jsSin(a) * (R + 0.2);
    const double z = dz + jsCos(a) * (R + 0.2);
    box(q, x, 46.1, z, 0.8, 1.3, 0.8, TRIM, FIXED);
    prism(q, x, z, 47.4, 48.2, 0.8, 6, BAND, FIXED, 0.1);
    box(q, x * 1.035, 46.3, dz + (z - dz) * 1.035, 0.45, 0.6, 0.45, GOLD, FIXED);
  }
  // the crown: the lantern's gilt rings and palmettes
  prism(q, 0, dz, 52, 52.5, 3.8, 16, GOLD, FIXED, 3.6);
  prism(q, 0, dz, 52.5, 54, 2.6, 12, shade(COPPER, 0.8), copper, 2.2);
  prism(q, 0, dz, 54, 54.6, 2.9, 16, GOLD, FIXED, 1.4);
  for (int i = 0; i < 12; i++) {
    const double a = (static_cast<double>(i) / 12) * PI * 2;
    prism(q, jsSin(a) * 3.3, dz + jsCos(a) * 3.3, 52.4, 53.9, 0.3, 5, GOLD, FIXED, 0.06);
  }

  // the fly tower: 54 m across and 34 m deep off the aerial, its gable facing the front, the ridge at 56 m (Wikipedia; OSM says 58)
  const double SZ0 = 22.5;
  const double SZ1 = 56.5;
  const double SW = 27;
  const double EAVES = 46;
  const double RIDGE = 56;
  block(q, -SW, SW, SZ0, SZ1, 0, EAVES, STONE);
  block(q, -SW - 0.6, SW + 0.6, SZ0 - 0.6, SZ1 + 0.6, EAVES - 1.1, EAVES, TRIM);
  // the roof: ridge along z, zinc, its skylights
  roof(q, -SW - 0.3, SW + 0.3, SZ0, SZ1, EAVES, RIDGE - EAVES, SW + 0.3, 0.001, LEAD);
  for (const double s : {-1.0, 1.0}) {
    for (int i = 0; i < 5; i++) {
      const double z = SZ0 + 4 + i * 6.5;
      const double u = 0.58;
      const double y = EAVES + (RIDGE - EAVES) * (1 - u);
      q.quad({{{s * SW * (u - 0.14), y + 1.4, z}, {s * SW * (u - 0.14), y + 1.4, z + 4}, {s * SW * (u + 0.14), y - 1.4, z + 4}, {s * SW * (u + 0.14), y - 1.4, z}}},
             V{s * 0.35, 0.94, 0}, UV, shade(GLASS, 2.3), FIXED);
    }
  }
  // the gables, front and back, with their raking cornices
  for (const std::array<double, 2> zn : {std::array<double, 2>{SZ0 - 0.1, -1}, std::array<double, 2>{SZ1 + 0.1, 1}}) {
    const double z = zn[0];
    const double nz = zn[1];
    q.quad({{{-SW, EAVES, z}, {SW, EAVES, z}, {0, RIDGE, z}, {0, RIDGE, z}}}, V{0, 0, nz}, UV, STONE, FIXED);
    for (const double s : {-1.0, 1.0}) {
      const V a{s * (SW + 0.9), EAVES - 0.2, z + nz * 0.5};
      const V b{0, RIDGE + 0.2, z + nz * 0.5};
      q.quad({{a, b, V{b[0], b[1] + 0.7, b[2]}, V{a[0], a[1] + 0.7, a[2]}}}, V{0, 0, nz}, UV, TRIM, FIXED);
      q.quad({{V{a[0], a[1] + 0.7, a[2]}, V{b[0], b[1] + 0.7, b[2]}, V{b[0], b[1] + 0.7, z}, V{a[0], a[1] + 0.7, z}}}, V{s * 0.3, 0.95, 0}, UV, TRIM, FIXED);
    }
  }
  // the flanks of the tower: tall blind arches between pilasters
  for (const double s : {-1.0, 1.0}) {
    const Face fc = s > 0 ? Face::px : Face::mx;
    for (int i = 0; i < 4; i++) {
      const double z = SZ0 + 5 + i * 8;
      rectOn(q, fc, s * SW, z - 1.6, z + 1.6, 28, 40, DEEP, 0.05);
      slabOn(q, fc, s * SW, z + 3.6, z + 4.4, 26, EAVES - 1.1, 0.4, TRIM);
    }
  }
  // Millet's Apollo: the verdigris group on a pedestal over the gable's apex, the lyre held up over his head
  block(q, -2.3, 2.3, SZ0 - 2, SZ0 + 1.2, RIDGE - 1.5, RIDGE + 0.6, TRIM);
  Relief ap(q, 0, RIDGE + 0.6, SZ0 - 1, VERD, 0.9);
  prism(q, 0, SZ0, RIDGE + 0.6, RIDGE + 4.6, 1.2, 8, shade(VERD, 0.9), plain, 0.5);
  figure(ap, Pose{.hip = V{0, 2.6, 0.5}, .chest = V{0, 3.9, 0.5}, .head = V{0, 4.95, 0.5},
                  .armL = std::array<V, 2>{V{-0.95, 4.9, 0.55}, V{-0.55, 6.1, 0.55}},
                  .armR = std::array<V, 2>{V{0.95, 4.9, 0.55}, V{0.55, 6.1, 0.55}}, .k = 0.52,
                  .skirt = Skirt{V{0, 0.2, 0.4}, 0.9}});
  // (the lyre, gilded)
  Relief ly(q, 0, RIDGE + 0.6, SZ0 - 1, GOLD, 0.5);
  ly.tube(V{-0.5, 6.1, 0.65}, V{-0.65, 7.2, 0.65}, 0.09, 0.07, 3);
  ly.tube(V{0.5, 6.1, 0.65}, V{0.65, 7.2, 0.65}, 0.09, 0.07, 3);
  ly.tube(V{-0.65, 7.2, 0.65}, V{0.65, 7.2, 0.65}, 0.08, 0.08, 3);
  ly.tube(V{-0.5, 6.1, 0.65}, V{0.5, 6.1, 0.65}, 0.1, 0.1, 3);
  for (const double s : {-1.0, 1.0}) {
    figure(ap, Pose{.hip = V{s * 1.6, 1.1, 0.6}, .chest = V{s * 1.55, 2, 0.6}, .head = V{s * 1.5, 2.7, 0.6},
                    .armL = std::array<V, 2>{V{s * 1.1, 2.15, 0.65}, V{s * 0.7, 2.7, 0.65}}, .k = 0.34,
                    .skirt = Skirt{V{s * 1.7, 0.05, 0.5}, 0.6}});
  }
  // Lequesne's Pegasi on the gable's feet, one wing up
  for (const double s : {-1.0, 1.0}) {
    const double x = s * (SW - 2);
    block(q, x - 2, x + 2, SZ0 - 1, SZ0 + 1.5, EAVES, EAVES + 1, TRIM);
    Relief r(q, x, EAVES + 1, SZ0 - 0.2, VERD, 0.7, s > 0);
    BeastOpts bo;
    bo.rump = V{1.3, 2.1, 0.4};
    bo.chest = V{-0.85, 2.6, 0.4};
    bo.poll = V{-1.5, 4.0, 0.4};
    bo.muzzle = V{-2.1, 3.7, 0.4};
    bo.legs = {{V{1.25, 1.85, 0.6}, V{1.5, 0.95, 0.65}, V{1.3, 0.05, 0.65}}, {V{1.0, 1.85, 0.25}, V{1.05, 0.95, 0.25}, V{1.2, 0.05, 0.25}},
               {V{-0.9, 2.1, 0.6}, V{-1.5, 1.8, 0.65}, V{-1.25, 1.1, 0.65}}, {V{-0.7, 2.1, 0.25}, V{-0.75, 1.1, 0.25}, V{-0.85, 0.05, 0.25}}};
    bo.tail = {V{1.8, 2.5, 0.4}, V{2.3, 1.8, 0.4}, V{2.2, 1.0, 0.4}};
    bo.girth = 0.72;
    beast(r, bo);
    r.wing(V{0.1, 3.15, 0.5}, 0.9, 1.95, 3.1, 6);
  }

  // the back block: the administration's plain walls, its windows and its mansard
  const std::vector<palaces::Storey> backStoreys = {palaces::Storey{1, 3.4}, palaces::Storey{7, 3.8}, palaces::Storey{13, 3.8}, palaces::Storey{19, 2.8}};
  {
    RangeOpts o;
    o.eaves = 26;
    o.storeys = backStoreys;
    o.bay = 4;
    o.win = 1.8;
    o.faces = std::vector<Face>{Face::mx, Face::px};
    o.courses = false;
    o.frames = false;
    range(q, -27, 27, SZ1, 66.5, P, o);
  }
  {
    RangeOpts o;
    o.eaves = 26;
    o.storeys = backStoreys;
    o.bay = 4;
    o.win = 1.8;
    o.faces = std::vector<Face>{Face::pz, Face::mx, Face::px};
    o.courses = true;
    o.frames = false;
    range(q, -23, 23, 66.5, 84, P, o);
  }
  block(q, -23, 23, SZ1, 84, 25.95, 26.1, LEAD);
  roof(q, -23.5, 23.5, SZ1 + 0.4, 84.5, 26, 4, 3, 3, P.slate);

  // the two rotundas on the flanks, off the aerial at x = +-41.5, z = 7: Pavillon de l'Empereur (-x) and des Abonnes (+x)
  for (const double s : {-1.0, 1.0}) {
    const double cx = s * 41.5;
    const double cz = 7;
    block(q, s > 0 ? 29 : -41.5, s > 0 ? 41.5 : -29, cz - 13, cz + 13, 0, 17, STONE);
    block(q, s > 0 ? 29 : -41.8, s > 0 ? 41.8 : -29, cz - 13.3, cz + 13.3, 16.6, 17.4, TRIM);
    block(q, s > 0 ? 29 : -41.5, s > 0 ? 41.5 : -29, cz - 13, cz + 13, 17.4, 17.5, LEAD);
    prism(q, cx, cz, 0, 19.5, 8.6, 24, STONE, FIXED);
    prism(q, cx, cz, 19.1, 20.2, 9.1, 24, TRIM, FIXED);
    for (int i = 0; i < 10; i++) {
      const double a = ((i + 0.5) / 10) * PI * 2;
      const double x = cx + jsSin(a) * 8.64;
      const double z = cz + jsCos(a) * 8.64;
      const V n{jsSin(a), 0, jsCos(a)};
      const std::array<double, 2> t{jsCos(a), -jsSin(a)};
      auto panel = [&](double y0, double y1, double w, const Rgb& c) {
        q.quad({{{x - t[0] * w, y0, z - t[1] * w}, {x + t[0] * w, y0, z + t[1] * w}, {x + t[0] * w, y1, z + t[1] * w}, {x - t[0] * w, y1, z - t[1] * w}}}, n, UV, c, FIXED);
      };
      panel(1, 8, 1.35, GLASS);
      panel(10.5, 17, 1.25, GLASS);
      box(q, x + jsSin(a + 0.32) * 0.2, 9, z + jsCos(a + 0.32) * 0.2, 0.25, 8.6, 0.25, TRIM, FIXED);
    }
    LatheProfile pr;
    for (int i = 0; i <= 8; i++) {
      const double t = (static_cast<double>(i) / 8) * PI * 0.5;
      pr.push_back({jsCos(t) * 8.2 + 0.2, 20.2 + jsSin(t) * 5.6});
    }
    column_ts::lathe(q, cx, cz, pr, 24, COPPER, copper);
    for (int i = 0; i < 12; i++) {
      const double a = (static_cast<double>(i) / 12) * PI * 2;
      for (int k = 0; k < 5; k++) {
        const double t0 = (static_cast<double>(k) / 5) * PI * 0.46, t1 = (static_cast<double>(k + 1) / 5) * PI * 0.46;
        const double r0 = jsCos(t0) * 8.2 + 0.25, r1 = jsCos(t1) * 8.2 + 0.25;
        const double d0 = 0.03, d1 = 0.05;
        q.quad({{{cx + jsSin(a - d0) * r0, 20.2 + jsSin(t0) * 5.6, cz + jsCos(a - d0) * r0}, {cx + jsSin(a + d0) * r0, 20.2 + jsSin(t0) * 5.6, cz + jsCos(a + d0) * r0},
                 {cx + jsSin(a + d1) * r1, 20.2 + jsSin(t1) * 5.6, cz + jsCos(a + d1) * r1}, {cx + jsSin(a - d1) * r1, 20.2 + jsSin(t1) * 5.6, cz + jsCos(a - d1) * r1}}},
               V{jsSin(a) * jsCos(t0), jsSin(t0), jsCos(a) * jsCos(t0)}, UV, RIB, copper);
      }
    }
    prism(q, cx, cz, 25.7, 27.8, 1.1, 10, shade(COPPER, 0.85), copper, 0.75);
    prism(q, cx, cz, 27.8, 29.6, 0.55, 8, GOLD, FIXED, 0.04);
  }
}

// palais-garnier.ts:~433 export function palaisGarnier(out, fit): fitted(out, fit, HX, HZ, (q) => { front(q); mass(q) })
inline void palaisGarnier(MeshBuilder& out, const Fit& fit) {
  using namespace palais_garnier_ts;
  using namespace palaces;
  fitted(out, fit, HX, HZ, [](MeshBuilder& q) {
    palais_garnier_ts::front(q);
    mass(q);
  });
}

}  // namespace geo
