// landmarks/paris/citeu/maison-inde.ts. `// file.ts:N` tags. batch2_tag::block() is batch2_tag::block. Names live in geo::citeu_j_ts.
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
namespace citeu_j_ts {

using palaces::rectOn;
using Box = std::array<double, 4>;

namespace inde {
// maison-inde.ts:17-31
inline const Rgb WHITE = hex("#e9e7e1"), GREEN = hex("#8fa58a"), RUST = hex("#8a4a32"), GLASS = hex("#2e3539");
inline const Rgb BROWN = hex("#5a3a2c"), TIMBER = hex("#7a4a30"), GROUND = hex("#3a3f42"), ROOF = hex("#8c8c88");
inline const double stone = surfaceTag("stucco");
inline const Box SLAB = {-18.5, 17.4, -14.1, -2.9}, LOW = {4, 26.3, -23.6, -6}, SOUTH = {-27.2, -15.4, -7.5, 5.7};
inline const Box SOUTH_NUB = {-25.4, -18.4, -16.1, -7.5}, ANNEX = {-1.9, 20.2, 10.5, 24.8}, BRIDGE = {12.9, 20.3, -2.9, 10.5};
constexpr double FL = 2.9, LEVELS = 7, GF = 3.4, PARAPET = 0.9, FRAME = 0.5;
constexpr double BAY = 3.0, WIN_W = 1.5, PANEL_W = 1.1, WIN_H = 1.9, SILL = 0.6;
constexpr double LOW_H1 = 3.6, LOW_H2 = 3.4, FASCIA = 1.1, LOW_EAVE = 1.2, COL = 0.25, COL_EVERY = 4.5, PIER_EVERY = 2.2;
constexpr double SOUTH_H = 7, ANNEX_LEVELS = 6, ANNEX_ROOF = 2.6, BRIDGE_Y = 3.4;

struct Span { double plane, a, c; };
// maison-inde.ts:36
inline Span span(Face f, const Box& b) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  return f == Face::mz ? Span{z0, x0, x1} : f == Face::pz ? Span{z1, x0, x1} : f == Face::mx ? Span{x0, z0, z1} : Span{x1, z0, z1};
}

// maison-inde.ts:40 the checker face: per bay a window and a coloured panel, the panel side and colour alternating floor by floor
inline void checker(MeshBuilder& out, Face f, const Box& b, double g, double levels, double from = 1) {
  const Span sp = span(f, b);
  const double plane = sp.plane, a = sp.a, c = sp.c;
  const int n = (int)std::max(1.0, std::floor((c - a - 2 * FRAME) / BAY));
  const double step = (c - a - 2 * FRAME) / n;
  for (int s = (int)from; s < levels; s++) {
    const double y = g + GF + (s - 1) * FL + SILL;
    for (int i = 0; i < n; i++) {
      const double t = a + FRAME + step * (i + 0.5);
      const bool left = (i + s) % 2 == 0;
      const double w0 = left ? t - (WIN_W + PANEL_W) / 2 + PANEL_W : t - (WIN_W + PANEL_W) / 2;
      rectOn(out, f, plane, w0, w0 + WIN_W, y, y + WIN_H, GLASS, 0.05);
      const double p0 = left ? w0 - PANEL_W : w0 + WIN_W;
      rectOn(out, f, plane, p0, p0 + PANEL_W, y - 0.2, y + WIN_H + 0.2, (i + s) % 3 == 0 ? RUST : GREEN, 0.07);
    }
  }
}

// maison-inde.ts:54
inline void slab(MeshBuilder& out, double g) {
  const double x0 = SLAB[0], x1 = SLAB[1], z0 = SLAB[2], z1 = SLAB[3], top = g + GF + (LEVELS - 1) * FL;
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, top + PARAPET, WHITE, stone);
  batch2_tag::block(out, x0 + 0.6, x1 - 0.6, z0 + 0.6, z1 - 0.6, top + PARAPET, top + PARAPET + 0.05, ROOF);
  // a plant room on the roof
  batch2_tag::block(out, -4, 3, z0 + 3, z1 - 3, top + PARAPET, top + PARAPET + 2.4, WHITE, stone);
  checker(out, Face::mz, SLAB, g, LEVELS);
  checker(out, Face::pz, SLAB, g, LEVELS);
  // the ends: the north blind end in brown, the south end white with a glazed stair slot
  rectOn(out, Face::px, x1, z0 + FRAME, z1 - FRAME, g + GF + 2 * FL, top, BROWN, 0.05);
  rectOn(out, Face::mx, x0, (z0 + z1) / 2 - 0.8, (z0 + z1) / 2 + 0.8, g + GF, top, GLASS, 0.05);
  // the slab's own ground floor where the low wing does not hide it
  rectOn(out, Face::mz, z0, x0 + FRAME, LOW[0] - 0.3, g, g + GF - 0.4, GROUND, 0.05);
  rectOn(out, Face::pz, z1, x0 + FRAME, BRIDGE[0] - 0.3, g + 0.4, g + GF - 0.4, GLASS, 0.05);
}

