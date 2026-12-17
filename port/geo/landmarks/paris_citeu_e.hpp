// landmarks/paris/citeu/maison-{heine,italie}.ts. `// file.ts:N` tags. block() is batch2_tag::block, qualified at every call.
// Names live in geo::citeu_e_ts.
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
namespace citeu_e_ts {

using palaces::rectOn;
using Box = std::array<double, 4>;

namespace heine {
// maison-heine.ts:8-23
inline const Rgb STONE = hex("#d6cbb2"), FRAME = hex("#9a9c9c"), RED = hex("#d4644c"), WIN = hex("#3c4650");
inline const Rgb GLASS = hex("#4d5a62"), WHITE = hex("#e8e8e4"), BASE = hex("#b8b4aa"), ROOF = hex("#8a8a86");
inline const Rgb SOFFIT = hex("#c9c6be"), LETTER = hex("#ebe6d8");
constexpr double W = 36.3, D = 76.6;
constexpr double GF = 3.8, FLOOR = 2.9, UPPER = 5, TOP = GF + UPPER * FLOOR;
constexpr double ATTIC = 2.6, ATTIC_IN = 1.4;
constexpr double SX0 = -5.1, SX1 = 5.5, SZ0 = -21.5, SZ1 = 38.3;
constexpr double BAYS[3][2] = {{2.4, 10.5}, {15.0, 23.2}, {27.8, 36.0}};
constexpr double BAY_OUT = 2.4, COLW = 3.0, LOBBY_H = 4.0;
inline const Box LOBBY = {-5.1, 5.4, -25.5, -15.6};
inline const std::array<Box, 2> WINGS = {{{-18.1, -6.7, -35.2, -15.2}, {6.8, 18.1, -35.4, -15.5}}};

// maison-heine.ts:28 a long side: grey grid, red spandrels, windows and balconies
inline void gridFace(MeshBuilder& out, Face f, double plane, double z0, double z1, double g) {
  const double n = jsMax(1, jsRound((z1 - z0) / COLW)), step = (z1 - z0) / n, s = f == Face::px ? 1 : -1;
  for (int k = 0; k < n; k++) {
    const double a = z0 + k * step, b = a + step;
    for (int j = 0; j < UPPER; j++) {
      const double y = g + GF + j * FLOOR;
      rectOn(out, f, plane, a + 0.25, b - 0.25, y + 0.1, y + 0.95, RED, 0.04);
      rectOn(out, f, plane, a + 0.35, b - 0.35, y + 0.95, y + FLOOR - 0.2, WIN, 0.05);
      if ((k + j) % 2 == 0) {  // a small white balcony box on alternate windows
        const double m = (a + b) / 2, x = plane + s * 0.45;
        batch2_tag::block(out, jsMin(plane, x), jsMax(plane, x), m - 0.7, m + 0.7, y + 0.9, y + 1.0, WHITE);
        batch2_tag::block(out, jsMin(x, x + s * 0.05), jsMax(x, x + s * 0.05), m - 0.7, m + 0.7, y + 1.0, y + 1.8, WHITE);
      }
    }
    rectOn(out, f, plane, a - 0.15, a + 0.15, g + GF, g + TOP, FRAME, 0.08);  // pilaster
  }
  rectOn(out, f, plane, z0, z1, g, g + GF, GLASS, 0.03);
  rectOn(out, f, plane, z0, z1, g + TOP - 0.35, g + TOP, FRAME, 0.1);
}
// maison-heine.ts:50
inline void glassBox(MeshBuilder& out, const Box& b, double g, double h) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  batch2_tag::block(out, x0, x1, z0, z1, g, g + 0.7, BASE);
  batch2_tag::block(out, x0 + 0.1, x1 - 0.1, z0 + 0.1, z1 - 0.1, g + 0.7, g + h - 0.4, GLASS);
  batch2_tag::block(out, x0 - 0.5, x1 + 0.5, z0 - 0.5, z1 + 0.5, g + h - 0.4, g + h, WHITE);  // thin flat roof slab
  for (double x = x0 + 1.5; x < x1 - 0.5; x += 2.5) {
    rectOn(out, Face::mz, z0 + 0.1, x - 0.06, x + 0.06, g + 0.7, g + h - 0.4, WHITE, 0.03);
  }
}
}  // namespace heine

