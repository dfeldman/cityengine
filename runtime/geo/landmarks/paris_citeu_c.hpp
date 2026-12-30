// landmarks/paris/citeu/maison-{egypte,canada,maroc}.ts. `// file.ts:N` tags. block() is batch2_tag::block, qualified at every call.
// Names live in geo::citeu_c_ts.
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
namespace citeu_c_ts {

using palaces::rectOn;
using Box = std::array<double, 4>;

namespace egypte {
// maison-egypte.ts:9-22
inline const Rgb OCHRE = hex("#ddc89c"), GLYPH = hex("#c2ad82"), GLASS = hex("#56707e"), MULL = hex("#b9bec0");
inline const Rgb ROOF = hex("#8c8a84"), DOOR = hex("#2e3437");
inline const double conc = surfaceTag("concrete"), glass = surfaceTag("glass");
constexpr double W = 46, D = 28, H = 30;
constexpr double PYLON = 9, SAG = 9, TOP_SAG = 2.2, GLASS_D = 2.5;
constexpr int SEGS = 16;
constexpr double FLOOR = 3.2, GF = 4.2;
constexpr double GLYPH_COL = 1.15, GLYPH_ROW = 2.0, GLYPH_W = 0.55, GLYPH_H = 1.2;
// maison-egypte.ts:21 the glass recess at x
inline double recess(double x) { const double a = W / 2 - PYLON, u = x / a; return SAG * (1 - u * u); }
// maison-egypte.ts:24 carve a face with staggered glyph cells
inline void glyphs(MeshBuilder& out, Face f, double plane, double t0, double t1, double g) {
  const int n = (int)std::floor((t1 - t0 - 0.6) / GLYPH_COL), rows = (int)std::floor((H - 1.5) / GLYPH_ROW);
  const double off = t0 + (t1 - t0 - n * GLYPH_COL) / 2;
  for (int r = 0; r < rows; r++) for (int k = 0; k < n; k++) {
    const double t = off + (k + 0.5) * GLYPH_COL, y = g + 0.8 + r * GLYPH_ROW + ((k * 7 + r * 3) % 4) * 0.12;
    const double h = GLYPH_H * (0.6 + ((k + r * 5) % 3) * 0.2);
    rectOn(out, f, plane, t - GLYPH_W / 2, t + GLYPH_W / 2, y, y + h, GLYPH, 0.03);
  }
}
}  // namespace egypte

// maison-egypte.ts:33
inline void maisonEgypte(MeshBuilder& out, const Fit& fit) {
  using namespace egypte;
  const double g = fit.grade.value_or(0), x0 = -W / 2, x1 = W / 2, z0 = -D / 2, z1 = D / 2, a = W / 2 - PYLON;
  // the two pylons and the carved shell
  batch2_tag::block(out, x0, x0 + PYLON, z0, z1, g - 0.3, H + g, OCHRE, conc);
  batch2_tag::block(out, x1 - PYLON, x1, z0, z1, g - 0.3, H + g, OCHRE, conc);
  glyphs(out, Face::mz, z0, x0 + 0.3, x0 + PYLON - 0.3, g);
  glyphs(out, Face::mz, z0, x1 - PYLON + 0.3, x1 - 0.3, g);
  glyphs(out, Face::mx, x0, z0 + 0.3, z1 - 0.3, g);
  glyphs(out, Face::px, x1, z0 + 0.3, z1 - 0.3, g);
  glyphs(out, Face::pz, z1, x0 + 0.3, x1 - 0.3, g);
  // the body behind the curtain, sliced along the arc, and the glass facets
  for (int i = 0; i < SEGS; i++) {
    const double xa = -a + 2 * a * i / SEGS, xb = -a + 2 * a * (i + 1) / SEGS, xm = (xa + xb) / 2;
    const double zf = z0 + recess(xm), top = g + H - TOP_SAG * (1 - std::pow(xm / a, 2));
    batch2_tag::block(out, xa, xb, zf + GLASS_D, z1, g - 0.3, g + H - TOP_SAG - 0.6, OCHRE, conc);
    batch2_tag::block(out, xa, xb, zf, zf + GLASS_D, g - 0.3, top, GLASS, glass);
    rectOn(out, Face::mz, zf, xa - 0.05, xa + 0.09, g, top, MULL, 0.05);
    for (double y = g + GF; y < top - 0.5; y += FLOOR) rectOn(out, Face::mz, zf, xa, xb, y - 0.12, y + 0.12, MULL, 0.04);
  }
  // flat roof behind the parapet, and the dark entrance at the foot of the curtain
  batch2_tag::block(out, -a, a, z0 + SAG + 0.5, z1 - 0.5, g + H - TOP_SAG - 0.6, g + H - TOP_SAG - 0.5, ROOF);
  rectOn(out, Face::mz, z0 + SAG, -3, 3, g, g + 3.4, DOOR, 0.3);
}

namespace canada {
// maison-canada.ts:10-22
inline const Rgb RED = hex("#a8393f"), STONE = hex("#ece8de"), GLASS = hex("#2f363c"), GROUND = hex("#8e9294");
inline const Rgb SLATE = hex("#4a4e55"), CANOPY = hex("#b8c4c8"), DOOR = hex("#c0282c"), TIMBER = hex("#e4e0d6");
inline const double brick = surfaceTag("brick"), stone = surfaceTag("stucco");
inline const Box MAIN = {-20, 26.7, -6.6, 16}, WING_W = {15.6, 26.7, -19.2, -6.6}, WING_E = {-20, -9, -19, -6.6};
inline const Box BACK = {-5.8, 12.5, 16, 19.2}, ANNEX = {-26.7, -20, -3.6, -0.3};
constexpr double FL = 3.1, LEVELS = 4, GF = 3.6, CORNICE = 0.5;
constexpr double ROOF_H = 4.2, DORMER_W = 1.3, DORMER_H = 1.5, DORMER_EVERY = 2;
constexpr double WIN_W = 1.2, WIN_H = 1.6, SILL = 0.8, FR = 0.18, BAY = 3.0, BALC_LEVEL = 2, BALC_D = 0.5;
constexpr double ANNEX_H = 7, CANOPY_W = 14, CANOPY_D = 2.5, CANOPY_Y = 3.2;

inline bool isZ(Face f) { return f == Face::mz || f == Face::pz; }
// maison-canada.ts:29
inline void face(MeshBuilder& out, Face f, double plane, double a, double b, double g) {
  const double n = jsMax(1, std::floor((b - a) / BAY)), step = (b - a) / n, top = g + GF + (LEVELS - 1) * FL;
  const double out1 = f == Face::mz || f == Face::mx ? -1 : 1;
  rectOn(out, f, plane, a + 0.05, b - 0.05, g, g + GF, GROUND, 0.03);
  for (int i = 0; i < n; i++) {
    const double t = a + step * (i + 0.5);
    for (int s = 0; s < LEVELS; s++) {
      const double y = g + (s == 0 ? 0.6 : GF + (s - 1) * FL + SILL), h = s == 0 ? 2.2 : WIN_H;
      if (s > 0) rectOn(out, f, plane, t - WIN_W / 2 - FR, t + WIN_W / 2 + FR, y - FR, y + h + FR, STONE, 0.05);
      rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, y, y + h, GLASS, 0.07);
      if (s == BALC_LEVEL) {
        const double w = WIN_W / 2 + 0.35, d = out1 * BALC_D;
        if (isZ(f)) batch2_tag::block(out, t - w, t + w, jsMin(plane, plane + d), jsMax(plane, plane + d), y - 0.25, y + 0.55, STONE, stone);
        else batch2_tag::block(out, jsMin(plane, plane + d), jsMax(plane, plane + d), t - w, t + w, y - 0.25, y + 0.55, STONE, stone);
      }
    }
    // dormers on the mansard, set back a little from the cornice
    if (i % (int)DORMER_EVERY == 0) {
      const double dz = out1 * -0.9, p0 = plane + dz, w = DORMER_W / 2, y0 = top + CORNICE;
      if (isZ(f)) batch2_tag::block(out, t - w, t + w, jsMin(p0, p0 - dz * 0.9), jsMax(p0, p0 - dz * 0.9), y0, y0 + DORMER_H, STONE, stone);
      else batch2_tag::block(out, jsMin(p0, p0 - dz * 0.9), jsMax(p0, p0 - dz * 0.9), t - w, t + w, y0, y0 + DORMER_H, STONE, stone);
      rectOn(out, f, p0, t - w + 0.25, t + w - 0.25, y0 + 0.2, y0 + DORMER_H - 0.25, GLASS, 0.02);
    }
  }
}
// maison-canada.ts:55
inline void wing(MeshBuilder& out, const Box& b, double g, const std::vector<Face>& faces) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  const double top = g + GF + (LEVELS - 1) * FL;
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, top, RED, brick);
  batch2_tag::block(out, x0 - 0.25, x1 + 0.25, z0 - 0.25, z1 + 0.25, top, top + CORNICE, STONE, stone);
  palaces::hipRoof(out, x0, x1, z0, z1, top + CORNICE, ROOF_H, SLATE, 0.05);
  for (Face f : faces) {
    if (f == Face::mz) face(out, f, z0, x0, x1, g);
    if (f == Face::pz) face(out, f, z1, x0, x1, g);
    if (f == Face::mx) face(out, f, x0, z0, z1, g);
    if (f == Face::px) face(out, f, x1, z0, z1, g);
  }
}
}  // namespace canada

