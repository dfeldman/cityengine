// landmarks/paris/palaces/cour-comptes.ts — courComptes (la Cour des comptes, Rue Cambon front with its frontispiece and the courts behind).
// Line-by-line; `// cour-comptes.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace cour_comptes_ts {

// cour-comptes.ts:8-10
constexpr double HX = 29.5;
constexpr double HZ = 42.4;
constexpr double FRONT = -41.6;
constexpr double EAVES = 18.8;

// cour-comptes.ts:12-15
inline Ring OUTER() {
  return palaces::pts({-25, 40.5, -24.8, 37.2, -29.5, 36.9, -25.8, -41.2, 25.8, -41.1, 27.1, -40, 27.1, -32.2, 26, -32.1, 25.4, -15.2, 29.5, -14.6, 29.2, -10.6, 25.1, -10.9, 24.6, 1.2, 20.2, 1, 19.5, 10.4,
                       24.2, 10.9, 22.6, 40.9, -1.3, 40.6, -1.3, 42.4, -10.2, 42.3, -9.7, 29.6, -18.1, 29.1, -18.7, 40.5});
}
// cour-comptes.ts:16-19
inline std::vector<Ring> COURTS() {
  return {palaces::pts({-18, 26.1, -9.6, 26.6, -8.9, 17.1, 23.3, 19.1, 23.6, 13.7, 8.6, 12.7, 8.7, 10.3, -17.1, 8.6}),
          palaces::pts({-12.5, -1.6, 9, -0.5, 13.8, -3.9, 14.6, -25.2, -14.9, -25.8, -16.5, -6})};
}

// cour-comptes.ts:63 window
inline void window(MeshBuilder& out, double x, double y, double h, const palaces::Pal& p) {
  using palaces::F;
  palaces::rectOn(out, F::mz, FRONT, x - 1.14, x + 1.14, y - 0.14, y + h + 0.12, p.trim, 0.04);
  palaces::rectOn(out, F::mz, FRONT, x - 0.92, x + 0.92, y, y + h, p.glass, 0.07);
  palaces::rectOn(out, F::mz, FRONT, x - 0.05, x + 0.05, y, y + h, p.trim, 0.09);
}

