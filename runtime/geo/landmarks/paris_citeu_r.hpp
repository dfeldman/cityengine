// landmarks/paris/citeu/fondation-biermans-lapotre.ts. `// file.ts:N` tags. batch2_tag::block() is batch2_tag::block. Names live in geo::citeu_r_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_batch2_fronts.hpp"

namespace geo {
namespace citeu_r_ts {

using palaces::rectOn;
using Box = std::array<double, 4>;

namespace bl {
// fondation-biermans-lapotre.ts:16-53
inline const Rgb BRICK = hex("#a4523b"), STONE = hex("#e3d8bf"), SLATE = hex("#4b5058"), GLASS = hex("#2c3238");
inline const Rgb CLOCK = hex("#f2eee4");
inline const double brick = surfaceTag("brick"), ashlar = surfaceTag("ashlar");
constexpr double GROUND = 4.6, FL = 3.2, BRICK_FLOORS = 4, TOP = 3.0;
constexpr double EAVES = GROUND + BRICK_FLOORS * FL + TOP;
constexpr double BAY = 3.4, WIN_W = 1.4, WIN_H = 1.9, QUOIN = 0.9, CORNICE = 0.35;
inline const Box BAR = {-6.7, 6.7, -14.6, 24.3};
inline const Box FRONT = {-16.9, 16.9, -27.8, -14.6};
inline const Box BACK = {-17.0, 16.8, 24.3, 37.6};
inline const Box NECK = {-9.7, 9.5, 21.3, 24.3};
inline const Box STAIR = {-4.8, 5.0, -29.4, -27.8};
constexpr double FRONTIS_Z = (-14.6 + 21.3) / 2, FRONTIS_W = 10, FRONTIS_D = 1.6, FRONTIS_DEEP = 3.5, FRONTIS_ANGLE = -M_PI / 2;
constexpr int ARCH_SEGS = 6;
constexpr double PAV_ROOF = 9.5, PAV_INSET = 5, BAR_ROOF = 7.5, ROOF_OVER = 0.5;
constexpr double STEPS = 5, STEP_H = 1.9, STEP_IN = 0.85, TURRET_R = 1.25, TURRET_SPIRE = 5.5, TURRET_UP = 2.2;
constexpr double DORMER_W = 6.5, DORMER_STEPS = 3, DORMER_STEP_H = 1.6;
struct Dorm { Face f; double t; const Box* b; };
inline const std::array<Dorm, 9> DORMERS = {{
  {Face::mx, -21.2, &FRONT}, {Face::px, -21.2, &FRONT}, {Face::mx, 31, &BACK}, {Face::px, 31, &BACK},
  {Face::mz, -11.5, &FRONT}, {Face::mz, 11.5, &FRONT}, {Face::pz, -11.5, &BACK}, {Face::pz, 11.5, &BACK}, {Face::pz, 0, &BACK},
}};
constexpr double BAR_DORMER_STEP = 6.5;
inline const std::array<std::array<double, 2>, 5> CHIMNEYS = {{{-3.5, -8}, {3.5, 4}, {-3.5, 16}, {8, 31}, {-8, -21}}};

struct FacePlane { Face f; double plane, t0, t1; };
// fondation-biermans-lapotre.ts:56
inline std::array<FacePlane, 4> faces(const Box& b) {
  return {{{Face::mz, b[2], b[0], b[1]}, {Face::pz, b[3], b[0], b[1]}, {Face::mx, b[0], b[2], b[3]}, {Face::px, b[1], b[2], b[3]}}};
}
inline double outward(Face f) { return f == Face::mz || f == Face::mx ? -1 : 1; }

// fondation-biermans-lapotre.ts:168 a point on a face: t along it, y up, d proud of it (rectOn's convention)
inline V3 at(Face f, double plane, double t, double y, double d) {
  return f == Face::mz ? V3{t, y, plane - d} : f == Face::pz ? V3{t, y, plane + d} : f == Face::mx ? V3{plane - d, y, t} : V3{plane + d, y, t};
}
inline V3 NORMAL(Face f) { return f == Face::mz ? V3{0, 0, -1} : f == Face::pz ? V3{0, 0, 1} : f == Face::mx ? V3{-1, 0, 0} : V3{1, 0, 0}; }

// fondation-biermans-lapotre.ts:174 a fan of segments from (t, cy) between angles a0..a1, radius r
inline void fan(MeshBuilder& out, Face f, double plane, double t, double cy, double r, double a0, double a1, int n, const Rgb& c, double d) {
  for (int i = 0; i < n; i++) {
    const double b0 = a0 + (a1 - a0) * i / n, b1 = a0 + (a1 - a0) * (i + 1) / n;
    out.quad({{at(f, plane, t, cy, d), at(f, plane, t + jsCos(b0) * r, cy + jsSin(b0) * r, d),
      at(f, plane, t + jsCos(b1) * r, cy + jsSin(b1) * r, d), at(f, plane, t, cy, d)}}, NORMAL(f),
      {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, 0);
  }
}
// fondation-biermans-lapotre.ts:184 a round-headed opening w wide, h tall overall, sill at y0
inline void arch(MeshBuilder& out, Face f, double plane, double t, double y0, double w, double h, const Rgb& c, double d) {
  rectOn(out, f, plane, t - w / 2, t + w / 2, y0, y0 + h - w / 2, c, d);
  fan(out, f, plane, t, y0 + h - w / 2, w / 2, 0, M_PI, ARCH_SEGS, c, d);
}
// fondation-biermans-lapotre.ts:187
inline void disc(MeshBuilder& out, Face f, double plane, double t, double cy, double r, const Rgb& c, double d) {
  fan(out, f, plane, t, cy, r, 0, M_PI * 2, ARCH_SEGS * 2, c, d);
}

// fondation-biermans-lapotre.ts:60 a wing: the stone base, the brick body, string courses, quoins, windows in bays (skipping covered spans)
inline void wing(MeshBuilder& out, const Box& b, double g, const std::function<bool(Face, double)>& skip) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], yb = g + GROUND, ye = g + EAVES;
  batch2_tag::block(out, x0, x1, z0, z1, g, yb, STONE, ashlar);
  batch2_tag::block(out, x0, x1, z0, z1, yb, ye, BRICK, brick);
  const double c = 0.12;
  batch2_tag::block(out, x0 - c, x1 + c, z0 - c, z1 + c, yb - 0.4, yb, STONE, ashlar);
  batch2_tag::block(out, x0 - 0.6, x1 + 0.6, z0 - 0.6, z1 + 0.6, ye - TOP - 0.25, ye - TOP, STONE, ashlar);
  batch2_tag::block(out, x0 - CORNICE, x1 + CORNICE, z0 - CORNICE, z1 + CORNICE, ye - 0.4, ye, STONE, ashlar);
  for (double x : {x0, x1}) for (double z : {z0, z1}) {
    batch2_tag::block(out, x - c, x + c, z - c, z + c, yb, ye, STONE, ashlar);
    batch2_tag::block(out, std::min(x, x + (x == x0 ? QUOIN : -QUOIN)), std::max(x, x + (x == x0 ? QUOIN : -QUOIN)),
      std::min(z, z + (z == z0 ? QUOIN : -QUOIN)), std::max(z, z + (z == z0 ? QUOIN : -QUOIN)), yb, ye, STONE, ashlar);
  }
  for (const FacePlane& fp : faces(b)) {
    const Face f = fp.f; const double plane = fp.plane, t0 = fp.t0, t1 = fp.t1;
    const double n = std::max(1.0, std::floor((t1 - t0 - 1.5) / BAY)), step = (t1 - t0) / n;
    for (int i = 0; i < (int)n; i++) {
      const double t = t0 + step * (i + 0.5);
      if (skip(f, t)) continue;
      // the ground floor: tall round-headed openings
      arch(out, f, plane, t, g + 0.9, WIN_W + 0.3, 3.2, GLASS, 0.06);
      for (int s = 0; s <= (int)BRICK_FLOORS; s++) {
        const double y = yb + s * FL + 0.7, h = s == (int)BRICK_FLOORS ? TOP - 0.9 : WIN_H;
        rectOn(out, f, plane, t - WIN_W / 2 - 0.25, t + WIN_W / 2 + 0.25, y - 0.25, y + h + 0.3, STONE, 0.04);
        rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, y, y + h, GLASS, 0.07);
      }
    }
  }
}

// fondation-biermans-lapotre.ts:87 a stepped brick gable on a face, stone copings on each step; returns its top
inline double steppedGable(MeshBuilder& out, Face f, double plane, double t, double w, double y0, double steps,
                           double stepH, double stepIn, double depth) {
  const double s = outward(f);
  double y = y0, hw = w / 2;
  for (int i = 0; i < (int)steps; i++, y += stepH, hw -= stepIn) {
    const double a = plane + s * 0.15, d = plane - s * depth;
    const double p0 = std::min(a, d), p1 = std::max(a, d);
    if (f == Face::mz || f == Face::pz) {
      batch2_tag::block(out, t - hw, t + hw, p0, p1, y, y + stepH, BRICK, brick);
      batch2_tag::block(out, t - hw - 0.1, t + hw + 0.1, p0 - 0.08, p1 + 0.08, y + stepH - 0.18, y + stepH, STONE, ashlar);
    } else {
      batch2_tag::block(out, p0, p1, t - hw, t + hw, y, y + stepH, BRICK, brick);
      batch2_tag::block(out, p0 - 0.08, p1 + 0.08, t - hw - 0.1, t + hw + 0.1, y + stepH - 0.18, y + stepH, STONE, ashlar);
    }
  }
  return y;
}

// fondation-biermans-lapotre.ts:105
inline void pavilionRoof(MeshBuilder& out, const Box& b, double y) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], o = ROOF_OVER;
  roof(out, x0 - o, x1 + o, z0 - o, z1 + o, y, PAV_ROOF, PAV_INSET, (z1 - z0) / 2 + o, SLATE);
}

