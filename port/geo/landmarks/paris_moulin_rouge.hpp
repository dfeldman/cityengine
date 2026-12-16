// landmarks/paris/palaces/moulin-rouge.ts — the Moulin Rouge: the hall, the low front with its hood and letters, the mill on its roof, the two cream
// houses, the entrance band bent round a house's foot, the BAL kiosk. Line-by-line; `// moulin-rouge.ts:N`. Letters are the showfront.ts stroke
// alphabet (paris_palaces_showfront.hpp); the architecture is palaces/common.ts.
#pragma once
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace moulin_rouge_ts {
using namespace palaces;

constexpr double FIXED_TAG = 0;                      // moulin-rouge.ts:7 `const FIXED = 0`
constexpr double HX = 39.25;                         // :10 the design footprint: OSM ways 77806977, 77807519 and relation 1528981 together, boxed at 22 degrees
constexpr double HZ = 42.3;
inline const Rgb RED = hex("#b5261f");               // :12
inline const Rgb CRIMSON = hex("#a31a22");
inline const Rgb DEEP = hex("#7e1a1d");
inline const Rgb CREAM = hex("#e9dfca");
constexpr Rgb WHITE = {0.93, 0.92, 0.88};

// :19 The hall behind the fronts: way 77806977 north of its low front on the boulevard, in the model's frame.
inline const Ring& HALL() {
  static const Ring r = pts({-39.2, -27.2, 7.8, -26.3, 8.2, 0, 25.2, -1.5, 31.9, -2.1, 35.8, 14.6, 39.2, 29.3, 3.9, 32.6, -15.4, 34.2, -15.1, 42.3, -36.1, 41.9, -36.4, 35.3,
                             -30.3, 34.9, -32.4, 26.3, -36.9, 24.1, -37.4, 13.4, -38.3, -7.1});
  return r;
}

// :63 The low front on the boulevard: doors, poster fascia, the hood, the letters and rail on top.
inline void lowFront(MeshBuilder& out, const Pal& p) {
  const double x0 = -22.1;
  const double x1 = 8;
  const double z = -41.5;
  block(out, x0, x1, z, -26.3, 0, 6.8, shade(CREAM, 0.96));
  block(out, x0, x1, z + 0.4, -26.6, 6.8, 6.9, p.lead);  // the terrace
  // the glazed doors and the dark band over them
  rectOn(out, Face::mz, z, x0 + 0.5, x1 - 0.2, 0, 2.7, p.dark, 0.06);
  for (double x = x0 + 1; x < x1; x += 2.6) rectOn(out, Face::mz, z, x - 0.08, x + 0.08, 0, 2.7, shade(p.lead, 1.5), 0.09);
  // the poster fascia: red from end to end, its big pale panels, the name of the Machine at the west end
  rectOn(out, Face::mz, z, x0 + 0.2, x1 - 0.1, 2.7, 5.1, RED, 0.07);
  rectOn(out, Face::mz, z, x0 + 0.2, x1 - 0.1, 2.68, 2.82, DEEP, 0.1);
  struct Panel { double a, b, y0, y1; const char* c; };
  static const Panel panels[] = {{-9, -5.5, 3.1, 4.9, "#e8c49a"}, {-3.8, -1.2, 3.0, 4.8, "#3d1216"}, {0.2, 3.6, 3.2, 5.0, "#e8a982"}, {4.6, 6.8, 3.0, 4.7, "#3d1216"}};
  for (const Panel& pn : panels) rectOn(out, Face::mz, z, pn.a, pn.b, pn.y0, pn.y1, hex(pn.c), 0.09);
  lettersOn(out, Face::mz, z, -15.5, 3.35, "MACHINE", LetterOpts{1.05, hex("#f4e4c4"), 0.7, 0.17, std::nullopt, std::nullopt, 0.1});
  // the hood: flared forward and up from the fascia's head, cream, ribbed; drawn in two falls so that it bends
  const double H0 = 5.1;
  const double H1 = 5.8;
  const double H2 = 6.45;
  const double Z1 = z - 0.45;
  const double Z2 = z - 1.7;
  auto hood = [&](double ya, double za, double yb, double zb, const Rgb& c) {
    const double l = jsOr1(jsHypot({yb - ya, zb - za}));
    // the hood's underside is what the street sees
    out.quad({{{x0, ya, za}, {x1, ya, za}, {x1, yb, zb}, {x0, yb, zb}}}, V3{0, -(za - zb) / l, -(yb - ya) / l}, UVQ, c, FIXED_TAG);
  };
  hood(H0, z - 0.02, H1, Z1, shade(CREAM, 0.93));
  hood(H1, Z1, H2, Z2, CREAM);
  for (double x = x0 + 0.6; x < x1; x += 1.3) {
    strut(out, {x, H0, z - 0.06}, {x, H1, Z1 - 0.04}, 0.09, 0.04, shade(CREAM, 0.62), FIXED_TAG, false);
    strut(out, {x, H1, Z1 - 0.04}, {x, H2, Z2 - 0.04}, 0.09, 0.04, shade(CREAM, 0.62), FIXED_TAG, false);
  }
  // its lip, and the top of it back to the wall
  block(out, x0, x1, Z2 - 0.08, Z2 + 0.08, H2 - 0.05, H2 + 0.2, CREAM);
  block(out, x0, x1, Z2, z + 0.4, H2 + 0.15, H2 + 0.25, shade(p.lead, 1.3));
  // the white rail along the terrace's edge, behind the letters
  const double ry = 6.7;
  for (double x = x0 + 0.5; x <= x1; x += 2) strut(out, {x, ry, z - 0.3}, {x, ry + 1.05, z - 0.3}, 0.05, 0.05, WHITE, FIXED_TAG, false);
  for (double y : {ry + 1.05, ry + 0.55}) strut(out, {x0 + 0.5, y, z - 0.3}, {x1 - 0.1, y, z - 0.3}, 0.05, 0.05, WHITE, FIXED_TAG, false);
  // the name along the hood's lip: red tube letters standing free against the rail and the sky
  lettersOn(out, Face::mz, Z2 - 0.1, -7, H2 + 0.22, "MOULIN ROUGE", LetterOpts{1.45, RED, 0.5, 0.17, 0.2, EMIT, 0.02, true});
}

// :111 The mill on its roof: `x`, `z` the drum's axis, standing on `y`. Red drum, a row of pointed windows, the flared cap, the disc and the four sails,
// each a lattice widening to its tip, the rails in neon.
inline void mill(MeshBuilder& out, double x, double z, double y) {
  const double yTop = 13.4;
  prism(out, x, z, y, yTop, 3.15, 16, RED, FIXED_TAG, 2.75, false);
  prism(out, x, z, yTop - 0.15, yTop, 2.82, 16, shade(RED, 0.8), FIXED_TAG, 2.82, false);
  // the row of little windows round it, pointed, in their pale frames, and a second row of little lozenges above
  const int n = 10;
  for (int i = 0; i < n; i++) {
    const double a = (((double)i + 0.5) / n) * M_PI * 2;
    const double r0 = 3.15 - (0.4 * (9.6 - y)) / (yTop - y) - 0.02;
    auto windowAt = [&](double rr, double y0, double w, double h, const Rgb& c) {
      const double sx = jsSin(a);
      const double sz = -jsCos(a);
      const double tx = jsCos(a);
      const double tz = jsSin(a);
      auto P = [&](double u, double v) -> V3 { return {x + sx * rr + tx * u, y0 + v, z + sz * rr + tz * u}; };
      out.quad({{P(-w / 2, 0), P(w / 2, 0), P(w / 2, h * 0.68), P(-w / 2, h * 0.68)}}, V3{sx, 0, sz}, UVQ, c, FIXED_TAG);
      out.quad({{P(-w / 2, h * 0.68), P(w / 2, h * 0.68), P(0, h), P(0, h)}}, V3{sx, 0, sz}, UVQ, c, FIXED_TAG);
    };
    windowAt(r0 + 0.1, 9.0, 1.05, 1.75, hex("#e6d9c8"));
    windowAt(r0 + 0.13, 9.1, 0.8, 1.45, hex("#39343a"));
    if (i % 2 == 0) windowAt(r0 - 0.08, 11.6, 0.7, 0.75, hex("#39343a"));
  }
  // the cap: its soffit, then a bell of three falls
  prism(out, x, z, yTop - 0.05, yTop, 2.8, 16, DEEP, FIXED_TAG, 4.05, false);
  prism(out, x, z, yTop, yTop + 0.75, 4.05, 16, shade(RED, 0.82), FIXED_TAG, 3.35, false);
  prism(out, x, z, yTop + 0.75, yTop + 1.6, 3.35, 16, shade(RED, 0.74), FIXED_TAG, 2.1, false);
  prism(out, x, z, yTop + 1.6, yTop + 2.2, 2.1, 16, shade(RED, 0.68), FIXED_TAG, 0.5);
  // the little dormer in the cap, to the street
  block(out, x - 0.42, x + 0.42, z - 3.1, z - 2.0, yTop + 0.75, yTop + 1.5, shade(RED, 0.74));
  rectOn(out, Face::mz, z - 3.1, x - 0.26, x + 0.26, yTop + 0.88, yTop + 1.38, hex("#39343a"), 0.03);
  // the windshaft and the disc
  const double hubY = 15.1;
  const double face = z - 4.15;
  strut(out, {x, hubY, z - 2}, {x, hubY, face}, 0.5, 0.5, DEEP, FIXED_TAG, false);
  discFront(out, x, hubY, face - 0.02, 0.85, DEEP);
  discFront(out, x, hubY, face - 0.04, 0.68, RED, EMIT);
  discFront(out, x, hubY, face - 0.06, 0.46, DEEP);
  discFront(out, x, hubY, face - 0.08, 0.26, RED, EMIT);
  // the sails: a little off the cross, as they stand most days. Each from the disc out to 6.4 m, narrow at the root and wide at the tip, rails and tip
  // in neon, square bays with their crosses
  const double turn = (11 * M_PI) / 180;
  for (int k = 0; k < 4; k++) {
    const double a = turn + ((double)k * M_PI) / 2;
    const double ca = jsCos(a);
    const double sa = jsSin(a);
    auto Q = [&](double along, double across, double dz = 0) -> V3 { return {x + ca * along - sa * across, hubY + sa * along + ca * across, face - 0.1 + dz}; };
    const double reach = 6.4;
    const double root = 0.75;
    auto half = [&](double s) { return 0.18 + (0.72 * (s - root)) / (reach - root); };
    strut(out, Q(root * 0.5, 0), Q(reach, 0), 0.09, 0.09, DEEP, FIXED_TAG, false);  // the whip
    for (double side : {-1.0, 1.0}) strut(out, Q(root, side * half(root)), Q(reach, side * half(reach)), 0.11, 0.08, RED, EMIT, false);
    strut(out, Q(reach, -half(reach)), Q(reach, half(reach)), 0.11, 0.08, RED, EMIT, false);
    const int bays = 5;
    for (int b = 0; b < bays; b++) {
      const double s0 = root + ((reach - root) * b) / bays;
      const double s1 = root + ((reach - root) * (b + 1)) / bays;
      strut(out, Q(s0, -half(s0)), Q(s0, half(s0)), 0.07, 0.05, RED, FIXED_TAG, false);
      strut(out, Q(s0, -half(s0)), Q(s1, half(s1)), 0.05, 0.04, CRIMSON, FIXED_TAG, false);
      strut(out, Q(s0, half(s0)), Q(s1, -half(s1)), 0.05, 0.04, CRIMSON, FIXED_TAG, false);
    }
  }
}

// :176 The two cream houses the entrance stands in front of, and what lies behind them to the hall.
inline void houses(MeshBuilder& out, const Pal& p) {
  const double z = -41;
  // the tall one, three bays, the entrance across its foot: stone, balconied, an attic behind a long balcony, its chimneys
  block(out, 8, 17, z, -26, 0, 19.6, p.stone);
  for (double x : {9.9, 12.5, 15.1}) {
    static const double YH[4][2] = {{7.6, 2.0}, {10.6, 2.0}, {13.6, 2.0}, {16.5, 1.9}};
    for (const auto& yh : YH) {
      const double y = yh[0], h = yh[1];
      rectOn(out, Face::mz, z, x - 0.72, x + 0.72, y - 0.15, y + h + 0.15, p.trim, 0.05);
      rectOn(out, Face::mz, z, x - 0.55, x + 0.55, y, y + h, p.glass, 0.08);
      rectOn(out, Face::mz, z, x - 0.7, x + 0.7, y + 0.02, y + 0.1, p.dark, 0.2);  // the iron balconette: rail, bars
      rectOn(out, Face::mz, z, x - 0.7, x + 0.7, y + 0.46, y + 0.54, p.dark, 0.2);
      for (double u = -0.6; u < 0.7; u += 0.3) rectOn(out, Face::mz, z, x + u - 0.02, x + u + 0.02, y + 0.05, y + 0.5, p.dark, 0.2);
    }
  }
  for (double y : {7.2, 10.3, 16.2}) block(out, 7.9, 17.1, z - 0.15, z + 0.2, y - 0.1, y + 0.1, p.trim);
  block(out, 7.8, 17.2, z - 0.35, z + 0.2, 19.2, 19.7, p.trim);
  block(out, 8.2, 16.8, z + 0.8, -26.4, 19.6, 22.3, shade(p.stone, 0.97));  // the attic, set back
  for (double x : {9.9, 12.5, 15.1}) rectOn(out, Face::mz, z + 0.8, x - 0.55, x + 0.55, 19.9, 21.8, p.glass, 0.06);
  block(out, 7.9, 17.1, z - 0.3, z + 0.8, 19.7, 19.78, p.lead);
  block(out, 7.9, 17.1, z - 0.32, z - 0.28, 20.5, 20.75, p.dark);  // its long iron rail
  for (double x = 8; x <= 17.05; x += 1.0) block(out, x - 0.025, x + 0.025, z - 0.32, z - 0.28, 19.75, 20.55, p.dark);
  block(out, 7.9, 17.1, z + 0.6, -26.2, 22.3, 22.5, p.trim);
  for (double x : {8.5, 16.5}) block(out, x - 0.5, x + 0.5, z + 0.8, -26.2, 22.3, 24.6, shade(p.stone, 0.92));  // the party-wall chimneys
  // the lower one, two bays, a mansard: the Billetterie's house
  const Pal q = palette("#e6dcc8", "#6c7276");
  {
    RangeOpts o; o.eaves = 10.8; o.bay = 2.75; o.win = 1.15; o.faces = std::vector<F>{Face::mz}; o.courses = true; o.cornice = 0.25;
    o.storeys = {{4.0, 2.1, false, 0.3}, {7.2, 2.1, false, 0.3}};
    range(out, 17, 22.6, z + 0.35, -25.5, q, o);
  }
  mansard(out, 17, 22.6, z + 0.35, -25.5, 10.8, 2.0, 0.6, q.slate, 1.1);
  // the awning and fascia of the Billetterie
  const double fz = z + 0.35;
  rectOn(out, Face::mz, fz, 17.2, 22.5, 0, 2.5, p.dark, 0.05);
  block(out, 17.2, 22.5, fz - 0.15, fz, 2.5, 3.1, CRIMSON);
  lettersOn(out, Face::mz, fz - 0.15, 19.85, 2.62, "BILLETTERIE", LetterOpts{0.36, WHITE, 0.62, 0.055, std::nullopt, std::nullopt, 0.02});
  out.quad({{{17.2, 3.1, fz - 0.15}, {22.5, 3.1, fz - 0.15}, {22.5, 4.0, fz}, {17.2, 4.0, fz}}}, V3{0, 0.6, -0.8}, UVQ, RED, FIXED_TAG);
  // behind them, the rest of relation 1528981 to the hall: a plain block under a mansard
  {
    RangeOpts o; o.eaves = 15; o.bay = 3.2; o.win = 1.2; o.faces = std::vector<F>{Face::px}; o.courses = false; o.cornice = 0.2;
    o.storeys = {{4, 2}, {7.4, 2}, {10.8, 2}};
    range(out, 7.8, 25.4, -26, -0.4, q, o);
  }
  hipRoof(out, 7.8, 25.4, -26, -0.4, 15, 2.2, q.slate, 0.1);
}

// :254 The little kiosk: a scalloped collar, the letters of BAL stacked on a red drum, a striped tent, a finial.
inline void kiosk(MeshBuilder& out, double x, double z, double y) {
  const int n = 12;
  const double R = 1.3;
  // the collar: alternate red and white, and DU on it
  prism(out, x, z, y, y + 0.1, R + 0.15, n, DEEP, FIXED_TAG, R + 0.15);
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    bandRound(out, x, z, R + 0.02, R + 0.02, a0, a1, y + 0.1, y + 0.55, i % 2 ? WHITE : RED, BandOpts{1});
  }
  // the drum and its stacked letters, to the street and to each side
  prism(out, x, z, y + 0.1, y + 3.3, 0.5, 8, DEEP, FIXED_TAG, 0.5, false);
  for (double at : {0.0, -1.2, 1.2}) {
    static const std::pair<const char*, double> CY[3] = {{"B", 2.32}, {"A", 1.42}, {"L", 0.52}};
    for (const auto& cy : CY) lettersRound(out, x, z, 1.28, 1.28, at, y + cy.second, cy.first, LetterOpts{0.84, RED, 1.05, 0.2, std::nullopt, EMIT, 0.0, true});
  }
  // posts holding the tent, the tent's own collar of scallops, the striped cone
  for (int i = 0; i < 6; i++) {
    const double a = (((double)i + 0.5) / 6) * M_PI * 2 + 0.26;
    strut(out, {x + jsSin(a) * 1.25, y + 0.5, z + jsCos(a) * 1.25}, {x + jsSin(a) * 1.25, y + 3.35, z + jsCos(a) * 1.25}, 0.07, 0.07, DEEP, FIXED_TAG, false);
  }
  const double yt = y + 3.3;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    const Rgb c = i % 2 ? WHITE : RED;
    bandRound(out, x, z, R + 0.2, R + 0.2, a0, a1, yt - 0.32, yt, c, BandOpts{1});
    auto P = [&](double a, double r, double yy) -> V3 { return {x + jsSin(a) * r, yy, z - jsCos(a) * r}; };
    const double m = (a0 + a1) / 2;
    out.quad({{P(a0, R + 0.2, yt), P(a1, R + 0.2, yt), P(m, 0.05, yt + 1.25), P(m, 0.05, yt + 1.25)}}, V3{jsSin(m) * 0.7, 0.7, -jsCos(m) * 0.7}, UVQ, c, FIXED_TAG);
  }
  prism(out, x, z, yt + 1.2, yt + 1.75, 0.05, 6, RED, FIXED_TAG, 0.02, false);
}

