// landmarks/paris/palaces/odeon.ts — odeon (the Odéon, Théâtre de l'Europe: a free-standing neoclassical block, Doric portico
// of eight columns two deep, rusticated front, arcades along both flanks, hipped hall roof and stage house). Line-by-line; `// odeon.ts:N`.
#pragma once
#include <array>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace odeon_ts {

// odeon.ts:6-9 — constants (FIXED is the TS `tag` of the block's faces)
constexpr double FIXED = 0;
constexpr double HX = 18.4;
constexpr double HZ = 29.9;

// odeon.ts:32 draw
inline void draw(MeshBuilder& out) {
  // odeon.ts:33
  const palaces::Pal p = palaces::palette("#ddd3bd", "#4d5459");
  // odeon.ts:34
  const double wall = -24.4;
  // odeon.ts:36-39 the block: rusticated to the first floor, two storeys of windows, the cornice at 17 m
  palaces::RangeOpts ro1;
  ro1.eaves = 17;
  ro1.bay = 3.4;
  ro1.win = 1.5;
  ro1.faces = std::vector<palaces::F>{palaces::F::mz, palaces::F::pz};
  ro1.rustic = 0.55;
  ro1.rusticTo = 6.6;
  ro1.courses = false;
  ro1.cornice = 0.7;
  ro1.storeys = {palaces::Storey{6.8, 3.1, false, 0.6}, palaces::Storey{12.0, 2.2, false, 0.5}};
  palaces::range(out, -18, 18, wall, 25.4, p, ro1);
  // odeon.ts:40-41 the upper part of the front, above the portico roof
  palaces::RangeOpts ro2;
  ro2.eaves = 17;
  ro2.bay = 3.4;
  ro2.win = 1.4;
  ro2.faces = std::vector<palaces::F>{palaces::F::pz};
  ro2.courses = false;
  ro2.storeys = {palaces::Storey{0, 3.2}, palaces::Storey{6.8, 3.1, false, 0.6}, palaces::Storey{12.0, 2.2, false, 0.5}};
  palaces::range(out, -17.4, 17.9, 25.4, 29.8, p, ro2);
  // odeon.ts:42 the string courses
  for (const double y : {11.7, 15.7}) block(out, -18.3, 18.3, wall - 0.3, 29.9, y, y + 0.3, p.trim);
  // odeon.ts:43-54 the flanks: the ground-floor arcade the whole length, its arches deep in shadow, windows over it
  for (int side = 0; side < 2; side++) {
    const palaces::F f = side == 0 ? palaces::F::mx : palaces::F::px;
    const double x = side == 0 ? -18.0 : 18.0;
    // odeon.ts:45-51
    for (int k = 0; k < 13; k++) {
      const double z = -21.6 + k * 3.6;
      palaces::archOn(out, f, x, z, 0, 2.6, 5.4, shade(p.dark, 1.6), 0.06);
      palaces::rectOn(out, f, x, z - 0.75, z + 0.75, 7.4, 10.5, p.glass, 0.08);
      palaces::rectOn(out, f, x, z - 0.95, z + 0.95, 7.2, 10.7, p.trim, 0.05);
      palaces::rectOn(out, f, x, z - 0.6, z + 0.6, 12.5, 14.7, p.glass, 0.08);
    }
    // odeon.ts:52 the joints of the rustication
    for (double y = 0.55; y < 6.6; y += 0.55) palaces::rectOn(out, f, x, -23.8, 24.8, y - 0.06, y + 0.06, p.deep, 0.04);
    // odeon.ts:53
    palaces::slabOn(out, f, x, -23.8, 24.8, 6.4, 6.8, 0.25, p.trim);
  }
  // odeon.ts:55-56 the portico: the steps, eight Doric columns two deep on them, the entablature and attic over them
  for (int i = 0; i < 4; i++) block(out, -14.6 + i * 0.25, 14.6 - i * 0.25, -29.8 + i * 0.35, wall, 0, 0.25 * (i + 1), shade(p.stone, 0.92 + (i % 2) * 0.04));
  // odeon.ts:57
  const double y0 = 1.0;
  // odeon.ts:58-60
  const std::array<double, 8> colX = {-12.9, -9.2, -5.5, -1.85, 1.85, 5.5, 9.2, 12.9};
  const std::array<double, 2> colZ = {-27.6, -25.1};
  ColumnOpts co;
  co.order = ColumnOrder::doric;
  co.tier = ColumnTier::near;
  co.tag = FIXED;
  co.trim = p.trim;
  for (const double x : colX) {
    for (const double z : colZ) classicalColumn(out, x, z, y0, 10, 0.62, p.stone, co);
  }
  // odeon.ts:61 the entablature
  block(out, -14.3, 14.3, -28.6, wall, 10, 11.6, p.trim);
  // odeon.ts:62
  block(out, -14.5, 14.5, -28.8, wall, 11.6, 12, shade(p.trim, 1.02));
  // odeon.ts:63 the attic
  block(out, -13.4, 13.4, -28.4, wall, 12, 13, p.stone);
  // odeon.ts:64 its soffit
  block(out, -14.3, 14.3, -28.6, wall, 9.95, 10, shade(p.stone, 0.7));
  // odeon.ts:66 the three tall doorways in the portico's shadow
  for (const double x : {-5.5, 0.0, 5.5}) palaces::archOn(out, palaces::F::mz, wall, x, y0, 2.6, 6.2, shade(p.dark, 1.5), 0.05);
  // odeon.ts:67 the windows in the portico's shadow
  for (const double x : {-11.0, 11.0}) palaces::rectOn(out, palaces::F::mz, wall, x - 0.8, x + 0.8, 3.0, 6.6, p.glass, 0.05);
  // odeon.ts:69 the balustrade behind the front cornice
  palaces::SideOpts so;
  so.sides = std::vector<palaces::F>{palaces::F::mz};
  so.h = 0.9;
  palaces::balustrade(out, -18, 18, wall, -13.8, 17, p, so);
  // odeon.ts:70 the flat leads
  block(out, -17.6, 17.6, wall + 0.6, -13.8, 16.95, 17.05, p.lead);
  // odeon.ts:71 the hall's base
  block(out, -12.4, 12.4, -13.9, 17.7, 17, 20, shade(p.stone, 0.95));
  // odeon.ts:72 the hall's hipped slate roof
  palaces::hipRoof(out, -12.4, 12.4, -13.9, 17.7, 20, 6, p.slate, 0.3);
  // odeon.ts:73-78 the low roofs either side of the hall, lean-to up to it
  for (const double s : {-1.0, 1.0}) {
    const double a = s * 12.4;
    const double b = s * 17.7;
    out.quad(std::array<V3, 4>{V3{b, 17, -13.9}, V3{b, 17, 9}, V3{a, 19, 9}, V3{a, 19, -13.9}}, V3{s * 0.7, 0.7, 0},
             std::array<V2, 4>{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, p.slate, FIXED);
  }
  // odeon.ts:79 the stage house
  block(out, -15.2, 15.2, 9, 26.9, 17, 21, shade(p.stone, 0.95));
  // odeon.ts:80 its hipped roof
  palaces::hipRoof(out, -15.2, 15.2, 9, 26.9, 21, 7, p.slate, 0.25);
}

}  // namespace odeon_ts

// odeon.ts:28 odeon
inline void odeon(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, odeon_ts::HX, odeon_ts::HZ, [](MeshBuilder& q) { odeon_ts::draw(q); });
}

}  // namespace geo
