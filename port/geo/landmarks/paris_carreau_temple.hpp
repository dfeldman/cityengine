// landmarks/paris/palaces/carreau-temple.ts — carreauTemple (le Carreau du Temple: three iron-and-glass naves, gabled ends and arched flanks).
// Line-by-line; `// carreau-temple.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace carreau_ts {

// carreau-temple.ts:7-13
constexpr double HX = 33.05;
constexpr double HZ = 36.15;
constexpr double EAVES = 13;
constexpr double APEX = 19;
constexpr double FRONT = -35.8;

// carreau-temple.ts:76 gable
inline void gable(MeshBuilder& out, palaces::F f, double z, double x0, double x1, const Rgb& iron, const Rgb& rib, const Rgb& brick, const Rgb& glass) {
  using palaces::rectOn;
  using palaces::archOn;
  using palaces::slabOn;
  // carreau-temple.ts:77-79
  const double w = x1 - x0;
  const double bay = w / 5;
  const double cx = (x0 + x1) / 2;
  // carreau-temple.ts:80
  auto y = [&](double x) { return APEX - ((APEX - EAVES) * std::fabs(x - cx)) / (w / 2); };
  // carreau-temple.ts:81-82
  rectOn(out, f, z, x0, x1, 0, 4, brick, 0.05);
  rectOn(out, f, z, x0, x1, 4, 5.2, iron, 0.07);
  // carreau-temple.ts:83-98
  for (int i = 0; i < 5; i++) {
    const double t = x0 + bay * (i + 0.5);
    // carreau-temple.ts:85 the opening in the brick
    rectOn(out, f, z, t - bay * 0.32, t + bay * 0.32, 0, 3.4, shade(glass, 0.6), 0.08);
    // carreau-temple.ts:87 the lattice frieze: a row of little rounds
    for (int k = -1; k <= 1; k++) archOn(out, f, z, t + k * bay * 0.28, 4.3, 0.74, 0.7, rib, 0.09);
    // carreau-temple.ts:89-94 the round-headed light, climbing with the gable
    const double top = std::min(y(t - bay / 2), y(t + bay / 2)) - 0.6;
    archOn(out, f, z, t, 5.4, bay * 0.86, top - 5.4, iron, 0.08);
    archOn(out, f, z, t, 5.55, bay * 0.74, top - 5.65, glass, 0.1);
    rectOn(out, f, z, t - 0.05, t + 0.05, 5.55, top - 0.2, iron, 0.12);
    for (double yy = 7.2; yy < top - 1.4; yy += 1.7) rectOn(out, f, z, t - bay * 0.37, t + bay * 0.37, yy - 0.04, yy + 0.04, iron, 0.12);
  }
  // carreau-temple.ts:99-105 the glass triangle over the lights, on its iron rakes
  const double nz = f == palaces::F::mz ? -1 : 1;
  const double d = nz * 0.09;
  for (const std::array<double, 2> ab : {std::array<double, 2>{x0, cx}, std::array<double, 2>{x1, cx}}) {
    const double a = ab[0];
    const double b = ab[1];
    const double yb = y(b);
    out.quad({V3{a, y(a) - 0.75, z + d}, V3{b, yb - 0.75, z + d}, V3{b, yb, z + d}, V3{a, y(a), z + d}}, V3{0, 0, nz}, UVQ, rib, 0);
  }
  // carreau-temple.ts:106-111 the posts, the full height up the gable; thick at the ends where the whole hall's frame comes down
  for (int i = 0; i <= 5; i++) {
    const double t = x0 + bay * i;
    const double e = (i == 0 || i == 5) ? 0.42 : 0.17;
    slabOn(out, f, z, t - e, t + e, 0, y(t) - 0.2, e == 0.42 ? 0.45 : 0.22, iron);
  }
}

// carreau-temple.ts:114 flank
inline void flank(MeshBuilder& out, palaces::F f, double x, double z0, double z1, const Rgb& iron, const Rgb& rib, const Rgb& brick, const Rgb& glass) {
  using palaces::rectOn;
  using palaces::archOn;
  using palaces::slabOn;
  // carreau-temple.ts:115-116
  const double n = std::max(1.0, jsRound((z1 - z0) / 7.2));
  const double bay = (z1 - z0) / n;
  // carreau-temple.ts:117-118
  rectOn(out, f, x, z0, z1, 0, 4, brick, 0.05);
  rectOn(out, f, x, z0, z1, 4, 5.2, iron, 0.07);
  // carreau-temple.ts:119-128
  for (int i = 0; i < n; i++) {
    const double t = z0 + bay * (i + 0.5);
    rectOn(out, f, x, t - bay * 0.34, t + bay * 0.34, 0.2, 3.3, shade(glass, 0.6), 0.08);
    for (int k = -2; k <= 2; k++) archOn(out, f, x, t + (k * bay) / 5, 4.3, bay * 0.18, 0.7, rib, 0.09);
    archOn(out, f, x, t, 5.3, bay * 0.92, EAVES - 5.5, iron, 0.08);
    archOn(out, f, x, t, 5.4, bay * 0.84, EAVES - 5.7, glass, 0.1);
    for (double yy = 6.8; yy < 11.8; yy += 1.25) rectOn(out, f, x, t - bay * 0.4, t + bay * 0.4, yy - 0.03, yy + 0.03, iron, 0.12);
    for (const double s : {-0.21, 0.0, 0.21}) rectOn(out, f, x, t + s * bay - 0.03, t + s * bay + 0.03, 5.4, EAVES - 1.3 - std::fabs(s) * 2, iron, 0.12);
  }
  // carreau-temple.ts:129-132
  for (int i = 0; i <= n; i++) {
    const double t = z0 + bay * i;
    slabOn(out, f, x, t - 0.28, t + 0.28, 0, EAVES + 0.2, 0.3, iron);
  }
  // carreau-temple.ts:133
  rectOn(out, f, x, z0, z1, EAVES - 0.4, EAVES + 0.15, rib, 0.1);
}

