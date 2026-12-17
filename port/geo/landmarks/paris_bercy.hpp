// landmarks/paris/palaces/bercy.ts — bercyMinistry (the Ministere des Finances at Bercy, Batiment Colbert). Line-by-line; `// bercy.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace bercy_ts {

// bercy.ts:7-52
constexpr double FIXED_ = 0;
constexpr double HX = 168;
constexpr double HZ = 15.8;
constexpr double RIVER = -194.4;
constexpr std::array<double, 2> END = {-194.4, -178};
constexpr std::array<double, 2> SPAN1 = {-178, -121};
constexpr std::array<double, 2> PYLON1 = {-121, -104};
constexpr std::array<double, 2> MID = {-104, 107};
constexpr std::array<double, 2> PYLON2 = {107, 112};
constexpr std::array<double, 2> SPAN2 = {112, 166};
constexpr std::array<double, 2> PYLON3 = {166, 179};
constexpr double Z0 = -15.5;
constexpr double Z1 = 6;
constexpr double S0 = -13;
constexpr double S1 = 4;
constexpr double TOP = 38;
constexpr double ATTIC = 30;
constexpr double BASE = 6.5;
constexpr double STOREY = 3.9;
constexpr double BAY = 3.9;
constexpr double UNDER = 13;
constexpr double DECK = 33.5;

// bercy.ts:127 the pylons: pale towers a storey proud of the roof, a tall dark slot up each flank
inline void pylon(MeshBuilder& out, double x0, double x1, double y0, double head, const Rgb& stone, const Rgb& stoneD, const Rgb& glass,
                  const Rgb& mullion) {
  using palaces::rectOn;
  block(out, x0, x1, Z0 - 0.4, Z1 + 0.4, y0, TOP + 1.5, stone);
  const double w = jsMin(5, x1 - x0 - 4);
  const double xm = (x0 + x1) / 2;
  const std::array<std::pair<Face, double>, 2> sides = {{{Face::mz, Z0 - 0.4}, {Face::pz, Z1 + 0.4}}};
  for (const auto& fp : sides) {
    const Face f = fp.first;
    const double plane = fp.second;
    rectOn(out, f, plane, xm - w / 2, xm + w / 2, 4, TOP + 0.8, glass, 0.05);
    for (double y = 4 + STOREY; y < TOP; y += STOREY) rectOn(out, f, plane, xm - w / 2, xm + w / 2, y - 0.12, y + 0.12, mullion, 0.08);
  }
  block(out, head - 3, head + 3, -6, 0, TOP + 1.5, TOP + 3.5, stoneD);  // the stair head
}

// bercy.ts:162 the spans: a set-back body over the road, then the open truss storey along the deck's edges
inline void span(MeshBuilder& out, double x0, double x1, const Rgb& stone, const Rgb& soffit, const Rgb& white, const Rgb& glass, const Rgb& mullion) {
  using palaces::rectOn;
  block(out, x0, x1, S0, S1, UNDER + 0.12, DECK, stone);
  block(out, x0, x1, S0, S1, UNDER, UNDER + 0.12, soffit);
  const std::array<std::pair<Face, double>, 2> sides = {{{Face::mz, S0}, {Face::pz, S1}}};
  for (const auto& fp : sides) {
    const Face f = fp.first;
    const double plane = fp.second;
    rectOn(out, f, plane, x0, x1, UNDER + 0.12, 18, glass, 0.03);  // the lowest storey, dark
    rectOn(out, f, plane, x0, x1, 18, 26, glass, 0.03);            // two storeys in the pale grid
    for (double x = x0 + BAY / 2; x < x1; x += BAY) rectOn(out, f, plane, x - 0.45, x + 0.45, 18, 26, stone, 0.35);
    for (const double y : {18.0, 22.0, 26.0}) rectOn(out, f, plane, x0, x1, y - 0.45, y + 0.45, stone, 0.3);
    rectOn(out, f, plane, x0, x1, 26, DECK, glass, 0.03);  // the upper storeys, dark
    rectOn(out, f, plane, x0, x1, 29.6, 29.9, mullion, 0.06);
    for (double x = x0 + BAY / 4; x < x1; x += BAY / 2) rectOn(out, f, plane, x - 0.07, x + 0.07, 26, DECK, mullion, 0.06);
  }
  // bercy.ts:176 the trusses: top chord at the fascia's height, bottom chord on the deck, posts and an X in every panel
  const int n = (int)jsMax(3, jsRound((x1 - x0) / 11.5));
  const double yt = TOP + 0.4;
  const double yb = DECK + 0.4;
  const std::array<double, 2> edges = {S0 + 0.7, S1 - 0.7};
  for (const double z : edges) {
    beam(out, {x0, yt, z}, {x1, yt, z}, 0.5, white);
    beam(out, {x0, yb, z}, {x1, yb, z}, 0.4, white);
    for (int k = 0; k <= n; k++) {
      const double x = x0 + ((x1 - x0) * k) / n;
      beam(out, {x, yb, z}, {x, yt, z}, 0.3, white);
      if (k < n) {
        const double xn = x0 + ((x1 - x0) * (k + 1)) / n;
        beam(out, {x, yb, z}, {xn, yt, z}, 0.2, white);
        beam(out, {x, yt, z}, {xn, yb, z}, 0.2, white);
      }
    }
  }
  // bercy.ts:190 the X-bracing across the top, between the girders
  for (int k = 0; k <= n; k++) {
    const double x = x0 + ((x1 - x0) * k) / n;
    beam(out, {x, yt, edges[0]}, {x, yt, edges[1]}, 0.3, white);
    if (k < n) {
      const double xn = x0 + ((x1 - x0) * (k + 1)) / n;
      beam(out, {x, yt, edges[0]}, {xn, yt, edges[1]}, 0.18, white);
      beam(out, {x, yt, edges[1]}, {xn, yt, edges[0]}, 0.18, white);
    }
  }
}