// fondation-biermans-lapotre.ts:143 drawn on the -z face of its own frame: the wall at z = 0, the centre at x = 0
inline void frontispiece(MeshBuilder& out, double g, double ye) {
  const double fx1 = FRONTIS_W / 2, fx0 = -fx1, fz0 = -FRONTIS_D, fz1 = 0.5;
  batch2_tag::block(out, fx0 - 1, fx1 + 1, fz0 - 0.3, fz1, g, g + GROUND + 0.6, STONE, ashlar);
  batch2_tag::block(out, fx0, fx1, fz0, fz1, g + GROUND, ye, BRICK, brick);
  arch(out, Face::mz, fz0 - 0.3, 0, g + 0.6, 3.2, 3.6, GLASS, 0.06);
  rectOn(out, Face::mz, fz0 - 0.3, -4.6, -2.0, g + 0.8, g + 4.6, STONE, 0.12);
  rectOn(out, Face::mz, fz0 - 0.3, 2.0, 4.6, g + 0.8, g + 4.6, STONE, 0.12);
  batch2_tag::block(out, -3.4, 3.4, fz0 - 2.2, fz0 - 0.3, g, g + 0.6, STONE, ashlar);
  for (int s = 0; s < (int)BRICK_FLOORS - 1; s++) for (double t : {-2.5, 0.0, 2.5}) {
    const double y = g + GROUND + s * FL + 0.7;
    rectOn(out, Face::mz, fz0, t - 0.8, t + 0.8, y - 0.25, y + WIN_H + 0.3, STONE, 0.04);
    rectOn(out, Face::mz, fz0, t - 0.55, t + 0.55, y, y + WIN_H, GLASS, 0.07);
  }
  const double yl = g + GROUND + (BRICK_FLOORS - 1) * FL;
  batch2_tag::block(out, fx0, fx1, fz0 - 0.2, fz1, yl, ye + 1.2, STONE, ashlar);
  for (double t : {-3.6, -1.2, 1.2, 3.6}) arch(out, Face::mz, fz0 - 0.2, t, yl + 0.6, 1.5, FL + 1.0, GLASS, 0.05);
  const double top = steppedGable(out, Face::mz, fz0, 0, fx1 - fx0, ye + 1.2, STEPS, STEP_H, STEP_IN, FRONTIS_DEEP);
  roof(out, fx0 + 0.6, fx1 - 0.6, fz0 + FRONTIS_DEEP, fz0 + FRONTIS_DEEP + 4, ye, STEPS * STEP_H, (fx1 - fx0) / 2 - 0.6, 0, SLATE);
  batch2_tag::block(out, -0.4, 0.4, fz0 - 0.1, fz0 + 0.7, top, top + 1.2, STONE, ashlar);
  const double yc = ye + 1.2 + STEP_H * 2.3;
  disc(out, Face::mz, fz0 - 0.15, 0, yc, 1.25, STONE, 0.02);
  disc(out, Face::mz, fz0 - 0.15, 0, yc, 1.0, CLOCK, 0.06);
  for (double x : {fx0, fx1}) turret(out, x, fz0, yl, ye + TURRET_UP, TURRET_R, TURRET_SPIRE, STONE, SLATE);
}
}  // namespace bl

