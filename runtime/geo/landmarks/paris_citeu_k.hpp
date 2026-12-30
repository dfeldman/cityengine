// landmarks/paris/citeu/maison-liban.ts. `// file.ts:N` tags. batch2_tag::block() is batch2_tag::block. Names live in geo::citeu_k_ts.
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
namespace citeu_k_ts {

using palaces::rectOn;
using Box = std::array<double, 4>;

namespace liban {
// maison-liban.ts:17-39
inline const Rgb STONE = hex("#d9d0bc"), RENDER = hex("#e6e3da"), WIN = hex("#3e4852"), GLASS = hex("#4a5860");
inline const Rgb CONC = hex("#b9b5ab"), ROOF = hex("#8c8a84"), FRAME = hex("#9da0a0"), LETTER = hex("#3d5a9a");
inline const Rgb VENT = hex("#7c7a72");
inline const std::array<Rgb, 4> PANELS = {hex("#c43a32"), hex("#2f4f9a"), hex("#e3c43a"), hex("#2f7a6a")};
constexpr double GF = 3.3, FLOOR = 2.85, UPPER = 6;
constexpr double TOP = GF + UPPER * FLOOR;
constexpr double PARAPET = 0.5;
inline const Box EAST = {18.8, 29.0, -26.4, 25.1};
inline const Box WEST = {-16.0, -5.6, -2.3, 24.7};
constexpr double COLW = 2.7;
inline const Box LINK = {-5.6, 18.8, -9.2, -0.6};
constexpr double LINK_H = 4.2;
inline const Box STUB = {1.9, 6.6, -16.1, -9.2};
inline const Box PORCH = {14.0, 18.8, -16.1, -9.2};
inline const Box CANOPY = {10.6, 20.4, -19.5, -9.2};
constexpr double CANOPY_Y = 3.9;
inline const Box HALL = {-29.0, -5.6, -14.4, -2.3};
constexpr double HALL_H = 6.8;

// maison-liban.ts:39 a long white side: punched windows on a module, a dark glazed ground floor
inline void longFace(MeshBuilder& out, Face f, double plane, double z0, double z1, double g) {
  const double n = std::max(1.0, jsRound((z1 - z0) / COLW)), step = (z1 - z0) / n;
  for (int k = 0; k < (int)n; k++) {
    const double m = z0 + (k + 0.5) * step;
    for (int j = 0; j < (int)UPPER; j++) {
      const double y = g + GF + j * FLOOR;
      rectOn(out, f, plane, m - 0.55, m + 0.55, y + 0.9, y + 2.3, WIN, 0.05);
    }
  }
  rectOn(out, f, plane, z0 + 0.3, z1 - 0.3, g + 0.2, g + GF - 0.3, GLASS, 0.04);
}

// maison-liban.ts:52 a stone end: horizontal window strips off to one side, a column of small vents beside them
inline void stoneEnd(MeshBuilder& out, Face f, double plane, double x0, double x1, double g) {
  rectOn(out, f, plane, x0, x1, g + GF * 0.3, g + TOP, STONE, 0.07);
  const double wa = x0 + (x1 - x0) * 0.55, wb = x1 - 0.8;
  for (int j = 0; j < (int)UPPER; j++) {
    const double y = g + GF + j * FLOOR;
    rectOn(out, f, plane, wa, wb, y + 1.2, y + 1.95, WIN, 0.1);
    for (int v = 0; v < 3; v++) rectOn(out, f, plane, wa + 0.4 + v * 0.9, wa + 0.65 + v * 0.9, y + 0.35 + (v % 2) * 0.3, y + 0.6 + (v % 2) * 0.3, VENT, 0.1);
  }
}

// maison-liban.ts:62
inline void slab(MeshBuilder& out, const Box& b, double g) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, g + TOP, RENDER);
  batch2_tag::block(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, z1 + 0.1, g + TOP, g + TOP + PARAPET, RENDER);
  batch2_tag::block(out, x0 + 0.3, x1 - 0.3, z0 + 0.3, z1 - 0.3, g + TOP + PARAPET, g + TOP + PARAPET + 0.05, ROOF);
  longFace(out, Face::mx, x0, z0, z1, g);
  longFace(out, Face::px, x1, z0, z1, g);
  stoneEnd(out, Face::mz, z0, x0, x1, g);
  stoneEnd(out, Face::pz, z1, x0, x1, g);
}
}  // namespace liban

