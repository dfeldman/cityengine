// landmarks/paris/citeu/maison-{norvege,mexique}.ts. `// file.ts:N` tags. block() is batch2_tag::block, qualified at every call.
// Names live in geo::citeu_d_ts.
#pragma once
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_batch2_fronts.hpp"

namespace geo {
namespace citeu_d_ts {

using palaces::rectOn;
using Box = std::array<double, 4>;

namespace norvege {
// maison-norvege.ts:9-26
inline const Rgb BRICK = hex("#6e3a2e"), IVY = hex("#4f6a32"), FRAME = hex("#f0eee8"), GLASS = hex("#2e3438");
inline const Rgb ROOF = hex("#55585c"), SOFFIT = hex("#d8d4cc"), BASE = hex("#5a3028");
inline const double brick = surfaceTag("brick");
constexpr double OX = 6.9, OZ = 3.5;
inline const Box SLAB = {-1.3, 31.7, -8.0, 4.0}, SOUTH = {-17.9, -2.3, 3.8, 21.8}, LINK = {-8.7, -1.3, -8.1, 3.8};
inline const Box PORCH = {-6.3, 2.1, -14.8, -8.1};
constexpr double TOWER[2] = {0.2, 6.0}, TOWER_R = 2.2;
constexpr double FL = 2.9, LEVELS = 6, PLINTH = 0.4, PORCH_H = 3.4;
constexpr double ROOF_H = 2.6, EAVE = 0.9, TOWER_UP = 1.6;
constexpr double WIN_W = 1.3, WIN_H = 1.35, SILL = 0.85, FR = 0.1, BAY = 3.0;
constexpr double IVY_TOP = 5.2;

// maison-norvege.ts:29
inline void face(MeshBuilder& out, Face f, double plane, double a, double b, double g, bool ivy) {
  const double n = jsMax(1, std::floor((b - a) / BAY)), step = (b - a) / n;
  if (ivy) rectOn(out, f, plane, a + 0.6, b - 0.6, g + PLINTH + 1.2, g + PLINTH + IVY_TOP * FL, IVY, 0.03);
  for (int i = 0; i < n; i++) {
    const double t = a + step * (i + 0.5);
    for (int s = 0; s < LEVELS; s++) {
      const double y = g + PLINTH + s * FL + SILL;
      rectOn(out, f, plane, t - WIN_W / 2 - FR, t + WIN_W / 2 + FR, y - FR, y + WIN_H + FR, FRAME, 0.05);
      rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, y, y + WIN_H, GLASS, 0.07);
    }
  }
}
// maison-norvege.ts:41
inline void wing(MeshBuilder& out, const Box& b, double g, const std::vector<Face>& faces, const std::vector<Face>& ivy) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  const double top = g + PLINTH + LEVELS * FL;
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, g + PLINTH, BASE, brick);
  batch2_tag::block(out, x0, x1, z0, z1, g + PLINTH, top, BRICK, brick);
  batch2_tag::block(out, x0 - EAVE, x1 + EAVE, z0 - EAVE, z1 + EAVE, top - 0.1, top + 0.15, SOFFIT, brick);
  palaces::hipRoof(out, x0, x1, z0, z1, top + 0.15, ROOF_H, ROOF, EAVE);
  for (Face f : faces) {
    bool v = false;
    for (Face i : ivy) if (i == f) v = true;
    if (f == Face::mz) face(out, f, z0, x0, x1, g, v);
    if (f == Face::pz) face(out, f, z1, x0, x1, g, v);
    if (f == Face::mx) face(out, f, x0, z0, z1, g, v);
    if (f == Face::px) face(out, f, x1, z0, z1, g, v);
  }
}
inline Box sh(const Box& b) { return {b[0] - OX, b[1] - OX, b[2] - OZ, b[3] - OZ}; }
}  // namespace norvege

