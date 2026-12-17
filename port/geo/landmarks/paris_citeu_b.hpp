// landmarks/paris/citeu/fondation-{avicenne,danoise,hellenique,victor-lyon}.ts. `// file.ts:N` tags. block() is batch2_tag::block, qualified at every call.
// victor-lyon's onWall/cap are maison-tunisie's, identical (citeu_tunisie_ts). Names live in geo::citeu_b_ts.
#pragma once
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
#include "paris_citeu_tunisie.hpp"

namespace geo {
namespace citeu_b_ts {

using palaces::rectOn;
using Box = std::array<double, 4>;

namespace avicenne {
// fondation-avicenne.ts:10-28
inline const Rgb STEEL = hex("#26292c"), GLASS = hex("#8f8a78"), DARK = hex("#3b4045"), SLAB_EDGE = hex("#5a5f63");
inline const Rgb PAVE = hex("#b8b2a6");
inline const double metal = surfaceTag("metal"), glass = surfaceTag("glass"), concrete = surfaceTag("concrete");
constexpr double X0 = -21.3, X1 = 19.7, Z0 = -19.9, Z1 = -8.8;
constexpr double PAV_C[2] = {12.6, 9.4}, PAV_HALF = 8.8, PAV_TURN = -20.6, PAV_H = 6.5;
constexpr double LINK[4] = {-9, 8, -8.8, 1};
constexpr double LOBBY = 5, LOBBY_SET = 2.0, FL = 3.1, STOREYS = 4;
constexpr double LOW0 = 7, LOW1 = LOW0 + STOREYS * FL, UP0 = LOW1 + 3.4, UP1 = UP0 + STOREYS * FL, TOP = UP1 + 2.2;
constexpr double PORTAL_X[3] = {X0 + 0.8, (X0 + X1) / 2, X1 - 0.8};
constexpr double LEG = 0.7, LEG_GAP = 1.2, BEAM_D = 1.6;
constexpr double MULLION = 1.55, MULL_W = 0.09, SPANDREL = 0.35;
constexpr double STAIRS[2][2] = {{-11, -1}, {9, 1}};
constexpr double ST_R = 2.1, ST_N = 14, ST_RISE = 3.1;

// fondation-avicenne.ts:30
inline void glassBlock(MeshBuilder& out, double y0, double y1) {
  batch2_tag::block(out, X0, X1, Z0, Z1, y0, y1, GLASS, glass);
  batch2_tag::block(out, X0 - 0.15, X1 + 0.15, Z0 - 0.15, Z1 + 0.15, y0 - 0.5, y0, SLAB_EDGE, metal);  // the hung floor's edge
  batch2_tag::block(out, X0 - 0.15, X1 + 0.15, Z0 - 0.15, Z1 + 0.15, y1, y1 + 0.5, SLAB_EDGE, metal);
  for (double y = y0 + FL; y < y1 - 0.1; y += FL) {  // spandrels
    rectOn(out, Face::mz, Z0, X0, X1, y - SPANDREL, y, DARK, 0.04);
    rectOn(out, Face::pz, Z1, X0, X1, y - SPANDREL, y, DARK, 0.04);
  }
  const double n = jsRound((X1 - X0) / MULLION), s = (X1 - X0) / n;
  for (int i = 1; i < n; i++) {
    const double x = X0 + i * s;
    rectOn(out, Face::mz, Z0, x - MULL_W, x + MULL_W, y0, y1, DARK, 0.06);
    rectOn(out, Face::pz, Z1, x - MULL_W, x + MULL_W, y0, y1, DARK, 0.06);
  }
  const double m = jsRound((Z1 - Z0) / MULLION), t = (Z1 - Z0) / m;
  for (int i = 1; i < m; i++) {
    const double z = Z0 + i * t;
    rectOn(out, Face::mx, X0, z - MULL_W, z + MULL_W, y0, y1, DARK, 0.06);
    rectOn(out, Face::px, X1, z - MULL_W, z + MULL_W, y0, y1, DARK, 0.06);
  }
}
// fondation-avicenne.ts:50
inline void portal(MeshBuilder& out, double x, double g) {
  const double za = Z0 - LEG_GAP - LEG, zb = Z1 + LEG_GAP + LEG;
  for (double z : {za + LEG / 2, zb - LEG / 2}) batch2_tag::block(out, x - LEG / 2, x + LEG / 2, z - LEG / 2, z + LEG / 2, g, g + TOP, STEEL, metal);
  batch2_tag::block(out, x - LEG / 2, x + LEG / 2, za, zb, g + TOP - BEAM_D, g + TOP, STEEL, metal);  // the top beam
  batch2_tag::block(out, x - LEG / 2, x + LEG / 2, za, zb, g + LOW1 + 0.5, g + LOW1 + 1.6, STEEL, metal);  // the transfer beam
}
// fondation-avicenne.ts:56
inline void spiral(MeshBuilder& out, double x, double side, double g) {
  const double zc = side < 0 ? Z0 - ST_R - 0.3 : Z1 + ST_R + 0.3;
  column(out, x, zc, g, g + UP1 + 1, 0.25, STEEL);
  const double steps = std::floor(UP1 / ST_RISE * ST_N);
  for (int i = 0; i < steps; i++) {
    const double a = (i / ST_N) * M_PI * 2, y = g + (i / ST_N) * ST_RISE;
    beam(out, {x + jsCos(a) * 0.3, y, zc + jsSin(a) * 0.3}, {x + jsCos(a) * ST_R, y, zc + jsSin(a) * ST_R}, 0.32, STEEL, 0.05);
    // the outer stringer, a black ribbon as in the photographs
    const double b = ((i + 1) / ST_N) * M_PI * 2, y1 = y + ST_RISE / ST_N;
    beam(out, {x + jsCos(a) * ST_R, y + 0.5, zc + jsSin(a) * ST_R}, {x + jsCos(b) * ST_R, y1 + 0.5, zc + jsSin(b) * ST_R}, 0.04, STEEL, 0.5);
  }
}
}  // namespace avicenne

// fondation-avicenne.ts:67
inline void fondationAvicenne(MeshBuilder& out, const Fit& fit) {
  using namespace avicenne;
  const double g = fit.grade.value_or(0);
  // the forecourt and the lobby, glazed and set back under the lower block
  batch2_tag::block(out, X0 - 3, X1 + 3, Z0 - 3, Z1 + 3, g, g + 0.15, PAVE, concrete);
  batch2_tag::block(out, X0 + LOBBY_SET, X1 - LOBBY_SET, Z0 + LOBBY_SET, Z1 - LOBBY_SET, g, g + LOBBY, GLASS, glass);
  batch2_tag::block(out, X0 + LOBBY_SET - 0.2, X1 - LOBBY_SET + 0.2, Z0 + LOBBY_SET - 0.2, Z1 - LOBBY_SET + 0.2, g + LOBBY, g + LOBBY + 0.4, DARK, metal);
  // the core: a dark shaft through the open storeys
  const double cx = (X0 + X1) / 2;
  batch2_tag::block(out, cx - 3, cx + 3, Z0 + 3, Z1 - 3, g, g + TOP - 0.2, DARK, concrete);
  glassBlock(out, g + LOW0, g + LOW1);
  glassBlock(out, g + UP0, g + UP1);
  // hangers from the transfer and top beams down the faces
  for (double x : PORTAL_X) {
    portal(out, x, g);
    for (double z : {Z0 - 0.3, Z1 + 0.3}) {
      batch2_tag::block(out, x - 0.2, x + 0.2, z - 0.2, z + 0.2, g + LOW0 - 0.5, g + LOW1 + 0.5, STEEL, metal);
      batch2_tag::block(out, x - 0.2, x + 0.2, z - 0.2, z + 0.2, g + UP0 - 0.5, g + TOP - BEAM_D, STEEL, metal);
    }
  }
  for (const auto& st : STAIRS) spiral(out, st[0], st[1], g);
  // the low pavilion and its link
  const double lx0 = LINK[0], lx1 = LINK[1], lz0 = LINK[2], lz1 = LINK[3];
  batch2_tag::block(out, lx0, lx1, lz0, lz1, g, g + 4, GLASS, glass);
  batch2_tag::block(out, lx0 - 0.3, lx1 + 0.3, lz0, lz1 + 0.3, g + 4, g + 4.5, DARK, metal);
  MeshBuilder pav;
  const double h = PAV_HALF;
  batch2_tag::block(pav, -h, h, -h, h, g, g + PAV_H, GLASS, glass);
  batch2_tag::block(pav, -h - 0.4, h + 0.4, -h - 0.4, h + 0.4, g + PAV_H, g + PAV_H + 0.6, DARK, metal);
  for (double t = -h + 2; t < h - 1; t += 2.2) for (Face f : {Face::mz, Face::pz, Face::mx, Face::px}) {
    const double plane = f == Face::mz || f == Face::mx ? -h : h;
    rectOn(pav, f, plane, t - 0.1, t + 0.1, g, g + PAV_H, STEEL, 0.06);
  }
  placed(out, pav, (PAV_TURN * M_PI) / 180, PAV_C[0], PAV_C[1]);
}

namespace danoise {
// fondation-danoise.ts:11-34
inline const Rgb BRICK = hex("#7d6358"), BASE = hex("#5e4c45"), FRAME = hex("#eeeeea"), GLASS = hex("#2f3437");
inline const Rgb TILE = hex("#6a3a2d"), SOFFIT = hex("#3b3330"), WHITE = hex("#f2f2ee"), STEP = hex("#b9b4aa");
inline const double brick = surfaceTag("brick"), stucco = surfaceTag("stucco");
inline const palaces::Pal PAL = palaces::palette();
constexpr double HX = 11.0, HZ = 7.0;
constexpr double FL = 3.0, LEVELS = 6, PLINTH = 0.6;
constexpr double ROOF_H = 3.4, EAVE = 0.9, BOARD = 0.35;
constexpr double WIN_W = 1.3, WIN_H = 1.75, SILL = 0.75, FR = 0.12;
constexpr double FRONT_BAYS = 7, BACK_BAYS = 11, END_BAYS = 3;
constexpr double DOOR_W = 1.8, DOOR_H = 2.9, STEP_N = 4, STEP_RISE = 0.16, STEP_RUN = 0.35, STEP_W = 6, CLOCK_R = 0.45;
constexpr double LOG_W = 4.6, BALC_D = 1.0, BALC_H = 1.0, GABLE_H = 3.0;
constexpr double CUP_W = 1.6, CUP_H = 1.3, CUP_ROOF = 0.8;
constexpr double CUPS_FRONT[2] = {-3.2, 3.2}, CUPS_BACK[5] = {-8, -4, 0, 4, 8};

// fondation-danoise.ts:36
inline void windowOn(MeshBuilder& out, Face f, double plane, double t, double y, double w = WIN_W, double h = WIN_H) {
  rectOn(out, f, plane, t - w / 2 - FR, t + w / 2 + FR, y - FR, y + h + FR, FRAME, 0.05);
  rectOn(out, f, plane, t - w / 2, t + w / 2, y, y + h, GLASS, 0.07);
}
// fondation-danoise.ts:40
inline void bays(MeshBuilder& out, Face f, double plane, double half, double n, double g, const std::function<bool(int, int)>& skip = nullptr) {
  const double step = (2 * half) / n;
  for (int b = 0; b < n; b++) for (int s = 0; s < LEVELS; s++) {
    if (skip && skip(b, s)) continue;
    windowOn(out, f, plane, -half + step * (b + 0.5), g + PLINTH + s * FL + SILL);
  }
}
// fondation-danoise.ts:47
inline void cupola(MeshBuilder& out, double x, double z, double y) {
  batch2_tag::block(out, x - CUP_W / 2, x + CUP_W / 2, z - CUP_W / 2, z + CUP_W / 2, y, y + CUP_H, WHITE, stucco);
  rectOn(out, Face::mz, z - CUP_W / 2, x - 0.45, x + 0.45, y + 0.25, y + CUP_H - 0.2, GLASS, 0.05);
  rectOn(out, Face::pz, z + CUP_W / 2, x - 0.45, x + 0.45, y + 0.25, y + CUP_H - 0.2, GLASS, 0.05);
  palaces::hipRoof(out, x - CUP_W / 2, x + CUP_W / 2, z - CUP_W / 2, z + CUP_W / 2, y + CUP_H, CUP_ROOF, TILE, 0.2);
}
}  // namespace danoise

// fondation-danoise.ts:53
inline void fondationDanoise(MeshBuilder& out, const Fit& fit) {
  using namespace danoise;
  const double g = fit.grade.value_or(0), eaves = g + PLINTH + LEVELS * FL;
  batch2_tag::block(out, -HX - 0.05, HX + 0.05, -HZ - 0.05, HZ + 0.05, g - 0.3, g + PLINTH, BASE, brick);
  batch2_tag::block(out, -HX, HX, -HZ, HZ, g + PLINTH, eaves, BRICK, brick);
  // the eave board and its dark soffit, then the roof
  batch2_tag::block(out, -HX - EAVE, HX + EAVE, -HZ - EAVE, HZ + EAVE, eaves - BOARD, eaves, SOFFIT, stucco);
  palaces::hipRoof(out, -HX, HX, -HZ, HZ, eaves, ROOF_H, TILE, EAVE);
  // the entrance front: seven bays, the middle one the door, clock and a tall stair window over it
  const double mid = (FRONT_BAYS - 1) / 2;
  bays(out, Face::mz, -HZ, HX, FRONT_BAYS, g, [&](int b, int s) { return b == mid && s == 0; });
  rectOn(out, Face::mz, -HZ, -DOOR_W / 2 - FR, DOOR_W / 2 + FR, g + PLINTH, g + PLINTH + DOOR_H + FR, FRAME, 0.05);
  rectOn(out, Face::mz, -HZ, -DOOR_W / 2, DOOR_W / 2, g + PLINTH, g + PLINTH + DOOR_H, GLASS, 0.07);
  palaces::clockOn(out, Face::mz, -HZ, 0, g + PLINTH + FL + 0.35, CLOCK_R, PAL);
  for (int i = 0; i < STEP_N; i++) {
    const double z1 = -HZ - i * STEP_RUN, w = STEP_W + i * 0.6;
    batch2_tag::block(out, -w / 2, w / 2, z1 - STEP_RUN, z1, g - 0.3, g + PLINTH - i * STEP_RISE, STEP, stucco);
  }
  // the garden face, closer set; the NW end, three bays
  bays(out, Face::pz, HZ, HX, BACK_BAYS, g);
  bays(out, Face::mx, -HX, HZ, END_BAYS, g);
  // the SE end: windows either side of a stack of white balconies before glazed loggias
  const double side = HZ - (HZ - LOG_W / 2) / 2;
  for (int s = 0; s < LEVELS; s++) {
    const double y = g + PLINTH + s * FL;
    windowOn(out, Face::px, HX, -side, y + SILL);
    windowOn(out, Face::px, HX, side, y + SILL);
    rectOn(out, Face::px, HX, -LOG_W / 2 + 0.4, LOG_W / 2 - 0.4, y + 0.1, y + FL - 0.5, GLASS, 0.04);
    if (s == 0) continue;
    batch2_tag::block(out, HX, HX + BALC_D, -LOG_W / 2, LOG_W / 2, y - 0.15, y + 0.1, WHITE, stucco);
    batch2_tag::block(out, HX + BALC_D - 0.08, HX + BALC_D, -LOG_W / 2, LOG_W / 2, y + 0.1, y + BALC_H, WHITE, stucco);
  }
  // the gabled bay over the stack, breaking the eaves
  const double gz = LOG_W / 2 + 0.3, gx0 = HX - 2.5, gx1 = HX + BALC_D;
  batch2_tag::block(out, gx0, gx1, -gz, gz, eaves - BOARD, eaves + 1.0, BRICK, brick);
  rectOn(out, Face::px, gx1, -1.2, 1.2, eaves - 0.2, eaves + 0.9, GLASS, 0.05);
  const double ridge = eaves + 1.0 + GABLE_H, ov = 0.5;
  const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  out.quad({{{gx1 + ov, eaves + 1.0, -gz - ov}, {gx0, eaves + 1.0, -gz - ov}, {gx0, ridge, 0}, {gx1 + ov, ridge, 0}}}, {0, 0.8, -0.6}, UV, TILE, 0);
  out.quad({{{gx0, eaves + 1.0, gz + ov}, {gx1 + ov, eaves + 1.0, gz + ov}, {gx1 + ov, ridge, 0}, {gx0, ridge, 0}}}, {0, 0.8, 0.6}, UV, TILE, 0);
  out.quad({{{gx1, eaves + 1.0, -gz}, {gx1, eaves + 1.0, gz}, {gx1, ridge - 0.3, 0}, {gx1, ridge - 0.3, 0}}}, {1, 0, 0}, UV, WHITE, stucco);
  // dormer cupolas on the slopes
  const double cy = eaves + ROOF_H * 0.3;
  for (double x : CUPS_FRONT) cupola(out, x, -HZ + 2.2, cy);
  for (double x : CUPS_BACK) cupola(out, x, HZ - 2.2, cy);
}

namespace hellenique {
// fondation-hellenique.ts:10-23
inline const Rgb STONE = hex("#e2d8c0"), TRIM = hex("#efe8d6"), FRIEZE = hex("#8e98a2"), GLASS = hex("#3a4046");
inline const Rgb SHUTTER = hex("#f2f0ea"), DOOR = hex("#6a2a22"), BASE = hex("#c8bea8"), ROOF = hex("#9a958c");
inline const double ashlar = surfaceTag("ashlar");
inline const Box BODY = {-6.5, 6.6, -13.8, 16.6}, SOUTH = {-7.5, 7.6, 16.5, 22.55}, NORTH = {-7.6, 7.4, -19.95, -13.7};
inline const Box PORCH = {-4.0, 3.8, -22.55, -19.95};
constexpr double PLINTH = 1.0, GROUND = 4.6, FL = 3.2, UPPER = 3, ATTIC = 1.6, CORNICE = 0.5;
constexpr double BODY_H = PLINTH + GROUND + UPPER * FL + ATTIC;
constexpr double PAV_UP = 1.0, FRONT_UP = 2.6, CROWN_UP = 1.6, CROWN_INSET = 3.2;
constexpr double COL_R = 0.42, COL_H = 7.2, PED_H = 1.7;
constexpr double BAY = 2.9, WIN_W = 1.25, WIN_H = 2.0, G_WIN_H = 3.2;

// fondation-hellenique.ts:30
inline void windows(MeshBuilder& out, Face f, double plane, double a, double b, double g, bool groundToo = true) {
  const double n = jsMax(1, jsRound((b - a) / BAY)), step = (b - a) / n;
  for (int i = 0; i < n; i++) {
    const double t = a + step * (i + 0.5);
    if (groundToo) {
      const double y = g + PLINTH + 0.6;
      rectOn(out, f, plane, t - WIN_W / 2 - 0.15, t + WIN_W / 2 + 0.15, y - 0.15, y + G_WIN_H + 0.15, TRIM, 0.05);
      rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, y, y + G_WIN_H, SHUTTER, 0.07);
    }
    for (int s = 0; s < UPPER; s++) {
      const double y = g + PLINTH + GROUND + s * FL + 0.7;
      rectOn(out, f, plane, t - WIN_W / 2 - 0.12, t + WIN_W / 2 + 0.12, y - 0.12, y + WIN_H + 0.12, TRIM, 0.05);
      rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, y, y + WIN_H, s == 0 ? SHUTTER : GLASS, 0.07);
    }
    const double ya = g + PLINTH + GROUND + UPPER * FL + 0.2;
    rectOn(out, f, plane, t - 0.45, t + 0.45, ya, ya + 0.8, GLASS, 0.07);
  }
}
// fondation-hellenique.ts:50 a stone mass with plinth, Greek-key frieze band under a cornice, and a flat roof
inline void mass(MeshBuilder& out, const Box& b, double g, double top) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, g + PLINTH, BASE, ashlar);
  batch2_tag::block(out, x0, x1, z0, z1, g + PLINTH, g + top, STONE, ashlar);
  const double fb = g + top - 1.1;
  struct FR { Face f; double p, a, b; };
  const FR fs[4] = {{Face::mz, z0, x0, x1}, {Face::pz, z1, x0, x1}, {Face::mx, x0, z0, z1}, {Face::px, x1, z0, z1}};
  for (const FR& r : fs) rectOn(out, r.f, r.p, r.a + 0.2, r.b - 0.2, fb, fb + 0.6, FRIEZE, 0.04);
  batch2_tag::block(out, x0 - 0.35, x1 + 0.35, z0 - 0.35, z1 + 0.35, g + top, g + top + CORNICE, TRIM, ashlar);
  batch2_tag::block(out, x0 + 0.3, x1 - 0.3, z0 + 0.3, z1 - 0.3, g + top + CORNICE, g + top + CORNICE + 0.05, ROOF);
}
}  // namespace hellenique

