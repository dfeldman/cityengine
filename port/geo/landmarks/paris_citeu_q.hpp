// landmarks/paris/citeu/college-franco-britannique.ts. `// file.ts:N` tags. batch2_tag::block() is batch2_tag::block. Names live in geo::citeu_q_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_batch2_fronts.hpp"

namespace geo {
namespace citeu_q_ts {

using palaces::rectOn;
using Box = std::array<double, 4>;

namespace fb {
// college-franco-britannique.ts:11-34
inline const Rgb BRICK = hex("#8e3f2e"), STONE = hex("#ddd4c0"), SLATE = hex("#4a4d55"), GLASS = hex("#323a42"), WHITE = hex("#eeeae0");
inline const Rgb LEAD = hex("#6f7a74");
inline const double brick = surfaceTag("brick");
constexpr double G = 3.6, FL = 3.0, LEVELS = 5, EAVES = G + (LEVELS - 1) * FL;
constexpr double WIN_W = 1.2, WIN_H = 1.8, BAY = 2.9, FRAME = 0.12, PLINTH = 0.9;
constexpr double ROOF_H = 7.5;
constexpr double GABLE_W = 8, GABLE_H = 7, GABLE_PROUD = 0.7, COPING = 0.35;
constexpr double TOWER[3] = {11, 14, 4.2};
constexpr double TOWER_H = EAVES + 9, LANTERN_R = 2.2, LANTERN_H = 3, DOME_H = 2.6;
inline const Box RANGE = {-26, 13.5, 5, 23};
inline const Box EAST = {13.5, 35.6, 5, 16.4};
inline const std::array<Box, 2> WINGS = {{{-26, -12.4, -29.4, 5}, {13.5, 26.8, -29.8, 5}}};
struct Gab { Face f; double t; };
inline const std::array<Gab, 11> GABLES = {{
  {Face::mz, -5}, {Face::mz, 5}, {Face::mz, 30.5}, {Face::pz, -18}, {Face::pz, -6}, {Face::pz, 6},
  {Face::mx, -24}, {Face::mx, -12}, {Face::px, -24}, {Face::mz, -19.2}, {Face::mz, 20.1},
}};

struct FacePlane { Face f; double plane, t0, t1; };
// college-franco-britannique.ts:41
inline std::array<FacePlane, 4> faces(const Box& b) {
  return {{{Face::mz, b[2], b[0], b[1]}, {Face::pz, b[3], b[0], b[1]}, {Face::mx, b[0], b[2], b[3]}, {Face::px, b[1], b[2], b[3]}}};
}

// college-franco-britannique.ts:45
inline void walls(MeshBuilder& out, double y, const Box& b, const std::vector<Face>& skip = {}) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  batch2_tag::block(out, x0, x1, z0, z1, y, y + EAVES, BRICK, brick);
  batch2_tag::block(out, x0 - 0.08, x1 + 0.08, z0 - 0.08, z1 + 0.08, y, y + PLINTH, STONE);
  batch2_tag::block(out, x0 - 0.06, x1 + 0.06, z0 - 0.06, z1 + 0.06, y + G - 0.25, y + G, STONE);
  for (const FacePlane& fp : faces(b)) {
    const Face f = fp.f; const double plane = fp.plane, t0 = fp.t0, t1 = fp.t1;
    if (std::find(skip.begin(), skip.end(), f) != skip.end()) continue;
    const double n = std::max(1.0, std::floor((t1 - t0 - 1) / BAY)), step = (t1 - t0) / n;
    for (int i = 0; i < (int)n; i++) {
      const double t = t0 + step * (i + 0.5);
      for (int s = 0; s < (int)LEVELS; s++) {
        const double ys = y + (s == 0 ? 1.2 : G + (s - 1) * FL + 0.6);
        rectOn(out, f, plane, t - WIN_W / 2 - FRAME, t + WIN_W / 2 + FRAME, ys - FRAME, ys + WIN_H + FRAME, WHITE, 0.04);
        rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, ys, ys + WIN_H, GLASS, 0.07);
      }
    }
  }
}

// college-franco-britannique.ts:64 a pointed brick gable with stone coping, standing proud of a face, its own slate roof running back into the main one
inline void gable(MeshBuilder& out, double y, Face f, double plane, double t) {
  const double w = GABLE_W / 2, back = 5, yr = y + EAVES, s = (f == Face::mz || f == Face::mx) ? -1 : 1;
  const double n0 = plane + s * GABLE_PROUD, n1 = plane - s * back;
  const double lo = std::min(n0, n1), hi = std::max(n0, n1);
  const bool along = f == Face::mz || f == Face::pz;
  auto bx = [&](double a, double b, double c, double d) -> Box { return along ? Box{a, b, c, d} : Box{c, d, a, b}; };
  const Box A = bx(t - w, t + w, lo, hi);
  batch2_tag::block(out, A[0], A[1], A[2], A[3], y, yr, BRICK, brick);
  const Box Rr = bx(t - w - 0.3, t + w + 0.3, lo - (s < 0 ? 0.2 : 0), hi + (s > 0 ? 0.2 : 0));
  roof(out, Rr[0], Rr[1], Rr[2], Rr[3], yr, GABLE_H, along ? w + 0.3 : 0, along ? 0 : w + 0.3, SLATE);
  // the gable wall: a stone coping triangle, the brick one just in front
  const double face = n0 + s * 0.05;
  const Box C = bx(t - w - COPING, t + w + COPING, std::min(face, face + s * 0.15), std::max(face, face + s * 0.15));
  roof(out, C[0], C[1], C[2], C[3], yr - 0.2, GABLE_H + 0.4, along ? w + COPING : 0, along ? 0 : w + COPING, STONE);
  const double f2 = face + s * 0.15;
  const Box Gx = bx(t - w, t + w, std::min(f2, f2 + s * 0.1), std::max(f2, f2 + s * 0.1));
  roof(out, Gx[0], Gx[1], Gx[2], Gx[3], yr - 0.2, GABLE_H, along ? w : 0, along ? 0 : w, BRICK);
  // windows on the bay front, three storeys up into the gable
  for (int s2 = 0; s2 < (int)LEVELS + 1; s2++) {
    const double ys = y + (s2 == 0 ? 1.2 : G + (s2 - 1) * FL + 0.6);
    const double ww = s2 == (int)LEVELS ? 1.0 : 1.6;
    rectOn(out, f, n0, t - ww / 2 - FRAME, t + ww / 2 + FRAME, ys - FRAME, ys + WIN_H + FRAME, WHITE, 0.04);
    rectOn(out, f, n0, t - ww / 2, t + ww / 2, ys, ys + WIN_H, GLASS, 0.07);
  }
}
}  // namespace fb

