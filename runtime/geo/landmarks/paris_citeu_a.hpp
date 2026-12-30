// landmarks/paris/citeu/college-espagne.ts and fondation-argentine.ts. `// file.ts:N` tags. block() is batch2_tag::block, qualified at every call.
// Names live in geo::citeu_a_ts.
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
namespace citeu_a_ts {

using Box = std::array<double, 4>;  // x0, x1, z0, z1
using palaces::rectOn;

namespace espagne {
// college-espagne.ts:11-30
inline const Rgb STONE = hex("#ddd3bd"), TRIM = hex("#eae3d2"), SLATE = hex("#59606a");
inline const Rgb GLASS = hex("#2e343a"), FRAME = hex("#efece4");
inline const double ashlar = surfaceTag("ashlar");
constexpr double PLINTH = 0.8, GROUND = 4.6, FL = 3.0, UPPER = 5, EAVES = GROUND + UPPER * FL, TOWER_EXTRA = 3.4;
constexpr double BAY = 3.0, WIN_W = 1.1, WIN_H = 1.65, ARCH_W = 1.8, ARCH_H = 3.0, CORNICE = 0.45;
constexpr double ROOF_H = 3.6, TOWER_ROOF_H = 2.2, BALUS_H = 1.0;
constexpr double SPIRE_H = 3.6, SPIRE_W = 0.7, BALL_R = 0.35;
inline const Box WEST = {7.7, 15.9, -19.4, 18.8};
inline const Box EAST = {-15.9, -7.7, -19.3, 18.9};
inline const Box SPINE = {-7.7, 7.7, -3.6, 5.4};
constexpr double TOWER_D = 9.7;
inline const std::array<Box, 4> TOWERS = {{{WEST[0], WEST[1], WEST[2], WEST[2] + TOWER_D}, {WEST[0], WEST[1], WEST[3] - TOWER_D, WEST[3]},
                                             {EAST[0], EAST[1], EAST[2], EAST[2] + TOWER_D}, {EAST[0], EAST[1], EAST[3] - TOWER_D, EAST[3]}}};
constexpr double DOOR_W = 2.6, DOOR_H = 4.0, LETTER_W = 7, LETTER_H = 0.5;

using Open = std::array<bool, 4>;  // indexed by Face (mz, pz, mx, px)
// college-espagne.ts:41 a range or tower body
inline void body(MeshBuilder& out, const Box& b, double g, double top, const Open& open) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], c = 0.12;
  batch2_tag::block(out, x0 - c, x1 + c, z0 - c, z1 + c, g, g + PLINTH, STONE, ashlar);
  batch2_tag::block(out, x0, x1, z0, z1, g + PLINTH, g + top, STONE, ashlar);
  batch2_tag::block(out, x0 - c, x1 + c, z0 - c, z1 + c, g + GROUND - 0.3, g + GROUND, TRIM, ashlar);
  batch2_tag::block(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, g + top - CORNICE, g + top, TRIM, ashlar);
  const double rows = jsRound((top - GROUND) / FL);
  struct FR { Face f; double plane, t0, t1; };
  const FR faces[4] = {{Face::mz, z0, x0, x1}, {Face::pz, z1, x0, x1}, {Face::mx, x0, z0, z1}, {Face::px, x1, z0, z1}};
  for (const FR& fr : faces) {
    if (!open[(int)fr.f]) continue;
    for (int s = 0; s < rows; s++)
      windows(out, fr.f, fr.plane, fr.t0 + 0.6, fr.t1 - 0.6, g + GROUND + s * FL + 0.7, WIN_W, WIN_H, BAY, GLASS, &FRAME);
    // ground storey: tall arched windows
    const double n = jsMax(1, std::floor((fr.t1 - fr.t0 - 1.2) / (BAY * 1.3))), step = (fr.t1 - fr.t0) / n;
    for (int i = 0; i < n; i++) {
      const double t = fr.t0 + step * (i + 0.5);
      if (fr.f == Face::mz) archedPane(out, fr.plane - 0.05, t, g + PLINTH + 0.4, ARCH_W, ARCH_H, GLASS);
      else rectOn(out, fr.f, fr.plane, t - ARCH_W / 2, t + ARCH_W / 2, g + PLINTH + 0.4, g + PLINTH + 0.4 + ARCH_H - 0.4, GLASS, 0.07);
    }
  }
}
// college-espagne.ts:65
inline void tower(MeshBuilder& out, const Box& b, double g, Face abuts) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], top = EAVES + TOWER_EXTRA;
  body(out, b, g, top, {abuts != Face::mz, abuts != Face::pz, true, true});
  // a balustrade on the parapet, a low hipped roof behind it
  const double y = g + top;
  const double bal[4][4] = {{x0, x1, z0, z0 + 0.35}, {x0, x1, z1 - 0.35, z1}, {x0, x0 + 0.35, z0, z1}, {x1 - 0.35, x1, z0, z1}};
  for (const auto& r : bal) batch2_tag::block(out, r[0], r[1], r[2], r[3], y, y + BALUS_H, TRIM, ashlar);
  roof(out, x0 + 0.4, x1 - 0.4, z0 + 0.4, z1 - 0.4, y, TOWER_ROOF_H, (x1 - x0) / 2 - 1, (z1 - z0) / 2 - 1, SLATE);
  const double spires[8][2] = {{x0, z0}, {x1, z0}, {x0, z1}, {x1, z1}, {(x0 + x1) / 2, z0}, {(x0 + x1) / 2, z1}, {x0, (z0 + z1) / 2}, {x1, (z0 + z1) / 2}};
  for (const auto& sp : spires) {
    const double sx = sp[0], sz = sp[1];
    const double ix = sx + jsSign((x0 + x1) / 2 - sx) * 0.3, iz = sz + jsSign((z0 + z1) / 2 - sz) * 0.3;
    pinnacle(out, ix, iz, y + BALUS_H, SPIRE_H, SPIRE_W, TRIM);
    dome(out, ix, iz, y + BALUS_H + SPIRE_H - 0.1, BALL_R, BALL_R * 2, TRIM, 6);
  }
}
}  // namespace espagne

