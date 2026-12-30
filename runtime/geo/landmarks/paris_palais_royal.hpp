// landmarks/paris/palaces/palais-royal.ts — palaisRoyal (the Palais-Royal and the Salle Richelieu). Line-by-line; `// palais-royal.ts:N`.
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
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace palais_royal_ts {

// palais-royal.ts:9-12
constexpr double FIXED_ = 0;
constexpr double HX = 71.8;
constexpr double HZ = 68.4;

// palais-royal.ts:23 OSM's outline of the palace
inline Ring PLAN() {
  return palaces::pts({
      -28.5, -35.5, -10.7, -35.2, -10.4, -62.0, -9.4, -64.1, -7.8, -65.6, -6.5, -66.0,
      10.2, -65.9, 11.5, -65.2, 11.5, -62.3, 11.7, -37.0, 12.2, -36.4, 49.9, -36.5, 50.2, -63.3, 50.5, -66.4, 52.3, -66.9, 69.2, -67.8,
      70.6, -67.2, 71.4, -64.9, 71.6, -11.6, 71.4, -5.7, 69.4, -4.2, 69.8, 1.2, 69.7, 6.3, 71.5, 7.5, 71.8, 68.4, 58.7, 68.3, 58.8, 62.3,
      45.0, 62.2, 45.0, 33.6, 46.3, 33.2, 46.6, -16.5, 42.4, -16.8, 40.7, -15.1, 21.0, -15.7, 7.3, -16.8, -13.1, -16.1, -14.7, -17.9,
      -19.2, -17.8, -19.8, 32.7, -20.4, 33.6, -20.6, 61.8, -32.1, 61.7, -32.2, 67.5, -45.5, 67.8, -44.9, 5.1, -28.5, 5.1,
  });
}

inline ColumnOpts CO(ColumnOrder order, ColumnTier tier, const Rgb& trim) {
  ColumnOpts o;
  o.order = order;
  o.tier = tier;
  o.tag = FIXED_;
  o.trim = trim;
  return o;
}

// palais-royal.ts:134 Round-headed arches down a face's ground floor, `bay` apart, deep in shadow, a cornice band over them.
inline void arcadeOn(MeshBuilder& out, const palaces::Pal& p, Face f, double plane, double t0, double t1, double bay) {
  using namespace palaces;
  const int n = (int)jsMax(1, jsRound((t1 - t0) / bay));
  const double step = (t1 - t0) / n;
  for (int k = 0; k < n; k++) archOn(out, f, plane, t0 + step * (k + 0.5), 0, step * 0.62, 5.0, shade(p.dark, 1.6), 0.13);
  slabOn(out, f, plane, t0, t1, 5.8, 6.2, 0.25, p.trim);
}

// palais-royal.ts:142 A frontispiece on a wing's end: four columns over the rusticated arcade, the entablature, a pediment with the arms.
inline void frontispiece(MeshBuilder& out, const palaces::Pal& p, Face f, double plane, double t, double w) {
  using namespace palaces;
  const double d = 1.2;
  const double z = plane - d;
  block(out, t - w / 2, t + w / 2, z, plane, 0, 17.9, p.stone);
  for (double y = 0.7; y < 6.2; y += 0.7) rectOn(out, f, z, t - w / 2, t + w / 2, y - 0.05, y + 0.05, p.deep, 0.035);
  for (const double x : {t - 3.6, t, t + 3.6}) archOn(out, f, z, x, 0, 2.4, 5.0, shade(p.dark, 1.6), 0.07);
  slabOn(out, f, z, t - w / 2 - 0.2, t + w / 2 + 0.2, 6.0, 6.6, 0.6, p.trim);
  for (const double x : {t - 5.4, t - 1.8, t + 1.8, t + 5.4}) classicalColumn(out, x, z - 0.5, 6.6, 15.6, 0.42, p.trim, CO(ColumnOrder::ionic, ColumnTier::mid, p.trim));
  for (const double x : {t - 3.6, t, t + 3.6}) {
    rectOn(out, f, z, x - 0.8, x + 0.8, 7.4, 11.0, p.glass, 0.06);
    rectOn(out, f, z, x - 0.7, x + 0.7, 12.0, 14.6, p.glass, 0.06);
  }
  slabOn(out, f, z, t - w / 2 - 0.3, t + w / 2 + 0.3, 15.6, 17.0, 1.0, p.trim);
  pedimentOn(out, f, z, t - w / 2 - 0.3, t + w / 2 + 0.3, 17.0, 3.2, 1.0, p.trim);
  rectOn(out, f, z - 1.0, t - 1.4, t + 1.4, 17.6, 18.9, shade(p.stone, 0.84), 0.03);  // the arms, scraped off in 1848
}

// palais-royal.ts:237 A front of the Salle Richelieu from its balcony to its cornice: `n` bays of `step` from `first`, pilasters between, three storeys.
inline void richelieuFront(MeshBuilder& out, const palaces::Pal& p, Face f, double plane, double t0, double t1, double step, double first, int n) {
  using namespace palaces;
  const Rgb blind = hex("#e7e2d4");
  const Rgb blind2 = hex("#a3a092");
  for (int k = 0; k <= n; k++) {
    const double t = jsMin(t1 - 0.4, jsMax(t0 + 0.4, first + k * step));
    slabOn(out, f, plane, t - 0.38, t + 0.38, 7.9, 19, 0.18, shade(p.stone, 1.03));
    slabOn(out, f, plane, t - 0.5, t + 0.5, 18.5, 19.2, 0.28, p.trim);
  }
  for (int k = 0; k < n; k++) {
    const double t = first + (k + 0.5) * step;
    const double hw = jsMin(0.92, step * 0.3);
    // palais-royal.ts:249 the tall storey: frame, panes under a striped blind, the little head over it
    rectOn(out, f, plane, t - hw - 0.2, t + hw + 0.2, 9.1, 12.9, p.trim, 0.04);
    rectOn(out, f, plane, t - hw, t + hw, 9.3, 12.7, p.glass, 0.06);
    rectOn(out, f, plane, t - hw, t + hw, 11.1, 12.7, blind, 0.08);
    for (const double u : {-hw * 0.5, 0.0, hw * 0.5}) rectOn(out, f, plane, t + u - 0.07, t + u + 0.07, 11.1, 12.7, blind2, 0.09);
    slabOn(out, f, plane, t - hw - 0.35, t + hw + 0.35, 12.95, 13.2, 0.22, p.trim);
    // palais-royal.ts:255 the second, shorter, the third, low
    rectOn(out, f, plane, t - hw - 0.14, t + hw + 0.14, 13.8, 16.4, p.trim, 0.04);
    rectOn(out, f, plane, t - hw + 0.04, t + hw - 0.04, 13.95, 16.25, p.glass, 0.06);
    rectOn(out, f, plane, t - hw * 0.8, t + hw * 0.8, 17, 18.3, p.glass, 0.06);
  }
}

// palais-royal.ts:166 The Salle Richelieu, the Comedie-Francaise.
inline void salleRichelieu(MeshBuilder& out) {
  using namespace palaces;
  const Pal p = palette("#cbbd9b", "#4c5358");
  const double X0 = -71.8;
  const double XR = -65;
  const double X1 = -28.4;
  const double ZS = -44.6;
  const double ZW = -36.9;
  const double ZN = 5.1;
  const double deep = 3.6;
  const double yP = 6.6;
  const double eaves = 20.2;
  // palais-royal.ts:177 the upper floors, carried over the colonnade
  block(out, XR, X1, ZS, ZW, yP, eaves, p.stone);
  block(out, X0, X1, ZW, ZN, yP, eaves, p.stone);
  // palais-royal.ts:180 the wall in the shade behind the columns
  block(out, X0 + deep, X1, ZW, ZN, 0, yP, shade(p.stone, 0.92));
  block(out, XR, X1, ZS + deep, ZW, 0, yP, shade(p.stone, 0.92));
  // palais-royal.ts:183 the piers at the ends of each colonnade
  auto pier = [&](double x0, double x1, double z0, double z1) {
    block(out, x0, x1, z0, z1, 0, yP, p.stone);
    for (double y = 0.6; y < 6; y += 0.6) block(out, x0 - 0.03, x1 + 0.03, z0 - 0.03, z1 + 0.03, y - 0.04, y + 0.04, p.deep);
  };
  pier(XR, XR + 2.8, ZS, ZS + deep);
  pier(X1 - 2.8, X1, ZS, ZS + deep);
  pier(X0, X0 + deep, ZW, ZW + 2.8);
  pier(X0, X0 + deep, ZN - 2.4, ZN);
  // palais-royal.ts:193 the colonnade on the place, on the street: Tuscan shafts, the entablature, the balcony and its rail
  const Rgb glow = hex("#f3d48c");
  const int nS = 10;
  const double stepS = (X1 - XR - 5.6) / nS;
  for (int k = 0; k <= nS; k++) {
    classicalColumn(out, XR + 2.8 + k * stepS, ZS + 0.6, 0, 6.2, 0.48, p.trim, CO(ColumnOrder::doric, ColumnTier::mid, p.trim));
  }
  for (int k = 0; k < nS; k++) {
    const double x = XR + 2.8 + (k + 0.5) * stepS;
    prism(out, x, ZS + 1.9, 4.6, 5.3, 0.17, 6, glow, EMIT, 0.17);
    archOn(out, Face::mz, ZS + deep, x, 3.6, 2.3, 2.4, p.glass, 0.05);
    if (k == 4 || k == 5) {
      rectOn(out, Face::mz, ZS + deep, x - 1.1, x + 1.1, 0, 3.4, p.dark, 0.05);
    } else {
      rectOn(out, Face::mz, ZS + deep, x - 0.85, x + 0.85, 0.2, 3.3, shade(p.dark, 2.2), 0.05);
      rectOn(out, Face::mz, ZS + deep, x - 0.03, x + 0.03, 0.2, 3.3, p.gold, 0.07);
    }
  }
  const int nW = 13;
  const double stepW = (ZN - ZW - 5.2) / nW;
  for (int k = 0; k <= nW; k++) {
    classicalColumn(out, X0 + 0.6, ZW + 2.8 + k * stepW, 0, 6.2, 0.48, p.trim, CO(ColumnOrder::doric, ColumnTier::mid, p.trim));
  }
  for (int k = 0; k < nW; k++) {
    const double z = ZW + 2.8 + (k + 0.5) * stepW;
    prism(out, X0 + 1.9, z, 4.6, 5.3, 0.17, 6, glow, EMIT, 0.17);
    archOn(out, Face::mx, X0 + deep, z, 0.6, 1.9, 5.2, p.glass, 0.05);
  }
  block(out, XR, X1, ZS - 0.1, ZS + 1.5, 6.2, 7.6, p.trim);
  block(out, X0 - 0.1, X0 + 1.5, ZW, ZN, 6.2, 7.6, p.trim);
  block(out, XR - 0.5, X1 + 0.1, ZS - 0.6, ZS + 1, 7.6, 7.9, shade(p.stone, 1.05));
  block(out, X0 - 0.6, X0 + 1, ZW - 0.1, ZN, 7.6, 7.9, shade(p.stone, 1.05));
  // palais-royal.ts:222 the iron rail
  auto railS = [&](double x) { block(out, x - 0.02, x + 0.02, ZS - 0.56, ZS - 0.52, 7.9, 8.95, p.dark); };
  for (double x = XR; x <= X1; x += 1) railS(x);
  block(out, XR - 0.4, X1, ZS - 0.57, ZS - 0.51, 8.9, 9, p.dark);
  block(out, XR - 0.4, X1, ZS - 0.57, ZS - 0.51, 8.1, 8.16, p.dark);
  for (double z = ZW; z <= ZN; z += 1) block(out, X0 - 0.56, X0 - 0.52, z - 0.02, z + 0.02, 7.9, 8.95, p.dark);
  block(out, X0 - 0.57, X0 - 0.51, ZW, ZN, 8.9, 9, p.dark);
  rectOn(out, Face::mz, ZS - 0.52, (XR + X1) / 2 - 7.2, (XR + X1) / 2 + 7.2, 8.1, 9, p.dark, 0.03);  // the rail is close-set behind the name
  {
    LetterOpts lo{0.66, hex("#f0cf6a")};
    lo.wide = 0.62; lo.th = 0.11; lo.gap = 0.12; lo.d = 0.08;
    lettersOn(out, Face::mz, ZS - 0.52, (XR + X1) / 2, 8.2, "COMEDIE-FRANCAISE", lo);
  }
  // palais-royal.ts:233 the fronts above: the pilasters and three storeys of windows
  richelieuFront(out, p, Face::mz, ZS, XR, X1, stepS, XR + 2.8, nS);
  richelieuFront(out, p, Face::mx, X0, ZW, ZN, stepW, ZW + 2.8, nW);
  richelieuFront(out, p, Face::mz, ZW, X0, XR, 3.4, X0, 2);
  richelieuFront(out, p, Face::mx, XR, ZS, ZW, 3.85, ZS, 2);
  richelieuFront(out, p, Face::px, X1, ZS, ZW, 3.85, ZS, 2);
  // palais-royal.ts:239 the red banner
  const double bx = (XR + X1) / 2 - 3.5 * stepS;
  rectOn(out, Face::mz, ZS, bx - 0.95, bx + 0.95, 9.2, 19, hex("#b4212b"), 0.3);
  auto word = [&](const std::string& w, double x, double y0, double step) {
    for (size_t i = 0; i < w.size(); i++) {
      LetterOpts lo{0.72, hex("#f4efe6")};
      lo.wide = 0.72; lo.th = 0.11; lo.d = 0.02;
      lettersOn(out, Face::mz, ZS - 0.3, x, y0 - (double)i * step, std::string(1, w[i]), lo);
    }
  };
  word("COMEDIE", bx - 0.42, 17.6, 1.24);
  word("FRANCAISE", bx + 0.42, 17.9, 0.98);
  // palais-royal.ts:246 the cornice, the balustrade, the mansard
  block(out, XR - 0.5, X1 + 0.3, ZS - 0.5, ZW, eaves - 0.8, eaves, shade(p.stone, 1.05));
  block(out, X0 - 0.5, X1 + 0.3, ZW - 0.3, ZN, eaves - 0.8, eaves, shade(p.stone, 1.05));
  // palais-royal.ts:249 the balustrade along both fronts
  block(out, XR, X1, ZS, ZS + 0.5, eaves, eaves + 0.22, p.trim);
  block(out, XR, X1, ZS, ZS + 0.5, eaves + 0.8, eaves + 0.98, p.trim);
  block(out, XR, X1, ZS + 0.1, ZS + 0.4, eaves + 0.22, eaves + 0.8, p.deep);
  block(out, X0, X0 + 0.5, ZW, ZN, eaves, eaves + 0.22, p.trim);
  block(out, X0, X0 + 0.5, ZW, ZN, eaves + 0.8, eaves + 0.98, p.trim);
  block(out, X0 + 0.1, X0 + 0.4, ZW, ZN, eaves + 0.22, eaves + 0.8, p.deep);
  for (int k = 0; k <= nS; k++) block(out, XR + 2.8 + k * stepS - 0.25, XR + 2.8 + k * stepS + 0.25, ZS - 0.02, ZS + 0.52, eaves, eaves + 1, p.trim);
  for (int k = 0; k <= nW; k++) block(out, X0 - 0.02, X0 + 0.52, ZW + 2.8 + k * stepW - 0.25, ZW + 2.8 + k * stepW + 0.25, eaves, eaves + 1, p.trim);
  mansard(out, XR + 0.7, X1, ZS + 0.7, ZW + 2, eaves, 3, 1.3, p.slate, 1.5);
  mansard(out, X0 + 0.7, X1, ZW + 0.5, ZN, eaves, 3, 1.3, p.slate, 1.5);
  DormOpts dopt;
  dopt.round = true; dopt.w = 1.1; dopt.h = 1.6; dopt.set = 0.4; dopt.every = 2;
  dormers(out, Face::mz, ZS + 0.7, XR + 1, X1 - 1, eaves + 0.3, stepS, p, dopt);
  dormers(out, Face::mx, X0 + 0.7, ZW + 1, ZN - 1, eaves + 0.3, stepW, p, dopt);
}

// palais-royal.ts:48
inline void draw(MeshBuilder& out) {
  using namespace palaces;
  const Pal p = palette("#e3d9c4", "#4c5358");
  const double eaves = 17.5;
  {
    ExtrudeOpts eo;
    eo.eaves = eaves; eo.bay = 3.6; eo.win = 1.5; eo.rise = 4.6; eo.inset = 2.6;
    Storey s0; s0.y = 0; s0.h = 3.4; s0.sill = 0.8;
    Storey s1; s1.y = 6.6; s1.h = 3.4; s1.sill = 0.7;
    Storey s2; s2.y = 11.4; s2.h = 2.8; s2.sill = 0.6;
    Storey s3; s3.y = 15.2; s3.h = 1.2; s3.sill = 0.4;
    eo.storeys = {s0, s1, s2, s3};
    extrude(out, std::vector<Ring>{PLAN()}, p, eo);
  }
  salleRichelieu(out);
  const Rgb dark = shade(p.dark, 1.5);
  // palais-royal.ts:55 the arcaded ground floor round the Cour d'honneur and along the wings on the place
  arcadeOn(out, p, Face::pz, -16.4, -12.5, 40, 3.6);
  arcadeOn(out, p, Face::px, -19.5, -17, 32, 3.6);
  arcadeOn(out, p, Face::mx, 46.45, -16, 32.6, 3.6);
  arcadeOn(out, p, Face::px, 11.6, -62, -37.5, 3.6);
  arcadeOn(out, p, Face::mx, 50.0, -63, -37.5, 3.6);
  // palais-royal.ts:61 the wings' frontispieces on the place: columns over the arcade, the pediment
  frontispiece(out, p, Face::mz, -66.0, 0.0, 14);
  frontispiece(out, p, Face::mz, -67.6, 60.6, 14);
  // palais-royal.ts:64 the screen closing the Cour de l'Horloge: the Doric colonnade in the middle, the grilled arcades either side
  const double sz = -65.6;
  for (const std::array<double, 2> ab : {std::array<double, 2>{11.6, 22.6}, std::array<double, 2>{39.2, 50.2}}) {
    const double a = ab[0], b = ab[1];
    block(out, a, b, sz, sz + 1.6, 0, 8.4, p.stone);
    for (int k = 0; k < 3; k++) {
      const double t = a + ((b - a) * (k + 0.5)) / 3;
      archOn(out, Face::mz, sz, t, 0, 2.6, 6.2, dark, 0.06);
      for (int g = -1; g <= 1; g++) rectOn(out, Face::mz, sz, t + g * 0.55 - 0.05, t + g * 0.55 + 0.05, 0, 5.4, p.dark, 0.1);  // the grille
    }
    for (double y = 0.7; y < 8; y += 0.7) rectOn(out, Face::mz, sz, a, b, y - 0.05, y + 0.05, p.deep, 0.035);
    block(out, a - 0.2, b + 0.2, sz - 0.2, sz + 1.8, 8.4, 9.2, p.trim);
    balustrade(out, a, b, sz, sz + 1.6, 9.2, p, SideOpts{std::vector<Face>{Face::mz, Face::pz}, 0.9});
  }
  for (int k = 0; k < 8; k++) {
    const double x = 23.4 + k * 2.2;
    for (const double z : {sz + 0.5, sz + 2.6}) classicalColumn(out, x, z, 0, 7.8, 0.42, p.stone, CO(ColumnOrder::doric, ColumnTier::mid, p.trim));
  }
  block(out, 22.6, 39.2, sz - 0.2, sz + 3.3, 7.8, 9.2, p.trim);
  balustrade(out, 22.6, 39.2, sz - 0.2, sz + 3.3, 9.2, p, SideOpts{std::vector<Face>{Face::mz, Face::pz}, 0.9});
  // palais-royal.ts:84 the central pavilion at the back of the court: the triple passage, columns, the clock in the pediment, statues
  const double cz = -36.45;
  block(out, 22.0, 40.0, cz - 1.6, cz, 0, eaves + 1.0, p.stone);
  const double fz = cz - 1.6;
  for (const double x : {26.4, 31.0, 35.6}) archOn(out, Face::mz, fz, x, 0, 3.0, 6.0, dark, 0.06);
  for (const double x : {23.2, 28.7, 33.3, 38.8}) {
    classicalColumn(out, x, fz - 0.5, 0, 6.6, 0.42, p.trim, CO(ColumnOrder::doric, ColumnTier::mid, p.trim));
    classicalColumn(out, x, fz - 0.5, 7.0, 14.6, 0.38, p.trim, CO(ColumnOrder::ionic, ColumnTier::mid, p.trim));
  }
  slabOn(out, Face::mz, fz, 22.0, 40.0, 6.6, 7.0, 1.0, p.trim);
  slabOn(out, Face::mz, fz, 21.8, 40.2, 14.6, 15.8, 1.0, p.trim);
  for (const double x : {26.0, 31.0, 36.0}) rectOn(out, Face::mz, fz, x - 0.85, x + 0.85, 8.0, 12.8, p.glass, 0.06);
  pedimentOn(out, Face::mz, fz, 21.8, 40.2, eaves + 1.0, 3.6, 1.0, p.trim);
  clockOn(out, Face::mz, fz - 0.9, 31.0, eaves + 2.2, 0.9, p);
  for (const double x : {22.4, 39.6}) statue(out, x, fz - 0.5, eaves + 1.0, 2.6, p.trim);
  statue(out, 31.0, fz - 0.5, eaves + 4.6, 2.6, p.trim);
  // palais-royal.ts:101 Contant d'Ivry's front on the Cour d'honneur: the avant-corps, its columns, Pajou's statues over the balustrade
  const double hz = -16.3;
  block(out, 3.0, 25.0, hz, hz + 1.4, 0, eaves + 0.8, p.stone);
  const double gz = hz + 1.4;
  for (const double x : {8.4, 14.0, 19.6}) archOn(out, Face::pz, gz, x, 0, 3.0, 6.0, dark, 0.06);
  for (int k = 0; k < 8; k++) {
    const double x = 4.4 + k * (19.2 / 7);
    classicalColumn(out, x, gz + 0.5, 7.0, 15.4, 0.38, p.trim, CO(ColumnOrder::corinthian, ColumnTier::mid, p.trim));
    statue(out, x, gz + 0.5, eaves + 1.7, 2.4, p.trim);
  }
  slabOn(out, Face::pz, gz, 2.8, 25.2, 6.6, 7.0, 0.8, p.trim);
  slabOn(out, Face::pz, gz, 2.8, 25.2, 15.4, 16.6, 1.0, p.trim);
  balustrade(out, 3.0, 25.0, gz, gz + 1.0, eaves + 0.8, p, SideOpts{std::vector<Face>{Face::pz}, 0.9});
  // palais-royal.ts:113 the Galerie d'Orleans: two single-storey Doric colonnades across the garden end of the court, roofed flat
  for (const std::array<double, 2> zz : {std::array<double, 2>{32.9, 36.2}, std::array<double, 2>{56.3, 61.9}}) {
    const double z0 = zz[0], z1 = zz[1];
    // palais-royal.ts:115 (the far tier's plain shafts: eighty-odd columns, and the palace's triangle budget)
    for (double x = -18.8; x <= 44.0; x += 3.1) {
      for (const double z : {z0 + 0.5, z1 - 0.5}) classicalColumn(out, x, z, 0, 6.2, 0.34, p.stone, CO(ColumnOrder::doric, ColumnTier::far, p.trim));
    }
    block(out, -20.4, 45.0, z0, z1, 6.2, 7.4, p.trim);
    for (const double z : {z0, z1}) block(out, -20.4, 45.0, z - 0.2, z + 0.2, 7.4, 8.2, p.trim);
  }
}

}  // namespace palais_royal_ts

// palais-royal.ts:46
inline void palaisRoyal(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, palais_royal_ts::HX, palais_royal_ts::HZ, [](MeshBuilder& q) { palais_royal_ts::draw(q); });
}

}  // namespace geo