// fondation-biermans-lapotre.ts:110
inline void fondationBiermansLapotre(MeshBuilder& out, const Fit& fit) {
  using namespace bl;
  const double g = fit.grade.value_or(0), ye = g + EAVES;
  auto inX = [](double t, double a, double b) -> bool { return t > a && t < b; };
  // the wings; no windows where another volume covers the face
  wing(out, FRONT, g, [&](Face f, double t) { return (f == Face::pz && inX(t, BAR[0] - 1, BAR[1] + 1)) || (f == Face::mz && inX(t, STAIR[0] - 0.5, STAIR[1] + 0.5)); });
  wing(out, BACK, g, [&](Face f, double t) { return f == Face::mz && inX(t, NECK[0] - 1, NECK[1] + 1); });
  wing(out, {BAR[0], BAR[1], BAR[2], NECK[2]}, g, [&](Face f, double t) { return f == Face::mz || f == Face::pz || (f == Face::px && inX(t, FRONTIS_Z - FRONTIS_W / 2 - 1, FRONTIS_Z + FRONTIS_W / 2 + 1)); });
  wing(out, NECK, g, [](Face f, double) { return f == Face::mz || f == Face::pz; });
  pavilionRoof(out, FRONT, ye);
  pavilionRoof(out, BACK, ye);
  roof(out, BAR[0] - ROOF_OVER, BAR[1] + ROOF_OVER, FRONT[3] - 2, BACK[2] + 2, ye, BAR_ROOF, (BAR[1] - BAR[0]) / 2 + ROOF_OVER, 0, SLATE);
  // roof dormers along the bar
  for (double z = BAR[2] + 4; z < NECK[2] - 3; z += BAR_DORMER_STEP) for (Face f : {Face::mx, Face::px}) {
    const double x = f == Face::mx ? BAR[0] + 0.8 : BAR[1] - 0.8, s = outward(f);
    batch2_tag::block(out, std::min(x, x - s * 1.6), std::max(x, x - s * 1.6), z - 0.9, z + 0.9, ye, ye + 2.2, STONE, ashlar);
    rectOn(out, f, x, z - 0.55, z + 0.55, ye + 0.3, ye + 1.8, GLASS, 0.05);
    roof(out, std::min(x, x - s * 1.6) - 0.1, std::max(x, x - s * 1.6) + 0.1, z - 1.1, z + 1.1, ye + 2.2, 1.0, 0, 1.1, SLATE);
  }
  // stepped dormer gables on the pavilions
  for (const Dorm& dm : DORMERS) {
    const Face f = dm.f; const double t = dm.t; const Box& b = *dm.b;
    const double plane = f == Face::mz ? b[2] : f == Face::pz ? b[3] : f == Face::mx ? b[0] : b[1];
    steppedGable(out, f, plane, t, DORMER_W, ye - 0.4, DORMER_STEPS, DORMER_STEP_H, 1.0, 1.6);
    rectOn(out, f, plane + outward(f) * 0.15, t - 0.8, t + 0.8, ye + 0.3, ye + 2.4, GLASS, 0.05);
  }
  for (const auto& xz : CHIMNEYS) batch2_tag::block(out, xz[0] - 0.6, xz[0] + 0.6, xz[1] - 0.9, xz[1] + 0.9, ye + 3, ye + PAV_ROOF - 1, BRICK, brick);
  // the stair bay the OSM outline pushes out of the far pavilion's end: plain brick on stone
  wing(out, STAIR, g, [](Face f, double) { return f == Face::pz; });
  // the frontispiece, centred on the bar's Boulevard Jourdan flank between the pavilions (+x)
  MeshBuilder part;
  frontispiece(part, g, ye);
  placed(out, part, FRONTIS_ANGLE, BAR[1], FRONTIS_Z);
}

}  // namespace citeu_r_ts
}  // namespace geo