// maison-heine.ts:59
inline void maisonHeine(MeshBuilder& out, const Fit& fit) {
  using namespace heine;
  const double g = fit.grade.value_or(0);
  // slab body: glazed recessed ground floor, rooms above
  batch2_tag::block(out, SX0 + 0.6, SX1 - 0.6, SZ0 + 0.6, SZ1 - 0.6, g - 0.3, g + GF, GLASS);
  batch2_tag::block(out, SX0, SX1, SZ0, SZ1, g + GF, g + TOP, FRAME);
  gridFace(out, Face::mx, SX0, SZ0, SZ1, g);
  gridFace(out, Face::px, SX1, SZ0, SZ1, g);
  for (const auto& ab : BAYS) {
    const double a = ab[0], b = ab[1];
    batch2_tag::block(out, SX0 - BAY_OUT, SX0, a, b, g + GF, g + TOP, FRAME);
    batch2_tag::block(out, SX1, SX1 + BAY_OUT, a, b, g + GF, g + TOP, FRAME);
    gridFace(out, Face::mx, SX0 - BAY_OUT, a, b, g);
    gridFace(out, Face::px, SX1 + BAY_OUT, a, b, g);
  }
  // ground-floor pilotis along the long sides
  for (double z = SZ0 + 1; z < SZ1; z += 6) for (double x : {SX0 + 0.3, SX1 - 0.3}) batch2_tag::block(out, x - 0.2, x + 0.2, z - 0.2, z + 0.2, g, g + GF, WHITE);
  // the stone ends, with the off-centre window column and the name band
  const std::pair<Face, double> ends[2] = {{Face::mz, SZ0}, {Face::pz, SZ1}};
  for (const auto& e : ends) {
    const Face f = e.first; const double z = e.second;
    rectOn(out, f, z, SX0, SX1, g + GF, g + TOP, STONE, 0.06);
    for (int j = 0; j < UPPER; j++) {
      const double y = g + GF + j * FLOOR + 0.5;
      rectOn(out, f, z, 1.1, 2.7, y, y + 1.9, WIN, 0.09);
    }
  }
  rectOn(out, Face::mz, SZ0, SX0, SX1, g + GF - 0.1, g + GF + 0.6, FRAME, 0.1);
  for (double x = -3.9; x < 4.4; x += 0.75) rectOn(out, Face::mz, SZ0, x, x + 0.45, g + GF + 0.12, g + GF + 0.45, LETTER, 0.12);
  // set-back attic and roof
  batch2_tag::block(out, SX0 - 0.1, SX1 + 0.1, SZ0 - 0.1, SZ1 + 0.1, g + TOP, g + TOP + 0.15, ROOF);
  batch2_tag::block(out, SX0 + ATTIC_IN, SX1 - ATTIC_IN, SZ0 + ATTIC_IN, SZ1 - ATTIC_IN, g + TOP, g + TOP + ATTIC, SOFFIT);
  for (Face f : {Face::mx, Face::px}) {
    rectOn(out, f, f == Face::mx ? SX0 + ATTIC_IN : SX1 - ATTIC_IN, SZ0 + ATTIC_IN, SZ1 - ATTIC_IN, g + TOP + 0.4, g + TOP + ATTIC - 0.4, WIN, 0.04);
  }
  // the glazed lobby and its wings, columns under the front canopy
  glassBox(out, LOBBY, g, LOBBY_H);
  for (const Box& w : WINGS) glassBox(out, w, g, LOBBY_H);
  batch2_tag::block(out, -6.7, 6.8, -21.6, -15.2, g, g + 0.7, BASE);
  batch2_tag::block(out, -6.7, 6.8, -21.6, -15.2, g + 0.7, g + LOBBY_H - 0.4, GLASS);
  batch2_tag::block(out, -6.7, 6.8, -21.6, -15.2, g + LOBBY_H - 0.4, g + LOBBY_H, WHITE);
  for (double x : {-4.5, 4.9}) batch2_tag::block(out, x - 0.25, x + 0.25, LOBBY[2] - 0.25, LOBBY[2] + 0.25, g, g + LOBBY_H, WHITE);
}

