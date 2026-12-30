// landmarks/paris/citeu/maison-internationale.ts. `// file.ts:N` tags. batch2_tag::block() is batch2_tag::block. Names live in geo::citeu_m_ts.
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
namespace citeu_m_ts {

using palaces::rectOn;

namespace intl {
// maison-internationale.ts:17-45
inline const Rgb STONE = hex("#e4d8bf"), BRICK = hex("#d2a690"), SLATE = hex("#4b5359"), GLASS = hex("#3a4248"), CHIM = hex("#b0664c");
inline const double stone = surfaceTag("ashlar"), brick = surfaceTag("brick");
constexpr double G = 4.6, FL = 3.4, EAVES = G + 3 * FL;
constexpr double WIN_W = 1.3, WIN_H = 2.1, BAY = 3.6, SUR = 0.22;
constexpr double CORNICE = 0.7, QUOIN = 1.1;
constexpr double MANSARD_H = 5.2, MANSARD_IN = 2.2, PAV_H = 10, PAV_LIFT = 1.6;

enum class Kind { range, pavilion, hall };
struct Part { double x0, x1, z0, z1; Kind kind; };
inline const std::array<Part, 7> PARTS = {{
  {-63.2, -51.1, -22.3, 13.1, Kind::pavilion},
  {-51.1, -24.5, -20.8, 13.5, Kind::range},
  {-24.6, -11.0, -33.8, 35.7, Kind::range},
  {-11.0, 26.4, -24.9, 2.6, Kind::hall},
  {26.4, 40.2, -33.7, 35.5, Kind::range},
  {40.0, 55.7, -14.7, 9.6, Kind::range},
  {55.7, 69.1, -18.9, 9.7, Kind::pavilion},
}};
inline const std::array<std::array<double, 4>, 2> FRONT_PAVILIONS = {{{-24.6, -11.0, -33.8, -20.8}, {26.4, 40.2, -33.7, -20.7}}};

// maison-internationale.ts:42
inline void chimney(MeshBuilder& out, double x, double z, double y0, double h) {
  batch2_tag::block(out, x - 0.6, x + 0.6, z - 0.9, z + 0.9, y0, y0 + h, CHIM, brick);
  batch2_tag::block(out, x - 0.75, x + 0.75, z - 1.05, z + 1.05, y0 + h, y0 + h + 0.35, STONE, stone);
}

// maison-internationale.ts:48 walls, stone dressings and windows of one rectangle, eaves at y + e
inline void walls(MeshBuilder& out, double y, double x0, double x1, double z0, double z1, double e, bool arcade) {
  batch2_tag::block(out, x0, x1, z0, z1, y, y + e, BRICK, brick);
  batch2_tag::block(out, x0 - 0.12, x1 + 0.12, z0 - 0.12, z1 + 0.12, y, y + 1.0, STONE, stone);
  batch2_tag::block(out, x0 - 0.25, x1 + 0.25, z0 - 0.25, z1 + 0.25, y + e - CORNICE, y + e, STONE, stone);
  for (double yb : {G, G + FL}) batch2_tag::block(out, x0 - 0.08, x1 + 0.08, z0 - 0.08, z1 + 0.08, y + yb - 0.25, y + yb, STONE, stone);
  const double qs[4][2] = {{x0, z0}, {x1, z0}, {x0, z1}, {x1, z1}};
  for (const auto& q : qs) {
    const double qx = q[0], qz = q[1];
    batch2_tag::block(out, qx - QUOIN / 2, qx + QUOIN / 2, qz - QUOIN / 2, qz + QUOIN / 2, y, y + e - CORNICE, STONE, stone);
  }
  struct FP { Face f; double plane, t0, t1; };
  const FP faces[4] = {{Face::mz, z0, x0, x1}, {Face::pz, z1, x0, x1}, {Face::mx, x0, z0, z1}, {Face::px, x1, z0, z1}};
  for (const FP& fp : faces) {
    const Face f = fp.f; const double plane = fp.plane, t0 = fp.t0, t1 = fp.t1;
    const int n = (int)std::max(1.0, std::floor((t1 - t0 - 2 * QUOIN) / BAY));
    const double step = (t1 - t0 - 2 * QUOIN) / n;
    for (int i = 0; i < n; i++) {
      const double t = t0 + QUOIN + step * (i + 0.5);
      for (int s = 0; s < 4; s++) {
        const double ys = s == 0 ? y + 1.3 : y + G + (s - 1) * FL + 0.7, h = s == 0 ? (arcade ? G - 1.6 : WIN_H + 0.3) : WIN_H;
        const double w = s == 0 && arcade ? WIN_W * 1.5 : WIN_W;
        rectOn(out, f, plane, t - w / 2 - SUR, t + w / 2 + SUR, ys - SUR, ys + h + SUR, STONE, 0.04);
        rectOn(out, f, plane, t - w / 2, t + w / 2, ys, ys + h, GLASS, 0.07);
        if (s == 0 && arcade) rectOn(out, f, plane, t - w / 2 - SUR, t + w / 2 + SUR, ys + h - 0.5, ys + h + SUR, STONE, 0.08);
      }
    }
  }
}

// maison-internationale.ts:73 stone dormers along a long face of a mansard, in step with the bays below
inline void dormers(MeshBuilder& out, double y, double x0, double x1, double z, double out_) {
  const int n = (int)std::max(1.0, std::floor((x1 - x0 - 2 * QUOIN) / BAY));
  const double step = (x1 - x0 - 2 * QUOIN) / n;
  for (int i = 0; i < n; i++) {
    const double t = x0 + QUOIN + step * (i + 0.5), zf = z - out_ * 0.6, zb = zf - out_ * 1.6;
    batch2_tag::block(out, t - 0.95, t + 0.95, std::min(zf, zb), std::max(zf, zb), y, y + 2.4, STONE, stone);
    rectOn(out, out_ < 0 ? Face::mz : Face::pz, zf, t - 0.55, t + 0.55, y + 0.3, y + 2.0, GLASS, 0.05);
    roof(out, t - 1.1, t + 1.1, std::min(zf, zb) - 0.1, std::max(zf, zb) + 0.1, y + 2.4, 1.2, 1.1, 0, SLATE);
  }
}
}  // namespace intl

// maison-internationale.ts:83
inline void maisonInternationale(MeshBuilder& out, const Fit& fit) {
  using namespace intl;
  const double y = fit.grade.value_or(0);
  for (const Part& pt : PARTS) {
    const double x0 = pt.x0, x1 = pt.x1, z0 = pt.z0, z1 = pt.z1;
    const double e = pt.kind == Kind::hall ? EAVES - FL : pt.kind == Kind::pavilion ? EAVES + PAV_LIFT : EAVES;
    walls(out, y, x0, x1, z0, z1, e, pt.kind == Kind::hall);
    const double yr = y + e;
    if (pt.kind == Kind::pavilion) {
      roof(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, yr, PAV_H * 0.7, std::min(3.0, (x1 - x0) / 3), std::min(3.0, (z1 - z0) / 3), SLATE);
      roof(out, x0 + 2.7, x1 - 2.7, z0 + 2.7, z1 - 2.7, yr + PAV_H * 0.7, PAV_H * 0.3, (x1 - x0) / 2 - 3, 0.5, SLATE);
      chimney(out, (x0 + x1) / 2, z0 + 5, yr, PAV_H + 2);
      chimney(out, (x0 + x1) / 2, z1 - 5, yr, PAV_H + 2);
      continue;
    }
    const bool along = x1 - x0 > z1 - z0;
    roof(out, x0 - 0.25, x1 + 0.25, z0 - 0.25, z1 + 0.25, yr, MANSARD_H, MANSARD_IN, MANSARD_IN, SLATE);
    if (along) {
      dormers(out, yr, x0, x1, z0 + 0.4, -1);
      dormers(out, yr, x0, x1, z1 - 0.4, 1);
      for (double cx : {x0 + 4, x1 - 4}) chimney(out, cx, (z0 + z1) / 2, yr, MANSARD_H + 2.5);
    } else {
      for (double cz : {z0 + 18, (z0 + z1) / 2 + 8, z1 - 4}) chimney(out, x0 + 2.5, cz, yr, MANSARD_H + 2);
    }
  }
  // the two lawn pavilions of the cross wings: a storey higher, under the great steep pyramids that mark the front
  for (const auto& fp : FRONT_PAVILIONS) {
    const double x0 = fp[0], x1 = fp[1], z0 = fp[2], z1 = fp[3];
    const double e = EAVES + PAV_LIFT;
    walls(out, y, x0, x1, z0, z1, e, false);
    roof(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, y + e, PAV_H * 1.25, (x1 - x0) / 2 + 0.3, (z1 - z0) / 2 + 0.3, SLATE);
    batch2_tag::block(out, (x0 + x1) / 2 - 0.15, (x0 + x1) / 2 + 0.15, (z0 + z1) / 2 - 0.15, (z0 + z1) / 2 + 0.15, y + e + PAV_H * 1.25, y + e + PAV_H * 1.25 + 2, shade(SLATE, 0.7));
    chimney(out, x0 + 1.5, z1 + 1.5, y + e, PAV_H * 0.8);
    chimney(out, x1 - 1.5, z1 + 1.5, y + e, PAV_H * 0.8);
  }
}

}  // namespace citeu_m_ts
}  // namespace geo