// maison-norvege.ts:54
inline void maisonNorvege(MeshBuilder& out, const Fit& fit) {
  using namespace norvege;
  const double g = fit.grade.value_or(0), top = g + PLINTH + LEVELS * FL;
  wing(out, sh(SLAB), g, {Face::mz, Face::pz, Face::px}, {Face::mz, Face::pz});
  wing(out, sh(SOUTH), g, {Face::mx, Face::px, Face::pz, Face::mz}, {Face::pz, Face::mx});
  wing(out, sh(LINK), g, {Face::mz}, {});
  // the low entrance porch, flat-roofed, glazed front
  const Box P = sh(PORCH);
  const double px0 = P[0], px1 = P[1], pz0 = P[2], pz1 = P[3];
  batch2_tag::block(out, px0, px1, pz0, pz1, g - 0.3, g + PORCH_H, BRICK, brick);
  batch2_tag::block(out, px0 - 0.4, px1 + 0.4, pz0 - 0.4, pz1, g + PORCH_H, g + PORCH_H + 0.3, SOFFIT, brick);
  rectOn(out, Face::mz, pz0, px0 + 1, px1 - 1, g, g + 2.6, GLASS, 0.05);
  // the round stair tower in the inside corner, a little above the eaves, under a shallow cap
  const double tx = TOWER[0] - OX, tz = TOWER[1] - OZ, N = 10;
  for (int i = 0; i < N; i++) {
    const double a = (i / N) * M_PI * 2, c = TOWER_R * jsCos(a), s = TOWER_R * jsSin(a), w = TOWER_R * 0.66;
    batch2_tag::block(out, tx + c - w / 2, tx + c + w / 2, tz + s - w / 2, tz + s + w / 2, g, top + TOWER_UP, BRICK, brick);
  }
  batch2_tag::block(out, tx - TOWER_R * 0.8, tx + TOWER_R * 0.8, tz - TOWER_R * 0.8, tz + TOWER_R * 0.8, g, top + TOWER_UP, BRICK, brick);
  palaces::hipRoof(out, tx - TOWER_R, tx + TOWER_R, tz - TOWER_R, tz + TOWER_R, top + TOWER_UP, 0.8, ROOF, 0.3);
}

namespace mexique {
// maison-mexique.ts:9-35
inline const Rgb STONE = hex("#ddd6c6"), BASE = hex("#a9a191"), TRIM = hex("#ece7dc"), SPANDREL = hex("#b0603e");
inline const Rgb GLASS = hex("#353b40"), FRAME = hex("#7a3a2a"), RELIEF = hex("#bdb5a5"), LETTER = hex("#3a3a3a");
inline const double stucco = surfaceTag("stucco");
constexpr double FL = 3.0, PLINTH = 0.5, PARAPET = 0.6;
constexpr double SLAB_LEVELS = 7, WING_LEVELS = 4, LOW_LEVELS = 2, LINK_LEVELS = 1;
constexpr double RIB_H = 1.3, RIB_SILL = 0.9, RIB_INSET = 0.8;
constexpr double TWIN_W = 3.2, TWIN_H = 1.8;
inline const Box SLAB = {2.1, 9.1, -23.0, 22.9};
inline const Box SLAB_BULGE = {9.1, 11.3, 9.4, 22.9};
inline const Box WING = {-22.3, -15.6, -1.0, 33.6};
inline const Box LINK = {-15.6, 2.1, 13.5, 22.9};
inline const Box FRONT = {-13.3, 19.7, -22.4, -11.5};
inline const Box MID = {-15.6, 2.1, -11.5, 13.5};
inline const Box BACK = {-2.0, 11.3, 22.9, 34.0};
constexpr double CANOPY_W = 12, CANOPY_D = 4.5, CANOPY_Y = 3.6, STEP_N = 6, STEP_RISE = 0.17, STEP_RUN = 0.4;
constexpr double LETTER_W = 4.5, LETTER_H = 0.7;
using Open = std::array<bool, 4>;  // indexed by Face (mz, pz, mx, px)

// maison-mexique.ts:36
inline void ribbons(MeshBuilder& out, Face f, double plane, double t0, double t1, double g, double levels, double from = 0) {
  for (int s = (int)from; s < levels; s++) {
    const double y = g + s * FL + RIB_SILL;
    rectOn(out, f, plane, t0 + RIB_INSET - 0.15, t1 - RIB_INSET + 0.15, y - 0.15, y + RIB_H + 0.15, FRAME, 0.05);
    rectOn(out, f, plane, t0 + RIB_INSET, t1 - RIB_INSET, y, y + RIB_H, GLASS, 0.08);
  }
}
// maison-mexique.ts:43
inline void mass(MeshBuilder& out, const Box& b, double g, double levels, const Open& open, double from = 0) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], top = g + levels * FL;
  batch2_tag::block(out, x0 - 0.05, x1 + 0.05, z0 - 0.05, z1 + 0.05, g, g + PLINTH, BASE, stucco);
  batch2_tag::block(out, x0, x1, z0, z1, g + PLINTH, top + PARAPET, STONE, stucco);
  batch2_tag::block(out, x0 - 0.15, x1 + 0.15, z0 - 0.15, z1 + 0.15, top + PARAPET - 0.25, top + PARAPET, TRIM, stucco);
  struct FR { Face f; double plane, t0, t1; };
  const FR faces[4] = {{Face::mz, z0, x0, x1}, {Face::pz, z1, x0, x1}, {Face::mx, x0, z0, z1}, {Face::px, x1, z0, z1}};
  for (const FR& r : faces) if (open[(int)r.f]) ribbons(out, r.f, r.plane, r.t0, r.t1, g, levels, from);
}
}  // namespace mexique