// maison-liban.ts:73
inline void maisonLiban(MeshBuilder& out, const Fit& fit) {
  using namespace liban;
  const double g = fit.grade.value_or(0);
  slab(out, EAST, g);
  slab(out, WEST, g);
  // name in blue letters low on the east slab's front end
  for (double x = EAST[0] + 1.6; x < EAST[0] + 6.6; x += 0.5) rectOn(out, Face::mz, EAST[2], x, x + 0.32, g + 1.9, g + 2.25, LETTER, 0.12);
  // the low link, glazed front, concrete fascia
  for (const Box* bp : {&LINK, &STUB, &PORCH}) {
    const double x0 = (*bp)[0], x1 = (*bp)[1], z0 = (*bp)[2], z1 = (*bp)[3];
    batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, g + LINK_H - 0.9, GLASS);
    batch2_tag::block(out, x0 - 0.15, x1 + 0.15, z0 - 0.15, z1 + 0.15, g + LINK_H - 0.9, g + LINK_H, CONC);
    for (double x = x0 + 1.5; x < x1 - 0.5; x += 2.2) rectOn(out, Face::mz, z0, x - 0.05, x + 0.05, g, g + LINK_H - 0.9, FRAME, 0.03);
  }
  // the cantilevered canopy and its splayed V legs
  const double cx0 = CANOPY[0], cx1 = CANOPY[1], cz0 = CANOPY[2], cz1 = CANOPY[3];
  batch2_tag::block(out, cx0, cx1, cz0, cz1, g + CANOPY_Y, g + CANOPY_Y + 0.45, CONC);
  const double lz = cz0 + 2.2;
  for (double x : {cx0 + 2.2, cx1 - 2.2}) {
    batch2_tag::block(out, x - 0.2, x + 0.2, lz - 0.2, lz + 0.2, g, g + 0.6, CONC);
    for (double s : {-1.0, 1.0}) {
      for (int k = 0; k < 3; k++) {
        const double t = x + s * (0.35 + k * 0.45), y = g + 0.6 + k * 1.1;
        batch2_tag::block(out, t - 0.2, t + 0.2, lz - 0.2, lz + 0.2, y, y + 1.15, CONC);
      }
    }
  }
  batch2_tag::block(out, cx0 + 2, cx1 - 2, cz0 + 2.5, cz1, g - 0.3, g + 0.45, CONC);
  // the Mondrian hall: rendered box, its long front glazed in a coloured grid
  const double hx0 = HALL[0], hx1 = HALL[1], hz0 = HALL[2], hz1 = HALL[3];
  batch2_tag::block(out, hx0, hx1, hz0, hz1, g - 0.3, g + HALL_H, RENDER);
  batch2_tag::block(out, hx0 - 0.1, hx1 + 0.1, hz0 - 0.1, hz1 + 0.1, g + HALL_H, g + HALL_H + 0.3, CONC);
  struct FZ { Face f; double z; };
  for (const FZ& fz : {FZ{Face::mz, hz0}, FZ{Face::pz, hz1}}) {
    const Face f = fz.f; const double z = fz.z;
    rectOn(out, f, z, hx0 + 0.6, hx1 - 0.6, g + 0.3, g + HALL_H - 1.4, GLASS, 0.04);
    const int n = 9;
    const double step = (hx1 - hx0 - 1.2) / n;
    for (int k = 0; k < n; k++) {
      const double a = hx0 + 0.6 + k * step;
      rectOn(out, f, z, a - 0.07, a + 0.07, g + 0.3, g + HALL_H - 1.4, FRAME, 0.06);
      const Rgb c = PANELS[(k * 3) % PANELS.size()];
      const double lo = g + 2.0 + (k % 3) * 0.7;
      if (k % 2 == 0 || k == 5) rectOn(out, f, z, a + 0.15, a + step - 0.15, lo, lo + 1.5, c, 0.07);
    }
    rectOn(out, f, z, hx0 + 0.6, hx1 - 0.6, g + 2.0, g + 2.12, FRAME, 0.06);
  }
}

}  // namespace citeu_k_ts
}  // namespace geo