// :216 The entrance: the band bent round the house's foot, the black mouth and fluted piers, the striped kiosk of the BAL.
inline void entrance(MeshBuilder& out, const Pal& p) {
  const double cx = 12.5;
  const double z = -41;
  const double rx = 4.45;
  const double rz = 2.6;
  const double end = M_PI / 2;
  const double yb = 4.85;
  const double yt = 7.2;
  // the mouth: black, the lobby's lights in it, the neon script of the show in pale gold
  block(out, 8.1, 16.9, z - 1.0, z, 0, yb, p.dark);
  lettersOn(out, Face::mz, z - 1.0, cx, 2.5, "FEERIE", LetterOpts{1.05, hex("#ecd98f"), 0.62, 0.07, 0.16, EMIT, 0.03});
  litOn(out, Face::mz, z - 1.0, cx - 2.8, cx + 2.8, 1.95, 2.05, hex("#f3f0e6"), 0.03);
  rectOn(out, Face::mz, z - 1.0, cx - 2.2, cx + 2.2, 0, 1.75, hex("#5b2a22"), 0.03);  // the doors, the lobby's warmth in them
  for (double x : {-1.1, 0.0, 1.1}) rectOn(out, Face::mz, z - 1.0, cx + x - 0.04, cx + x + 0.04, 0, 1.75, p.dark, 0.05);
  // the fluted piers each side, standing out to the band's front
  for (double s : {-1.0, 1.0}) {
    const double x = cx + s * 3.7;
    block(out, x - 0.75, x + 0.75, z - 1.9, z, 0, yb, CRIMSON);
    for (double t : {-0.5, 0.0, 0.5}) rectOn(out, Face::mz, z - 1.9, x + t - 0.08, x + t + 0.08, 0, yb, shade(CRIMSON, 0.6), 0.03);
    block(out, x - s * 0.75 - 0.06, x - s * 0.75 + 0.06, z - 1.9, z - 1.0, 0, yb, shade(CRIMSON, 0.6));
  }
  // the head of the mouth, stepped
  rectOn(out, Face::mz, z - 1.92, cx - 3, cx + 3, 4.35, yb, DEEP, 0.02);
  // the band: pale between its crimson rims, the letters round it in tall thin tube
  const Rgb pale = hex("#cfc6b4");
  bandRound(out, cx, z, rx, rz, -end, end, yb + 0.22, yt - 0.24, pale, BandOpts{14});
  bandRound(out, cx, z, rx + 0.07, rz + 0.07, -end, end, yb - 0.1, yb + 0.25, CRIMSON, BandOpts{14});
  bandRound(out, cx, z, rx + 0.07, rz + 0.07, -end, end, yt - 0.27, yt, CRIMSON, BandOpts{14});
  bandRound(out, cx, z, rx + 0.09, rz + 0.09, -end, end, yb + 0.26, yb + 0.31, RED, BandOpts{14, EMIT});
  bandRound(out, cx, z, rx + 0.09, rz + 0.09, -end, end, yt - 0.33, yt - 0.28, RED, BandOpts{14, EMIT});
  capRound(out, cx, z, rx + 0.07, rz + 0.07, -end, end, yb - 0.1, shade(p.dark, 1.2), false, 14);
  capRound(out, cx, z, rx + 0.07, rz + 0.07, -end, end, yt, shade(CRIMSON, 0.8), true, 14);
  lettersRound(out, cx, z, rx, rz, 0, yb + 0.36, "MOULIN ROUGE", LetterOpts{1.55, CRIMSON, 0.27, 0.12, 0.14, EMIT, 0.1});
  // ---- the kiosk of the BAL on top of the band
  kiosk(out, cx, z - 1.5, yt);
}

// :51
inline void draw(MeshBuilder& out) {
  const Pal p = palette("#e9dfca", "#585e62");
  const Pal plain = palette("#cfc6b5", "#5d6367");
  // ---- the hall behind: a plain shed
  {
    ExtrudeOpts o; o.eaves = 11; o.bay = 9; o.rise = 3; o.inset = 2.2; o.dormers = false;
    extrude(out, {HALL()}, plain, o);
  }
  lowFront(out, p);
  mill(out, 0.6, -34.5, 6.8);
  houses(out, p);
  entrance(out, p);
}

}  // namespace moulin_rouge_ts

// moulin-rouge.ts:47 The Moulin Rouge (Joseph Oller and Charles Zidler, 1889; the hall rebuilt after the fire of 1915), 82 Boulevard de Clichy.
inline void moulinRouge(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, moulin_rouge_ts::HX, moulin_rouge_ts::HZ, [](MeshBuilder& q) { moulin_rouge_ts::draw(q); });
}

}  // namespace geo