// cour-comptes.ts:69 frontispiece
inline void frontispiece(MeshBuilder& out, const palaces::Pal& p) {
  using palaces::F;
  using palaces::rectOn;
  using palaces::slabOn;
  using palaces::pedimentOn;
  using palaces::archOn;
  // cour-comptes.ts:70-72
  const Rgb iron{0.1, 0.1, 0.11};
  const Rgb gold = p.gold;
  const double Z = FRONT - 0.7;
  // cour-comptes.ts:74-75 it stands forward, the whole height
  block(out, -9.4, 9.4, Z, FRONT, 0, EAVES, shade(p.stone, 1.02));
  for (double y = 0.6; y < 8.8; y += 0.6) rectOn(out, F::mz, Z, -9.4, 9.4, y - 0.05, y + 0.05, p.deep, 0.03);
  // cour-comptes.ts:77-79 the arch: the moulded surround, the void, the gate
  archOn(out, F::mz, Z, 0, 0, 7.4, 8.8, p.trim, 0.04);
  archOn(out, F::mz, Z, 0, 0, 6.4, 8.3, p.glass, 0.06);
  for (double t = -2.9; t <= 2.95; t += 0.46) rectOn(out, F::mz, Z, t - 0.05, t + 0.05, 0, 4.6 + 3.2 * std::sqrt(std::max(0.0, 1 - (t / 3.2) * (t / 3.2))), iron, 0.08);
  // cour-comptes.ts:80-82
  rectOn(out, F::mz, Z, -3.2, 3.2, 4.4, 4.72, iron, 0.09);
  rectOn(out, F::mz, Z, -3.2, 3.2, 2.2, 2.32, gold, 0.09);
  // cour-comptes.ts:83-94 the trophies carved in the wall beside the arch
  for (const double s : {-1.0, 1.0}) {
    for (const std::array<double, 2> dw : {std::array<double, 2>{2.6, 1.2}, std::array<double, 2>{3.9, 1.8}, std::array<double, 2>{5.1, 1.5}, std::array<double, 2>{6.2, 0.9}}) {
      rectOn(out, F::mz, Z, s * 5.15 - dw[1] / 2, s * 5.15 + dw[1] / 2, dw[0], dw[0] + 0.9, shade(p.stone, 0.88), 0.05);
    }
    // cour-comptes.ts:86 the two pairs of huge drum-coursed columns
    for (const double x : {s * 6.8, s * 8.5}) {
      const double cz = Z - 0.55;
      prism(out, x, cz, 0.9, 8.2, 0.68, 12, p.stone, 0);
      block(out, x - 0.82, x + 0.82, cz - 0.82, cz + 0.82, 0, 0.9, shade(p.stone, 0.92));
      block(out, x - 0.86, x + 0.86, cz - 0.86, cz + 0.86, 8.2, 8.8, p.trim);
      for (double y = 1.5; y < 8; y += 1.05) prism(out, x, cz, y - 0.2, y + 0.2, 0.74, 12, shade(p.stone, 1.04), 0);
    }
  }
  // cour-comptes.ts:96-99 the entablature over the columns, the tablet, the name
  slabOn(out, F::mz, Z, -9.9, 9.9, 8.8, 9.75, 1.3, p.trim);
  rectOn(out, F::mz, Z - 1.3, -5.1, 5.1, 8.9, 9.65, hex("#59554d"), 0.02);
  palaces::lettersOn(out, F::mz, Z - 1.32, 0, 9.03, "COUR DES COMPTES", palaces::LetterOpts{0.5, hex("#e6d9b2"), 0.62, 0.07, 0.12, std::nullopt, 0.02});
  // cour-comptes.ts:101-104 the balcony across it, with its iron, and the flags
  slabOn(out, F::mz, Z, -9.6, 9.6, 9.75, 10, 1.5, p.trim);
  rectOn(out, F::mz, Z - 1.45, -9.6, 9.6, 10, 11, iron, 0.02);
  for (double t = -9.4; t < 9.5; t += 0.42) rectOn(out, F::mz, Z - 1.45, t - 0.12, t + 0.12, 10.1, 10.9, shade(p.stone, 0.72), 0.03);
  // cour-comptes.ts:106-114 three tall windows under their pediments, the middle the broadest
  for (const std::array<double, 3> xwh : {std::array<double, 3>{-5.6, 2.3, 3.4}, std::array<double, 3>{0, 2.8, 3.6}, std::array<double, 3>{5.6, 2.3, 3.4}}) {
    const double x = xwh[0];
    const double w = xwh[1];
    const double h = xwh[2];
    rectOn(out, F::mz, Z, x - w / 2 - 0.35, x + w / 2 + 0.35, 10.1, 10.2 + h + 0.2, p.trim, 0.04);
    rectOn(out, F::mz, Z, x - w / 2, x + w / 2, 10.2, 10.2 + h, p.glass, 0.07);
    rectOn(out, F::mz, Z, x - 0.05, x + 0.05, 10.2, 10.2 + h, p.trim, 0.09);
    slabOn(out, F::mz, Z, x - w / 2 - 0.5, x + w / 2 + 0.5, 13.8, 14.05, 0.4, p.trim);
    pedimentOn(out, F::mz, Z, x - w / 2 - 0.5, x + w / 2 + 0.5, 14.05, 0.72, 0.38, p.trim);
    rectOn(out, F::mz, Z, x - w / 2 + 0.1, x + w / 2 - 0.1, 15.5, 17.2, p.trim, 0.04);
    rectOn(out, F::mz, Z, x - w / 2 + 0.26, x + w / 2 - 0.26, 15.65, 17.05, p.glass, 0.07);
  }
  // cour-comptes.ts:115
  block(out, -9.9, 9.9, Z - 0.5, FRONT, EAVES - 0.9, EAVES, p.trim);
  // cour-comptes.ts:116-123 the flags, from the balcony's middle
  for (const double s : {-1.0, 1.0}) {
    const double x = s * 1.8;
    prism(out, x, Z - 1.1, 10.9, 14.2, 0.04, 5, iron, 0);
    const std::array<const char*, 3> cols = {"#23408e", "#f2f2f2", "#d0232b"};
    for (int i = 0; i < 3; i++) {
      const double x0 = x + s * (0.1 + i * 0.5);
      block(out, std::min(x0, x0 + s * 0.5), std::max(x0, x0 + s * 0.5), Z - 1.14, Z - 1.08, 12.6, 14.1, hex(cols[i]));
    }
  }
}

