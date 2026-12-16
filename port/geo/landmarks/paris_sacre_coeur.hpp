// paris/monuments/sacre-coeur.ts — sacreCoeurFull (line-by-line). `// sacre-coeur.ts:N` tags on every block.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_monuments_common.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace sacre {  // sacre-coeur.ts module scope
using namespace monuments;  // paris/monuments/common.ts names
using namespace palaces;   // paris/palaces/common.ts names

constexpr double HX = 25.2;  // sacre-coeur.ts:11 the design footprint
constexpr double HZ = 48.1;  // sacre-coeur.ts:12

// sacre-coeur.ts:19 the plan at the ground, OSM way 23762981 in this frame
inline const Ring PLAN = ring({
    -24.7, 19.9, -24.3, 17.3, -21.9, 14.5, -22.3, 8.1, -21.8, 8.0, -21.8, 6.7, -25.1, 6.9, -25.1, -34.0, -21.6, -34.2,
    -21.6, -34.7, -19.9, -35.7, -20.0, -39.5, -10.6, -39.2, -10.5, -44.0, -9.3, -44.0, -9.3, -47.7, -8.3, -47.7, -8.2, -47.2,
    2.8, -47.3, 8.1, -47.4, 8.0, -48.0, 9.2, -48.0, 9.1, -44.0, 10.5, -44.0, 10.4, -39.2, 19.8, -39.3, 19.9, -35.8, 21.0, -35.2,
    21.0, -34.7, 25.0, -34.4, 25.0, 6.7, 21.6, 6.7, 22.1, 8.7, 21.5, 14.6, 22.7, 15.3, 24.1, 20.2, 22.8, 23.0, 20.6, 24.4,
    20.2, 29.3, 18.1, 31.7, 14.6, 32.2, 14.5, 32.9, 13.6, 33.0, 12.8, 35.6, 10.8, 37.5, 6.9, 37.7, 7.1, 48.0, -7.4, 48.0,
    -7.2, 37.3, -8.8, 37.7, -10.9, 37.3, -12.5, 36.2, -14.0, 33.0, -14.9, 32.9, -15.0, 32.2, -17.2, 32.1, -19.2, 31.0,
    -20.7, 28.7, -20.5, 25.4, -21.1, 25.1, -20.7, 24.3, -23.4, 22.8,
});

// sacre-coeur.ts:51-59
constexpr Rgb WHITE{0.83, 0.82, 0.785};
constexpr Rgb DOME{0.85, 0.84, 0.81};
inline const Rgb SHADOW = shade(WHITE, 0.9);  // sacre-coeur.ts:54
constexpr Rgb TRIM{0.87, 0.86, 0.83};
constexpr Rgb DARK{0.2, 0.2, 0.22};
constexpr Rgb GLASS{0.24, 0.26, 0.3};
constexpr Rgb BRONZE{0.32, 0.43, 0.37};
constexpr Rgb GOLD{0.8, 0.66, 0.32};

// sacre-coeur.ts:154-160 (dome option objects, written out per call as in the TS)
inline DomeOpts domeOpts(int sides, int steps, int ribs = 0, const Rgb* rib = nullptr) {
  DomeOpts o;
  o.sides = sides;
  o.steps = steps;
  o.ribs = ribs;
  if (rib) o.rib = *rib;
  return o;
}

}  // namespace sacre

