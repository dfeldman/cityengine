// landmarks/paris/palaces/lapin-agile.ts — Au Lapin Agile, 22 Rue des Saules: the pink gabled cabaret, the zinc room, the
// picket-fenced terrace on its rubble wall and the pink pier with the old green board. Line-by-line; `// lapin-agile.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lapin_agile_ts {

// lapin-agile.ts:6-7 — the design footprint
constexpr double FIXED = 0;
constexpr double HX = 4.2;
constexpr double HZ = 6.7;
// lapin-agile.ts:8-15 — the colours and the UV corners of a quad
const Rgb PINK = hex("#d97f72");
const Rgb GREEN = hex("#2f7a55");
const Rgb TILES = hex("#5d4a3e");
const Rgb ZINC = hex("#8d9498");
const Rgb WHITE = hex("#ece9df");
const Rgb SIGN = hex("#24524a");
const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// lapin-agile.ts:33 draw
inline void draw(MeshBuilder& out) {
  // lapin-agile.ts:34
  const Rgb glass = hex("#2a2c2e");
  // lapin-agile.ts:35-41 the gabled house: pink under its tiled roof, ridge along x, the gable to the lane
  const double x0 = -4.2;
  const double x1 = 1.4;
  const double z0 = -6.7;
  const double z1 = 6.7;
  const double eaves = 4.5;
  const double ridge = 7.1;
  block(out, x0, x1, z0, z1, 0, eaves, PINK);
  palaces::rectOn(out, palaces::F::mz, z0, x0, x1, 0, 0.6, shade(PINK, 0.7), 0.03);
  // lapin-agile.ts:43-47 the slopes
  const double zm = (z0 + z1) / 2;
  auto slope = [&](double za, double sign) -> void {
    out.quad({V3{x0 - 0.3, eaves - 0.15, za + sign * 0.35}, V3{x1 + 0.15, eaves - 0.15, za + sign * 0.35}, V3{x1 + 0.15, ridge, zm}, V3{x0 - 0.3, ridge, zm}},
              V3{0, 0.85, sign * 0.5}, UV, TILES, FIXED);
  };
  slope(z0, -1);
  slope(z1, 1);
  // lapin-agile.ts:48-52 the white gable on the lane
  const std::array<V3, 4> gable = {{V3{x1, eaves - 0.3, z0}, V3{x1, eaves - 0.3, z1}, V3{x1, ridge, zm}, V3{x1, ridge, zm}}};
  out.quad(gable, V3{1, 0, 0}, UV, WHITE, FIXED);
  palaces::rectOn(out, palaces::F::px, x1, z0, z1, 3.6, eaves - 0.3, WHITE, 0);
  out.quad({V3{x0, eaves, z0}, V3{x0, eaves, z1}, V3{x0, ridge - 0.1, zm}, V3{x0, ridge - 0.1, zm}}, V3{-1, 0, 0}, UV, shade(PINK, 0.92), FIXED);
  palaces::lettersOn(out, palaces::F::px, x1, zm, 5.75, "AU", palaces::LetterOpts{0.38, GREEN, 0.7, 0.06, std::nullopt, std::nullopt, 0.03});
  palaces::lettersOn(out, palaces::F::px, x1, zm, 5, "LAPIN AGILE", palaces::LetterOpts{0.55, GREEN, 0.6, 0.08, 0.08, std::nullopt, 0.03});
  palaces::lettersOn(out, palaces::F::px, x1, zm, 4.5, "CABARET ARTISTIQUE", palaces::LetterOpts{0.24, GREEN, 0.62, 0.035, 0.04, std::nullopt, 0.03});
  // lapin-agile.ts:55-62 on the Rue Saint-Vincent wall: green shutters and the framed picture of the rabbit
  palaces::rectOn(out, palaces::F::mz, z0, x0 + 0.5, x0 + 1.5, 2.5, 4.1, GREEN, 0.05);
  for (const double x : {x0 + 0.72, x0 + 1, x0 + 1.28}) palaces::rectOn(out, palaces::F::mz, z0, x - 0.02, x + 0.02, 2.5, 4.1, shade(GREEN, 0.65), 0.06);
  palaces::rectOn(out, palaces::F::mz, z0, x0 + 2.2, x0 + 3.8, 2.3, 4.2, hex("#3a2b22"), 0.05);
  palaces::rectOn(out, palaces::F::mz, z0, x0 + 2.35, x0 + 3.65, 2.45, 4.05, hex("#a0764e"), 0.07);
  palaces::rectOn(out, palaces::F::mz, z0, x0 + 0.5, x0 + 1.5, 0.3, 2, GREEN, 0.05);
  palaces::rectOn(out, palaces::F::mz, z0, x0 + 3.9, x0 + 5.3, 0.1, 2.2, GREEN, 0.05);
  for (const double x : {x0 + 4.2, x0 + 4.6, x0 + 5}) palaces::rectOn(out, palaces::F::mz, z0, x - 0.02, x + 0.02, 0.1, 2.2, shade(GREEN, 0.65), 0.06);
  // lapin-agile.ts:64-72 the zinc room toward the lane
  const double zx0 = x1;
  const double zx1 = 4.2;
  block(out, zx0, zx1, z0, z1, 0, 3.1, PINK);
  out.quad({V3{zx0, 3.85, z0 - 0.25}, V3{zx0, 3.85, z1 + 0.25}, V3{zx1 + 0.25, 3.1, z1 + 0.25}, V3{zx1 + 0.25, 3.1, z0 - 0.25}}, V3{0.3, 0.95, 0}, UV, ZINC, FIXED);
  for (double z = z0 + 1; z < z1; z += 1.2) strut(out, V3{zx0, 3.88, z}, V3{zx1 + 0.25, 3.13, z}, 0.05, 0.05, shade(ZINC, 0.8), FIXED, false);
  palaces::rectOn(out, palaces::F::px, zx1, -2.2, -0.2, 0.2, 2.4, GREEN, 0.05);
  palaces::rectOn(out, palaces::F::px, zx1, 1.2, 3, 0.8, 2.3, glass, 0.05);
  palaces::rectOn(out, palaces::F::px, zx1, 1, 3.2, 0.65, 0.8, GREEN, 0.06);
  palaces::rectOn(out, palaces::F::mz, z0, zx0 + 0.3, zx1 - 0.3, 0.7, 2.2, glass, 0.05);
  // lapin-agile.ts:74-98 the terrace on the crossing: rubble wall, the picket fence with yellow tips, a bush of green behind it
  const double fz0 = z0 - 3.2;
  const double fx1 = zx1 + 0.4;
  const double fx0 = -1.4;
  block(out, fx0, fx1, fz0, z0, 0, 0.7, hex("#8b8578"));
  block(out, fx0 + 0.3, fx1 - 0.4, fz0 + 0.3, z0, 0.7, 1.9, hex("#3f7a39"));
  auto pale = [&](const std::array<double, 2>& a, const std::array<double, 2>& b) -> void {
    const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
    const double n = jsRound(L / 0.14);
    for (int i = 0; i <= n; i++) {
      const double x = a[0] + ((b[0] - a[0]) * i) / n;
      const double z = a[1] + ((b[1] - a[1]) * i) / n;
      strut(out, V3{x, 0.7, z}, V3{x, 2.05, z}, 0.08, 0.03, GREEN, FIXED, false);
      strut(out, V3{x, 2.05, z}, V3{x, 2.25, z}, 0.08, 0.03, hex("#e0c531"), FIXED, false);
    }
    strut(out, V3{a[0], 1.0, a[1]}, V3{b[0], 1.0, b[1]}, 0.06, 0.05, shade(GREEN, 0.75), FIXED, false);
    strut(out, V3{a[0], 1.8, a[1]}, V3{b[0], 1.8, b[1]}, 0.06, 0.05, shade(GREEN, 0.75), FIXED, false);
  };
  pale({fx0, fz0}, {fx1, fz0});
  pale({fx1, fz0}, {fx1, z0});
  // lapin-agile.ts:100-104 the pink pier at the corner of the lane with the old green board
  const double px = fx1 + 0.05;
  block(out, px - 0.45, px + 0.45, fz0 - 0.55, fz0 + 0.35, 0, 3.7, PINK);
  palaces::rectOn(out, palaces::F::mz, fz0 - 0.55, px - 0.38, px + 0.38, 1.0, 3.0, SIGN, 0.03);
  palaces::lettersOn(out, palaces::F::mz, fz0 - 0.55, px, 2.3, "LAPIN", palaces::LetterOpts{0.2, hex("#e6d487"), 0.62, 0.035, 0.03, std::nullopt, 0.05});
  palaces::lettersOn(out, palaces::F::mz, fz0 - 0.55, px, 2.0, "AGILE", palaces::LetterOpts{0.2, hex("#e6d487"), 0.62, 0.035, 0.03, std::nullopt, 0.05});
  block(out, px - 0.55, px + 0.55, fz0 - 0.65, fz0 + 0.45, 3.7, 3.82, ZINC);
}

}  // namespace lapin_agile_ts

// lapin-agile.ts:24 lapinAgile
inline void lapinAgile(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, lapin_agile_ts::HX, lapin_agile_ts::HZ, [](MeshBuilder& q) { lapin_agile_ts::draw(q); });
}

}  // namespace geo
