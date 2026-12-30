// park_cabin.hpp — PORT-ONLY: the cabin of Salesforce Park's gondola (the owner, D3) in place of bart_trains.hpp's box. +z ahead, metres, y = 0 its path; it hangs level from two cables 4.75 m over the
// path (sf_lmt22_transbay.hpp gondola). Bevelled corners, panes all round with the saloon behind them (GLASS, moto.gdshader), sliding doors on both flanks, a hanger with a bogie of eight wheels.
#pragma once
#include "rail_cars.hpp"
namespace geo {
namespace railcars {
inline Car parkCabin(int fine, bool open = false) {
  Car c; c.fine = fine; c.open = open; c.wheelR = .14; const std::array<double, 3> cab{.66, .10, .72};
  c.paint(LOWER, GLOSS, {.86, .87, .86}); c.paint(BELT, GLOSS, {.10, .30, .58}); c.paint(ROOFC, GLOSS, {.80, .82, .82}); c.paint(MASK, GLOSS, {.05, .055, .06}); c.paint(GLASS, PANE, cab); c.paint(ALU, STEEL, {0, 0, 0}); c.paint(GREY, DULL, {.30, .32, .34}); c.paint(LETTER, LIT, {1, .93, .78}); c.paint(ACCENT, DULL, {.88, .62, .10});
  const double W = 1.72, L = 2.35, B = .52, Y0 = .34, Y1 = 1.02, Y2 = 3.02, Y3 = 3.42;   // half width, half length, the bevel; floor edge, sill, head, eave
  struct Q { double x, z; }; const auto ring = [&](double in) { const double w = W - in, l = L - in, b = B - in * .4; return std::array<Q, 8>{{{w, -l + b}, {w, l - b}, {w - b, l}, {-w + b, l}, {-w, l - b}, {-w, -l + b}, {-w + b, -l}, {w - b, -l}}}; };   // seen from above against the clock
  const auto wall = [&](double i0, double y0, double i1, double y1, Mat m) { const auto a = ring(i0), b = ring(i1); for (int k = 0; k < 8; k++) { const int n = (k + 1) % 8; c.quad({a[k].x, y0, a[k].z}, {b[k].x, y1, b[k].z}, {b[n].x, y1, b[n].z}, {a[n].x, y0, a[n].z}, m); } };
  const auto lid = [&](double in, double y, bool up, Mat m) { const auto a = ring(in); for (int k = 0; k < 8; k++) { const int n = (k + 1) % 8; const P3 o{0, y, 0}, p{a[k].x, y, a[k].z}, q{a[n].x, y, a[n].z}; if (up) c.quad(o, q, p, o + (p - o) * .5, m); else c.quad(o, p, q, o + (q - o) * .5, m); } };
  wall(.42, .16, .10, Y0, GREY); lid(.42, .16, false, GREY); wall(.10, Y0, 0, .52, LOWER); wall(0, .52, 0, .84, LOWER); wall(-.012, .84, -.012, .93, BELT); wall(0, .93, 0, Y1, LOWER);
  wall(.035, Y1, .10, Y2, GLASS); wall(.07, Y2, .07, 3.18, MASK); wall(.04, 3.18, 0, Y3, ROOFC); wall(0, Y3, .16, 3.56, ROOFC); wall(.16, 3.56, .75, 3.70, ROOFC); lid(.75, 3.70, true, ROOFC);
  // the frame: a post at every corner, a rail at sill and head, one bar in each long pane
  { const auto a = ring(.0), b = ring(.065); for (int k = 0; k < 8; k++) { c.rod({a[k].x, Y1, a[k].z}, {b[k].x, Y2 + .02, b[k].z}, .045, fine > 1 ? 10 : 5, ALU); if (fine > 1) { const int n = (k + 1) % 8; c.rod({a[k].x, Y1, a[k].z}, {a[n].x, Y1, a[n].z}, .032, 8, ALU); c.rod({b[k].x, Y2, b[k].z}, {b[n].x, Y2, b[n].z}, .03, 8, ALU); } } }
  for (int s : {-1, 1}) c.box({0, (Y1 + Y2) / 2, s * (L - .055)}, {.028, (Y2 - Y1) / 2, .04}, ALU);
  // doors on both flanks: two leaves with rubber where they meet, their rail over them, a sill to step on; the kerb side stands open at a station
  for (int s : {-1, 1}) { const double off = open && s > 0 ? .60 : 0, X = s * (W + .035); if (off > 0) c.box({s * (W + .006), 1.72, 0}, {.012, 1.28, .62}, MASK);
    for (int l : {-1, 1}) { const double z = l * (.325 + off); c.box({X, .74, z}, {.026, .27, .315}, LOWER); c.box({X, 2.96, z}, {.026, .055, .315}, ALU); for (int e : {-1, 1}) c.box({X, 1.96, z + e * .285}, {.026, .95, .03}, e == -l ? MASK : ALU);
      const double x = X + s * .004; if (s > 0) c.quad({x, 1.01, z + .255}, {x, 1.01, z - .255}, {x, 2.905, z - .255}, {x, 2.905, z + .255}, GLASS); else c.quad({x, 1.01, z - .255}, {x, 1.01, z + .255}, {x, 2.905, z + .255}, {x, 2.905, z - .255}, GLASS);
      if (fine > 1) c.rod({X + s * .05, 1.35, z - l * .19}, {X + s * .05, 1.95, z - l * .19}, .014, 8, CHROME); }
    c.box({s * (W + .05), 3.08, 0}, {.05, .05, 1.28}, ALU); c.box({s * (W + .05), .42, 0}, {.09, .025, .72}, ACCENT);
    if (fine > 1) { c.text("SALESFORCE PARK", {s * (W + .016), .68, 1.25}, {0, 0, s > 0 ? -1. : 1.}, .08, BELT); c.box({s * (W - .02), 3.27, 0}, {.03, .025, 1.55}, LETTER); } }
  // lamps: white ahead, red behind, a warm line round the floor's underside
  for (int e : {-1, 1}) { for (int s : {-1, 1}) c.lathe({s * .78, .68, e * (L - .01)}, {0, 0, (double)e}, {{0, .10}, {.05, .10}, {.05, .078}, {.03, .072}, {.03, .001}}, fine > 1 ? 16 : 8, e > 0 ? HEADLAMP : TAILLAMP); c.box({0, .20, e * 1.55}, {.95, .012, .03}, LETTER); }
  for (int s : {-1, 1}) { c.box({s * .95, .20, 0}, {.03, .012, 1.55}, LETTER); c.box({s * .55, .10, 0}, {.05, .07, 1.7}, IRON); }   // two skids that settle in the station's guides
  // the hanger: a foot on the roof, the arm, the bogie with its wheels on the two cables
  c.box({0, 3.74, 0}, {.42, .06, .62}, GREY); for (int s : {-1, 1}) { c.rod({s * .30, 3.76, .45}, {s * .10, 4.50, .10}, .05, fine > 1 ? 10 : 5, GREY); c.rod({s * .30, 3.76, -.45}, {s * .10, 4.50, -.10}, .05, fine > 1 ? 10 : 5, GREY); }
  c.box({0, 4.56, 0}, {.16, .10, .24}, GREY); c.box({0, 4.62, 0}, {.10, .07, 1.1}, ACCENT); for (int e : {-1, 1}) for (double z : {.45, 1.0}) { c.rod({-.40, 4.70 + .16, e * z}, {.40, 4.70 + .16, e * z}, .03, 6, IRON); c.box({0, 4.76, e * z}, {.07, .12, .07}, GREY); for (int s : {-1, 1}) c.lathe({s * .29, 4.86, e * z}, {(double)s, 0, 0}, {{0, .001}, {0, .14}, {.03, .14}, {.05, .10}, {.07, .14}, {.10, .14}, {.10, .001}}, fine > 1 ? 14 : 7, IRON); }
  return c;
}
/** the same cabin from within, for the one who rides in it (the panes left out: only their frames): floor, lining, benches at both ends, poles with straps, the ceiling's lamps */
constexpr double CABIN_FLOOR = .54;
inline Car parkCabinInside() {
  Car c; c.fine = 2; c.wheelR = .14; c.paint(LOWER, GLOSS, {.70, .71, .69}); c.paint(ROOFC, GLOSS, {.78, .79, .78}); c.paint(MASK, DULL, {.07, .075, .08}); c.paint(ALU, STEEL, {0, 0, 0}); c.paint(GREY, DULL, {.17, .18, .19}); c.paint(LETTER, LIT, {1, .93, .78}); c.paint(BELT, DULL, {.10, .28, .52}); c.paint(ACCENT, DULL, {.88, .62, .10});
  const double W = 1.66, L = 2.29, B = .50, SILL = 1.04, HEAD = 3.0, UP = 3.14; struct Q { double x, z; }; const std::array<Q, 8> r{{{W, -L + B}, {W, L - B}, {W - B, L}, {-W + B, L}, {-W, L - B}, {-W, -L + B}, {-W + B, -L}, {W - B, -L}}};
  const auto wall = [&](double y0, double y1, Mat m) { for (int k = 0; k < 8; k++) { const Q a = r[(size_t)k], b = r[(size_t)((k + 1) % 8)]; c.quad({b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}, {a.x, y0, a.z}, m); } };
  wall(CABIN_FLOOR, SILL, LOWER); wall(HEAD, UP, LOWER);
  for (int k = 0; k < 8; k++) { const Q a = r[(size_t)k], b = r[(size_t)((k + 1) % 8)]; c.quad({0, CABIN_FLOOR, 0}, {a.x, CABIN_FLOOR, a.z}, {(a.x + b.x) / 2, CABIN_FLOOR, (a.z + b.z) / 2}, {b.x, CABIN_FLOOR, b.z}, GREY); c.quad({0, UP, 0}, {b.x, UP, b.z}, {(a.x + b.x) / 2, UP, (a.z + b.z) / 2}, {a.x, UP, a.z}, ROOFC);
    c.rod({a.x, SILL, a.z}, {a.x, HEAD, a.z}, .045, 10, ALU); for (double y : {SILL, HEAD}) c.rod({a.x, y, a.z}, {b.x, y, b.z}, .032, 8, ALU); }
  for (int s : {-1, 1}) { for (double z : {-.62, 0.0, .62}) c.box({s * W, (CABIN_FLOOR + HEAD) / 2, z}, {.025, (HEAD - CABIN_FLOOR) / 2, .035}, MASK); c.box({s * W, HEAD + .07, 0}, {.05, .06, 1.25}, ALU); c.box({s * (W - .12), CABIN_FLOOR + .012, 0}, {.10, .008, .62}, ACCENT);   // the doors' leaves, their rail, the yellow line before them
    c.box({0, CABIN_FLOOR + .43, s * (L - .24)}, {1.0, .035, .21}, BELT); c.box({0, CABIN_FLOOR + .20, s * (L - .12)}, {.9, .20, .04}, GREY); c.rod({-1.0, 1.42, s * (L - .05)}, {1.0, 1.42, s * (L - .05)}, .018, 8, ALU); c.rod({s * .62, CABIN_FLOOR, .95}, {s * .62, UP, .95}, .02, 10, ALU); c.rod({s * .62, UP - .24, -1.4}, {s * .62, UP - .24, 1.4}, .016, 8, ALU);
    c.box({s * 1.05, UP - .012, 0}, {.05, .01, 1.5}, LETTER); for (double z : {-.8, -.3, .2, .6}) c.box({s * .62, UP - .36, z}, {.012, .11, .03}, MASK); }
  return c;
}
}  // namespace railcars
}  // namespace geo