// sacre-coeur.ts:124 A half-circle apse at (cx, cz), opening toward -z
inline void apse(MeshBuilder& out, double cx, double cz, double r, double y0, double eaves, double ridge) {
  using namespace sacre;
  const int n = 10;
  auto P = [&](double i, double rr) -> P2 {
    const double a = -M_PI / 2 + (i / n) * M_PI;
    return P2{cx + jsSin(a) * rr, cz + jsCos(a) * rr};
  };
  for (int i = 0; i < n; i++) {
    const P2 a = P(i, r);
    const P2 b = P(i + 1, r);
    const double mx = (a.x + b.x) / 2 - cx;
    const double mz = (a.z + b.z) / 2 - cz;
    double l = jsHypot({mx, mz});
    if (!l) l = 1;
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, eaves, b.z}, V3{a.x, eaves, a.z}}, V3{mx / l, 0, mz / l}, UVQ, WHITE, FIXED);
    // the roof: a fan up to the ridge's end
    const P2 a2 = P(i, r + 0.4);
    const P2 b2 = P(i + 1, r + 0.4);
    out.quad({V3{a2.x, eaves, a2.z}, V3{b2.x, eaves, b2.z}, V3{cx, ridge, cz}, V3{cx, ridge, cz}}, V3{mx / l, 0.8, mz / l}, UVQ, SHADOW, FIXED);
    // a window in every other bay
    if (i % 2 == 1 && eaves - y0 > 5) {
      const P2 m = P(i + 0.5, r + 0.06);
      const double ang = -M_PI / 2 + ((i + 0.5) / n) * M_PI;
      const double nx = jsSin(ang);
      const double nz = jsCos(ang);
      box(out, m.x, y0 + (eaves - y0) * 0.5, m.z, std::fabs(nz) * 0.7 + 0.06, (eaves - y0) * 0.28, std::fabs(nx) * 0.7 + 0.06, GLASS, FIXED);
    }
  }
}

// sacre-coeur.ts:153 A roof ridged along x (the transept's)
inline void roofX(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double h) {
  using namespace sacre;
  roof(out, x0, x1, z0, z1, y, h, 0.01, (z1 - z0) / 2, SHADOW);
}

// sacre-coeur.ts:158 The gable wall at the end of the transept: a triangle on the plane x = plane, facing +-x
inline void gableX(MeshBuilder& out, double plane, double z0, double z1, double y, double h, double s) {
  using namespace sacre;
  const double zm = (z0 + z1) / 2;
  const double x = plane + s * 0.02;
  out.quad({V3{x, y, z0}, V3{x, y, z1}, V3{x, y + h, zm}, V3{x, y + h, zm}}, V3{s, 0, 0}, UVQ, WHITE, FIXED);
  // the coping along its two rakes
  for (double za : {z0, z1}) beam(out, V3{plane + s * 0.15, y + 0.2, za}, V3{plane + s * 0.15, y + h + 0.2, zm}, 0.35, TRIM);
}

// sacre-coeur.ts:167 A small dome at (x, z)
inline void smallDome(MeshBuilder& out, double x, double z) {
  using namespace sacre;
  prism(out, x, z, 16, 24, 5.9, 8, WHITE, FIXED);
  prism(out, x, z, 23.6, 24.4, 6.2, 8, TRIM, FIXED);
  prism(out, x, z, 24.4, 33, 5.4, 16, WHITE, FIXED);
  drumArches(out, x, z, 5.4, 25.6, 8, 1.3, 5.2, GLASS, &TRIM);
  prism(out, x, z, 32.4, 33.2, 5.75, 16, TRIM, FIXED);
  domeOf(out, x, z, 33.2, 5.5, 12.8, DOME, egg, [] { DomeOpts o = domeOpts(20, 10, 8, &TRIM); return o; }());
  // the lantern: colonnettes round a core, a cap, a finial
  prism(out, x, z, 45.6, 49.6, 0.55, 8, SHADOW, FIXED);
  for (int i = 0; i < 6; i++) {
    const double a = ((double)i / 6) * M_PI * 2;
    prism(out, x + jsSin(a) * 0.95, z + jsCos(a) * 0.95, 45.6, 49.4, 0.11, 5, WHITE, FIXED);
  }
  prism(out, x, z, 49.4, 49.9, 1.15, 8, TRIM, FIXED);
  domeOf(out, x, z, 49.9, 1.05, 2.4, WHITE, egg, domeOpts(10, 5));
  prism(out, x, z, 52.2, 53.2, 0.07, 4, GOLD, FIXED);
}