// bercy.ts:61 draw
inline void draw(MeshBuilder& out) {
  using palaces::rectOn;
  const Rgb stone = hex("#d6cdba");
  const Rgb stoneD = shade(stone, 0.9);
  const Rgb soffit = shade(stone, 0.5);
  const Rgb white = hex("#ebe7de");
  const Rgb glass = {0.12, 0.15, 0.18};
  const Rgb mullion = {0.78, 0.78, 0.76};

  // bercy.ts:70 the long middle: body, set-back attic, fascia
  block(out, MID[0], MID[1], Z0, Z1, -1, ATTIC, stone);
  block(out, MID[0], MID[1], Z0 + 1.5, Z1 - 1.5, ATTIC, TOP, glass);
  block(out, MID[0], MID[1], Z0 - 0.2, Z1 + 0.2, TOP, TOP + 0.8, white);
  struct FPI { Face f; double plane, inner; };
  const std::array<FPI, 2> fpi = {{{Face::mz, Z0, Z0 + 1.5}, {Face::pz, Z1, Z1 - 1.5}}};
  for (const FPI& e : fpi) {
    const Face f = e.f;
    const double plane = e.plane, inner = e.inner;
    // bercy.ts:73 the storeys: dark glass behind a grid of pale piers and floor bands, one bay a storey, square
    rectOn(out, f, plane, MID[0], MID[1], BASE, ATTIC, glass, 0.03);
    for (double x = MID[0] + BAY / 2; x < MID[1]; x += BAY) rectOn(out, f, plane, x - 0.45, x + 0.45, BASE - 0.5, ATTIC, stone, 0.35);
    for (double y = BASE; y <= ATTIC + 0.01; y += STOREY) rectOn(out, f, plane, MID[0], MID[1], y - 0.45, y + 0.45, stone, 0.3);
    // bercy.ts:77 the attic's mullions
    rectOn(out, f, inner, MID[0], MID[1], ATTIC + 3.9, ATTIC + 4.3, mullion, 0.06);
    for (double x = MID[0] + BAY / 2; x < MID[1]; x += BAY) rectOn(out, f, inner, x - 0.08, x + 0.08, ATTIC, TOP, mullion, 0.06);
  }
  // bercy.ts:82 the arcade along the boulevard's foot: a dark gallery behind square piers, open where the service road goes through
  rectOn(out, Face::mz, Z0, MID[0], MID[1], -1, BASE, glass, 0.02);
  for (double x = MID[0] + BAY / 2; x < MID[1]; x += BAY) {
    if (x > -58 && x < -49) continue;
    block(out, x - 0.6, x + 0.6, Z0 - 0.7, Z0 + 0.6, -1, BASE, stone);
  }
  rectOn(out, Face::mz, Z0 - 0.7, MID[0], MID[1], BASE - 0.5, BASE + 0.4, stone, 0.05);
  // bercy.ts:89 the garden side's base: glass between piers, down to the sunken gardens
  rectOn(out, Face::pz, Z1, MID[0], MID[1], -1, BASE, glass, 0.03);
  for (double x = MID[0] + BAY / 2; x < MID[1]; x += BAY) rectOn(out, Face::pz, Z1, x - 0.45, x + 0.45, -1, BASE, stone, 0.3);
  // bercy.ts:92 the roof's plant along the middle
  for (double x = -86; x < 100; x += 24) block(out, x - 6, x + 6, -9, -2, TOP, TOP + 2.6, stoneD);

  // bercy.ts:95 the pylons
  pylon(out, PYLON1[0], PYLON1[1], -1, PYLON1[0] + 4, stone, stoneD, glass, mullion);  // its head clear of the helipad's saucer
  pylon(out, PYLON2[0], PYLON2[1], -1, (PYLON2[0] + PYLON2[1]) / 2, stone, stoneD, glass, mullion);
  pylon(out, PYLON3[0], PYLON3[1], -1, (PYLON3[0] + PYLON3[1]) / 2, stone, stoneD, glass, mullion);
  // bercy.ts:111 the far pylon's street face
  rectOn(out, Face::px, PYLON3[1], -7, -2.5, 4, TOP + 0.8, glass, 0.05);

  // bercy.ts:114 the river tower: the block's underside 5 m over the water, on four round piers; a boat dock between them
  pylon(out, END[0], END[1], 2.5, (END[0] + END[1]) / 2, stone, stoneD, glass, mullion);
  for (const double x : {-190.5, -182.0}) for (const double z : {-9.5, 0.0}) prism(out, x, z, -10, 2.5, 2.3, 12, stoneD);
  // bercy.ts:118 its river face: two rows of square windows, and the glass box at the top rising past the roof
  for (double z = Z0 + 1.6; z < Z1 - 2; z += 3.2) for (const double y : {12.0, 17.0}) rectOn(out, Face::mx, RIVER, z, z + 2.2, y, y + 2.6, glass, 0.05);
  block(out, RIVER - 1, RIVER + 0.3, -8.5, -1, 24, TOP + 3, glass);
  for (double y = 24; y <= TOP + 3; y += STOREY) rectOn(out, Face::mx, RIVER - 1, -8.5, -1, y - 0.12, y + 0.12, mullion, 0.06);
  for (const double z : {-8.5, -1.0}) rectOn(out, Face::mx, RIVER - 1, z - 0.15, z + 0.15, 24, TOP + 3, mullion, 0.06);

  // bercy.ts:123 the spans
  span(out, SPAN1[0], SPAN1[1], stone, soffit, white, glass, mullion);
  span(out, SPAN2[0], SPAN2[1], stone, soffit, white, glass, mullion);

  // bercy.ts:210 the wedge pavilion on the garden side, at the main entrance (OSM 1227184965, 30 m): glass in a white frame
  {
    const std::array<std::array<double, 2>, 4> ring = {{{-89.4, 5.7}, {-65.3, 5.8}, {-67.7, 15.8}, {-90.6, 10.3}}};
    const double h = 27;
    for (int i = 0; i < 4; i++) {
      const double ax = ring[i][0], az = ring[i][1];
      const double bx = ring[(i + 1) % 4][0], bz = ring[(i + 1) % 4][1];
      const double l = jsHypot({bx - ax, bz - az});
      out.quad({{{ax, 0, az}, {bx, 0, bz}, {bx, h, bz}, {ax, h, az}}}, V3{(bz - az) / l, 0, -(bx - ax) / l}, UVQ, glass, FIXED_);
      beam(out, {ax, 0, az}, {ax, h + 0.3, az}, 0.35, white);
      beam(out, {ax, h + 0.3, az}, {bx, h + 0.3, bz}, 0.35, white);
      for (double y = 4; y < h; y += STOREY) beam(out, {ax, y, az}, {bx, y, bz}, 0.12, mullion);
    }
    const auto& a = ring[0];
    const auto& b = ring[1];
    const auto& c = ring[2];
    const auto& d = ring[3];
    out.quad({{{a[0], h, a[1]}, {d[0], h, d[1]}, {c[0], h, c[1]}, {b[0], h, b[1]}}}, V3{0, 1, 0}, UVQ, white, FIXED_);
  }

  // bercy.ts:240 THE HELIPAD: the round deck over the roof by the quai pylon, on its ring of raking struts, its rim railed
  {
    const double hx = -98.5;
    const double hz = -4.7;
    const double deck = TOP + 5;
    const double R = 13;
    const Rgb steel = {0.55, 0.57, 0.58};
    prism(out, hx, hz, deck - 1.4, deck, R, 32, shade(stone, 0.55));                // the deck's dark underside
    prism(out, hx, hz, deck, deck + 0.15, R - 0.4, 32, Rgb{0.86, 0.86, 0.84});      // the pad
    prism(out, hx, hz, TOP, deck - 1.4, 3.2, 12, stoneD);                           // the core it stands on
    for (int k = 0; k < 12; k++) {                                                  // raking struts out to the rim
      const double a = (k / 12.0) * M_PI * 2;
      beam(out, {hx + jsCos(a) * 3, TOP + 0.6, hz + jsSin(a) * 3}, {hx + jsCos(a) * (R - 1), deck - 1.5, hz + jsSin(a) * (R - 1)}, 0.2, steel);
    }
    for (int k = 0; k < 36; k++) {                                                  // the rim's railing posts
      const double a = (k / 36.0) * M_PI * 2;
      box(out, hx + jsCos(a) * (R - 0.2), deck + 0.7, hz + jsSin(a) * (R - 0.2), 0.05, 0.55, 0.05, steel, FIXED_);
    }
    const Rgb mark = {0.18, 0.2, 0.22};
    for (int k = 0; k < 32; k++) {
      const double a = (k / 32.0) * M_PI * 2;
      box(out, hx + jsCos(a) * 8.5, deck + 0.17, hz + jsSin(a) * 8.5, 0.45, 0.02, 0.45, mark, FIXED_);
    }
    for (const double dz : {-2.4, 2.4}) box(out, hx, deck + 0.17, hz + dz, 3, 0.02, 0.4, mark, FIXED_);
    box(out, hx, deck + 0.17, hz, 0.4, 0.02, 2.4, mark, FIXED_);
  }
}

}  // namespace bercy_ts

// bercy.ts:57
inline void bercyMinistry(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, bercy_ts::HX, bercy_ts::HZ, [](MeshBuilder& q) { bercy_ts::draw(q); });
}

}  // namespace geo