// maison-canada.ts:68
inline void maisonCanada(MeshBuilder& out, const Fit& fit) {
  using namespace canada;
  const double g = fit.grade.value_or(0);
  wing(out, MAIN, g, {Face::pz, Face::mx, Face::px});
  // the courtyard face of the main block, between the wings
  face(out, Face::mz, MAIN[2], WING_E[1], WING_W[0], g);
  wing(out, WING_W, g, {Face::mz, Face::px, Face::mx});
  wing(out, WING_E, g, {Face::mz, Face::mx, Face::px});
  wing(out, BACK, g, {Face::pz});
  // the entrance canopy and red door, centred in the courtyard
  const double cx = (WING_E[1] + WING_W[0]) / 2, cz = MAIN[2];
  batch2_tag::block(out, cx - CANOPY_W / 2, cx + CANOPY_W / 2, cz - CANOPY_D, cz, g + CANOPY_Y, g + CANOPY_Y + 0.35, CANOPY, stone);
  rectOn(out, Face::mz, cz, cx - 1.4, cx + 1.4, g, g + 2.6, DOOR, 0.09);
  // the low side annex with its pergola terrace
  const double ax0 = ANNEX[0], ax1 = ANNEX[1], az0 = ANNEX[2], az1 = ANNEX[3];
  batch2_tag::block(out, ax0, ax1, az0, az1, g - 0.3, g + ANNEX_H, RED, brick);
  batch2_tag::block(out, ax0 - 0.2, ax1, az0 - 0.2, az1 + 0.2, g + ANNEX_H, g + ANNEX_H + 0.3, STONE, stone);
  const double pp[5][2] = {{ax0, az0}, {ax0, az1}, {ax0, (az0 + az1) / 2}, {ax1 - 0.3, az0}, {ax1 - 0.3, az1}};
  for (const auto& p : pp) batch2_tag::block(out, p[0], p[0] + 0.3, p[1] - 0.15, p[1] + 0.15, g + ANNEX_H + 0.3, g + ANNEX_H + 2.6, TIMBER, stone);
  for (double z = az0; z <= az1; z += 1.2) batch2_tag::block(out, ax0, ax1, z - 0.08, z + 0.08, g + ANNEX_H + 2.6, g + ANNEX_H + 2.8, TIMBER, stone);
  // a chimney on the main ridge
  batch2_tag::block(out, 6, 7.2, 4, 5.2, g + GF + (LEVELS - 1) * FL, g + GF + (LEVELS - 1) * FL + CORNICE + ROOF_H + 1, RED, brick);
}