// sacre-coeur.ts:189 The great dome at (cx, cz)
inline void greatDome(MeshBuilder& out, double cx, double cz) {
  using namespace sacre;
  const double r = 10.4;
  // the crossing's square, with a small gable on each face, from the roofs to the drum
  block(out, cx - 11.3, cx + 11.3, cz - 11.3, cz + 11.3, 24, 34.5, WHITE);
  block(out, cx - 11.6, cx + 11.6, cz - 11.6, cz + 11.6, 34.0, 34.8, TRIM);
  for (Face f : {Face::mz, Face::pz, Face::mx, Face::px}) {
    const double plane = f == Face::mz ? cz - 11.3 : f == Face::pz ? cz + 11.3 : f == Face::mx ? cx - 11.3 : cx + 11.3;
    const double t = f == Face::mz || f == Face::pz ? cx : cz;
    for (double d : {-6.0, 0.0, 6.0}) archOn(out, f, plane, t + d, 27.5, 1.6, 4.8, GLASS);
  }
  // the drum: a plinth, the arcade of windows and colonnettes, the gallery and cornice
  prism(out, cx, cz, 34.8, 37.2, r + 0.5, 32, WHITE, FIXED);
  prism(out, cx, cz, 37.2, 49.0, r, 32, WHITE, FIXED);
  drumArches(out, cx, cz, r, 38.6, 16, 1.6, 7.0, GLASS, &TRIM);
  prism(out, cx, cz, 46.6, 47.3, r + 0.35, 32, TRIM, FIXED);
  roundBalustrade(out, cx, cz, r + 0.25, 47.3, TRIM, 1.0, 24);
  prism(out, cx, cz, 48.3, 49.0, r + 0.15, 32, WHITE, FIXED);
  prism(out, cx, cz, 49.0, 50.0, r + 0.55, 32, TRIM, FIXED);
  // the dome, with sixteen ribs
  domeOf(out, cx, cz, 50.0, r, 20.5, DOME, egg, domeOpts(28, 12, 16, &TRIM));
  // the lantern: a little round temple of eight colonnettes on a ring, its own egg cap, the cross
  prism(out, cx, cz, 69.6, 70.6, 2.7, 16, TRIM, FIXED);
  prism(out, cx, cz, 70.6, 76.0, 1.55, 12, SHADOW, FIXED);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2;
    prism(out, cx + jsSin(a) * 2.25, cz + jsCos(a) * 2.25, 70.6, 75.8, 0.2, 6, WHITE, FIXED);
  }
  prism(out, cx, cz, 75.8, 76.6, 2.6, 16, TRIM, FIXED);
  domeOf(out, cx, cz, 76.6, 2.35, 4.3, WHITE, egg, domeOpts(16, 7, 8, &TRIM));
  prism(out, cx, cz, 80.7, 81.4, 0.35, 8, WHITE, FIXED);
  box(out, cx, 82.2, cz, 0.09, 0.85, 0.09, GOLD, FIXED);
  box(out, cx, 82.5, cz, 0.45, 0.08, 0.09, GOLD, FIXED);
}