// college-espagne.ts:83
inline void collegeEspagne(MeshBuilder& out, const Fit& fit) {
  using namespace espagne;
  const double g = fit.grade.value_or(0);
  // the two long ranges between their towers, the centre range between them
  for (const Box* rp : {&WEST, &EAST}) {
    const Box& r = *rp;
    const Box mid = {r[0], r[1], r[2] + TOWER_D, r[3] - TOWER_D};
    body(out, mid, g, EAVES, {false, false, true, true});
    roof(out, mid[0] - 0.3, mid[1] + 0.3, mid[2], mid[3], g + EAVES, ROOF_H, (mid[1] - mid[0]) / 2 + 0.3, 0, SLATE);
  }
  body(out, SPINE, g, EAVES, {true, true, false, false});
  roof(out, SPINE[0], SPINE[1], SPINE[2] - 0.3, SPINE[3] + 0.3, g + EAVES, ROOF_H, 0, (SPINE[3] - SPINE[2]) / 2 + 0.3, SLATE);
  for (const Box& t : TOWERS) tower(out, t, g, t[2] < 0 ? Face::pz : Face::mz);
  // the entrance in the court face of the centre range
  const double z = SPINE[2];
  rectOn(out, Face::mz, z, -DOOR_W / 2 - 0.6, DOOR_W / 2 + 0.6, g, g + DOOR_H + 0.9, TRIM, 0.12);
  archedPane(out, z - 0.16, 0, g + 0.3, DOOR_W, DOOR_H, GLASS);
  rectOn(out, Face::mz, z, -LETTER_W / 2, LETTER_W / 2, g + GROUND - 0.9, g + GROUND - 0.9 + LETTER_H, hex("#9c907a"), 0.1);
  batch2_tag::block(out, -DOOR_W, DOOR_W, z - 1.8, z, g, g + 0.3, TRIM, ashlar);
}

namespace argentine {
// fondation-argentine.ts:9-23
inline const Rgb RENDER = hex("#ece4cf"), BAND = hex("#ddd3ba"), WIN = hex("#3a4046"), SHUT = hex("#d8d2c2");
inline const Rgb TILE = hex("#94503a"), COL = hex("#e6dcc4"), DOOR = hex("#4a3426"), CHIM = hex("#ddd2bb");
constexpr double W = 33.6, D = 37.6;
constexpr double GF = 4.2, FLOOR = 3.1, STOREYS = 5;
constexpr double EAVES = GF + (STOREYS - 1) * FLOOR;
constexpr double ROOF_H = 2.6, CENTRE_ROOF = 3.4;
constexpr double BAY = 3.25, WIN_W = 1.3, WIN_H = 1.9;
constexpr double CENTRE = 5.2;
inline const Box FRONT = {-16.8, 16.8, -18.8, -4.9};
inline const Box NECK = {-1.6, 1.6, -5.2, 5.3};
inline const Box BACK = {-12, 11.6, 5, 18.8};

// fondation-argentine.ts:27 upper-floor windows along a face, ground floor arched on the front, plain elsewhere
inline void windows(MeshBuilder& out, Face f, double plane, double t0, double t1, double g, double top, bool arched) {
  const double n = jsMax(1, std::floor((t1 - t0) / BAY)), step = (t1 - t0) / n;
  for (int k = 0; k < n; k++) {
    const double t = t0 + (k + 0.5) * step;
    if (arched) palaces::archOn(out, f, plane, t, g + 0.6, WIN_W + 0.3, 2.9, WIN, 0.05);
    else rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, g + 1.0, g + 1.0 + WIN_H, WIN, 0.05);
    for (double y = g + GF + 0.9; y + WIN_H < top - 0.3; y += FLOOR) {
      rectOn(out, f, plane, t - WIN_W / 2 - 0.12, t + WIN_W / 2 + 0.12, y - 0.15, y + WIN_H + 0.1, SHUT, 0.04);
      rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, y, y + WIN_H, WIN, 0.06);
    }
  }
  rectOn(out, f, plane, t0, t1, g + GF - 0.1, g + GF + 0.25, BAND, 0.12);
  rectOn(out, f, plane, t0, t1, g + EAVES - FLOOR - 0.1, g + EAVES - FLOOR + 0.2, BAND, 0.1);
}
// fondation-argentine.ts:42
inline void wing(MeshBuilder& out, const Box& b, double g, bool archedFront) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, g + EAVES, RENDER);
  windows(out, Face::mz, z0, x0 + 0.4, x1 - 0.4, g, g + EAVES, archedFront);
  windows(out, Face::pz, z1, x0 + 0.4, x1 - 0.4, g, g + EAVES, false);
  windows(out, Face::mx, x0, z0 + 0.4, z1 - 0.4, g, g + EAVES, false);
  windows(out, Face::px, x1, z0 + 0.4, z1 - 0.4, g, g + EAVES, false);
  rectOn(out, Face::mz, z0, x0, x1, g + EAVES - 0.5, g + EAVES, BAND, 0.25);  // cornice
  rectOn(out, Face::pz, z1, x0, x1, g + EAVES - 0.5, g + EAVES, BAND, 0.25);
  palaces::hipRoof(out, x0, x1, z0, z1, g + EAVES, ROOF_H, TILE, 0.7);
}
}  // namespace argentine