// cour-comptes.ts:26 draw
inline void draw(MeshBuilder& out) {
  using palaces::F;
  using palaces::rectOn;
  using palaces::slabOn;
  // cour-comptes.ts:27
  const palaces::Pal p = palaces::palette("#d9cfba", "#4d5459");
  // cour-comptes.ts:28-29
  palaces::ExtrudeOpts eo;
  eo.eaves = EAVES;
  eo.bay = 3.8;
  eo.win = 1.6;
  eo.rise = 4;
  eo.inset = 2;
  eo.dormers = true;
  eo.storeys = {palaces::Storey{0.3, 3}, palaces::Storey{6, 2.9}, palaces::Storey{10.5, 3}, palaces::Storey{15, 1.9}};
  std::vector<Ring> rings{OUTER()};
  for (const Ring& c : COURTS()) rings.push_back(c);
  palaces::extrude(out, rings, p, eo);
  // cour-comptes.ts:30-31
  const double X0 = -25.8;
  const double X1 = 25.8;
  // cour-comptes.ts:32-33 the Rue Cambon front: a stone slab over the extruded wall
  block(out, X0, X1, FRONT, -38, 0, EAVES, p.stone);
  // cour-comptes.ts:34 the rusticated ground floor
  for (double y = 0.6; y < 8.8; y += 0.6) rectOn(out, F::mz, FRONT, X0, X1, y - 0.05, y + 0.05, p.deep, 0.03);
  // cour-comptes.ts:35-41
  for (const double x : {-22.4, -18.4, -14.4, -10.4, 10.4, 14.4, 18.4, 22.4}) {
    rectOn(out, F::mz, FRONT, x - 1.2, x + 1.2, 1.1, 7, shade(p.stone, 1.03), 0.05);
    palaces::archOn(out, F::mz, FRONT, x, 1.4, 1.9, 5.3, p.glass, 0.07);
    rectOn(out, F::mz, FRONT, x - 0.95, x + 0.95, 1.4, 2.4, p.dark, 0.09);
    // cour-comptes.ts:39 a console over the head
    slabOn(out, F::mz, FRONT, x - 0.4, x + 0.4, 6.7, 7.5, 0.25, p.trim);
  }
  // cour-comptes.ts:43
  slabOn(out, F::mz, FRONT, X0 - 0.2, X1 + 0.2, 8.8, 9.75, 0.42, p.trim);
  // cour-comptes.ts:44-56 the storeys above, tall windows under alternating pediments
  const double storey[2][2] = {{10.6, 3.2}, {15, 2}};
  for (const double x : {-23.2, -19.8, -16.4, -13.0, 13.0, 16.4, 19.8, 23.2}) {
    window(out, x, storey[0][0], storey[0][1], p);
    rectOn(out, F::mz, FRONT, x - 1.14, x + 1.14, storey[1][0] - 0.12, storey[1][0] + storey[1][1] + 0.12, p.trim, 0.04);
    rectOn(out, F::mz, FRONT, x - 0.9, x + 0.9, storey[1][0], storey[1][0] + storey[1][1], p.glass, 0.07);
    const double i = jsRound((x + 23.2) / 3.4);
    if (std::fmod(i, 2.0) == 0) palaces::pedimentOn(out, F::mz, FRONT, x - 1.3, x + 1.3, 14.04, 0.62, 0.3, p.trim);
    else palaces::segmentOn(out, F::mz, FRONT, x, 14.06, 2.6, 0.55, p.trim, 0.3);
    slabOn(out, F::mz, FRONT, x - 1.3, x + 1.3, 13.92, 14.06, 0.33, p.trim);
  }
  // cour-comptes.ts:57
  slabOn(out, F::mz, FRONT, X0, X1, 14.56, 14.74, 0.14, p.trim);
  // cour-comptes.ts:58-59 the frontispiece
  frontispiece(out, p);
  // cour-comptes.ts:60-62 the cornice and the mansard on the street range (the dormers are the extruded plan's)
  block(out, X0 - 0.3, X1 + 0.3, FRONT - 0.45, -38, EAVES - 0.8, EAVES, p.trim);
  for (double x = X0 + 0.5; x < X1; x += 1.9) slabOn(out, F::mz, FRONT - 0.2, x - 0.14, x + 0.14, EAVES - 1.25, EAVES - 0.8, 0.22, p.trim);
  palaces::mansard(out, X0 + 0.1, X1 - 0.1, FRONT + 0.2, -32, EAVES, 3.8, 1, p.slate, 1.5);
}

}  // namespace cour_comptes_ts

// cour-comptes.ts:22 courComptes
inline void courComptes(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, cour_comptes_ts::HX, cour_comptes_ts::HZ, [](MeshBuilder& q) { cour_comptes_ts::draw(q); });
}

}  // namespace geo