namespace italie {
// maison-italie.ts:9-30
inline const Rgb RENDER = hex("#e8d8cc"), TRIM = hex("#f1e9e1"), SHADOW = hex("#b9a89c"), TILE = hex("#9a6a55");
inline const Rgb GLASS = hex("#3a3f44"), MARBLE = hex("#8f9294"), LETTER = hex("#8a7a6c");
inline const double stucco = surfaceTag("stucco");
constexpr double PLINTH = 0.6, GROUND = 4.4, FL = 3.0, UPPER = 5, EAVES = GROUND + UPPER * FL, CORNICE = 0.4;
constexpr double BAY = 3.2, WIN_W = 1.3, WIN_H = 1.5;
constexpr double ARCADE_BAY = 3.6, ARCADE_DEPTH = 2.2, ARCH_SPRING = 3.0, COL_R = 0.2;
constexpr double ROOF_H = 3.0, PED_H = 3.0;
inline const Box SLAB = {-19.5, 27.6, -6.2, 4.7};
inline const Box FRONT = {-9.5, 1.2, -11.2, -6.2};
inline const Box BACK = {-4.3, 4.4, 4.7, 15.0};
constexpr double DOOR_W = 2.4, DOOR_H = 3.6, LETTER_W = 5, LETTER_H = 0.6;
using Open = std::array<bool, 4>;  // indexed by Face (mz, pz, mx, px)

// maison-italie.ts:31
inline void shell(MeshBuilder& out, const Box& b, double g, const Open& open) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  batch2_tag::block(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, z1 + 0.1, g, g + PLINTH, SHADOW, stucco);
  batch2_tag::block(out, x0, x1, z0, z1, g + PLINTH, g + EAVES, RENDER, stucco);
  batch2_tag::block(out, x0 - 0.35, x1 + 0.35, z0 - 0.35, z1 + 0.35, g + EAVES - CORNICE, g + EAVES, TRIM, stucco);
  struct FR { Face f; double plane, t0, t1; };
  const FR faces[4] = {{Face::mz, z0, x0, x1}, {Face::pz, z1, x0, x1}, {Face::mx, x0, z0, z1}, {Face::px, x1, z0, z1}};
  for (const FR& r : faces) {
    if (!open[(int)r.f]) continue;
    for (int s = 0; s < UPPER; s++) {
      const double y = g + GROUND + s * FL + 0.8;
      windows(out, r.f, r.plane, r.t0 + 0.8, r.t1 - 0.8, y, WIN_W, WIN_H, BAY, GLASS, &TRIM);
    }
    const double n = jsMax(1, std::floor((r.t1 - r.t0 - 1) / ARCADE_BAY)), step = (r.t1 - r.t0) / n;
    for (int i = 0; i < n; i++) palaces::archOn(out, r.f, r.plane, r.t0 + step * (i + 0.5), g + PLINTH, 1.6, ARCH_SPRING - 0.2, GLASS);
  }
}
// maison-italie.ts:46 the garden arcade along the slab's back face
inline void arcade(MeshBuilder& out, double x0, double x1, double z, double g) {
  const double n = jsMax(1, jsRound((x1 - x0) / ARCADE_BAY)), step = (x1 - x0) / n;
  batch2_tag::block(out, x0, x1, z, z + ARCADE_DEPTH, g, g + 0.3, SHADOW, stucco);  // the loggia floor
  for (int i = 0; i <= n; i++) column(out, x0 + i * step, z + ARCADE_DEPTH - COL_R, g + 0.3, g + ARCH_SPRING, COL_R, MARBLE);
  batch2_tag::block(out, x0, x1, z, z + ARCADE_DEPTH, g + ARCH_SPRING + step / 2, g + GROUND, RENDER, stucco);  // the floor over
  // the spandrels
  rectOn(out, Face::pz, z + ARCADE_DEPTH, x0, x1, g + ARCH_SPRING, g + ARCH_SPRING + step / 2, RENDER, 0.02);
  for (int i = 0; i < n; i++) palaces::archOn(out, Face::pz, z + ARCADE_DEPTH, x0 + step * (i + 0.5), g + ARCH_SPRING - 0.4, step - 0.5, step / 2 + 0.3, SHADOW, 0.04);
}
}  // namespace italie