// sacre-coeur.ts:228 The front: the porch of three arches, the horsemen, the gable, the great window, the turrets
inline void front(MeshBuilder& out) {
  using namespace sacre;
  const double zf = -47.4;
  const double zb = -41.7;
  // the porch: three arches on four piers, a frieze, a balustrade along its top
  block(out, -8.2, 8.2, zf, zb, 0, 9.2, WHITE);
  block(out, -8.5, 8.5, zf - 0.3, zb, 9.2, 12.0, WHITE);
  block(out, -8.7, 8.7, zf - 0.45, zb, 11.6, 12.1, TRIM);
  for (double x : {-5.4, 0.0, 5.4}) {
    archOn(out, Face::mz, zf, x, 0, 4.2, 8.4, DARK, 0.08);
    archOn(out, Face::mz, zf, x, 0, 4.9, 8.9, TRIM, 0.05);
    // the doors deep under the arches, in bronze
    rectOn(out, Face::mz, zf, x - 1.3, x + 1.3, 0, 4.8, Rgb{0.17, 0.2, 0.18}, 0.1);
  }
  for (double x : {-8.2, -2.6, 2.6, 8.2}) {
    // the piers, each with a colonnette on its face
    prism(out, x, zf - 0.35, 0, 7.4, 0.28, 8, TRIM, FIXED);
  }
  rectOn(out, Face::mz, zf - 0.3, -8.4, 8.4, 9.9, 10.9, shade(WHITE, 0.94), 0.05);  // the inscription band
  balustrade(out, -8.5, 8.5, zf - 0.3, zb, 12.1, Pal{WHITE, TRIM, SHADOW, GLASS, SHADOW, SHADOW, GOLD, DARK, BRONZE}, [] {
    SideOpts so;
    so.sides = std::vector<Face>{Face::mz};
    so.h = 0.9;
    return so;
  }());
  // the statue piers at the porch's ends, and the two horsemen on them looking out over Paris
  for (double s : {-1.0, 1.0}) {
    block(out, s * 8.6 - 0.75, s * 8.6 + 0.75, -48.0, -44.0, 0, 13.0, WHITE);
    block(out, s * 8.6 - 0.95, s * 8.6 + 0.95, -48.2, -43.8, 12.6, 13.2, TRIM);
    block(out, s * 8.6 - 0.6, s * 8.6 + 0.6, -47.4, -44.6, 13.2, 13.9, SHADOW);
    horseman(out, s * 8.6, 13.9, -46.0, M_PI, BRONZE, 1.45);
  }

  // the front wall over the porch, up to the eaves and its gable
  block(out, -10.5, 10.5, zb - 0.6, zb + 1.2, 0, 24.5, WHITE);
  pedimentOn(out, Face::mz, zb - 0.6, -10.5, 10.5, 24.5, 9.0, 0.4, WHITE);
  block(out, -10.9, 10.9, zb - 1.0, zb + 0.6, 23.9, 24.6, TRIM);
  // the great arched window over the porch, two lesser ones beside it, an arcade of small arches under the gable
  archOn(out, Face::mz, zb - 0.6, 0, 13.4, 5.6, 8.6, GLASS, 0.1);
  archOn(out, Face::mz, zb - 0.6, 0, 12.9, 6.8, 9.6, TRIM, 0.06);
  for (double x : {-6.6, 6.6}) archOn(out, Face::mz, zb - 0.6, x, 14.5, 1.8, 6.0, GLASS, 0.1);
  for (int i = -3; i <= 3; i++) archOn(out, Face::mz, zb - 0.6, i * 1.3, 25.4, 0.8, 1.9 - std::fabs((double)i) * 0.2, SHADOW, 0.1);
  // Christ in his niche at the head of the gable
  archOn(out, Face::mz, zb - 0.6, 0, 29.4, 2.2, 4.4, SHADOW, 0.14);
  block(out, -1.6, 1.6, zb - 1.0, zb + 0.4, 33.0, 35.5, WHITE);
  figure(out, 0, 29.6, zb - 1.05, 3.4, TRIM);
  // the two domed turrets either side of the gable
  for (double s : {-1.0, 1.0}) {
    const double x = s * 9.3;
    const double z = -42.9;
    prism(out, x, z, 16, 28.4, 1.15, 12, WHITE, FIXED);
    prism(out, x, z, 28.4, 29.0, 1.35, 12, TRIM, FIXED);
    domeOf(out, x, z, 29.0, 1.2, 4.0, WHITE, egg, domeOpts(12, 6));
  }
}