namespace maroc {
// maison-maroc.ts:9-19
inline const Rgb CREAM = hex("#e6dbb8"), GREEN = hex("#2f7468"), GLASS = hex("#33393c"), OCHRE = hex("#b8955a");
inline const Rgb BASE = hex("#cfc3a0"), FLAT = hex("#8c8a84");
inline const double stone = surfaceTag("stucco");
inline const Box WEST = {-31.6, -19.8, -36.5, 3}, TOWER = {12.4, 31.6, -30.2, -15.2}, EAST = {18.5, 30.4, -15.2, 37.5};
inline const Box HALL = {-9.4, 12.4, -29.2, -18.2}, LINK = {-19.8, 12.4, -18.2, -15.2}, LINK_W = {-19.8, -9.4, -37.5, -18.2};
constexpr double FL = 2.95, GF = 3.4, CORNICE = 0.35, EAVE = 0.6, ROOF_PITCH = 0.42;
constexpr double BAY = 3.2, WIN_W = 1.3, WIN_H = 1.6, SILL = 0.8;
constexpr double HALL_H = 4.6, HALL_PIER = 2.4, HALL_ROOF = 3.4, LINK_H = 4.0;

struct Span { double plane, a, c; };
// maison-maroc.ts:23
inline Span span(Face f, const Box& b) {
  return f == Face::mz ? Span{b[2], b[0], b[1]} : f == Face::pz ? Span{b[3], b[0], b[1]} : f == Face::mx ? Span{b[0], b[2], b[3]} : Span{b[1], b[2], b[3]};
}
// maison-maroc.ts:26 a rendered wing
inline void wing(MeshBuilder& out, const Box& b, double g, double levels, const std::vector<Face>& faces) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], top = g + GF + (levels - 1) * FL;
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, top, CREAM, stone);
  batch2_tag::block(out, x0 - 0.05, x1 + 0.05, z0 - 0.05, z1 + 0.05, g - 0.3, g + 0.8, BASE, stone);
  batch2_tag::block(out, x0 - 0.25, x1 + 0.25, z0 - 0.25, z1 + 0.25, top - CORNICE, top, CREAM, stone);
  palaces::hipRoof(out, x0, x1, z0, z1, top, jsMin(x1 - x0, z1 - z0) * ROOF_PITCH, GREEN, EAVE);
  for (Face f : faces) {
    const Span sp = span(f, b);
    const double n = jsMax(1, std::floor((sp.c - sp.a) / BAY));
    for (int s = 0; s < levels; s++) {
      const double y = s == 0 ? g + 1.2 : g + GF + (s - 1) * FL + SILL;
      for (int i = 0; i < n; i++) {
        const double t = sp.a + (sp.c - sp.a) * (i + 0.5) / n;
        rectOn(out, f, sp.plane, t - WIN_W / 2, t + WIN_W / 2, y, y + (s == 0 ? 2.0 : WIN_H), GLASS, 0.05);
      }
    }
  }
}
// maison-maroc.ts:46 the low glazed hall on the boulevard
inline void hall(MeshBuilder& out, double g) {
  const double x0 = HALL[0], x1 = HALL[1], z0 = HALL[2], z1 = HALL[3], y = g + HALL_H;
  batch2_tag::block(out, x0 + 0.4, x1 - 0.4, z0 + 0.4, z1 - 0.4, g - 0.3, y, GLASS);
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, g + 0.7, CREAM, stone);
  batch2_tag::block(out, x0 - 0.2, x1 + 0.2, z0 - 0.2, z1 + 0.2, y - 0.9, y, CREAM, stone);
  for (Face f : {Face::mz, Face::mx, Face::px}) {
    const Span sp = span(f, HALL);
    const double n = jsMax(1, jsRound((sp.c - sp.a) / HALL_PIER));
    for (int i = 0; i <= n; i++) {
      const double t = sp.a + (sp.c - sp.a) * i / n;
      rectOn(out, f, sp.plane, jsMax(sp.a, t - 0.25), jsMin(sp.c, t + 0.25), g + 0.7, y - 0.9, CREAM, 0.25);
      if (i < n) rectOn(out, f, sp.plane, t + 0.4, t + (sp.c - sp.a) / n - 0.4, y - 0.8, y - 0.15, OCHRE, 0.22);
    }
  }
  palaces::hipRoof(out, x0, x1, z0, z1, y, HALL_ROOF, GREEN, 0.9);
}
// maison-maroc.ts:63
inline void flatLink(MeshBuilder& out, const Box& b, double g, const std::vector<Face>& faces) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], y = g + LINK_H;
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, y, CREAM, stone);
  batch2_tag::block(out, x0 + 0.3, x1 - 0.3, z0 + 0.3, z1 - 0.3, y, y + 0.05, FLAT);
  for (Face f : faces) {
    const Span sp = span(f, b);
    for (double t = sp.a + 0.6; t + 1.8 < sp.c; t += 2.6) rectOn(out, f, sp.plane, t, t + 1.8, g + 0.8, y - 0.6, GLASS, 0.05);
  }
}
}  // namespace maroc

// maison-maroc.ts:73
inline void maisonMaroc(MeshBuilder& out, const Fit& fit) {
  using namespace maroc;
  const double g = fit.grade.value_or(0);
  wing(out, TOWER, g, 7, {Face::mz, Face::px, Face::mx, Face::pz});
  wing(out, EAST, g, 5, {Face::px, Face::mx, Face::pz});
  wing(out, WEST, g, 4, {Face::mx, Face::px, Face::mz, Face::pz});
  hall(out, g);
  flatLink(out, LINK, g, {Face::pz});
  flatLink(out, LINK_W, g, {Face::mz, Face::mx});
}

}  // namespace citeu_c_ts

inline void maisonEgypte(MeshBuilder& out, const Fit& fit) { citeu_c_ts::maisonEgypte(out, fit); }
inline void maisonCanada(MeshBuilder& out, const Fit& fit) { citeu_c_ts::maisonCanada(out, fit); }
inline void maisonMaroc(MeshBuilder& out, const Fit& fit) { citeu_c_ts::maisonMaroc(out, fit); }

}  // namespace geo