// maison-inde.ts:71
inline void lowWing(MeshBuilder& out, double g) {
  const double x0 = LOW[0], x1 = LOW[1], z0 = LOW[2], z1 = LOW[3], y1 = g + LOW_H1, y2 = y1 + LOW_H2, r = 1.4;
  // ground floor recessed behind its columns, the upper storey and fascia flush with the outline
  batch2_tag::block(out, x0, x1 - r, z0 + r, z1, g - 0.3, y1, GLASS);
  batch2_tag::block(out, x0, x1, z0, z1, y1, y2, WHITE, stone);
  batch2_tag::block(out, x0, x1 + LOW_EAVE, z0 - LOW_EAVE, z1, y2, y2 + FASCIA, BROWN);
  batch2_tag::block(out, x0, x1 + LOW_EAVE - 0.4, z0 - LOW_EAVE + 0.4, z1 - 0.4, y2 + FASCIA, y2 + FASCIA + 0.05, ROOF);
  batch2_tag::block(out, x0, x1, z0, z1, y1 - 0.35, y1, WHITE, stone);
  for (double x = x0 + 0.6; x < x1; x += COL_EVERY) batch2_tag::block(out, x - COL / 2, x + COL / 2, z0 + 0.3, z0 + 0.3 + COL, g, y1 - 0.35, WHITE, stone);
  for (double z = z0 + 0.6; z < z1; z += COL_EVERY) batch2_tag::block(out, x1 - 0.3 - COL, x1 - 0.3, z - COL / 2, z + COL / 2, g, y1 - 0.35, WHITE, stone);
  // upper band: tall windows between brown timber piers, on the front and the north end
  auto band = [&](Face f, double a, double b, double plane) {
    for (double t = a + 0.4; t < b - 0.4; t += PIER_EVERY) {
      rectOn(out, f, plane, t, t + 0.45, y1 + 0.1, y2 - 0.1, TIMBER, 0.08);
      rectOn(out, f, plane, t + 0.6, t + PIER_EVERY - 0.15, y1 + 0.5, y2 - 0.3, GLASS, 0.06);
    }
  };
  band(Face::mz, x0, x1, z0);
  band(Face::px, z0, z1, x1);
  // the entrance: a brown door panel under the fascia, mid-front
  rectOn(out, Face::mz, z0 + r, (x0 + x1) / 2 - 2, (x0 + x1) / 2 + 2, g, g + 2.6, BROWN, 0.08);
}

// maison-inde.ts:89
inline void plainBlock(MeshBuilder& out, const Box& b, double g, double h, const std::vector<Face>& faces, const Rgb& colour = WHITE) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, g + h, colour, stone);
  batch2_tag::block(out, x0 - 0.15, x1 + 0.15, z0 - 0.15, z1 + 0.15, g + h, g + h + 0.4, WHITE, stone);
  for (Face f : faces) {
    const Span sp = span(f, b);
    const double plane = sp.plane, a = sp.a, c = sp.c;
    const int n = (int)std::max(1.0, std::floor((c - a) / BAY));
    for (int s = 0; s * FL + 2.4 < h; s++)
      for (int i = 0; i < n; i++) {
        const double t = a + (c - a) * (i + 0.5) / n, y = g + 0.9 + s * FL;
        rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, y, y + 1.6, GLASS, 0.05);
      }
  }
}
}  // namespace inde

// maison-inde.ts:103
inline void maisonInde(MeshBuilder& out, const Fit& fit) {
  using namespace inde;
  const double g = fit.grade.value_or(0), top = g + GF + (LEVELS - 1) * FL;
  slab(out, g);
  lowWing(out, g);
  plainBlock(out, SOUTH, g, SOUTH_H, {Face::mx, Face::pz, Face::mz});
  plainBlock(out, SOUTH_NUB, g, SOUTH_H - FL, {Face::mx, Face::mz});
  // the bridge to the annexe, open underneath
  const double bx0 = BRIDGE[0], bx1 = BRIDGE[1], bz0 = BRIDGE[2], bz1 = BRIDGE[3];
  batch2_tag::block(out, bx0, bx1, bz0, bz1, g + BRIDGE_Y, top, WHITE, stone);
  checker(out, Face::mx, BRIDGE, g, LEVELS, 1);
  checker(out, Face::px, BRIDGE, g, LEVELS, 1);
  const double piers[4][2] = {{bx0, bz1 - 0.5}, {bx1 - 0.5, bz1 - 0.5}, {bx0, (bz0 + bz1) / 2}, {bx1 - 0.5, (bz0 + bz1) / 2}};
  for (const auto& pp : piers) batch2_tag::block(out, pp[0], pp[0] + 0.5, pp[1], pp[1] + 0.5, g, g + BRIDGE_Y, WHITE, stone);
  // the annexe: six storeys of the same checker and a set-back roof storey
  const double ax0 = ANNEX[0], ax1 = ANNEX[1], az0 = ANNEX[2], az1 = ANNEX[3], ah = GF + (ANNEX_LEVELS - 1) * FL;
  batch2_tag::block(out, ax0, ax1, az0, az1, g - 0.3, g + ah + PARAPET, WHITE, stone);
  for (Face f : {Face::mx, Face::px, Face::pz, Face::mz}) checker(out, f, ANNEX, g, ANNEX_LEVELS);
  rectOn(out, Face::mz, az0, ax0 + 0.5, bx0 - 0.2, g + 0.4, g + GF - 0.4, GLASS, 0.05);
  rectOn(out, Face::pz, az1, ax0 + 0.5, ax1 - 0.5, g + 0.4, g + GF - 0.4, GLASS, 0.05);
  batch2_tag::block(out, ax0 + 1.5, ax1 - 1.5, az0 + 1.5, az1 - 1.5, g + ah + PARAPET, g + ah + PARAPET + ANNEX_ROOF, WHITE, stone);
  rectOn(out, Face::mx, ax0 + 1.5, az0 + 2, az1 - 2, g + ah + PARAPET + 0.4, g + ah + PARAPET + ANNEX_ROOF - 0.4, GLASS, 0.05);
  rectOn(out, Face::px, ax1 - 1.5, az0 + 2, az1 - 2, g + ah + PARAPET + 0.4, g + ah + PARAPET + ANNEX_ROOF - 0.4, GLASS, 0.05);
}

}  // namespace citeu_j_ts
}  // namespace geo