// college-franco-britannique.ts:90
inline void collegeFrancoBritannique(MeshBuilder& out, const Fit& fit) {
  using namespace fb;
  const double y = fit.grade.value_or(0), yr = y + EAVES;
  const double rx0 = RANGE[0], rx1 = RANGE[1], rz0 = RANGE[2], rz1 = RANGE[3];
  walls(out, y, RANGE);
  roof(out, rx0 - 0.4, rx1 + 0.4, rz0 - 0.4, rz1 + 0.4, yr, ROOF_H, 0, (rz1 - rz0) / 2 + 0.4, SLATE);
  const double ex0 = EAST[0], ex1 = EAST[1], ez0 = EAST[2], ez1 = EAST[3];
  walls(out, y, EAST, {Face::mx});
  roof(out, ex0 - 2, ex1 + 0.4, ez0 - 0.4, ez1 + 0.4, yr, ROOF_H * 0.75, 0, (ez1 - ez0) / 2 + 0.4, SLATE);
  for (const Box& b : WINGS) {
    const double x0 = b[0], x1 = b[1], z0 = b[2];
    walls(out, y, {x0, x1, z0, rz0}, {Face::pz});
    roof(out, x0 - 0.4, x1 + 0.4, z0 - 0.4, rz0 + 4, yr, ROOF_H, (x1 - x0) / 2 + 0.4, 0, SLATE);
  }
  auto planes = [&](Face f, double t) -> std::optional<double> {
    switch (f) {
      case Face::mz: return ((t < -12.4 && t > -26) || (t > 13.5 && t < 26.8)) ? WINGS[t < 0 ? 0 : 1][2] : t > 26.8 ? ez0 : rz0;
      case Face::pz: return t < rx1 ? rz1 : ez1;
      case Face::mx: return t < rz0 ? WINGS[0][0] : rx0;
      default: if (t < rz0) return WINGS[1][1]; if (t < ez1) return ex1; return std::nullopt;
    }
  };
  for (const Gab& gb : GABLES) {
    const std::optional<double> p = planes(gb.f, gb.t);
    if (!p) continue;
    gable(out, y, gb.f, *p, gb.t);
  }
  // the tower and its lantern
  const double tx = TOWER[0], tz = TOWER[1], th = TOWER[2];
  batch2_tag::block(out, tx - th, tx + th, tz - th, tz + th, y, y + TOWER_H, BRICK, brick);
  batch2_tag::block(out, tx - th - 0.2, tx + th + 0.2, tz - th - 0.2, tz + th + 0.2, y + TOWER_H - 0.5, y + TOWER_H, STONE);
  for (const FacePlane& fp : faces({tx - th, tx + th, tz - th, tz + th})) {
    const double c = (fp.f == Face::mz || fp.f == Face::pz) ? tx : tz;
    rectOn(out, fp.f, fp.plane, c - 0.6, c + 0.6, y + TOWER_H - 4, y + TOWER_H - 1.5, GLASS, 0.07);
  }
  batch2_tag::block(out, tx - LANTERN_R, tx + LANTERN_R, tz - LANTERN_R, tz + LANTERN_R, y + TOWER_H, y + TOWER_H + LANTERN_H, WHITE);
  dome(out, tx, tz, y + TOWER_H + LANTERN_H, LANTERN_R + 0.3, DOME_H, LEAD, 8);
  batch2_tag::block(out, tx - 0.12, tx + 0.12, tz - 0.12, tz + 0.12, y + TOWER_H + LANTERN_H + DOME_H, y + TOWER_H + LANTERN_H + DOME_H + 1.8, LEAD);
}

}  // namespace citeu_q_ts
}  // namespace geo