// maison-mexique.ts:51
inline void maisonMexique(MeshBuilder& out, const Fit& fit) {
  using namespace mexique;
  const double g = fit.grade.value_or(0);
  mass(out, FRONT, g, LOW_LEVELS, {false, false, true, true});
  mass(out, MID, g, LOW_LEVELS, {false, false, false, false});
  mass(out, BACK, g, LOW_LEVELS, {false, true, true, true});
  mass(out, LINK, g, LINK_LEVELS, {false, false, false, false});
  mass(out, WING, g, WING_LEVELS, {true, true, true, true});
  mass(out, SLAB, g, SLAB_LEVELS, {false, true, true, true}, LOW_LEVELS);
  mass(out, SLAB_BULGE, g, SLAB_LEVELS, {false, true, false, true}, LOW_LEVELS);
  // the tower end over the entrance: a window per storey on a terracotta spandrel strip, the lettering at the top
  const double sx0 = SLAB[0], sx1 = SLAB[1], sz0 = SLAB[2], mid = (sx0 + sx1) / 2;
  rectOn(out, Face::mz, sz0, mid - TWIN_W / 2 - 0.3, mid + TWIN_W / 2 + 0.3, g + LOW_LEVELS * FL, g + SLAB_LEVELS * FL, SPANDREL, 0.04);
  for (int s = (int)LOW_LEVELS; s < SLAB_LEVELS; s++)
    rectOn(out, Face::mz, sz0, mid - TWIN_W / 2, mid + TWIN_W / 2, g + s * FL + 0.9, g + s * FL + 0.9 + TWIN_H, GLASS, 0.08);
  const double ly = g + SLAB_LEVELS * FL - 0.2;
  rectOn(out, Face::mz, sz0, sx0 + 0.3, sx0 + 0.3 + LETTER_W * 0.6, ly - LETTER_H, ly, LETTER, 0.1);
  // the canopy, glazed door and steps on the front block
  const double fz = FRONT[2];
  batch2_tag::block(out, mid - CANOPY_W / 2, mid + CANOPY_W / 2, fz - CANOPY_D, fz, g + CANOPY_Y, g + CANOPY_Y + 0.5, TRIM, stucco);
  rectOn(out, Face::mz, fz, mid - 4, mid + 4, g + PLINTH, g + CANOPY_Y - 0.2, GLASS, 0.06);
  for (int i = 0; i < STEP_N; i++) {
    const double w = CANOPY_W + i * 1.2, z1 = fz - CANOPY_D - i * STEP_RUN;
    batch2_tag::block(out, mid - w / 2, mid + w / 2, z1 - STEP_RUN, z1, g - (i + 1) * STEP_RISE, g - i * STEP_RISE, BASE, stucco);
  }
  // the relief frieze on the front wall west of the door, and the ribbon of the upper storey east of it
  rectOn(out, Face::mz, fz, FRONT[0] + 1, mid - CANOPY_W / 2 - 0.5, g + FL + 0.4, g + LOW_LEVELS * FL, RELIEF, 0.1);
  ribbons(out, Face::mz, fz, mid + CANOPY_W / 2, FRONT[1], g, LOW_LEVELS, 1);
  ribbons(out, Face::mz, fz, FRONT[0], mid - CANOPY_W / 2, g, 1);
}

}  // namespace citeu_d_ts

inline void maisonNorvege(MeshBuilder& out, const Fit& fit) { citeu_d_ts::maisonNorvege(out, fit); }
inline void maisonMexique(MeshBuilder& out, const Fit& fit) { citeu_d_ts::maisonMexique(out, fit); }

}  // namespace geo
