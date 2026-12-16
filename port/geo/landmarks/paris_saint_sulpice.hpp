// landmarks/paris/monuments/saint-sulpice.ts — Saint-Sulpice. Line-by-line; `// saint-sulpice.ts:N`.
#pragma once
#include "paris_monuments_common.hpp"

namespace geo {
namespace saint_sulpice_ts {
using namespace palaces;
using monuments::colOpts;
using monuments::domeOf;
using monuments::drumArches;
using monuments::quarter;
using monuments::roundBalustrade;

constexpr double HX = 28.9;   // saint-sulpice.ts:9 the design footprint: OSM way 16077204's box turned to the church's axis
constexpr double HZ = 61.2;

// :102 A tower at (cx, cz), half-width `hw`: the square base to the front's balustrade, the square belfry storey, the round stage, the crown.
inline void tower(MeshBuilder& out, double cx, double cz, double hw, const Pal& p, bool north) {
  const Rgb& c = p.stone;
  block(out, cx - hw, cx + hw, cz - hw - 0.5, cz + hw + 0.5, 0, 33.0, c);
  block(out, cx - hw - 0.3, cx + hw + 0.3, cz - hw - 0.8, cz + hw + 0.8, 30.0, 32.0, p.trim);
  for (F f : {Face::mz, Face::mx, Face::px}) {
    const double plane = f == Face::mz ? cz - hw - 0.5 : f == Face::mx ? cx - hw : cx + hw;
    const double t = f == Face::mz ? cx : cz;
    archOn(out, f, plane, t, 3.0, 2.6, 7.0, p.dark);
    archOn(out, f, plane, t, 19.0, 2.4, 7.0, p.glass);
  }
  // the square belfry storey: an arched opening on each face between paired columns
  const double sq = hw - 0.8;
  block(out, cx - sq, cx + sq, cz - sq, cz + sq, 33.0, 49.0, c);
  for (F f : {Face::mz, Face::pz, Face::mx, Face::px}) {
    const double plane = f == Face::mz ? cz - sq : f == Face::pz ? cz + sq : f == Face::mx ? cx - sq : cx + sq;
    const bool zf = f == Face::mz || f == Face::pz;
    const double t = zf ? cx : cz;
    archOn(out, f, plane, t, 35.5, 3.4, 10.0, p.dark, 0.08);
    if (north) {
      for (double d : {-4.1, -3.1, 3.1, 4.1}) {
        const double x = zf ? cx + d : plane + (f == Face::mx ? -0.6 : 0.6);
        const double z = zf ? plane + (f == Face::mz ? -0.6 : 0.6) : cz + d;
        classicalColumn(out, x, z, 33.6, 46.8, 0.38, c, colOpts(ColumnOrder::corinthian, ColumnTier::mid));
      }
    }
  }
  block(out, cx - sq - 0.6, cx + sq + 0.6, cz - sq - 0.6, cz + sq + 0.6, 46.8, 49.0, p.trim);
  { SideOpts so; so.h = 1.0; balustrade(out, cx - sq - 0.4, cx + sq + 0.4, cz - sq - 0.4, cz + sq + 0.4, 49.0, p, so); }
  // the round stage: Chalgrin's ringed with columns and crowned with a balustrade; the south one's plainer and lower
  const double r = 4.6;
  if (north) {
    prism(out, cx, cz, 49.0, 66.5, r, 24, c, FIXED);
    drumArches(out, cx, cz, r, 52.5, 6, 1.8, 7.5, p.dark);
    for (int i = 0; i < 12; i++) {
      const double a = (((double)i + 0.5) / 12) * M_PI * 2;
      classicalColumn(out, cx + jsSin(a) * (r + 0.6), cz + jsCos(a) * (r + 0.6), 50.0, 65.0, 0.36, c, colOpts(ColumnOrder::corinthian, ColumnTier::far));
    }
    prism(out, cx, cz, 65.0, 66.8, r + 1.1, 24, p.trim, FIXED);
    roundBalustrade(out, cx, cz, r + 0.8, 66.8, p.trim, 1.0, 24);
    prism(out, cx, cz, 66.8, 71.6, r - 1.0, 16, c, FIXED);
    prism(out, cx, cz, 71.6, 73.0, r - 0.6, 16, p.trim, FIXED);
  } else {
    prism(out, cx, cz, 49.0, 63.5, r + 0.2, 16, c, FIXED);
    for (int i = 0; i < 8; i++) {
      const double a = ((double)i / 8) * M_PI * 2;
      prism(out, cx + jsSin(a) * (r + 0.35), cz + jsCos(a) * (r + 0.35), 49.0, 63.0, 0.4, 4, shade(c, 0.97), FIXED);
    }
    prism(out, cx, cz, 63.0, 65.0, r + 0.9, 16, p.trim, FIXED);
    roundBalustrade(out, cx, cz, r + 0.6, 65.0, p.trim, 1.0, 20);
    prism(out, cx, cz, 65.0, 68.0, r - 1.2, 12, c, FIXED);
  }
}

// :31
inline void draw(MeshBuilder& out) {
  const Rgb stone = hex("#d9cfbc");
  const Pal p{stone, shade(stone, 1.05), shade(stone, 0.82), {0.2, 0.21, 0.23}, hex("#4d5458"),
              {0.34, 0.37, 0.38}, {0.8, 0.65, 0.3}, {0.15, 0.15, 0.15}, {0.3, 0.33, 0.29}};
  const double zf = -61.2;
  const double zw = -54.6;   // the wall behind the colonnades

  // ---- the body: the chapels and aisles between the buttresses, the nave, the transept, the Lady Chapel
  block(out, -28.9, 28.9, -47.6, 44.0, 0, 19.5, stone);                              // :41
  block(out, -29.2, 29.2, -47.6, 44.0, 18.8, 19.6, p.trim);
  block(out, -8.6, 8.6, -47.6, 36.7, 19.5, 34.0, stone);
  roof(out, -9.0, 9.0, -47.6, 36.7, 34.0, 8.0, 9.0, 4, p.slate);
  block(out, -24.2, 24.2, -6.3, 10.8, 19.5, 34.0, stone);
  roof(out, -24.6, 24.6, -6.5, 11.0, 34.0, 8.0, 4, 8.7, p.slate);
  for (F f : {Face::mx, Face::px}) {                                                 // :47
    const double plane = f == Face::mx ? -8.6 : 8.6;
    for (double z = -42; z < 34; z += 7.2) if (z < -8 || z > 12) archOn(out, f, plane, z, 22.5, 2.6, 8.2, p.glass);
    for (double z = -44; z < 42; z += 7.2) archOn(out, f, f == Face::mx ? -28.9 : 28.9, z, 6.0, 2.4, 9.0, p.glass);
    // the transept's porches: two storeys of columns and a pediment on each end
    const double tp = f == Face::mx ? -28.9 : 28.9;
    const double s = f == Face::mx ? -1 : 1;
    block(out, std::min(s * 24.2, tp), std::max(s * 24.2, tp), -6.3, 10.8, 19.5, 34.0, stone);
    pedimentOn(out, f, tp, -6.3, 10.8, 34.0, 4.5, 0.6, p.trim);
    for (double z : {-3.6, 0.6, 3.6, 7.9}) {
      classicalColumn(out, tp + s * 0.9, z, 0.6, 15.5, 0.6, stone, colOpts(ColumnOrder::doric, ColumnTier::mid));
      classicalColumn(out, tp + s * 0.9, z, 17.0, 31.5, 0.5, stone, colOpts(ColumnOrder::corinthian, ColumnTier::mid));
    }
    archOn(out, f, tp, 2.25, 0, 3.6, 9.0, p.dark);
    archOn(out, f, tp, 2.25, 19.5, 3.0, 9.5, p.glass);
  }
  // the buttresses with their volutes along the nave, carrying the clerestory
  for (double z = -45.5; z < 36; z += 7.2) {                                         // :64
    if (z > -8 && z < 12) continue;
    for (double s : {-1.0, 1.0}) block(out, s > 0 ? 8.6 : -12.4, s > 0 ? 12.4 : -8.6, z - 0.8, z + 0.8, 19.5, 27.0, shade(stone, 0.96));
  }
  // the Lady Chapel at the east end, its dome
  prism(out, 0, 50.5, 0, 22.0, 8.6, 20, stone, FIXED);                               // :69
  prism(out, 0, 50.5, 21.4, 22.4, 9.0, 20, p.trim, FIXED);
  { monuments::DomeOpts d; d.sides = 20; d.steps = 7; d.ribs = 10; domeOf(out, 0, 50.5, 22.4, 8.4, 6.6, p.lead, quarter, d); }
  prism(out, 0, 50.5, 29.0, 31.5, 1.0, 8, p.trim, FIXED);

  // ---- the front between the towers: the two storeys of colonnade, the wall behind, the balustrade
  block(out, -15.5, 14.2, zw, -47.6, 0, 33.0, stone);                                // :75
  for (int k = 0; k < 5; k++) block(out, -15.5, 14.2, zf + k * 0.45, zw, 0, 0.44 * (k + 1), k % 2 ? stone : p.trim);
  std::vector<double> cols;
  for (double d : {-12.0, -7.2, -2.4, 2.4, 7.2, 12.0}) cols.push_back(-0.65 + d);
  for (double z : {-59.8, -57.3}) {                                                  // :78
    for (double x : cols) {
      classicalColumn(out, x, z, 2.2, 15.4, 0.85, stone, colOpts(ColumnOrder::doric, z < -58 ? ColumnTier::near : ColumnTier::mid, M_PI));
      classicalColumn(out, x, z, 18.2, 30.0, 0.7, stone, colOpts(ColumnOrder::ionic, z < -58 ? ColumnTier::near : ColumnTier::mid, M_PI));
    }
  }
  // the Doric entablature with its triglyphs, the gallery's floor, the Ionic entablature, the balustrade
  block(out, -15.5, 14.2, zf, zw, 15.4, 17.0, p.trim);                               // :85
  for (double x = -15; x < 14; x += 1.6) block(out, x - 0.3, x + 0.3, zf - 0.06, zf, 15.6, 16.6, p.deep);
  block(out, -15.5, 14.2, zf, zw, 17.0, 18.2, stone);
  block(out, -15.5, 14.2, zf, zw, 30.0, 32.0, p.trim);
  { SideOpts so; so.sides = std::vector<F>{Face::mz}; so.h = 1.1; balustrade(out, -15.5, 14.2, zf, zw, 32.0, p, so); }
  // the doors and windows deep in the loggias
  for (double x : {-7.4, -0.65, 6.1}) {                                              // :91
    archOn(out, Face::mz, zw, x, 2.2, 3.0, 8.5, p.dark, 0.06);
    archOn(out, Face::mz, zw, x, 19.0, 2.6, 7.5, p.glass, 0.06);
  }

  // ---- the towers: north (-x) Chalgrin's, south (+x) unfinished
  tower(out, -21.8, -54.4, 6.3, p, true);                                            // :97
  tower(out, 21.0, -54.3, 6.8, p, false);
}

}  // namespace saint_sulpice_ts

// saint-sulpice.ts:27
inline void saintSulpice(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, saint_sulpice_ts::HX, saint_sulpice_ts::HZ, [](MeshBuilder& q) { saint_sulpice_ts::draw(q); });
}

}  // namespace geo
