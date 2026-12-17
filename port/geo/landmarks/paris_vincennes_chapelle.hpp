// landmarks/paris/vincennes/chapelle.ts — the Sainte-Chapelle de Vincennes: nave, three-sided apse, west front, north range. Complete line-by-line port;
// `// chapelle.ts:N` tags. Names live in geo::chapelle_vincennes_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace chapelle_vincennes_ts {

using bowl_ts::quadN;
using palaces::archOn;
using palaces::rectOn;

// chapelle.ts:17-37
inline const Rgb STONE = hex("#d8cfbb"), STONE_D = hex("#c4baa4"), SLATE = hex("#4a5058"), DARK = hex("#2e2c2a"), GLASS = hex("#3a4250");
constexpr double X_W = -20.5, X_E = 12.5, HW = 7, EAVES = 25.5, RIDGE = 39;
constexpr int APSE_SIDES = 3;
constexpr int BAYS = 5;
constexpr double BUTT_D = 2.2, BUTT_W = 1.4, PIN_H = 4.5;
constexpr double WIN_W = 4.2, WIN_Y0 = 4.5, WIN_H = 18;
constexpr double BAL_H = 1.1;
constexpr double ROSE_Y = 15, ROSE_W = 10, ROSE_H = 13;
constexpr double TUR_R = 1.6, TUR_TOP = 29, TUR_SPIRE = 5;
constexpr double DOOR_W = 4.5, DOOR_H = 7.5;
constexpr double N_RANGE[4] = {0, 15.5, HW, 17.5};
constexpr double N_H = 21, N_ROOF = 3.5;

// chapelle.ts:39
inline void nave(MeshBuilder& out, double y) {
  block(out, X_W, X_E, -HW, HW, y, y + EAVES, STONE);
  block(out, X_W - 0.3, X_E, -HW - 0.3, HW + 0.3, y, y + 1.2, STONE_D);
  block(out, X_W, X_E, -HW - 0.4, HW + 0.4, y + EAVES - 0.6, y + EAVES, STONE_D);
  block(out, X_W, X_E, HW + 0.1, HW + 0.4, y + EAVES, y + EAVES + BAL_H, STONE_D);
  block(out, X_W, X_E, -HW - 0.4, -HW - 0.1, y + EAVES, y + EAVES + BAL_H, STONE_D);
  const double bay = (X_E - X_W) / BAYS;
  for (int i = 0; i <= BAYS; i++) {
    const double x = X_W + i * bay;
    for (const double s : {-1.0, 1.0}) {
      const double z0 = s < 0 ? -HW - BUTT_D : HW, z1 = s < 0 ? -HW : HW + BUTT_D;
      block(out, x - BUTT_W / 2, x + BUTT_W / 2, z0, z1, y, y + EAVES - 1, STONE);
      pinnacle(out, x, s * (HW + BUTT_D / 2), y + EAVES - 1, PIN_H + 2, BUTT_W, STONE_D);
    }
    if (i == BAYS) continue;
    const double t = x + bay / 2;
    if (t > N_RANGE[0]) archOn(out, Face::pz, HW, t, y + N_H + 0.5, WIN_W * 0.9, EAVES - N_H - 2.5, GLASS);
    else archOn(out, Face::pz, HW, t, y + WIN_Y0, WIN_W, WIN_H, GLASS);
    archOn(out, Face::mz, -HW, t, y + WIN_Y0, WIN_W, WIN_H, GLASS);
  }
  const double yE = y + EAVES, yR = y + RIDGE;
  for (const double s : {-1.0, 1.0}) quadN(out, {{{X_W, yE, s * (HW + 0.4)}, {X_E, yE, s * (HW + 0.4)}, {X_E, yR, 0}, {X_W, yR, 0}}}, {0, 1, s}, SLATE);
  quadN(out, {{{X_W, yE, -HW}, {X_W, yE, HW}, {X_W, yR, 0}, {X_W, yR, 0}}}, {-1, 0, 0}, STONE);
}

