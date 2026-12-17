// landmarks/paris/palaces/bourse-travail.ts — bourseTravail (la Bourse du Travail: rusticated ground floor with three gates, giant order of
// seven pilasters, lettered frieze, mansard and clock gable). Line-by-line; `// bourse-travail.ts:N`.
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
namespace bourse_travail_ts {

// bourse-travail.ts:7-10
constexpr double FIXED = 0;
constexpr double HX = 25.15;
constexpr double HZ = 21.65;

// bourse-travail.ts:13-16
inline Ring PLAN() {
  return palaces::pts({25.1, 3.6, 8, 21.6, 4.8, 18.6, 4.8, 17, 0.3, 17.7, -6.1, 15.6, -10, 12, -18, 20.3, -23.7, 15.3, -20.5, 11.7, -25.2, 7.5, -21.9, 3.9, -19.8, 5.9, -19.7, 3.9, -17.7, 4,
                       -17.7, 1.8, -20, 1.7, -17.3, -1.2, -17.6, -4.4, -21.3, -7.6, -16.7, -12.9, -19.5, -15, 19.8, -15, 21.8, -11, 19.8, -9.7, 20.2, 2.6, 24.9, 2.5});
}

// bourse-travail.ts:38 draw
inline void draw(MeshBuilder& out) {
  using palaces::F;
  using palaces::rectOn;
  using palaces::segmentOn;
  using palaces::slabOn;
  // bourse-travail.ts:39
  const palaces::Pal p = palaces::palette("#d9d0ba", "#4e5459");
  // bourse-travail.ts:40-41
  palaces::ExtrudeOpts eo;
  eo.eaves = 18.6;
  eo.bay = 3.6;
  eo.win = 1.4;
  eo.rise = 4;
  eo.inset = 1.8;
  eo.dormers = false;
  eo.storeys = {palaces::Storey{0, 3, false, 1.0}, palaces::Storey{7, 3.2}, palaces::Storey{12, 2.6}, palaces::Storey{18, 0.01, false, 0.0}};
  palaces::extrude(out, std::vector<Ring>{PLAN()}, p, eo);
  // bourse-travail.ts:42-45
  const double z = -21.4;
  const double X0 = -15.2;
  const double X1 = 19.4;
  const double cx = (X0 + X1) / 2;
  // bourse-travail.ts:46
  block(out, X0, X1, z, -15, 0, 18.6, p.stone);
  // bourse-travail.ts:47 the rusticated ground floor
  for (double y = 0.55; y < 6; y += 0.55) rectOn(out, F::mz, z, X0, X1, y - 0.04, y + 0.04, p.deep, 0.03);
  // bourse-travail.ts:48-58
  for (const double s : {-1.0, 0.0, 1.0}) {
    const double x = cx + s * 4.7;
    rectOn(out, F::mz, z, x - 1.8, x + 1.8, 0, 5.3, shade(p.deep, 0.95), 0.05);
    rectOn(out, F::mz, z, x - 1.5, x + 1.5, 0, 5, p.dark, 0.07);
    for (double t = -1.25; t <= 1.3; t += 0.42) rectOn(out, F::mz, z, x + t - 0.03, x + t + 0.03, 0, 5, shade(p.dark, 2.6), 0.09);
    rectOn(out, F::mz, z, x - 1.5, x + 1.5, 3.2, 3.32, shade(p.dark, 2.6), 0.09);
    // bourse-travail.ts:54 the carved lintel over it
    rectOn(out, F::mz, z, x - 2, x + 2, 5.3, 6.1, shade(p.stone, 1.06), 0.1);
    segmentOn(out, F::mz, z, x, 5.5, 2.6, 0.5, shade(p.stone, 0.82), 0.12);
  }
  // bourse-travail.ts:59-62
  for (const double x : {cx - 12.6, cx - 9.4, cx + 9.4, cx + 12.6}) {
    rectOn(out, F::mz, z, x - 0.8, x + 0.8, 0.9, 4.4, p.glass, 0.06);
    for (double t = -0.6; t <= 0.65; t += 0.3) rectOn(out, F::mz, z, x + t - 0.02, x + t + 0.02, 0.9, 4.4, p.dark, 0.08);
  }
  // bourse-travail.ts:63
  slabOn(out, F::mz, z, X0 - 0.1, X1 + 0.1, 6.1, 6.5, 0.28, p.trim);
  // bourse-travail.ts:64-66 the balcony over the gates, the flags
  block(out, cx - 8.2, cx + 8.2, z - 1, z, 6.5, 6.75, p.trim);
  palaces::SideOpts so;
  so.sides = std::vector<F>{F::mz};
  so.h = 0.95;
  palaces::balustrade(out, cx - 8.2, cx + 8.2, z - 1, z, 6.75, p, so);
  // bourse-travail.ts:67-74
  for (const double s : {-1.0, 1.0}) {
    const double x = cx + s * 1.5;
    strut(out, V3{x, 7, z - 0.6}, V3{x, 10.4, z - 1.4}, 0.05, 0.05, p.dark, FIXED, false);
    const std::array<std::pair<int, const char*>, 3> flag = {{{0, "#23408e"}, {1, "#f2f2f2"}, {2, "#d0232b"}}};
    for (const auto& [i, c] : flag) {
      const double y = 8.3 + (2 - i) * 0.58;
      out.quad({V3{x - 0.45, y - 0.58, z - 1.2}, V3{x + 0.45, y - 0.58, z - 1.2}, V3{x + 0.45, y, z - 1.2}, V3{x - 0.45, y, z - 1.2}}, V3{0, 0, -1}, UVQ, hex(c), FIXED);
    }
  }
  // bourse-travail.ts:76-86 the giant order and the two storeys of windows between
  const double pitch = 4.7;
  for (int k = -3; k <= 3; k++) {
    const double x = cx + k * pitch;
    block(out, x - 0.62, x + 0.62, z - 0.34, z, 6.5, 15.8, shade(p.stone, 1.03));
    for (const double t : {-0.3, 0.0, 0.3}) rectOn(out, F::mz, z - 0.34, x + t - 0.05, x + t + 0.05, 7, 15.4, p.deep, 0.015);
    block(out, x - 0.8, x + 0.8, z - 0.5, z, 15.8, 16.8, p.trim);
    block(out, x - 0.7, x + 0.7, z - 0.42, z, 6.5, 7, p.trim);
  }
  // bourse-travail.ts:87-99
  for (int k = 0; k < 6; k++) {
    const double x = cx + (k - 2.5) * pitch;
    rectOn(out, F::mz, z, x - 1.42, x + 1.42, 7.4, 11.3, p.trim, 0.04);
    rectOn(out, F::mz, z, x - 1.22, x + 1.22, 7.55, 11.15, p.glass, 0.06);
    for (const double t : {-0.4, 0.4}) rectOn(out, F::mz, z, x + t - 0.04, x + t + 0.04, 7.55, 11.15, shade(p.stone, 1.1), 0.08);
    rectOn(out, F::mz, z, x - 1.22, x + 1.22, 10.2, 10.27, shade(p.stone, 1.1), 0.08);
    // bourse-travail.ts:94 the plaque with its names between the storeys
    rectOn(out, F::mz, z, x - 1.5, x + 1.5, 11.5, 12.2, shade(p.stone, 0.9), 0.04);
    rectOn(out, F::mz, z, x - 1.05, x + 1.05, 12.5, 15.3, p.trim, 0.04);
    rectOn(out, F::mz, z, x - 0.88, x + 0.88, 12.65, 15.15, p.glass, 0.06);
    rectOn(out, F::mz, z, x - 0.04, x + 0.04, 12.65, 15.15, shade(p.stone, 1.1), 0.08);
    rectOn(out, F::mz, z, x - 0.88, x + 0.88, 14.3, 14.36, shade(p.stone, 1.1), 0.08);
  }
  // bourse-travail.ts:100-104 the end bays beyond the order, a smaller window each
  for (const double x : {X0 + 1.7, X1 - 1.7}) {
    for (const std::array<double, 2> yh : {std::array<double, 2>{8, 2.8}, std::array<double, 2>{12.6, 2.3}}) {
      rectOn(out, F::mz, z, x - 0.72, x + 0.72, yh[0], yh[0] + yh[1], p.glass, 0.06);
    }
  }
  // bourse-travail.ts:105-107 the frieze, its name, the cornice, the attic and its balustrade
  rectOn(out, F::mz, z, X0, X1, 16.8, 18, p.trim, 0.02);
  palaces::lettersOn(out, F::mz, z, cx, 17.08, "BOURSE DU TRAVAIL", palaces::LetterOpts{0.62, shade(p.stone, 0.56), 0.72, 0.09, 0.2, std::nullopt, 0.04});
  block(out, X0 - 0.3, X1 + 0.3, z - 0.55, -15, 18, 18.6, shade(p.stone, 1.05));
  block(out, X0 + 0.2, X1 - 0.2, z + 0.1, -15, 18.6, 20.7, p.stone);
  // bourse-travail.ts:111-116
  for (int k = -3; k <= 3; k++) {
    const double x = cx + (k < 0 ? k + 0.5 : k > 0 ? k - 0.5 : 0) * pitch;
    if (k == 0) continue;
    rectOn(out, F::mz, z + 0.1, x - 0.62, x + 0.62, 19, 20.4, p.glass, 0.05);
    rectOn(out, F::mz, z + 0.1, x - 0.78, x + 0.78, 18.85, 20.55, p.trim, 0.03);
  }
  // bourse-travail.ts:117-121
  block(out, X0 + 0.1, X1 - 0.1, z, -15, 20.7, 21, p.trim);
  palaces::mansard(out, X0 + 0.2, X1 - 0.2, z + 0.1, -15, 21, 2.6, 1, p.slate, 1.3);
  palaces::DormOpts d1;
  d1.round = true; d1.w = 1.2; d1.h = 1.7; d1.set = 0.5;
  palaces::dormers(out, F::mz, z + 0.1, X0 + 1, cx - 3.2, 21.2, 3.2, p, d1);
  palaces::dormers(out, F::mz, z + 0.1, cx + 3.2, X1 - 1, 21.2, 3.2, p, d1);
  // bourse-travail.ts:122-130 the clock gable in the middle of the attic
  const double gz = z - 0.05;
  block(out, cx - 3, cx + 3, gz, gz + 1.6, 18.6, 22.8, shade(p.stone, 1.03));
  segmentOn(out, F::mz, gz, cx, 22.8, 6.4, 1.5, shade(p.stone, 1.03), 0.02);
  palaces::clockOn(out, F::mz, gz, cx, 20.9, 1.0, p);
  for (const double s : {-1.0, 1.0}) rectOn(out, F::mz, gz, cx + s * 2.3 - 0.3, cx + s * 2.3 + 0.3, 19, 22.3, p.deep, 0.02);
  block(out, cx - 3.2, cx + 3.2, gz - 0.2, gz + 1.6, 22.7, 22.95, p.trim);
}

}  // namespace bourse_travail_ts

// bourse-travail.ts:34 bourseTravail
inline void bourseTravail(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, bourse_travail_ts::HX, bourse_travail_ts::HZ, [](MeshBuilder& q) { bourse_travail_ts::draw(q); });
}

}  // namespace geo
