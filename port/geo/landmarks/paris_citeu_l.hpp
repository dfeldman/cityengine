// landmarks/paris/citeu/maison-armeniens.ts. `// file.ts:N` tags. batch2_tag::block() is batch2_tag::block. Names live in geo::citeu_l_ts.
#pragma once
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_batch2_fronts.hpp"

namespace geo {
namespace citeu_l_ts {

using palaces::rectOn;
using palaces::archOn;
using Box = std::array<double, 4>;

namespace armeniens {
// maison-armeniens.ts:20-32
inline const Rgb STONE = hex("#d8ccb2"), CARVE = hex("#b9ab8e"), SLATE = hex("#5d6168"), WIN = hex("#3a3f45");
inline const Rgb SHUTTER = hex("#6a5444"), IRON = hex("#2a2a2a"), FLAT = hex("#8e8b84");
constexpr double GF = 3.6, FLOOR = 3.1, LEVELS = 5;
constexpr double EAVE = GF + (LEVELS - 1) * FLOOR;
constexpr double RIDGE_H = 5.2;
inline const Box MAIN = {-12.7, 0.0, -20.1, 17.5};
inline const Box PORCH = {-11.6, -1.1, -23.2, -20.1};
constexpr double PORCH_H = 4.0;
inline const Box ANNEX = {0.0, 14.2, -12.8, -9.2};
constexpr double ANNEX_H = 7.0;
constexpr double TOWER_H = EAVE + 1.5;
inline const Box TOWER = {-10.8, -2.5, 17.5, 21.7};
inline const Box WBAY = {-13.4, -12.7, -16.5, -5.0};
constexpr double SIDE_BAY = 3.1;

// maison-armeniens.ts:34
inline void window(MeshBuilder& out, Face f, double plane, double t, double y, bool top) {
  if (top) {
    archOn(out, f, plane, t, y + 0.4, 1.4, 2.4, WIN, 0.05);
    archOn(out, f, plane, t, y + 0.2, 1.9, 2.9, CARVE, 0.03);
  } else {
    rectOn(out, f, plane, t - 0.65, t + 0.65, y + 0.5, y + 2.5, WIN, 0.05);
    rectOn(out, f, plane, t - 0.65, t + 0.65, y + 1.6, y + 2.5, SHUTTER, 0.07);
  }
  rectOn(out, f, plane, t - 0.75, t + 0.75, y + 0.5, y + 1.05, IRON, 0.12);
}

// maison-armeniens.ts:45
inline void face(MeshBuilder& out, Face f, double plane, double t0, double t1, double g, int n) {
  const double step = (t1 - t0) / n;
  for (int k = 0; k < n; k++) {
    const double t = t0 + (k + 0.5) * step;
    for (int j = 0; j < (int)LEVELS; j++) window(out, f, plane, t, g + (j == 0 ? 0.2 : GF + (j - 1) * FLOOR), j == (int)LEVELS - 1);
  }
  rectOn(out, f, plane, t0, t1, g + EAVE - 0.7, g + EAVE - 0.2, CARVE, 0.1);
  rectOn(out, f, plane, t0, t1, g + GF - 0.25, g + GF, CARVE, 0.08);
}

// maison-armeniens.ts:56 a stone gable triangle on a ±z end, a carved band up its rakes, paired small windows in it
inline void gable(MeshBuilder& out, Face f, double z, double g) {
  const double x0 = MAIN[0], x1 = MAIN[1], y0 = g + EAVE, y1 = y0 + RIDGE_H, cx = (x0 + x1) / 2, s = f == Face::mz ? -1 : 1;
  const double zz = z + s * 0.02;
  const V3 n = {0, 0, s};
  auto tri = [&](double a, double b, const Rgb& c, double dz, double inset) {
    const std::array<V3, 4> p = {{{a + inset, y0, zz + s * dz}, {b - inset, y0, zz + s * dz}, {cx, y1 - inset * 0.8, zz + s * dz}, {cx, y1 - inset * 0.8, zz + s * dz}}};
    const std::array<V3, 4> q = s > 0 ? p : std::array<V3, 4>{{p[1], p[0], p[3], p[2]}};
    out.quad(q, n, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, 0);
  };
  tri(x0 - 0.3, x1 + 0.3, CARVE, 0.26, 0);
  tri(x0, x1, STONE, 0.3, 0.6);
  for (double dx : {-3.2, 0.0, 3.2}) {
    const double h = dx == 0 ? 2.2 : 1.2;
    for (double p : {-0.4, 0.4}) rectOn(out, f, z + s * 0.3, cx + dx + p - 0.3, cx + dx + p + 0.3, y0 + 0.5, y0 + 0.5 + h, WIN, 0.03);
  }
}
}  // namespace armeniens

// maison-armeniens.ts:72
inline void maisonArmeniens(MeshBuilder& out, const Fit& fit) {
  using namespace armeniens;
  const double g = fit.grade.value_or(0);
  const double x0 = MAIN[0], x1 = MAIN[1], z0 = MAIN[2], z1 = MAIN[3];
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, g + EAVE, STONE);
  roof(out, x0 - 0.35, x1 + 0.35, z0 - 0.2, z1 + 0.2, g + EAVE, RIDGE_H, (x1 - x0) / 2 + 0.35, 0, SLATE);
  gable(out, Face::mz, z0, g);
  gable(out, Face::pz, z1, g);
  face(out, Face::mz, z0, x0 + 0.8, x1 - 0.8, g, 3);
  const int n = (int)jsRound((z1 - z0 - 2) / SIDE_BAY);
  face(out, Face::px, x1, z0 + 1, z1 - 1, g, n);
  face(out, Face::mx, WBAY[0], z0 + 1, WBAY[2] - 0.3, g, 1);
  face(out, Face::mx, x0, WBAY[3] + 0.3, z1 - 1, g, n - 5);
  // the west pilastered bay
  batch2_tag::block(out, WBAY[0], x0, WBAY[2], WBAY[3], g - 0.3, g + EAVE, STONE);
  face(out, Face::mx, WBAY[0], WBAY[2], WBAY[3], g, 3);
  for (double z : {WBAY[2], WBAY[3]}) batch2_tag::block(out, WBAY[0] - 0.3, WBAY[0] + 0.2, z - 0.3, z + 0.3, g, g + EAVE, CARVE);
  // the stair tower at the back, slate cap
  const double tx0 = TOWER[0], tx1 = TOWER[1], tz0 = TOWER[2], tz1 = TOWER[3];
  batch2_tag::block(out, tx0, tx1, tz0, tz1, g - 0.3, g + TOWER_H, STONE);
  roof(out, tx0 - 0.2, tx1 + 0.2, tz0, tz1 + 0.2, g + TOWER_H, 2.4, (tx1 - tx0) / 2 + 0.2, 1.5, SLATE);
  for (int j = 0; j < (int)LEVELS; j++) rectOn(out, Face::pz, tz1, -7.1, -6.2, g + 1.2 + j * FLOOR, g + 2.6 + j * FLOOR, WIN, 0.05);
  // the low porch before the boulevard gable: carved frieze, flat terrace in roof colour inset behind its coping
  const double px0 = PORCH[0], px1 = PORCH[1], pz0 = PORCH[2], pz1 = PORCH[3];
  batch2_tag::block(out, px0, px1, pz0, pz1, g - 0.3, g + PORCH_H - 0.8, STONE);
  for (Face f : {Face::mz, Face::mx, Face::px}) {
    const double plane = f == Face::mz ? pz0 : f == Face::mx ? px0 : px1;
    const double a = f == Face::mz ? px0 : pz0, b = f == Face::mz ? px1 : pz1;
    rectOn(out, f, plane, a, b, g + PORCH_H - 1.5, g + PORCH_H - 0.9, CARVE, 0.08);
  }
  for (double x : {px0 + 2.2, (px0 + px1) / 2, px1 - 2.2}) archOn(out, Face::mz, pz0, x, g + 0.2, 1.6, 2.4, WIN, 0.05);
  batch2_tag::block(out, px0 - 0.15, px1 + 0.15, pz0 - 0.15, pz1, g + PORCH_H - 0.8, g + PORCH_H - 0.5, CARVE);
  const Box cop[3] = {{px0 - 0.15, px1 + 0.15, pz0 - 0.15, pz0 + 0.15}, {px0 - 0.15, px0 + 0.15, pz0, pz1}, {px1 - 0.15, px1 + 0.15, pz0, pz1}};
  for (const Box& q : cop) batch2_tag::block(out, q[0], q[1], q[2], q[3], g + PORCH_H - 0.5, g + PORCH_H, STONE);
  batch2_tag::block(out, px0 + 0.15, px1 - 0.15, pz0 + 0.15, pz1, g + PORCH_H - 0.5, g + PORCH_H - 0.45, FLAT);
  // the east annex, two storeys, flat roof behind a coping; entrance porch with gabled hood on its front
  const double ax0 = ANNEX[0], ax1 = ANNEX[1], az0 = ANNEX[2], az1 = ANNEX[3];
  batch2_tag::block(out, ax0, ax1, az0, az1, g - 0.3, g + ANNEX_H, STONE);
  batch2_tag::block(out, ax0, ax1 + 0.1, az0 - 0.1, az1 + 0.1, g + ANNEX_H, g + ANNEX_H + 0.4, CARVE);
  batch2_tag::block(out, ax0, ax1 - 0.3, az0 + 0.3, az1 - 0.3, g + ANNEX_H + 0.4, g + ANNEX_H + 0.45, FLAT);
  for (double x = ax0 + 4; x < ax1 - 1; x += 2.6) {
    rectOn(out, Face::mz, az0, x - 0.6, x + 0.6, g + 0.8, g + 2.8, WIN, 0.05);
    rectOn(out, Face::mz, az0, x - 0.6, x + 0.6, g + 4.0, g + 6.0, WIN, 0.05);
  }
  const double ex = ax0 + 1.8;
  batch2_tag::block(out, ex - 1.4, ex + 1.4, az0 - 0.9, az0, g - 0.3, g + 3.6, STONE);
  roof(out, ex - 1.6, ex + 1.6, az0 - 1.0, az0, g + 3.6, 1.2, 1.6, 0, SLATE);
  archOn(out, Face::mz, az0 - 0.9, ex, g, 1.8, 2.9, CARVE, 0.04);
  archOn(out, Face::mz, az0 - 0.9, ex, g, 1.2, 2.5, WIN, 0.07);
}

}  // namespace citeu_l_ts
}  // namespace geo
