// landmarks/paris/museums/bourse-commerce.ts — the Bourse de Commerce (drum, zinc roof ring, iron dome, portico, Medicis column).
// Line-by-line; `// bourse-commerce.ts:N`.
#pragma once
#include "paris_palaces_common.hpp"
#include "gothic.hpp"

namespace geo {
namespace bourse_ts {
using namespace palaces;
using namespace gothic;

constexpr double HX = 35;     // bourse-commerce.ts:30
constexpr double HZ = 35;
constexpr double R = 33.2;
constexpr double EAVES = 17.6;
constexpr double FLAT = 0;    // :35

inline const Pal p = palette("#dcd2bd");   // :42
inline const Rgb METAL = hex("#6f8782");
inline const Rgb IRON = hex("#4d605d");
inline const Rgb PANE_A = hex("#3b4c4d");
inline const Rgb PANE_B = hex("#4a5d5c");
inline const Rgb ZINC = hex("#7c8a8b");
inline const double METAL_TAG = surfaceTag("metal");

// :57 The drum: 40 flat facets, two to a bay; a window in one, a pilaster on the join; everything but the portico's bays.
inline void drum(MeshBuilder& out) {
  const int n = 40;
  auto at = [&](int i, double r) -> P2 {
    const double a = (((double)i + 0.5) / n) * M_PI * 2 + M_PI;
    return {jsSin(a) * r, jsCos(a) * r};
  };
  prism(out, 0, 0, -1.5, 0.9, R + 0.45, n, shade(p.stone, 0.88), FLAT, R + 0.45, false);
  prism(out, 0, 0, 0.9, 1.25, R + 0.45, n, shade(p.stone, 0.96), FLAT, R + 0.05, false);
  const P2 centre{0, 0};
  for (int i = 0; i < n; i++) {
    const EdgeFrame fr = edgeFrame(out, at(i, R), at(i + 1, R), centre);
    rect(fr, 0, fr.L, 0.9, EAVES, 0, p.stone);
    const double am = std::fmod(std::fabs((((double)((i + 1) % n)) / n) * 360 - 0) + 360, 360.0);
    // the bays behind the portico, either side of -z, have only its wing to show
    const bool hidden = am < 25 || am > 335;
    if (i % 2 == 0) {
      if (hidden) continue;
      Tracery t; t.stone = p.trim; t.glass = p.glass; t.head = Head::round; t.lights = 2; t.far = true; t.transoms = 2;
      traceryWindow(fr, fr.L / 2, 2.1, 3.3, 9.4, t);
      // a small square window over it, in its frame, under the entablature
      rect(fr, fr.L / 2 - 1.15, fr.L / 2 + 1.15, 12.6, 14.9, 0.05, p.trim);
      rect(fr, fr.L / 2 - 0.9, fr.L / 2 + 0.9, 12.85, 14.65, 0.08, p.glass);
      boxOn(fr, fr.L / 2 - 1.5, fr.L / 2 + 1.5, 11.75, 12.05, 0, 0.25, p.trim);
    } else {
      pilaster(fr, 0, 1.2, 15.6, 1.1, 0.42, p.stone);
      pilaster(fr, fr.L, 1.2, 15.6, 1.1, 0.42, p.stone);
    }
  }
  // the entablature, the cornice, the attic
  prism(out, 0, 0, 15.6, 16.35, R + 0.42, n, p.trim, FLAT, R + 0.42, false);
  prism(out, 0, 0, 16.35, 16.8, R + 0.42, n, shade(p.trim, 1.04), FLAT, R + 0.95, false);
  prism(out, 0, 0, 16.8, EAVES, R + 0.1, n, p.stone, FLAT, R + 0.1, false);
}

// :99 The zinc roof: up from the attic to a ring ridge, down inside to the dome's foot; lucarnes round its outer slope.
inline void roofRing(MeshBuilder& out) {
  const int n = 40;
  prism(out, 0, 0, EAVES, 19.4, R + 0.1, n, ZINC, METAL_TAG, 26.8, false);
  prism(out, 0, 0, 19.4, 18.1, 26.8, n, shade(ZINC, 0.82), METAL_TAG, 20.4, false);
  const int k = 20;
  for (int i = 0; i < k; i++) {
    const double a = (((double)i + 1) / k) * M_PI * 2 + M_PI;
    const double r = 30.6;
    const double cx = jsSin(a) * r;
    const double cz = jsCos(a) * r;
    const double tx = jsCos(a);
    const double tz = -jsSin(a);
    if (std::fabs(jsSin(a)) < 0.2 && jsCos(a) < 0) continue;
    const EdgeFrame fr = edgeFrame(out, {cx - tx * 0.85, cz - tz * 0.85}, {cx + tx * 0.85, cz + tz * 0.85}, {0, 0});
    boxOn(fr, 0, 1.7, 18, 19.5, -1.1, 0, p.trim);
    Tracery t; t.stone = p.trim; t.glass = p.glass; t.head = Head::round; t.lights = 1; t.far = true;
    traceryWindow(fr, 0.85, 18.15, 1.1, 1.15, t);
  }
}

// :120 The dome, on OSM's rings: the solid metal to r 15.7 at 28.4 m, glass from there, the crown. Iron ribs and rings of iron.
inline void domeOver(MeshBuilder& out) {
  const int sides = 32;
  struct Ring_ { double y, r; Rgb c; };
  const std::vector<Ring_> prof = {
    {18, 20.4, METAL}, {21.2, 19.5, shade(METAL, 0.96)}, {24.2, 18.1, METAL}, {26.6, 16.8, shade(METAL, 0.96)}, {28.4, 15.7, IRON},
    {29, 15.1, PANE_A}, {31, 12.5, PANE_B}, {32.6, 9.6, PANE_A}, {33.7, 6.8, IRON}, {35.2, 4.6, PANE_B}, {36.3, 0.4, IRON},
  };
  for (size_t i = 0; i + 1 < prof.size(); i++) {
    const double y0 = prof[i].y, r0 = prof[i].r;
    const Rgb& c = prof[i].c;
    const double y1 = prof[i + 1].y, r1 = prof[i + 1].r;
    // (`c === METAL`: identity with the first colour object; only the rows built from METAL itself)
    const bool isMetal = i == 0 || i == 2;
    prism(out, 0, 0, y0, y1, r0, sides, c, isMetal ? METAL_TAG : FLAT, r1, i == prof.size() - 2);
  }
  const int ribs = 16;
  for (int m = 0; m < ribs; m++) {
    const double a = ((double)m / ribs) * M_PI * 2;
    const double sa = jsSin(a);
    const double ca = jsCos(a);
    for (size_t i = 0; i + 1 < prof.size() - 1; i++) {
      const double y0 = prof[i].y, r0 = prof[i].r;
      const double y1 = prof[i + 1].y, r1 = prof[i + 1].r;
      const double w = 0.2;
      auto up = [&](double r, double y, double s) -> V3 { return {sa * (r + 0.08) + ca * w * s, y, ca * (r + 0.08) - sa * w * s}; };
      out.quad({{up(r0, y0, -1), up(r0, y0, 1), up(r1, y1, 1), up(r1, y1, -1)}}, {sa, 0.5, ca}, UVQ, IRON, FLAT);
    }
  }
}

// :153 The portico on the Rue de Viarmes and the wing behind it.
inline void portico(MeshBuilder& out) {
  const double m = -0.35;
  // the wing back to the drum, under its own gable
  block(out, -6.4, 5.6, -33.5, -19.5, -1, 17.4, p.stone);
  block(out, -6.7, 5.9, -33.7, -19.5, 16.7, 17.5, p.trim);
  roof(out, -6.7, 5.9, -33.7, -19.5, 17.5, 3, 6.3, 0.01, ZINC);
  // the plinth under the columns, and the steps up to it
  block(out, -7.1, 6.4, -35.8, -33.4, -1, 1.5, shade(p.stone, 0.9));
  for (int i = 0; i < 4; i++) block(out, -6.8 + i * 0.1, 6.1 - i * 0.1, -35.8 - (4 - i) * 0.34, -35.8, -1, (i + 1) * 0.36, shade(p.stone, 0.86));
  // the doors, and the windows behind the columns
  archOn(out, Face::mz, -33.5, m, 1.5, 3.8, 9.5, p.dark);
  rectOn(out, Face::mz, -33.5, m - 2.4, m + 2.4, 11.6, 11.9, p.trim, 0.1);
  archOn(out, Face::mz, -33.5, m, 12.2, 3, 3.8, p.glass);
  for (double x : {-6.1, -4.5, 3.9, 5.4}) classicalColumn(out, x, -34.6, 1.5, 17.3, 0.62, p.stone, [] { ColumnOpts o; o.order = ColumnOrder::corinthian; o.tier = ColumnTier::mid; o.heading = M_PI; return o; }());
  // the entablature, and the pediment on it
  block(out, -7.2, 6.5, -35.9, -33.3, 17.3, 18.4, p.trim);
  block(out, -7.5, 6.8, -36.1, -33.3, 18.4, 18.8, shade(p.trim, 1.03));
  pedimentOn(out, Face::mz, -33.3, -7.5, 6.8, 18.8, 2.8, 2.8, p.trim);
}

// :180 The Medicis Column: its pedestal and the fountain against it, the fluted shaft, its capital, and the iron cage on the platform at the head.
inline void medicisColumn(MeshBuilder& out, double x, double z) {
  const Rgb stone = shade(p.stone, 0.96);
  const double H = 31;
  block(out, x - 2.7, x + 2.7, z - 2.7, z + 2.7, -1, 2.4, shade(stone, 0.9));
  block(out, x - 2.9, x + 2.9, z - 2.9, z + 2.9, 2.4, 2.8, stone);
  { ColumnOpts o; o.order = ColumnOrder::doric; o.tier = ColumnTier::near; o.flutes = true; classicalColumn(out, x, z, 2.8, H - 4, 1.5, stone, o); }
  // the platform at the head, and the cage: six uprights, a ring and a ball
  const double y = H - 4;
  block(out, x - 2, x + 2, z - 2, z + 2, y, y + 0.35, p.trim);
  const Rgb iron = hex("#2d3331");
  const double r = 1.45;
  const double top = y + 3.4;
  auto ring = [&](double a, double rr, double yy) -> V3 { return {x + jsSin(a) * rr, yy, z + jsCos(a) * rr}; };
  for (int i = 0; i < 6; i++) {
    const double a = ((double)i / 6) * M_PI * 2;
    const double b = (((double)i + 1) / 6) * M_PI * 2;
    strut(out, ring(a, r, y + 0.35), ring(a, r * 0.72, top), 0.09, 0.09, iron, FLAT, false);
    strut(out, ring(a, r * 0.86, y + 1.9), ring(b, r * 0.86, y + 1.9), 0.07, 0.07, iron, FLAT, false);
    strut(out, ring(a, r * 0.72, top), ring(b, r * 0.72, top), 0.07, 0.07, iron, FLAT, false);
    strut(out, ring(a, r * 0.72, top), {x, top + 0.7, z}, 0.07, 0.07, iron, FLAT, false);
  }
  box(out, x, top + 0.8, z, 0.14, 0.14, 0.14, iron, FLAT);
}

// :50
inline void draw(MeshBuilder& out) {
  drum(out);
  roofRing(out);
  domeOver(out);
  portico(out);
  medicisColumn(out, 25.25, 22.55);
}

}  // namespace bourse_ts

// bourse-commerce.ts:44
inline void bourseCommerce(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, bourse_ts::HX, bourse_ts::HZ, [](MeshBuilder& q) { bourse_ts::draw(q); });
}

}  // namespace geo
