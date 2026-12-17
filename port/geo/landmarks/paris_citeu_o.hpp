// landmarks/paris/citeu/maison-provinces-france.ts. `// file.ts:N` tags. batch2_tag::block() is batch2_tag::block. Names live in geo::citeu_o_ts.
#pragma once
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "paris_batch2_fronts.hpp"

namespace geo {
namespace citeu_o_ts {

using palaces::rectOn;
using palaces::discFront;
using Box = std::array<double, 4>;

namespace prov {
// maison-provinces-france.ts:18-50
inline const Rgb BUFF = hex("#c8b38b"), RED = hex("#ad5238"), STONE = hex("#e4dccb"), SLATE = hex("#4a4f58");
inline const Rgb GLASS = hex("#2c3238"), FRAME = hex("#e9e5dc"), GOLD = hex("#c9a54a");
inline const double brick = surfaceTag("brick"), ashlar = surfaceTag("ashlar");
constexpr double PLINTH = 0.9, GROUND = 4.2, FL = 3.0, UPPER = 5, EAVES = GROUND + UPPER * FL, TOP_RED = 2.4;
constexpr double BAY = 3.1, WIN_W = 1.15, WIN_H = 1.7, PIL = 1.1, CORNICE = 0.4;
constexpr double MAN_H1 = 4.6, MAN_H2 = 1.8, MAN_IN = 1.8, DORMER_STEP = 6.2, DORMER_W = 1.6, DORMER_H = 1.9;
inline const std::array<Box, 4> BOXES = {{{-31.7, -18.6, -21.2, 24.9}, {17.3, 30.3, -21.4, 24.9}, {-18.6, 17.3, 11.0, 23.9}, {-8.3, 7.0, -3.8, 11.0}}};
constexpr double GABLE_W = 4.6, GABLE_H = 7.8, GABLE_DEEP = 5.5, MEDAL_R = 1.0;
struct Gab { Face f; double t, plane; };
inline const std::array<Gab, 10> GABLES = {{
  {Face::mz, -25.15, -21.2}, {Face::mz, 23.85, -21.4}, {Face::pz, -25.05, 24.9}, {Face::pz, 23.85, 24.9},
  {Face::mx, -15.35, -31.7}, {Face::px, -15.6, 30.3}, {Face::px, -15.4, -18.6}, {Face::mx, -15.45, 17.3},
  {Face::px, 3.5, -18.6}, {Face::mx, 5.8, 17.3},
}};
inline const Box PORT = {-5.2, 3.9, -7.0, -3.8};
constexpr double PORT_H = 7.4, PORT_POST = 0.45;
constexpr double ARCADE_Z = -1.2, ARCADE_D = 0.7, ARCADE_H = 4.4, ARCADE_ARCH = 2.8;
inline const std::array<std::array<double, 2>, 2> ARCADES = {{{-18.6, -8.3}, {7.0, 17.3}}};

struct FacePlane { Face f; double plane, t0, t1; };
// maison-provinces-france.ts:49
inline std::array<FacePlane, 4> faces(const Box& b) {
  return {{{Face::mz, b[2], b[0], b[1]}, {Face::pz, b[3], b[0], b[1]}, {Face::mx, b[0], b[2], b[3]}, {Face::px, b[1], b[2], b[3]}}};
}
inline double outward(Face f) { return f == Face::mz || f == Face::mx ? -1 : 1; }
// maison-provinces-france.ts:55
inline bool inside(double x, double z, const Box* skip) {
  for (const Box& b : BOXES) if (&b != skip && x > b[0] && x < b[1] && z > b[2] && z < b[3]) return true;
  return false;
}
// maison-provinces-france.ts:57
inline bool covered(Face f, double plane, double t, const Box* b) {
  const double o = plane + outward(f) * 0.3;
  return f == Face::mz || f == Face::pz ? inside(t, o, b) : inside(o, t, b);
}
// maison-provinces-france.ts:61
inline bool nearGable(Face f, double plane, double t) {
  for (const Gab& g : GABLES) if (g.f == f && std::fabs(g.plane - plane) < 0.5 && std::fabs(g.t - t) < GABLE_W / 2 + PIL + 0.4) return true;
  return false;
}

// maison-provinces-france.ts:63 a range: red ground storey, buff upper storeys, red top storey and cornice, red corner pilasters, windows in bays
inline void range(MeshBuilder& out, const Box& b, double g) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], c = 0.12;
  batch2_tag::block(out, x0 - c, x1 + c, z0 - c, z1 + c, g, g + PLINTH, STONE, ashlar);
  batch2_tag::block(out, x0, x1, z0, z1, g + PLINTH, g + GROUND, RED, brick);
  batch2_tag::block(out, x0, x1, z0, z1, g + GROUND, g + EAVES - TOP_RED, BUFF, brick);
  batch2_tag::block(out, x0, x1, z0, z1, g + EAVES - TOP_RED, g + EAVES, RED, brick);
  batch2_tag::block(out, x0 - c, x1 + c, z0 - c, z1 + c, g + GROUND - 0.3, g + GROUND, STONE, ashlar);
  batch2_tag::block(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, g + EAVES - CORNICE, g + EAVES, STONE, ashlar);
  const double cs[4][2] = {{x0, z0}, {x1, z0}, {x0, z1}, {x1, z1}};
  for (const auto& xz : cs) {
    const double x = xz[0], z = xz[1];
    if (inside(x + jsSign((x0 + x1) / 2 - x) * -0.3, z + jsSign((z0 + z1) / 2 - z) * -0.3, &b)) continue;
    batch2_tag::block(out, x - PIL / 2, x + PIL / 2, z - PIL / 2, z + PIL / 2, g + GROUND, g + EAVES - TOP_RED, RED, brick);
  }
  for (const FacePlane& fp : faces(b)) {
    const Face f = fp.f; const double plane = fp.plane, t0 = fp.t0, t1 = fp.t1;
    const double n = std::max(1.0, jsRound((t1 - t0 - 2 * PIL) / BAY)), step = (t1 - t0 - 2 * PIL) / n;
    for (int i = 0; i < (int)n; i++) {
      const double t = t0 + PIL + step * (i + 0.5);
      if (covered(f, plane, t, &b) || nearGable(f, plane, t)) continue;
      for (int s = 0; s <= (int)UPPER; s++) {
        const double y = g + (s == 0 ? PLINTH + 1.0 : GROUND + (s - 1) * FL + 0.7);
        rectOn(out, f, plane, t - WIN_W / 2 - 0.1, t + WIN_W / 2 + 0.1, y - 0.1, y + WIN_H + 0.1, FRAME, 0.04);
        rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, y, y + WIN_H, GLASS, 0.07);
      }
    }
    // dormers in the mansard's lower slope
    const double nd = std::floor((t1 - t0 - 3) / DORMER_STEP);
    for (int i = 0; i < (int)nd; i++) {
      const double t = t0 + (t1 - t0) * (i + 0.5) / nd, o = outward(f), d = plane - o * (MAN_IN * 0.45);
      if (covered(f, plane, t, &b) || nearGable(f, plane, t)) continue;
      const double yb = g + EAVES + 0.5;
      const bool along = f == Face::mz || f == Face::pz;
      const double dm = std::min(d, d + o * -1.4), dM = std::max(d, d + o * -1.4);
      const double bx0 = along ? t - DORMER_W / 2 : dm, bx1 = along ? t + DORMER_W / 2 : dM;
      const double bz0 = along ? dm : t - DORMER_W / 2, bz1 = along ? dM : t + DORMER_W / 2;
      batch2_tag::block(out, bx0, bx1, bz0, bz1, yb, yb + DORMER_H, FRAME);
      rectOn(out, f, d, t - DORMER_W / 2 + 0.25, t + DORMER_W / 2 - 0.25, yb + 0.2, yb + DORMER_H - 0.15, GLASS, 0.03);
      roof(out, bx0 - 0.15, bx1 + 0.15, bz0 - 0.15, bz1 + 0.15, yb + DORMER_H, 0.9,
           along ? DORMER_W / 2 + 0.15 : 0, along ? 0 : DORMER_W / 2 + 0.15, SLATE);
    }
  }
  palaces::mansard(out, x0, x1, z0, z1, g + EAVES, MAN_H1, MAN_H2, SLATE, MAN_IN);
}