// sacre-coeur.ts:282 The campanile at (cx, cz), x +-6.6 x z +-6.3
inline void campanile(MeshBuilder& out, double cx, double cz) {
  using namespace sacre;
  const double hx = 6.6;  // sacre-coeur.ts:283
  const double hz = 6.3;  // sacre-coeur.ts:284
  block(out, cx - hx, cx + hx, cz - hz, cz + hz, 0, 57, WHITE);
  // the corner buttresses, standing a little proud of both faces
  for (double sx : {-1.0, 1.0}) {
    for (double sz : {-1.0, 1.0}) {
      const double x = cx + sx * (hx - 0.6);
      const double z = cz + sz * (hz - 0.6);
      block(out, x - 1.0, x + 1.0, z - 1.0, z + 1.0, 0, 55, TRIM);
    }
  }
  for (double y : {24.0, 33.0, 44.5}) block(out, cx - hx - 0.3, cx + hx + 0.3, cz - hz - 0.3, cz + hz + 0.3, y, y + 0.6, TRIM);
  for (Face f : {Face::mz, Face::pz, Face::mx, Face::px}) {
    const double plane = f == Face::mz ? cz - hz : f == Face::pz ? cz + hz : f == Face::mx ? cx - hx : cx + hx;
    const double t = f == Face::mz || f == Face::pz ? cx : cz;
    archOn(out, f, plane, t, 26, 1.4, 5.0, GLASS);
    archOn(out, f, plane, t, 35.5, 1.6, 6.0, GLASS);
    // the belfry: three tall open arches
    for (double d : {-3.4, 0.0, 3.4}) archOn(out, f, plane, t + d, 46.0, 2.3, 9.0, DARK, 0.1);
  }
  block(out, cx - hx - 0.6, cx + hx + 0.6, cz - hz - 0.6, cz + hz + 0.6, 56.3, 57.3, TRIM);
  // the parapet round the belfry's head, and its corner posts
  const std::array<std::array<double, 4>, 4> parapet = {{{-hx, hx, -hz, -hz + 0.4}, {-hx, hx, hz - 0.4, hz}, {-hx, -hx + 0.4, -hz, hz}, {hx - 0.4, hx, -hz, hz}}};
  for (const auto& pr : parapet) {
    block(out, cx + pr[0] - 0.3, cx + pr[1] + 0.3, cz + pr[2] - 0.3, cz + pr[3] + 0.3, 57.3, 58.3, TRIM);
  }
  // the octagon and its arches, little domed turrets on the four corners of the square
  prism(out, cx, cz, 57.3, 65, 5.4, 8, WHITE, FIXED);
  drumArches(out, cx, cz, 5.0, 58.3, 8, 1.4, 4.8, DARK);
  prism(out, cx, cz, 64.6, 65.4, 5.75, 8, TRIM, FIXED);
  for (double sx : {-1.0, 1.0}) {
    for (double sz : {-1.0, 1.0}) {
      const double x = cx + sx * (hx - 0.5);
      const double z = cz + sz * (hz - 0.5);
      prism(out, x, z, 57.3, 61.0, 0.7, 8, WHITE, FIXED);
      domeOf(out, x, z, 61.0, 0.75, 2.2, WHITE, egg, domeOpts(8, 5));
    }
  }
  // the domed top, its lantern and the cross
  domeOf(out, cx, cz, 65.4, 5.2, 12.0, DOME, egg, domeOpts(16, 10, 8, &TRIM));
  prism(out, cx, cz, 77.0, 79.6, 0.9, 8, WHITE, FIXED);
  domeOf(out, cx, cz, 79.6, 1.0, 1.9, WHITE, egg, domeOpts(8, 5));
  box(out, cx, 82.7, cz, 0.1, 1.3, 0.1, GOLD, FIXED);
  box(out, cx, 83.2, cz, 0.55, 0.09, 0.1, GOLD, FIXED);
}