// fondation-hellenique.ts:60
inline void fondationHellenique(MeshBuilder& out, const Fit& fit) {
  using namespace hellenique;
  const double g = fit.grade.value_or(0);
  mass(out, BODY, g, BODY_H);
  mass(out, SOUTH, g, BODY_H + PAV_UP);
  mass(out, NORTH, g, BODY_H + FRONT_UP);
  // the front pavilion's stepped attic and crown, the eagle relief on its face
  const double nx0 = NORTH[0], nx1 = NORTH[1], nz0 = NORTH[2], nz1 = NORTH[3], ft = g + BODY_H + FRONT_UP + CORNICE;
  batch2_tag::block(out, nx0 + CROWN_INSET, nx1 - CROWN_INSET, nz0 + 0.4, nz1 - 0.6, ft, ft + CROWN_UP, STONE, ashlar);
  batch2_tag::block(out, nx0 + CROWN_INSET - 0.3, nx1 - CROWN_INSET + 0.3, nz0 + 0.1, nz1 - 0.3, ft + CROWN_UP, ft + CROWN_UP + 0.35, TRIM, ashlar);
  const double cx = (nx0 + nx1) / 2;
  rectOn(out, Face::mz, nz0, cx - 1.3, cx + 1.3, ft - 3.6, ft - 1.6, BASE, 0.12);
  rectOn(out, Face::mz, nz0, cx - 0.5, cx + 0.5, ft - 3.3, ft - 1.9, FRIEZE, 0.16);
  // long sides and the ends
  const double bx0 = BODY[0], bx1 = BODY[1], bz0 = BODY[2], bz1 = BODY[3];
  windows(out, Face::mx, bx0, bz0 + 0.5, bz1 - 0.5, g);
  windows(out, Face::px, bx1, bz0 + 0.5, bz1 - 0.5, g);
  for (const Box* bp : {&SOUTH, &NORTH}) {
    const double x0 = (*bp)[0], x1 = (*bp)[1], z0 = (*bp)[2], z1 = (*bp)[3];
    windows(out, Face::mx, x0, z0 + 0.6, z1 - 0.6, g);
    windows(out, Face::px, x1, z0 + 0.6, z1 - 0.6, g);
  }
  windows(out, Face::pz, SOUTH[3], SOUTH[0] + 1, SOUTH[1] - 1, g);
  // front face: a window each side of the portico, upper floors only
  windows(out, Face::mz, nz0, nx0 + 0.6, nx0 + 3.4, g, false);
  windows(out, Face::mz, nz0, nx1 - 3.4, nx1 - 0.6, g, false);
  // the portico: podium, four Ionic columns, entablature, pediment, the door behind
  const double px0 = PORCH[0], px1 = PORCH[1], pz0 = PORCH[2], pz1 = PORCH[3];
  batch2_tag::block(out, px0, px1, pz0, pz1, g - 0.3, g + PLINTH, BASE, ashlar);
  rectOn(out, Face::mz, nz0, -1.0 + (px0 + px1) / 2, 1.0 + (px0 + px1) / 2, g + PLINTH, g + PLINTH + 3.6, DOOR, 0.05);
  const double yc = g + PLINTH;
  for (int i = 0; i < 4; i++) column(out, px0 + 0.6 + i * ((px1 - px0 - 1.2) / 3), pz0 + 0.6, yc, yc + COL_H, COL_R, TRIM);
  batch2_tag::block(out, px0 - 0.2, px1 + 0.2, pz0 - 0.1, pz1, yc + COL_H, yc + COL_H + 1.0, TRIM, ashlar);
  rectOn(out, Face::mz, pz0 - 0.1, px0 + 0.5, px1 - 0.5, yc + COL_H + 0.3, yc + COL_H + 0.7, FRIEZE, 0.03);
  pediment(out, px0 - 0.2, px1 + 0.2, pz0 - 0.1, yc + COL_H + 1.0, PED_H, pz1 - pz0 + 0.1, TRIM);
  // side stairs up to the podium
  for (int s = 0; s < 4; s++) {
    const double h = PLINTH * (s + 1) / 4;
    batch2_tag::block(out, px0 - 2.4 + s * 0.6, px0, pz0 + 0.2, pz1, g - 0.3, g + h, BASE, ashlar);
    batch2_tag::block(out, px1, px1 + 2.4 - s * 0.6, pz0 + 0.2, pz1, g - 0.3, g + h, BASE, ashlar);
  }
}