// maison-provinces-france.ts:106 one gable bay built facing -z at the origin (the building at +z)
inline MeshBuilder gable(double g) {
  MeshBuilder p;
  const double hw = GABLE_W / 2, y0 = g + GROUND, ye = g + EAVES, yt = ye + GABLE_H;
  for (double s : {-1.0, 1.0}) batch2_tag::block(p, s * hw + (s < 0 ? -PIL : 0), s * hw + (s < 0 ? 0 : PIL), -0.25, 0.3, y0, ye, RED, brick);
  batch2_tag::block(p, -hw, hw, -0.25, 0.6, ye - 0.2, yt - hw, BUFF, brick);
  // the round top: stepped slabs following a semicircle, a stone coping over each
  const int n = 5;
  for (int i = 0; i < n; i++) {
    const double a = ((i + 1.0) / n) * (M_PI / 2), w = jsCos(a - M_PI / (2 * n)) * hw;
    const double ya = yt - hw + jsSin((i / (double)n) * (M_PI / 2)) * hw, yb = yt - hw + jsSin(a) * hw;
    batch2_tag::block(p, -w, w, -0.25, 0.6, ya, yb, BUFF, brick);
    batch2_tag::block(p, -w - 0.15, w + 0.15, -0.35, 0.7, yb - 0.2, yb + 0.05, STONE, ashlar);
  }
  for (double s : {-1.0, 1.0}) batch2_tag::block(p, s * hw - 0.15, s * hw + 0.15, -0.35, 0.7, ye - 0.2, yt - hw, STONE, ashlar);
  discFront(p, 0, yt - hw + 0.4, -0.3, MEDAL_R + 0.15, STONE);
  discFront(p, 0, yt - hw + 0.4, -0.32, MEDAL_R, GOLD);
  for (int s = 0; s <= (int)UPPER + 1; s++) {
    const double y = g + (s == 0 ? PLINTH + 1.0 : GROUND + (s - 1) * FL + 0.7);
    if (y + WIN_H > yt - hw - 0.5) break;
    rectOn(p, Face::mz, -0.25, -WIN_W / 2 - 0.1, WIN_W / 2 + 0.1, y - 0.1, y + WIN_H + 0.1, STONE, 0.04);
    rectOn(p, Face::mz, -0.25, -WIN_W / 2, WIN_W / 2, y, y + WIN_H, GLASS, 0.07);
  }
  roof(p, -hw - 0.2, hw + 0.2, 0.4, GABLE_DEEP, yt - hw - 0.6, hw, hw + 0.2, 0, SLATE);
  batch2_tag::block(p, -hw, hw, 0.4, GABLE_DEEP, ye, yt - hw - 0.6, BUFF, brick);
  return p;
}
}  // namespace prov