// maison-italie.ts:57
inline void maisonItalie(MeshBuilder& out, const Fit& fit) {
  using namespace italie;
  const double g = fit.grade.value_or(0);
  const double sx0 = SLAB[0], sx1 = SLAB[1], sz0 = SLAB[2], sz1 = SLAB[3];
  // the slab: its back face at ground storey sits behind the arcade
  shell(out, {sx0, sx1, sz0, sz1 - ARCADE_DEPTH}, g, {true, false, true, true});
  batch2_tag::block(out, sx0, sx1, sz1 - ARCADE_DEPTH, sz1, g + GROUND, g + EAVES, RENDER, stucco);
  batch2_tag::block(out, sx0 - 0.35, sx1 + 0.35, sz1 - ARCADE_DEPTH, sz1 + 0.35, g + EAVES - CORNICE, g + EAVES, TRIM, stucco);
  for (int s = 0; s < UPPER; s++) {
    const double y = g + GROUND + s * FL + 0.8;
    windows(out, Face::pz, sz1, sx0 + 0.8, BACK[0] - 0.6, y, WIN_W, WIN_H, BAY, GLASS, &TRIM);
    windows(out, Face::pz, sz1, BACK[1] + 0.6, sx1 - 0.8, y, WIN_W, WIN_H, BAY, GLASS, &TRIM);
  }
  arcade(out, sx0, BACK[0], sz1 - ARCADE_DEPTH, g);
  arcade(out, BACK[1], sx1, sz1 - ARCADE_DEPTH, g);
  roof(out, sx0 - 0.3, sx1 + 0.3, sz0 - 0.3, sz1 + 0.3, g + EAVES, ROOF_H, 5.8, 5.8, TILE);
  // the pavilion on the avenue and the garden wing, each gable-roofed with a pediment on its end
  shell(out, FRONT, g, {true, false, true, true});
  shell(out, BACK, g, {false, true, true, true});
  const std::pair<const Box*, double> bs[2] = {{&FRONT, -1}, {&BACK, 1}};
  for (const auto& bf : bs) {
    const Box& b = *bf.first; const double f = bf.second;
    const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], y = g + EAVES;
    const double za = f < 0 ? z0 - 0.3 : sz0, zb = f < 0 ? sz1 : z1 + 0.3;
    roof(out, x0 - 0.3, x1 + 0.3, za, zb, y, PED_H, (x1 - x0) / 2 + 0.3, 0, TILE);
    const double zEnd = f < 0 ? z0 - 0.35 : z1 + 0.35;
    if (f < 0) pediment(out, x0 - 0.35, x1 + 0.35, zEnd, y, PED_H, 0.3, TRIM);
    else rectOn(out, Face::pz, zEnd, x0 - 0.35, x1 + 0.35, y, y + 0.05, TRIM);  // the back pediment is the roof's own gable
    // attic windows in the tympanum
    for (double t : {-1.6, 0.0, 1.6}) rectOn(out, f < 0 ? Face::mz : Face::pz, zEnd + (f < 0 ? -0.02 : 0.02), (x0 + x1) / 2 + t - 0.4,
      (x0 + x1) / 2 + t + 0.4, y + 0.5, y + 1.3 - std::fabs(t) * 0.3, GLASS, 0.03);
  }
  // the door and the ITALIA lettering on the pavilion
  const double fx0 = FRONT[0], fx1 = FRONT[1], fz0 = FRONT[2], mid = (fx0 + fx1) / 2;
  rectOn(out, Face::mz, fz0, mid - DOOR_W / 2 - 0.5, mid + DOOR_W / 2 + 0.5, g, g + DOOR_H + 0.6, TRIM, 0.1);
  palaces::archOn(out, Face::mz, fz0, mid, g + 0.2, DOOR_W, DOOR_H, GLASS, 0.14);
  rectOn(out, Face::mz, fz0, mid - LETTER_W / 2, mid + LETTER_W / 2, g + GROUND - 0.4, g + GROUND - 0.4 + LETTER_H, LETTER, 0.1);
  batch2_tag::block(out, mid - DOOR_W, mid + DOOR_W, fz0 - 1.6, fz0, g, g + 0.25, TRIM, stucco);
}

}  // namespace citeu_e_ts

inline void maisonHeine(MeshBuilder& out, const Fit& fit) { citeu_e_ts::maisonHeine(out, fit); }
inline void maisonItalie(MeshBuilder& out, const Fit& fit) { citeu_e_ts::maisonItalie(out, fit); }

}  // namespace geo