// sacre-coeur.ts:61 the body of the church, drawn in the fit's frame
inline void sacreDraw(MeshBuilder& out) {
  using namespace sacre;
  // sacre-coeur.ts:62-68 the walls round the whole plan, 16 m
  walls(out, PLAN, 0, 16, WHITE, &SHADOW);
  band(out, PLAN, 15.2, 0.8, 0.35, TRIM);
  band(out, PLAN, 5.0, 0.35, 0.15, TRIM);
  archesOn(out, PLAN, 7.0, 1.5, 5.2, 4.2, GLASS, 3.2);
  archesOn(out, PLAN, 1.2, 1.0, 2.2, 4.2, DARK, 3.2);  // the crypt's windows

  // sacre-coeur.ts:69-77 the nave, x +-10.7, its roof ridged at 33
  const double n0 = -41.8;
  block(out, -10.7, 10.7, n0, 18.3, 16, 24, WHITE);
  roof(out, -11.1, 11.1, n0, 18.3, 24, 9, 11.1, 0, SHADOW);
  for (Face f : {Face::mx, Face::px}) {
    const double plane = f == Face::mx ? -10.7 : 10.7;
    for (double z : {-38.0, -34.0}) archOn(out, f, plane, z, 17.5, 1.5, 4.5, GLASS);
    for (double z = 9; z < 18; z += 4) archOn(out, f, plane, z, 17.5, 1.5, 4.5, GLASS);
  }
  // sacre-coeur.ts:78 the apse
  apse(out, 0, 18.3, 10.6, 16, 24, 33);
  // sacre-coeur.ts:80-83 the ambulatory round it, 24 m, and its roof
  block(out, -17.9, 17.9, -2.3, 16.6, 16, 24, WHITE);
  apse(out, 0, 16.6, 17.9, 16, 24, 26);
  roof(out, -18.2, 18.2, -2.6, 16.6, 24, 2, 6, 6, SHADOW);

  // sacre-coeur.ts:85-109 the transept, x +-24.9, z -24.4...-2.9
  const double t0 = -24.4;
  const double t1 = -2.9;
  block(out, -24.9, 24.9, t0, t1, 16, 24, WHITE);
  roofX(out, -25.3, 25.3, t0 - 0.4, t1 + 0.4, 24, 9);
  for (double s : {-1.0, 1.0}) {
    const Face f = s < 0 ? Face::mx : Face::px;
    const double plane = s * 24.9;
    gableX(out, plane, t0, t1, 24, 9, s);
    archOn(out, f, plane, (t0 + t1) / 2, 8, 6.0, 12.5, GLASS, 0.1);
    archOn(out, f, plane, (t0 + t1) / 2, 7.4, 7.2, 13.5, TRIM, 0.06);
    // the two gabled turrets at the corners of each end
    for (double z : {-22.9, -4.5}) {
      block(out, s * 23.4 - 1.7, s * 23.4 + 1.7, z - 1.5, z + 1.5, 16, 28, WHITE);
      roof(out, s * 23.4 - 1.9, s * 23.4 + 1.9, z - 1.7, z + 1.7, 28, 2.4, 1.9, 1.9, WHITE);
    }
    for (double z : {-34.0, 5.5}) {
      // the round corner turrets with their little domes
      const double x = s * (z < 0 ? 19.8 : 20.5);
      prism(out, x, z, 16, 25, 1.25, 12, WHITE, FIXED);
      prism(out, x, z, 24.6, 25.2, 1.45, 12, TRIM, FIXED);
      domeOf(out, x, z, 25.2, 1.3, 4.2, WHITE, egg, domeOpts(12, 6));
    }
  }

  // sacre-coeur.ts:110-119 the four small domes, the great dome, the front, the campanile
  const std::array<std::array<double, 2>, 4> smalls = {{{-14.0, -27.7}, {13.3, -28.0}, {-14.7, -0.2}, {14.2, -0.3}}};
  for (const auto& xz : smalls) smallDome(out, xz[0], xz[1]);
  greatDome(out, -0.1, -14.0);
  front(out);
  campanile(out, -0.1, 40.9);
}

// sacre-coeur.ts:47 sacreCoeurFull: the Basilique du Sacre-Coeur, fitted to the footprint
inline void sacreCoeurFull(MeshBuilder& out, const Fit& fit) {
  using namespace sacre;
  fitted(out, fit, HX, HZ, [](MeshBuilder& q) { sacreDraw(q); });
}

}  // namespace geo