// maison-provinces-france.ts:132
inline void maisonProvincesFrance(MeshBuilder& out, const Fit& fit) {
  using namespace prov;
  const double g = fit.grade.value_or(0);
  for (const Box& b : BOXES) range(out, b, g);
  const MeshBuilder part = gable(g);
  for (const Gab& gb : GABLES) {
    if (gb.f == Face::mz) placed(out, part, 0, gb.t, gb.plane);
    else if (gb.f == Face::pz) placed(out, part, M_PI, gb.t, gb.plane);
    else if (gb.f == Face::mx) placed(out, part, M_PI / 2, gb.plane, gb.t);
    else placed(out, part, -M_PI / 2, gb.plane, gb.t);
  }
  // the portico: stone posts, an entablature, a flat top, the glazed doorway and steps
  const double px0 = PORT[0], px1 = PORT[1], pz0 = PORT[2], pz1 = PORT[3], yp = g + PORT_H;
  for (int i = 0; i < 4; i++) {
    const double x = px0 + PORT_POST + (px1 - px0 - 2 * PORT_POST) * i / 3;
    batch2_tag::block(out, x - PORT_POST, x + PORT_POST, pz0, pz0 + PORT_POST * 2, g + PLINTH, yp - 1.2, STONE, ashlar);
  }
  for (double x : {px0, px1 - 0.5}) batch2_tag::block(out, x, x + 0.5, pz0, pz1, g + PLINTH, yp - 1.2, STONE, ashlar);
  batch2_tag::block(out, px0 - 0.3, px1 + 0.3, pz0 - 0.3, pz1, yp - 1.2, yp, STONE, ashlar);
  batch2_tag::block(out, px0, px1, pz0, pz1, g, g + PLINTH, STONE, ashlar);
  batch2_tag::block(out, px0 + 1.5, px1 - 1.5, pz0 - 2.4, pz0, g, g + PLINTH * 0.5, STONE, ashlar);
  rectOn(out, Face::mz, pz1, (px0 + px1) / 2 - 1.4, (px0 + px1) / 2 + 1.4, g + PLINTH, g + PLINTH + 4.6, GLASS, 0.06);
  // the arcades: red brick, round arches, a stone coping
  for (const auto& ar : ARCADES) {
    const double a0 = ar[0], a1 = ar[1];
    batch2_tag::block(out, a0, a1, ARCADE_Z, ARCADE_Z + ARCADE_D, g, g + ARCADE_H, RED, brick);
    batch2_tag::block(out, a0, a1, ARCADE_Z - 0.1, ARCADE_Z + ARCADE_D + 0.1, g + ARCADE_H, g + ARCADE_H + 0.3, STONE, ashlar);
    const int n = (int)std::max(1.0, jsRound((a1 - a0) / 4.5));
    for (int i = 0; i < n; i++) archedPane(out, ARCADE_Z, a0 + (a1 - a0) * (i + 0.5) / n, g, ARCADE_ARCH, ARCADE_H - 0.6, GLASS);
  }
}

}  // namespace citeu_o_ts
}  // namespace geo