// carreau-temple.ts:21 draw
inline void draw(MeshBuilder& out) {
  using palaces::F;
  using palaces::rectOn;
  using palaces::archOn;
  using palaces::slabOn;
  // carreau-temple.ts:22-27
  const palaces::Pal p = palaces::palette("#d9cdb3", "#59625f");
  const Rgb iron = hex("#4d5655");
  const Rgb rib = shade(iron, 1.18);
  const Rgb brick = hex("#8c7869");
  const Rgb glass{0.34, 0.39, 0.41};
  const Rgb zinc = hex("#6f787a");
  // carreau-temple.ts:28-62 the naves
  const std::array<std::array<double, 3>, 3> NAVES = {{{-33, -11, 14.2}, {-11, 11, 14.2}, {11, 33, 36}}};
  for (const auto& n3 : NAVES) {
    const double x0 = n3[0];
    const double x1 = n3[1];
    const double z1 = n3[2];
    const double w = x1 - x0;
    block(out, x0, x1, FRONT, z1, 0, EAVES, shade(glass, 0.85));
    roof(out, x0, x1, FRONT, z1, EAVES, APEX - EAVES, w / 2, 0, zinc);
    // carreau-temple.ts:34 the glass strip down each slope under the lantern
    for (const double s : {-1.0, 1.0}) {
      const double a = (x0 + x1) / 2 + s * w * 0.3;
      const double b = (x0 + x1) / 2 + s * w * 0.1;
      const double ya = EAVES + (APEX - EAVES) * 0.4;
      const double yb = EAVES + (APEX - EAVES) * 0.8;
      out.quad({V3{a, ya + 0.08, FRONT + 0.6}, V3{b, yb + 0.08, FRONT + 0.6}, V3{b, yb + 0.08, z1 - 0.6}, V3{a, ya + 0.08, z1 - 0.6}}, V3{s * 0.5, 0.86, 0}, UVQ, glass, 0);
    }
    gable(out, F::mz, FRONT, x0, x1, iron, rib, brick, glass);
    gable(out, F::pz, z1, x0, x1, iron, rib, brick, glass);
    // carreau-temple.ts:46 the lantern along the ridge
    const double cx = (x0 + x1) / 2;
    const double lw = 2.4;
    const double y0 = APEX - 1.05;
    block(out, cx - lw, cx + lw, FRONT + 0.2, z1 - 0.2, y0, APEX + 1, shade(glass, 0.95));
    roof(out, cx - lw - 0.2, cx + lw + 0.2, FRONT + 0.1, z1 - 0.1, APEX + 1, 0.9, lw + 0.2, 0, zinc);
    // carreau-temple.ts:51-53
    for (const double s : {-1.0, 1.0}) {
      for (double z = FRONT + 0.3; z < z1 - 0.2; z += 2.4) slabOn(out, s < 0 ? F::mx : F::px, cx + s * lw, z - 0.06, z + 0.06, y0, APEX + 1, 0.05, rib);
    }
    // carreau-temple.ts:54-60
    struct FZ { F f; double z; };
    for (const FZ& fz : {FZ{F::mz, FRONT + 0.2}, FZ{F::pz, z1 - 0.2}}) {
      archOn(out, fz.f, fz.z, cx - 1.1, APEX - 0.75, 1.4, 1.5, rib, 0.04);
      archOn(out, fz.f, fz.z, cx + 1.1, APEX - 0.75, 1.4, 1.5, rib, 0.04);
      archOn(out, fz.f, fz.z, cx - 1.1, APEX - 0.68, 1.2, 1.34, glass, 0.06);
      archOn(out, fz.f, fz.z, cx + 1.1, APEX - 0.68, 1.2, 1.34, glass, 0.06);
    }
  }
  // carreau-temple.ts:63-65 the low block filling the back of the L behind the middle nave, up to Rue de Picardie
  block(out, 0, 11, 14.2, 36, 0, 9.5, brick);
  block(out, 0, 11, 14.2, 36, 9.5, 10, iron);
  // carreau-temple.ts:66-68 the flanks: one great arch after another, on Rue Perree and on the Dupetit-Thouars side
  flank(out, F::px, 33, FRONT, 36, iron, rib, brick, glass);
  flank(out, F::mx, -33, FRONT, 14.2, iron, rib, brick, glass);
  // carreau-temple.ts:69-74 the stone doorway let into the Rue Perree flank, by the corner
  const double dz = FRONT + 8.8;
  slabOn(out, F::px, 33, dz - 2.1, dz + 2.1, 0, 4.3, 0.3, p.stone);
  archOn(out, F::px, 33.3, dz, 4.3, 4.2, 1.5, p.stone, 0);
  archOn(out, F::px, 33.3, dz, 0, 2.5, 3.5, shade(glass, 0.5), 0.05);
  for (const double s : {-1.0, 1.0}) rectOn(out, F::px, 33.3, dz + s * 1.7 - 0.08, dz + s * 1.7 + 0.08, 0.3, 4.1, p.deep, 0.03);
}

}  // namespace carreau_ts

// carreau-temple.ts:17 carreauTemple
inline void carreauTemple(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, carreau_ts::HX, carreau_ts::HZ, [](MeshBuilder& q) { carreau_ts::draw(q); });
}

}  // namespace geo