// fondation-argentine.ts:53
inline void fondationArgentine(MeshBuilder& out, const Fit& fit) {
  using namespace argentine;
  const double g = fit.grade.value_or(0);
  wing(out, FRONT, g, true);
  wing(out, BACK, g, false);
  batch2_tag::block(out, NECK[0], NECK[1], NECK[2], NECK[3], g - 0.3, g + EAVES, RENDER);
  palaces::hipRoof(out, NECK[0], NECK[1], NECK[2] + 1.5, NECK[3] - 1.5, g + EAVES, 1.5, TILE, 0.4);
  // the raised middle of the front, one storey more, its own hip
  const double z0 = FRONT[2], ct = g + EAVES + FLOOR;
  batch2_tag::block(out, -CENTRE, CENTRE, z0 - 0.2, z0 + 7, g + EAVES - 0.5, ct, RENDER);
  for (double t : {-BAY, 0.0, BAY}) rectOn(out, Face::mz, z0 - 0.2, t - WIN_W / 2, t + WIN_W / 2, g + EAVES + 0.5, g + EAVES + 0.5 + WIN_H, WIN, 0.06);
  rectOn(out, Face::mz, z0 - 0.2, -CENTRE, CENTRE, ct - 0.5, ct, BAND, 0.25);
  palaces::hipRoof(out, -CENTRE, CENTRE, z0 - 0.2, z0 + 7, ct, CENTRE_ROOF, TILE, 0.7);
  // oculi in the end bays, second and third floors
  for (double x : {FRONT[0] + 1.9, FRONT[1] - 1.9}) for (double y : {g + GF + FLOOR + 1.3, g + GF + 2 * FLOOR + 1.3}) palaces::archOn(out, Face::mz, z0, x, y - 0.45, 0.9, 0.9, WIN, 0.08);
  // the columned porch with its tiled lean-to, and the canopies over the arched ground windows
  const double pz = z0 - 2.4;
  for (double x : {-4.4, -1.5, 1.5, 4.4}) batch2_tag::block(out, x - 0.25, x + 0.25, pz, pz + 0.5, g, g + 3.6, COL);
  batch2_tag::block(out, -5.2, 5.2, pz - 0.3, z0, g + 3.6, g + 3.9, TILE);
  palaces::hipRoof(out, -5.2, 5.2, pz - 0.3, z0 - 0.05, g + 3.9, 0.8, TILE, 0.2);
  rectOn(out, Face::mz, z0, -1.1, 1.1, g, g + 3.0, DOOR, 0.08);
  const double can[2][2] = {{-15.6, -6.2}, {6.2, 15.6}};
  for (const auto& c : can) batch2_tag::block(out, c[0], c[1], z0 - 0.9, z0, g + 3.9, g + 4.1, TILE);
  // chimneys
  const double chs[4][2] = {{-9, -12}, {9, -12}, {-2.5, -7}, {6, 12}};
  for (const auto& c : chs) batch2_tag::block(out, c[0] - 0.5, c[0] + 0.5, c[1] - 0.4, c[1] + 0.4, g + EAVES, g + EAVES + ROOF_H + 1.4, CHIM);
}

}  // namespace citeu_a_ts

inline void collegeEspagne(MeshBuilder& out, const Fit& fit) { citeu_a_ts::collegeEspagne(out, fit); }
inline void fondationArgentine(MeshBuilder& out, const Fit& fit) { citeu_a_ts::fondationArgentine(out, fit); }

}  // namespace geo