namespace victor {
// fondation-victor-lyon.ts:9-22
inline const Rgb BRICK = hex("#8a4636"), STONE = hex("#e6e0d2"), FRAME = hex("#efebe2"), GLASS = hex("#38404a");
inline const Rgb ROOF = hex("#4f4f4c"), TOWER = hex("#f1eee6");
inline const double brickTag = surfaceTag("brick"), stoneTag = surfaceTag("ashlar"), glassTag = surfaceTag("glass"), towerTag = surfaceTag("stucco");
constexpr double STOREYS = 6, GF = 4.0, FL = 2.9;
constexpr double COPING_H = 0.45, COPING_OUT = 0.08;
constexpr double PARAPET = 0.9;
constexpr double BAY = 3.4, PAIR_W = 2.3, WIN_H = 1.6, SILL_Y = 0.85, FRAME_W = 0.18;
constexpr double GF_WIN_W = 0.9, GF_WIN_H = 2.6, GF_BAY = 1.7;
constexpr double TOWER_W = 4.2, TOWER_OUT = 1.6, TOWER_UP = 2.0, TOWER_AT = 0.12;
constexpr double TOWER_WIN_W = 1.0, TOWER_WIN_H = 1.7;
}  // namespace victor

// fondation-victor-lyon.ts:36
inline void fondationVictorLyon(MeshBuilder& out, const Fit& fit) {
  using namespace victor;
  using citeu_tunisie_ts::onWall; using citeu_tunisie_ts::cap;
  using P = P2; using V = V3;
  std::vector<P> ring;
  if (fit.ring && fit.ring->size() >= 3) ring = *fit.ring;
  else ring = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const int N = (int)ring.size();
  const double eave = GF + (STOREYS - 1) * FL, top = eave + PARAPET;
  double area = 0;
  for (int i = 0; i < N; i++) { const P a = ring[i], b = ring[(i + 1) % N]; area += a.x * b.z - b.x * a.z; }
  const bool ccw = area > 0;
  std::vector<double> len; std::vector<V> nrm;
  for (int i = 0; i < N; i++) { const P a = ring[i], b = ring[(i + 1) % N]; len.push_back(jsHypot({b.x - a.x, b.z - a.z})); }
  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N];
    const double L = jsOr1(len[i]), dx = (b.x - a.x) / L, dz = (b.z - a.z) / L;
    nrm.push_back(ccw ? V{dz, 0, -dx} : V{-dz, 0, dx});
  }
  int longest = 0;
  { double mx = len[0]; for (double l : len) mx = jsMax(mx, l); while (len[longest] != mx) longest++; }
  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N]; const double L = len[i]; const V n = nrm[i];
    if (L < 0.2) continue;
    onWall(out, a, b, n, 0, L, -0.3, GF, STONE, 0, stoneTag);
    onWall(out, a, b, n, 0, L, GF, top, BRICK, 0, brickTag);
    onWall(out, a, b, n, 0, L, top - COPING_H, top, FRAME, COPING_OUT);  // the coping band only
    onWall(out, a, b, n, 0, L, GF - 0.2, GF + 0.05, FRAME, 0.05);  // cornice over the stone storey
    if (L < 2.6) continue;
    // ground storey: tall narrow windows
    const double gc = jsMax(1, std::floor(L / GF_BAY)), gs = L / gc;
    for (int k = 0; k < gc; k++) {
      const double t = (k + 0.5) * gs;
      onWall(out, a, b, n, t - GF_WIN_W / 2, t + GF_WIN_W / 2, 0.7, 0.7 + GF_WIN_H, GLASS, 0.04, glassTag);
    }
    // upper storeys: paired windows in pale stone frames
    const double cols = jsMax(1, jsRound(L / BAY)), step = L / cols, w = jsMin(PAIR_W, step - 0.6);
    for (int s = 1; s < STOREYS; s++) {
      const double wy = GF + (s - 1) * FL + SILL_Y;
      for (int k = 0; k < cols; k++) {
        const double t = (k + 0.5) * step;
        if (i == longest && std::fabs(t - L * TOWER_AT) < TOWER_W / 2 + 0.6) continue;
        onWall(out, a, b, n, t - w / 2 - FRAME_W, t + w / 2 + FRAME_W, wy - FRAME_W, wy + WIN_H + FRAME_W, FRAME, 0.05);
        onWall(out, a, b, n, t - w / 2, t + w / 2, wy, wy + WIN_H, GLASS, 0.08, glassTag);
      }
    }
  }
  cap(out, ring, eave, ROOF);  // the roof deck, dark, sunk below the parapet
  // the white stair tower with its canted front
  {
    const P a = ring[longest], b = ring[(longest + 1) % N]; const double L = len[longest]; const V n = nrm[longest];
    const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L, c = L * TOWER_AT + TOWER_W / 2 < L ? jsMax(TOWER_W / 2, L * TOWER_AT) : L / 2;
    auto at = [&](double t, double d) -> P { return {a.x + ux * t + n[0] * d, a.z + uz * t + n[2] * d}; };
    const double h = TOWER_W / 2, k = TOWER_W * 0.25;
    const std::vector<P> pts = {at(c - h, -0.2), at(c - h, TOWER_OUT * 0.5), at(c - k, TOWER_OUT), at(c + k, TOWER_OUT), at(c + h, TOWER_OUT * 0.5), at(c + h, -0.2)};
    const double ty = top + TOWER_UP;
    for (size_t j = 0; j + 1 < pts.size(); j++) {
      const P p = pts[j], q = pts[j + 1]; const double l = jsHypot({q.x - p.x, q.z - p.z});
      V fn = {(q.z - p.z) / l, 0, -(q.x - p.x) / l}; const P mid = at(c, TOWER_OUT * 0.4);
      // keep the normal pointing away from the tower's middle
      if (fn[0] * ((p.x + q.x) / 2 - mid.x) + fn[2] * ((p.z + q.z) / 2 - mid.z) < 0) { fn[0] = -fn[0]; fn[2] = -fn[2]; }
      onWall(out, p, q, fn, 0, l, -0.3, ty, TOWER, 0, towerTag);
      if (j == 2) for (int s = 1; s < STOREYS + 1; s++) {
        const double wy = GF + (s - 1) * FL + 0.6 - FL * 0.5;
        onWall(out, p, q, fn, (l - TOWER_WIN_W) / 2, (l + TOWER_WIN_W) / 2, wy, wy + TOWER_WIN_H, GLASS, 0.05, glassTag);
      }
    }
    cap(out, pts, ty, TOWER);
  }
}

}  // namespace citeu_b_ts

inline void fondationAvicenne(MeshBuilder& out, const Fit& fit) { citeu_b_ts::fondationAvicenne(out, fit); }
inline void fondationDanoise(MeshBuilder& out, const Fit& fit) { citeu_b_ts::fondationDanoise(out, fit); }
inline void fondationHellenique(MeshBuilder& out, const Fit& fit) { citeu_b_ts::fondationHellenique(out, fit); }
inline void fondationVictorLyon(MeshBuilder& out, const Fit& fit) { citeu_b_ts::fondationVictorLyon(out, fit); }

}  // namespace geo