// chapelle.ts:64
inline void apse(MeshBuilder& out, double y) {
  std::array<std::array<double, 2>, APSE_SIDES + 1> pts;
  for (int i = 0; i <= APSE_SIDES; i++) {
    const double a = -M_PI / 2 + (i * M_PI) / APSE_SIDES;
    pts[i] = {X_E + jsCos(a) * HW, jsSin(a) * HW};
  }
  const double yE = y + EAVES, yR = y + RIDGE;
  for (int i = 0; i < APSE_SIDES; i++) {
    const double ax = pts[i][0], az = pts[i][1], bx = pts[i + 1][0], bz = pts[i + 1][1];
    const double mx = (ax + bx) / 2 - X_E, mz = (az + bz) / 2, l = jsHypot({mx, mz}), nx = mx / l, nz = mz / l;
    quadN(out, {{{ax, y, az}, {bx, y, bz}, {bx, yE, bz}, {ax, yE, az}}}, {nx, 0, nz}, STONE);
    const double cx = X_E + mx + nx * 0.08, cz = mz + nz * 0.08, tx = -nz, tz = nx, w = WIN_W * 0.9;
    const double sp = y + WIN_Y0 + WIN_H - w * 0.6;
    quadN(out, {{{cx - tx * w / 2, y + WIN_Y0, cz - tz * w / 2}, {cx + tx * w / 2, y + WIN_Y0, cz + tz * w / 2},
                 {cx + tx * w / 2, sp, cz + tz * w / 2}, {cx - tx * w / 2, sp, cz - tz * w / 2}}}, {nx, 0, nz}, GLASS);
    quadN(out, {{{cx - tx * w / 2, sp, cz - tz * w / 2}, {cx + tx * w / 2, sp, cz + tz * w / 2},
                 {cx, sp + w * 0.6, cz}, {cx, sp + w * 0.6, cz}}}, {nx, 0, nz}, GLASS);
    quadN(out, {{{ax + (ax - X_E) * 0.05, yE, az * 1.05}, {bx + (bx - X_E) * 0.05, yE, bz * 1.05}, {X_E, yR, 0}, {X_E, yR, 0}}}, {nx, 1, nz}, SLATE);
    if (i > 0) {
      const double ux = (ax - X_E) / HW, uz = az / HW;
      block(out, ax + ux * BUTT_D / 2 - 0.7, ax + ux * BUTT_D / 2 + 0.7, az + uz * BUTT_D / 2 - 0.7, az + uz * BUTT_D / 2 + 0.7, y, y + EAVES - 1, STONE);
      pinnacle(out, ax + ux * BUTT_D / 2, az + uz * BUTT_D / 2, y + EAVES - 1, PIN_H + 2, BUTT_W, STONE_D);
    }
  }
  prism(out, X_E - 2, 0, y + RIDGE - 0.5, y + RIDGE + 6, 0.5, 6, SLATE, FIXED, 0.05);
}

// chapelle.ts:98
inline void westFront(MeshBuilder& out, double y) {
  archOn(out, Face::mx, X_W, 0, y + ROSE_Y, ROSE_W, ROSE_H, GLASS, 0.1);
  archOn(out, Face::mx, X_W, 0, y + ROSE_Y - 0.6, ROSE_W + 1.6, ROSE_H + 1.4, STONE_D, 0.05);
  block(out, X_W - 2.2, X_W, -4, 4, y, y + 11, STONE);
  quadN(out, {{{X_W - 2.2, y + 11, -4}, {X_W - 2.2, y + 11, 4}, {X_W - 2.2, y + 15.5, 0}, {X_W - 2.2, y + 15.5, 0}}}, {-1, 0, 0}, STONE);
  archOn(out, Face::mx, X_W - 2.2, 0, y + 0.3, DOOR_W, DOOR_H, DARK, 0.06);
  rectOn(out, Face::mx, X_W, -HW + 0.5, HW - 0.5, y + EAVES, y + EAVES + BAL_H, STONE_D, 0.3);
  for (const double s : {-1.0, 1.0}) {
    const double z = s * (HW + 0.6), x = X_W + 0.4;
    prism(out, x, z, y, y + TUR_TOP, TUR_R, 8, STONE);
    prism(out, x, z, y + TUR_TOP - 0.6, y + TUR_TOP, TUR_R + 0.35, 8, STONE_D);
    prism(out, x, z, y + TUR_TOP, y + TUR_TOP + TUR_SPIRE, TUR_R * 0.8, 8, STONE_D, FIXED, 0.05);
  }
}

// chapelle.ts:117
inline void northRange(MeshBuilder& out, double y) {
  const double x0 = N_RANGE[0], x1 = N_RANGE[1], z0 = N_RANGE[2], z1 = N_RANGE[3];
  block(out, x0, x1, z0, z1, y, y + N_H, STONE);
  block(out, x0 - 0.3, x1 + 0.3, z0, z1 + 0.3, y + N_H - 0.5, y + N_H, STONE_D);
  const double yE = y + N_H, yR = yE + N_ROOF, zm = (z0 + z1) / 2;
  quadN(out, {{{x0, yE, z1 + 0.3}, {x1, yE, z1 + 0.3}, {x1, yR, zm}, {x0, yR, zm}}}, {0, 1, 1}, SLATE);
  quadN(out, {{{x0, yE, z0}, {x1, yE, z0}, {x1, yR, zm}, {x0, yR, zm}}}, {0, 1, -1}, SLATE);
  for (const double sx : {x0, x1}) quadN(out, {{{sx, yE, z0}, {sx, yE, z1}, {sx, yR, zm}, {sx, yR, zm}}}, {sx == x0 ? -1.0 : 1.0, 0, 0}, STONE);
  for (int i = 0; i < 4; i++) {
    const double t = x0 + 2 + i * ((x1 - x0 - 4) / 3);
    archOn(out, Face::pz, z1, t, y + 3, 1.8, 4.5, GLASS);
    archOn(out, Face::pz, z1, t, y + 12, 1.8, 5, GLASS);
  }
}

}  // namespace chapelle_vincennes_ts

// chapelle.ts:134
inline void chapelleVincennes(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  chapelle_vincennes_ts::nave(out, y);
  chapelle_vincennes_ts::apse(out, y);
  chapelle_vincennes_ts::westFront(out, y);
  chapelle_vincennes_ts::northRange(out, y);
}

}  // namespace geo
