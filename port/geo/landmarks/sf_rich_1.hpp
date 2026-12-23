// The two San Francisco buildings everyone knows by their ornament, richer than the TypeScript's: City Hall (rusticated granite base, the Doric loggias with gilt balconies, two porticoes with
// carved pediments, the drum of paired columns, the ribbed lead dome with its gilding) and the Palace of Fine Arts' rotunda (eight open arches, rose Corinthian pairs on their pedestals, urns,
// the attic with its carved panels, the coffered inside of the dome). Own headers: the builders the golden tests compare stay as they are. City Hall's plan is OSM way 494810795 turned to
// its front (bearing 81), to a decimetre; the rotunda's is way 288371295 (the faces of its octagon 21.8 m from the middle). Shapes from photographs (Wikimedia Commons); no picture is in the game.
// Switched by SF_RICH (port/tune): off, the old builders.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "../tune.hpp"
#include "paris_rich_1.hpp"
#include "floodlights.hpp"
#include "sf_city_hall.hpp"
#include "sf_palace_of_fine_arts.hpp"

namespace geo {
namespace sfrich1 {
using namespace rich1;
using rich1::turned;   // (fountain_turned.hpp has a namespace of this name)

TUNE(bool, SF_RICH, true);
TUNE(double, CH_FLOOD, 1.0);      // City Hall's own floodlights (nearly white: the columns from inside the loggias, the drum, the dome and its gilding), as a whole
TUNE(double, PFA_FLOOD, 1.0);     // the Palace of Fine Arts' amber ones
TUNE(double, LOGGIA_DEEP, 1.9);   // City Hall: how far the wall stands back behind the columns, m
TUNE(double, PFA_APOTHEM, 20.4);  // the rotunda's outer wall, from the middle to the middle of a face, m
TUNE(double, PFA_ARCH_HALF, 4.9); // half the width of one of its arches, m

/** a fluted column: n flutes, a square plinth, Doric head (or `leafy`: Corinthian) */
inline void fluted(MB& m, double x, double z, double heading, double y0, double y1, double r, const Rgb& c, const Rgb& trim, bool leafy, int n = 16) {
  if (lv()) { if (r * 2 < sees()) return; turned(m, x, z, lv() == 1 ? Prof{{r * 1.35, y0}, {r, y0 + r * .9}, {r * .86, y1 - r * (leafy ? 2.5 : 1)}, {r * 1.4, y1}} : Prof{{r, y0}, {r * .9, y1}}, lv() == 1 ? 8 : r > .8 ? 4 : 3, c, 0, heading); return; }
  const Fr f{x, z, std::sin(heading), std::cos(heading)}; const double H = y1 - y0, base = r * .9, cap = leafy ? r * 2.5 : r * 1.05, top = y1 - cap;
  slab(m, f, -r * 1.4, r * 1.4, y0, y0 + base * .42, -r * 1.4, r * 1.4, trim, 0, false); flat(m, Fr{x, z, -f.nx, -f.nz}, -r * 1.4, r * 1.4, y0, y0 + base * .42, r * 1.4, trim);
  turned(m, x, z, {{r * 1.32, y0 + base * .42}, {r * 1.36, y0 + base * .6}, {r * 1.14, y0 + base * .72}, {r * 1.2, y0 + base * .9}, {r, y0 + base}}, 12, trim);
  const double P[4][2] = {{1, y0 + base}, {.985, y0 + base + H * .33}, {.93, y0 + base + H * .66}, {.85, top}};
  for (int k = 0; k < 3; k++) for (int i = 0; i < n * 2; i++) {   // arris, hollow, arris
    const double a = heading + M_PI * i / n, b = a + M_PI / n, ra = r * (i % 2 ? .91 : 1), rb = r * (i % 2 ? 1 : .91), s = i % 2 ? .5 : -.5, mid = (a + b) / 2 + s;
    m.quad({{{x + std::sin(a) * ra * P[k][0], P[k][1], z + std::cos(a) * ra * P[k][0]}, {x + std::sin(b) * rb * P[k][0], P[k][1], z + std::cos(b) * rb * P[k][0]}, {x + std::sin(b) * rb * P[k + 1][0], P[k + 1][1], z + std::cos(b) * rb * P[k + 1][0]}, {x + std::sin(a) * ra * P[k + 1][0], P[k + 1][1], z + std::cos(a) * ra * P[k + 1][0]}}}, {std::sin(mid), .01, std::cos(mid)}, UVQ, c, 0);
  }
  const double w = leafy ? r * 1.42 : r * 1.34, ab = leafy ? cap * .14 : cap * .34;
  for (int k = 0; k < 4; k++) { const Fr s = spoke(x, z, heading + k * M_PI / 2, w); flat(m, s, -w, w, y1 - ab, y1, 0, trim); q4(m, s, {-w, y1 - ab, 0}, {w, y1 - ab, 0}, {0, y1 - ab, -w}, {0, y1 - ab, -w}, {0, -1, 0}, trim); }
  if (!leafy) { turned(m, x, z, {{r * .85, top}, {r * .92, top + cap * .06}, {r * .86, top + cap * .12}, {r * .87, top + cap * .3}, {r * 1.22, y1 - ab}}, 16, trim); return; }
  turned(m, x, z, {{r * .92, top}, {r * .8, top + cap * .06}, {r * .82, top + cap * .5}, {r * 1.15, y1 - ab}}, 12, shade(trim, .72));
  for (int row = 0; row < 2; row++) for (int i = 0; i < 8; i++) {   // two rows of leaves, their tips turned over
    const Fr s = spoke(x, z, heading + (i + row * .5) * M_PI / 4, r * .8); const double y = top + cap * (.05 + .0 * row), h = cap * (row ? .68 : .42), W = r * .34, L[5][3] = {{0, .02, 1}, {.45, .06, 1.1}, {.78, .16, .95}, {1, .36, .6}, {.88, .46, .25}};
    for (int k = 0; k < 4; k++) q4(m, s, {-W * L[k][2], y + h * L[k][0], r * L[k][1]}, {W * L[k][2], y + h * L[k][0], r * L[k][1]}, {W * L[k + 1][2], y + h * L[k + 1][0], r * L[k + 1][1]}, {-W * L[k + 1][2], y + h * L[k + 1][0], r * L[k + 1][1]}, k == 3 ? C{0, .3, 1} : C{0, -(L[k + 1][1] - L[k][1]) * r, h * (L[k + 1][0] - L[k][0])}, k % 2 ? shade(trim, .94) : trim);
  }
  for (int k = 0; k < 4; k++) { const Fr s = spoke(x, z, heading + M_PI / 4 + k * M_PI / 2, r * 1.1); for (int e = 0; e < 6; e++) { const double a = e * M_PI / 3, b = a + M_PI / 3, R = r * .24, cy = y1 - ab - R * .9; for (double q : {-1.0, 1.0}) q4(m, s, {q * .07 * r, cy, R * .7}, {q * .07 * r, cy + std::sin(a) * R, R * .7 + std::cos(a) * R}, {q * .07 * r, cy + std::sin(b) * R, R * .7 + std::cos(b) * R}, {q * .07 * r, cy, R * .7}, {q, 0, 0}, trim); q4(m, s, {-.07 * r, cy + std::sin(a) * R, R * .7 + std::cos(a) * R}, {.07 * r, cy + std::sin(a) * R, R * .7 + std::cos(a) * R}, {.07 * r, cy + std::sin(b) * R, R * .7 + std::cos(b) * R}, {-.07 * r, cy + std::sin(b) * R, R * .7 + std::cos(b) * R}, {0, std::sin((a + b) / 2), std::cos((a + b) / 2)}, trim); } }
}
/** the same column many times over */
struct Columns { MB part; double h; Columns(double H, double r, const Rgb& c, const Rgb& t, bool leafy, int n) : h(H) { fluted(part, 0, 0, 0, 0, H, r, c, t, leafy, n); } void put(MB& m, const Fr& f, double t, double y, double d) const { const V3 p = f.at(t, y, d); stamp(m, part, p[0], y, p[2], f.heading()); } };
/** a figure leaning by `lean` (radians, over its feet, along the wall), pressed flat by `flatten`: relief */
inline void relief(MB& m, const Fr& f, const MB& who, double t, double y, double d, double h, double lean, double flatten = .7) {
  const double c = std::cos(lean), s = std::sin(lean); const uint32_t b = (uint32_t)m.vertexCount();
  for (size_t i = 0; i < who.positions.size(); i += 3) { const double x = who.positions[i] * h, Y = who.positions[i + 1] * h, z = who.positions[i + 2] * h; const V3 p = f.at(t + x * c + Y * s, y - x * s + Y * c, d + z * flatten), n = f.dir(who.normals[i] * c + who.normals[i + 1] * s, -who.normals[i] * s + who.normals[i + 1] * c, who.normals[i + 2]); m.positions.insert(m.positions.end(), {p[0], p[1], p[2]}); m.normals.insert(m.normals.end(), {n[0], n[1], n[2]}); }
  m.uvs.insert(m.uvs.end(), who.uvs.begin(), who.uvs.end()); m.colors.insert(m.colors.end(), who.colors.begin(), who.colors.end()); const bool mirror = f.dir(1, 0, 0)[0] * f.dir(0, 0, 1)[2] - f.dir(1, 0, 0)[2] * f.dir(0, 0, 1)[0] < 0;
  for (size_t i = 0; i + 2 < who.indices.size(); i += 3) { m.indices.push_back(b + who.indices[i]); m.indices.push_back(b + who.indices[i + (mirror ? 2 : 1)]); m.indices.push_back(b + who.indices[i + (mirror ? 1 : 2)]); }
}
inline void disc(MB& m, const Fr& f, double t, double y, double d, double r, const Rgb& c, int n = 8, double thick = .06) { if (lv()) { if (r * 2 < sees() * 2) return; for (int i = 0; i < 6; i += 2) { auto P = [&](int j) { const double a = M_PI * j / 3; return C{t + std::cos(a) * r, y + std::sin(a) * r, d + thick * 1.3}; }; q4(m, f, {t, y, d + thick * 1.3}, P(i), P(i + 1), P(i + 2), {0, 0, 1}, c); } return; } for (int i = 0; i < n; i++) { const double a = 2 * M_PI * i / n, b = a + 2 * M_PI / n; q4(m, f, {t, y, d + thick * 1.6}, {t + std::cos(a) * r, y + std::sin(a) * r, d + thick}, {t + std::cos(b) * r, y + std::sin(b) * r, d + thick}, {t, y, d + thick * 1.6}, {0, 0, 1}, c); q4(m, f, {t + std::cos(a) * r, y + std::sin(a) * r, d}, {t + std::cos(b) * r, y + std::sin(b) * r, d}, {t + std::cos(b) * r, y + std::sin(b) * r, d + thick}, {t + std::cos(a) * r, y + std::sin(a) * r, d + thick}, {std::cos((a + b) / 2), std::sin((a + b) / 2), 0}, c); } }
inline void urn(MB& m, double x, double z, double y, double h, double r, const Rgb& c, int n = 12) { turned(m, x, z, {{r * .62, y}, {r * .62, y + h * .06}, {r * .3, y + h * .12}, {r * .34, y + h * .17}, {r * .85, y + h * .36}, {r, y + h * .58}, {r * .95, y + h * .68}, {r * .6, y + h * .76}, {r * .58, y + h * .8}, {r * .82, y + h * .84}, {r * .8, y + h * .88}, {r * .4, y + h * .95}, {0, y + h}}, n, c); }

// ---------------------------------------------------------------- City Hall
namespace ch {
constexpr double HX = 63.5, HZ = 48.9;
constexpr double B = 8, E0 = 21.6, E1 = 25.2, AT = 28.4;   // the base's top, the columns' head, the cornice's top, the attic's
constexpr Rgb ST{.785, .775, .745}, TR{.85, .84, .815}, RU{.755, .745, .715}, JT{.60, .59, .565}, GL{.17, .19, .215}, BL{.78, .76, .70}, SA{.36, .37, .36}, RL{.17, .21, .24}, GT{.84, .67, .25}, LD{.385, .415, .435}, LD2{.33, .355, .375}, DR{.15, .125, .10}, CU{.50, .58, .53}, CR{.70, .69, .655};
struct Kit { Columns loggia{E0 - B - .5, .66, ST, TR, false, 16}, porch{E0 - B - .5, .92, ST, TR, false, 20}, drum{12, .64, ST, TR, false, 14}; MB man[4]; int next = 0; double lead = surfaceTag("metal"); };

/** a tall window: glass, sashes, now and then a blind let down */
inline void light(MB& m, Kit& k, const Fr& f, double t, double w, double y, double h, double d, int cols = 2) {
  if (lv() == 2) return; if (lv()) flat(m, f, t - w / 2 - .2, t + w / 2 + .2, y - .5, y + h + .1, d - .01, GL); else flat(m, f, t - w / 2, t + w / 2, y, y + h, d, GL); const double e = .055; slab(m, f, t - w / 2, t + w / 2, y + h * .5 - e, y + h * .5 + e, d, d + .05, SA); for (int i = 0; i <= cols; i++) { const double u = t - w / 2 + w * i / cols; slab(m, f, u - e, u + e, y, y + h, d, d + .045, SA, 0, false); }
  const double b = rnd(k.next++, 9); if (b > .45) flat(m, f, t - w / 2 + e, t + w / 2 - e, y + h * (1 - (b - .35) * .8), y + h - e, d + .015, BL);
}
/** courses of banded stone between t0 and t1 */
inline void bands(MB& m, const Fr& f, double t0, double t1, double y0, double y1, double pitch = 1.02, double d = .10) { if (t1 - t0 < .05) return; if (lv()) { flat(m, f, t0, t1, y0, y1, d, shade(RU, .985)); return; } const int n = std::max(1, (int)std::lround((y1 - y0) / pitch)); const double h = (y1 - y0) / n; for (int i = 0; i < n; i++) slab(m, f, t0, t1, y0 + h * i + .055, y0 + h * (i + 1) - .055, 0, d, RU); flat(m, f, t0, t1, y0, y1, 0, JT); }
/** a head over a keystone */
inline void mask(MB& m, const Fr& f, double t, double y, double r) { if (lv()) return; limb(m, {{f.at(t, y - r, .16), .02, .02}, {f.at(t, y - r * .7, .2), r * .5, r * .42}, {f.at(t, y, .22), r * .68, r * .6}, {f.at(t, y + r * .6, .2), r * .7, r * .55}, {f.at(t, y + r, .16), r * .3, r * .3}}, 7, TR); }
/** the banded base with a window a bay */
inline void base(MB& m, Kit& k, const Fr& f, double t0, double t1, int n, double m0, double m1, bool windows = true) {
  const double s = (t1 - t0) / n, w = std::min(2.1, s * .52), y0 = 1.1, y1 = B - .75, sill = 2.2, h = 4.0;
  if (lv() == 2) { flat(m, f, t0, t1, 0, B, .1, shade(RU, .985)); if (windows && s >= 2.4) for (int i = 0; i < n; i++) { const double c = t0 + s * (i + .5); flat(m, f, c - w / 2, c + w / 2, sill, sill + h, .2, GL); } return; }
  course(m, f, t0, t1, 0, {{0, .28}, {.85, .28}, {1.0, .12}, {1.1, .12}, {1.1, 0}}, RU, m0, m1);
  for (int i = 0; i < n; i++) { const double a = t0 + s * i, c = a + s / 2; if (!windows || s < 2.4) { bands(m, f, a, a + s, y0, y1); continue; }
    bands(m, f, a, c - w / 2 - .02, y0, y1); bands(m, f, c + w / 2 + .02, a + s, y0, y1); bands(m, f, c - w / 2, c + w / 2, y0, lv() ? sill : sill - .15, 1.0); slab(m, f, c - w / 2 - .1, c + w / 2 + .1, sill - .15, sill, 0, .2, TR); bands(m, f, c - w / 2, c + w / 2, sill + h, y1, 1.05, .12);
    for (double q : {-1.0, 1.0}) q4(m, f, {c + q * w / 2, sill, .1}, {c + q * w / 2, sill + h, .1}, {c + q * w / 2, sill + h, -.5}, {c + q * w / 2, sill, -.5}, {-q, 0, 0}, RU); q4(m, f, {c - w / 2, sill + h, .1}, {c + w / 2, sill + h, .1}, {c + w / 2, sill + h, -.5}, {c - w / 2, sill + h, -.5}, {0, -1, 0}, RU);
    light(m, k, f, c, w, sill, h, -.5); slab(m, f, c - .26, c + .26, sill + h - .1, sill + h + 1.0, .05, .24, TR); mask(m, f, c, sill + h + .5, .32); }
  course(m, f, t0, t1, y1, {{0, 0}, {0, .14}, {.18, .2}, {.18, .1}, {.45, .1}, {.45, .3}, {.75, .34}, {.75, 0}}, TR, m0, m1);
}
/** a gilt and iron balcony front from a to b */
inline void rail(MB& m, const Fr& f, double a, double b, double y, double d, bool rich = false) {
  const double tag = surfaceTag("metal"), h = 1.05; if (lv() == 2 && !rich) return; if (lv()) { flat(m, f, a, b, y, y + h, d, rich ? Rgb{.54, .46, .24} : Rgb{.40, .37, .24}, tag); return; } slab(m, f, a, b, y + .04, y + .12, d - .03, d + .03, RL, tag); slab(m, f, a, b, y + h - .08, y + h, d - .04, d + .04, rich ? GT : RL, rich ? 0 : tag); const int n = std::max(2, (int)std::lround((b - a) / .62)); const double s = (b - a) / n;
  for (int i = 0; i <= n; i++) slab(m, f, a + s * i - .025, a + s * i + .025, y + .12, y + h - .08, d - .02, d + .02, RL, tag, false);
  for (int i = 0; i < n; i++) { disc(m, f, a + s * (i + .5), y + h * .5, d, .2, GT, 6, .03); if (rich) for (double q : {.24, .76}) disc(m, f, a + s * (i + .5), y + h * q, d, .1, GT, 5, .03); }
}
/** architrave, frieze with its wreaths, cornice, and the attic with its slots and its crest */
inline void head(MB& m, const Fr& f, double t0, double t1, int n, double m0, double m1, bool attic = true) {
  course(m, f, t0, t1, E0, {{0, -.0}, {0, .06}, {.42, .06}, {.42, .12}, {.9, .12}, {.9, .24}, {1.05, .24}, {1.05, .02}, {2.2, .02}, {2.2, .2}, {2.4, .24}, {2.4, .02}}, TR, m0, m1);
  const double s = (t1 - t0) / n; if (!lv()) for (int i = 0; i < n; i++) { disc(m, f, t0 + s * (i + .5), E0 + 1.63, .02, .42, TR, 10, .07); disc(m, f, t0 + s * (i + .5), E0 + 1.63, .09, .2, TR, 6, .07); if (i) for (double q : {-.32, 0.0, .32}) slab(m, f, t0 + s * i + q - .11, t0 + s * i + q + .11, E0 + 1.08, E0 + 2.18, .02, .1, TR, 0, false); }
  course(m, f, t0, t1, E0 + 2.4, {{0, 0}, {0, .1}, {.4, .1}, {.4, .9}, {.72, .95}, {.8, 1.1}, {1.2, 1.18}, {1.2, 0}}, TR, m0, m1); dentils(m, f, t0, t1, E0 + 2.44, .32, .42, .62, TR);
  q4(m, f, {t0, E1, 0}, {t1, E1, 0}, {t1, E1, -1.0}, {t0, E1, -1.0}, {0, 1, 0}, CR); if (!attic) return; const double d = -.9; const Fr g = f.move(0, d); const double a = t0 - m0 * d, b = t1 + m1 * d;   // (set back: it is shorter where the wall turns an outer corner)
  flat(m, g, a, b, E1, AT, 0, ST); course(m, g, a, b, E1, {{0, 0}, {0, .16}, {.35, .16}, {.45, 0}}, ST, m0, m1); const double p = (b - a) / n; if (!lv()) for (int i = 0; i < n; i++) for (int j = 0; j < 4; j++) { const double c = a + p * i + p * (.2 + j * .2); flat(m, g, c - p * .045, c + p * .045, E1 + .8, E1 + 1.7, .012, SA); }
  course(m, g, a, b, AT - 1.05, {{0, 0}, {0, .28}, {.28, .34}, {.28, .06}, {1.0, .06}, {1.05, .14}, {1.15, .14}, {1.15, -.3}}, TR, m0, m1); if (lv()) return; const int c = std::max(2, (int)std::lround((b - a) / .9)); for (int i = 0; i < c; i++) disc(m, g, a + (b - a) * (i + .5) / c, AT - .42, .06, .26, TR, 6, .05);
}
/** the storeys over the base: a loggia with columns at `at` (their plane 1 m in), or, with none, a wall of pilasters */
inline void storeys(MB& m, Kit& k, const Fr& f, double t0, double t1, int n, const std::vector<double>& at, const Columns& cs, double inset, double deep, bool rails = true, double edge = 0) {
  const double s = (t1 - t0 - 2 * edge) / n; const Fr g = f.move(0, -deep); if (edge > 0) { flat(m, g, t0, t0 + edge, B, E0, 0, ST); flat(m, g, t1 - edge, t1, B, E0, 0, ST); }
  if (lv() == 2) { flat(m, g, t0 + edge, t1 - edge, B, E0, 0, ST); for (int i = 0; i < n; i++) { const double c = t0 + edge + s * (i + .5), w = std::min(edge > 0 ? 2.3 : 1.75, s * .46) / 2; flat(m, g, c - w, c + w, B + .75, B + 5.35, .1, GL); flat(m, g, c - w, c + w, B + 7.6, B + 11, .1, GL); } } else
  for (int i = 0; i < n; i++) { const double a = t0 + edge + s * i, c = a + s / 2, w = std::min(edge > 0 ? 2.3 : 1.75, s * .46); const Op lo{c, w, B + .75, 4.6, false}, hi{c, w, B + 7.6, 3.4, false};
    bay(m, g, a, a + s, B, B + 6.6, lo, ST, nullptr, .4); bay(m, g, a, a + s, B + 6.6, E0, hi, ST, nullptr, .4); light(m, k, g, c, w, lo.sill, lo.h, -.4); light(m, k, g, c, w, hi.sill, hi.h, -.4); frame(m, g, lo, .22, .09, TR, 1); frame(m, g, hi, .2, .08, TR); slab(m, g, c - w * .5, c + w * .5, B + 6.35, B + 6.95, 0, .08, TR); }
  if (deep > .1) { q4(m, f, {t0, B, 0}, {t1, B, 0}, {t1, B, -deep}, {t0, B, -deep}, {0, 1, 0}, ST); q4(m, f, {t0, E0, 0}, {t1, E0, 0}, {t1, E0, -deep}, {t0, E0, -deep}, {0, -1, 0}, CR); if (edge == 0) for (int e = 0; e < 2; e++) { const double t = e ? t1 : t0; q4(m, f, {t, B, 0}, {t, E0, 0}, {t, E0, -deep}, {t, B, -deep}, {e ? -1.0 : 1.0, 0, 0}, ST); } }
  for (size_t i = 0; i < at.size(); i++) { slab(m, f, at[i] - .98, at[i] + .98, B, B + .5, -inset * 2, .04, TR, 0, false); cs.put(m, f, at[i], B + .5, -inset); if (rails && i + 1 < at.size() && at[i + 1] - at[i] > 2.4) rail(m, f, at[i] + .98, at[i + 1] - .98, B, -.25); }
  if (at.empty()) for (int i = 0; i <= n; i++) { const double t = std::clamp(t0 + s * i, t0 + .5, t1 - .5); pilaster(m, f, t, B, E0, 1.0, .22, TR); if (i < n) rail(m, f, t0 + s * i + .8, t0 + s * (i + 1) - .8, B, .22); }
}
/** a plain stretch where the building turns a corner */
inline void corner(MB& m, const Fr& f, double t0, double t1, double m0, double m1) {
  if (lv() == 2) { flat(m, f, t0, t1, 0, B, .1, shade(RU, .985)); if (t1 - t0 < 4.5) { flat(m, f, t0, t1, B, AT, 0, ST); return; } flat(m, f, t0, t1, B, E0, 0, ST); head(m, f, t0, t1, 1, m0, m1); return; }
  bands(m, f, t0, t1, 1.1, B - .75); course(m, f, t0, t1, 0, {{0, .28}, {.85, .28}, {1.0, .12}, {1.1, .12}, {1.1, 0}}, RU, m0, m1); course(m, f, t0, t1, B - .75, {{0, 0}, {0, .14}, {.18, .2}, {.18, .1}, {.45, .1}, {.45, .3}, {.75, .34}, {.75, 0}}, TR, m0, m1);
  flat(m, f, t0, t1, B, E0, 0, ST); if (t1 - t0 > 2) slab(m, f, t0 + .5, t1 - .5, B + 1.2, E0 - 1.4, 0, .1, ST); head(m, f, t0, t1, 1, m0, m1);
}
/** the carved gable of a portico, or (small) of an end pavilion: moulded rakes, modillions, figures */
inline void gable(MB& m, Kit& k, const Fr& f, double hw, double y, double h, int figures) {
  pedi(m, f, -hw, hw, y, h, 1.0, TR, false, .1); if (!lv()) for (double q : {-1.0, 1.0}) { const int n = (int)(hw / .7); for (int i = 1; i < n; i++) { const double u = q * (hw - 1.1) * i / n, v = y + h - .62 - (h - .3) * std::fabs(u) / hw; if (v > y + .3) slab(m, f, u - .16, u + .16, v, v + .26, .1, .62, TR); } }
  if (lv() != 2) for (int i = 0; i < figures; i++) { const double u = figures > 1 ? -1 + 2.0 * i / (figures - 1) : 0, t = u * hw * .74, H = std::max(.7, (h - .95) * (1 - std::fabs(u) * .86)); relief(m, f, k.man[i % 4], t, y + .02, .42, std::min(H, h * .78), u * .62, .8); }
  if (figures > 3) disc(m, f, 0, y + h * .3, .16, h * .2, TR, 12, .2); else disc(m, f, 0, y + h * .36, .1, h * .2, TR, 10, .16);
}
struct Planes { double flank, pav, mid, porch; };
/** one long front, whole */
inline void front(MB& m, Kit& k, Face side, const Planes& p) {
  auto F = [&](double d) { return face(side, side == Face::mz ? -d : d); }; const Fr fl = F(p.flank), pv = F(p.pav), md = F(p.mid), po = F(p.porch); const double D = LOGGIA_DEEP;
  for (double s : {-1.0, 1.0}) {
    auto T = [&](double a, double b) { return s > 0 ? std::pair<double, double>{a, b} : std::pair<double, double>{-b, -a}; }; auto M = [&](double in, double out) { return s > 0 ? std::pair<double, double>{in, out} : std::pair<double, double>{out, in}; };
    { const auto t = T(15.5, 48.1); const auto c = M(-1, -1); std::vector<double> at; for (int i = 0; i <= 8; i++) at.push_back(t.first + .85 + (t.second - t.first - 1.7) * i / 8); base(m, k, fl, t.first, t.second, 8, c.first, c.second); storeys(m, k, fl, t.first + .85, t.second - .85, 8, at, k.loggia, .85, D); for (double e : {t.first, t.second - .85}) flat(m, fl, e, e + .85, B, E0, 0, ST); head(m, fl, t.first, t.second, 8, c.first, c.second); }
    { const auto t = T(48.1, 60.3); const auto c = M(1, 1); const double x = (t.first + t.second) / 2; const Fr g = pv.move(x, 0); base(m, k, g, -6.1, 6.1, 3, c.first, c.second); flat(m, g, -6.1, -5.2, B, E0, 0, ST); flat(m, g, 5.2, 6.1, B, E0, 0, ST); storeys(m, k, g, -5.2, 5.2, 3, {-4.4, -2.7, 2.7, 4.4}, k.loggia, .85, D); head(m, g, -6.1, 6.1, 3, c.first, c.second, false);
      gable(m, k, g.move(0, .2), 6.6, E1, 2.6, 3); flat(m, g.move(0, -.9), -6.1, 6.1, E1, AT, 0, ST); course(m, g.move(0, -.9), -6.1, 6.1, AT - .8, cornice(.8, .4), TR, 1, 1);
      const double back = p.pav - p.flank; const Fr sd{g.at(-s * 6.1, 0, -back / 2)[0], g.at(-s * 6.1, 0, -back / 2)[2], g.dir(-s, 0, 0)[0], g.dir(-s, 0, 0)[2]}; flat(m, sd, -back / 2 - .01, back / 2, 0, E1, 0, ST); }
  }
  // the middle: the block, and the portico standing out of it
  for (double s : {-1.0, 1.0}) { const Fr g = md.move(s * 13.9, 0); base(m, k, g, -1.7, 1.7, 1, s < 0 ? 1 : 0, s > 0 ? 1 : 0, false); flat(m, g, -1.7, 1.7, B, E0, 0, ST); pilaster(m, g, 0, B, E0, 1.7, .25, TR); head(m, g, -1.7, 1.7, 1, s < 0 ? 1 : 0, s > 0 ? 1 : 0, false);
    const double e = p.mid - p.flank; const Fr sd{md.at(s * 15.5, 0, -e / 2)[0], md.at(s * 15.5, 0, -e / 2)[2], md.dir(s, 0, 0)[0], md.dir(s, 0, 0)[2]}; flat(m, sd, -e / 2 - .01, e / 2, 0, E1, 0, ST);
    const double q = p.porch - p.mid; const Fr se{po.at(s * 12.2, 0, -q / 2)[0], po.at(s * 12.2, 0, -q / 2)[2], po.dir(s, 0, 0)[0], po.dir(s, 0, 0)[2]}; const bool fw = se.tx() * po.nx + se.tz() * po.nz > 0; base(m, k, se, -q / 2, q / 2, 1, fw ? -1 : 1, fw ? 1 : -1, false); head(m, se, -q / 2, q / 2, 1, fw ? -1 : 1, fw ? 1 : -1, false); slab(m, se, -q / 2, q / 2, B, B + .5, -1.9, .04, TR); }
  { const double w = 3.4, sp = 5.3, h = 6.0, y0 = .9, y1 = B - .75; for (int i = -1; i <= 1; i++) { const Op o{i * sp, w, y0, h}; bay(m, po, i * sp - sp / 2, i * sp + sp / 2, 0, y1, o, RU, &DR, 1.3); archi(m, po, i * sp, y0 + h - w / 2, w / 2, w / 2 + .55, .16, TR, true, 12); mask(m, po, i * sp, y0 + h + .25, .42);
      for (double q : {-1.0, 1.0}) bands(m, po.move(0, .01), i * sp + q * (sp / 2 + w / 2 + .1) / 2 - .4, i * sp + q * (sp / 2 + w / 2 + .1) / 2 + .4, 1.1, y0 + h - w / 2 - .2);
      const Fr g = po.move(i * sp, -1.28); for (double q : {-1.0, 0.0, 1.0}) slab(m, g, q * w * .3 - .5, q * w * .3 + .5, y0 + .1, y0 + 3.1, 0, .05, RL, surfaceTag("metal")); slab(m, g, -w / 2, w / 2, y0 + 3.3, y0 + 3.6, 0, .16, GT); for (int j = 1; j < 8; j++) { const double a = M_PI * j / 8; q4(m, g, {std::cos(a) * .4 - .04, y0 + 4.3 + std::sin(a) * .4, .05}, {std::cos(a) * .4 + .04, y0 + 4.3 + std::sin(a) * .4, .05}, {std::cos(a) * 1.55 + .04, y0 + 4.3 + std::sin(a) * 1.55, .05}, {std::cos(a) * 1.55 - .04, y0 + 4.3 + std::sin(a) * 1.55, .05}, {0, 0, 1}, GT); } disc(m, g, 0, y0 + 4.3, .02, .5, GT, 10, .08); }
    for (double s : {-1.0, 1.0}) { const double a = s > 0 ? sp * 1.5 : -12.2, b = s > 0 ? 12.2 : -sp * 1.5; bands(m, po, a, b, 1.1, y1); } if (lv() == 2) flat(m, po, -12.2, 12.2, y1, B, .2, TR); course(m, po, -12.2, 12.2, y1, {{0, 0}, {0, .14}, {.18, .2}, {.18, .1}, {.45, .1}, {.45, .3}, {.75, .34}, {.75, 0}}, TR, 1, 1);
    slab(m, po, -8.4, 8.4, B - .5, B, 0, 1.5, TR); for (double t : {-7.95, -2.65, 2.65, 7.95}) { course(m, po.move(t, 0), -.4, .4, B - 2.3, {{0, 0}, {.2, .35}, {.9, .5}, {1.4, .95}, {1.8, 1.35}, {1.8, 0}}, TR); relief(m, po, k.man[1], t, 3.4, .45, 2.5, 0, .9); } rail(m, po, -8.4, 8.4, B, 1.42, true);
    for (int i = 0; i < 6; i += lv() == 2 ? 5 : 1) slab(m, po, -8.6, 8.6, 0, .9 - .15 * i, .38 * i, .38 * (i + 1), CR); for (double s : {-1.0, 1.0}) { slab(m, po, s * 9.4 - .8, s * 9.4 + .8, 0, 1.25, 0, 2.6, ST); const V3 l = po.at(s * 9.4, 0, 1.6); turned(m, l[0], l[2], {{.42, 1.25}, {.5, 1.5}, {.14, 1.8}, {.1, 3.9}, {.2, 4.1}, {.1, 4.3}}, 8, RL, k.lead); turned(m, l[0], l[2], {{.16, 4.3}, {.36, 4.6}, {.36, 5.2}, {.1, 5.6}, {.02, 6.0}}, 8, GT); } }
  storeys(m, k, po, -12.2, 12.2, 3, {-11.1, -9.0, -3.1, 3.1, 9.0, 11.1}, k.porch, 1.1, p.porch - p.mid, false, 3.1); for (double s : {-1.0, 0.0, 1.0}) { const Fr g = po.move(s * 6.07, -(p.porch - p.mid)); disc(m, g, 0, B + 12.3, 0, .8, TR, 12, .14); disc(m, g, 0, B + 12.3, .1, .52, CR, 10, .12); }
  head(m, po, -12.2, 12.2, 6, 1, 1, false); gable(m, k, po.move(0, .2), 13.3, E1, 5.4, 9);
  { const double y = E1, a = 13.3, r = y + 5.4; const Fr g = po; for (double s : {-1.0, 1.0}) q4(m, g, {s * a, y, .2}, {0, r, .2}, {0, r, -(p.porch - 19)}, {s * a, y, -(p.porch - 19)}, {s * 5.4, a, 0}, CU, surfaceTag("copper")); }
  { const Fr g = md.move(0, -1.2); flat(m, g, -15.5, 15.5, E1, AT + .6, 0, ST); course(m, g, -15.5, 15.5, AT - .3, cornice(.9, .5), TR, 1, 1); for (double s : {-1.0, 1.0}) { const Fr sd{g.at(s * 15.5, 0, -6)[0], g.at(s * 15.5, 0, -6)[2], g.dir(s, 0, 0)[0], g.dir(s, 0, 0)[2]}; const bool fw = sd.tx() * g.nx + sd.tz() * g.nz > 0; flat(m, sd, fw ? -10 : -6, fw ? 6 : 10, E1, AT + .6, 0, ST); course(m, sd, fw ? -10 : -6, fw ? 6 : 10, AT - .3, cornice(.9, .5), TR, fw ? 0 : 1, fw ? 1 : 0); } q4(m, g, {-15.5, AT + .6, 0}, {15.5, AT + .6, 0}, {15.5, AT + .6, -16}, {-15.5, AT + .6, -16}, {0, 1, 0}, CR); q4(m, g, {-15.5, E1, -16}, {15.5, E1, -16}, {15.5, AT + .6, -16}, {-15.5, AT + .6, -16}, {0, 0, -1}, ST); }
}
/** the short sides */
inline void flankSide(MB& m, Kit& k, double s) {
  auto run = [&](double plane, double z0, double z1) { const Fr f = face(s > 0 ? Face::px : Face::mx, s * plane); return f.move(s * (z0 + z1) / 2, 0); };
  for (int e = 0; e < 2; e++) { const double z0 = e ? 20.6 : -42.2, z1 = e ? 38 : -24.2, h = (z1 - z0) / 2; const Fr f = run(63.5, z0, z1); base(m, k, f, -h, h, 5, 1, 1); flat(m, f, -h, -h + 1, B, E0, 0, ST); flat(m, f, h - 1, h, B, E0, 0, ST); storeys(m, k, f, -h + 1, h - 1, 5, {-h + 1.7, -h + 3.5, -2.0, 2.0, h - 3.5, h - 1.7}, k.loggia, .85, LOGGIA_DEEP); head(m, f, -h, h, 5, 1, 1);
    for (double q : {z0, z1}) { const double n = q == z0 ? -1 : 1, x0 = (q == -42.2 || q == 38) ? 60.3 : 61.35; Fr g{s * (x0 + 63.5) / 2, q, 0, n}; const double w = (63.5 - x0) / 2; if (x0 < 61) corner(m, g, -w, w, g.tx() * s > 0 ? -1 : 1, g.tx() * s > 0 ? 1 : -1); else { flat(m, g, -w, w, 0, AT, 0, ST); } } }
  { const Fr f = run(61.35, -24.2, 20.6); const double h = 22.4; base(m, k, f, -h, h, 11, -1, -1); storeys(m, k, f, -h, h, 11, {}, k.loggia, 0, 0); head(m, f, -h, h, 11, -1, -1); }
  // the returns of the end pavilions, x 60.3
  for (int e = 0; e < 2; e++) { const double z0 = e ? 38 : -46.3, z1 = e ? 42.3 : -42.2; const Fr f = run(60.3, z0, z1); const double h = (z1 - z0) / 2; const bool outer1 = (e == 1) == (s > 0); corner(m, f, -h, h, outer1 ? -1 : 1, outer1 ? 1 : -1); }
}
inline std::array<double, 2> domeAt(double u) { const double th = u * 80.4 * M_PI / 180; return {16 * std::pow(std::cos(th), .8), 58 + 15 * std::sin(th)}; }
/** podium, drum, attic, dome and lantern */
inline void dome(MB& m, Kit& k) {
  const int N = 16; const double S = M_PI / N;
  for (int e = 0; e < 4; e++) { const Fr f = spoke(0, 0, e * M_PI / 2, 20.6); flat(m, f, -20.6, 20.6, E1, 32.4, 0, ST); for (int i = 0; i < 4; i++) slab(m, f, -20.6, 20.6, 28.9 + i * .85 + .05, 28.9 + (i + 1) * .85 - .05, 0, .09, ST); course(m, f, -20.6, 20.6, 32.4, cornice(.9, .6), TR, 1, 1); q4(m, f, {-20.6, 33.3, 0}, {20.6, 33.3, 0}, {0, 33.3, -20.6}, {0, 33.3, -20.6}, {0, 1, 0}, CR); }
  for (int i = 0; i < 4; i++) { const double a = M_PI / 4 + i * M_PI / 2; urn(m, std::sin(a) * 26.6, std::cos(a) * 26.6, 33.3, 3.2, 1.0, TR); }
  if (lv() == 2) turned_(m, 0, 0, {{20.4, 33.3}, {19.7, 39.2}, {16.4, 39.2}}, 20, ST, 0, 0, true); else turned(m, 0, 0, {{20.4, 33.3}, {20.4, 34.3}, {20.0, 34.4}, {20.0, 35.4}, {19.6, 35.5}, {19.6, 38.7}, {19.75, 38.8}, {19.75, 39.2}, {16.4, 39.2}}, 48, ST); 
  for (int i = 0; i < N; i++) {
    const double a = M_PI + 2 * S * i, R = 16.6, hw = R * std::tan(S); const Fr f = spoke(0, 0, a, R), g = spoke(0, 0, a + S, R * 1.0);
    const Op o{0, 2.3, 41.2, 6.0, false}; bay(m, f, -hw, hw, 39.2, 51.2, o, ST, nullptr, .6); light(m, k, f, 0, 2.3, 41.2, 6.0, -.6, 3); frame(m, f, o, .3, .16, TR); slab(m, f, -1.7, 1.7, 47.5, 47.75, 0, .5, TR); pedi(m, f, -1.8, 1.8, 47.9, 1.1, .5, TR, false, .1); slab(m, f, -1.35, 1.35, 39.9, 40.7, 0, .14, TR); slab(m, f, -1.2, 1.2, 49.5, 50.6, 0, .12, TR);
    slab(m, g, -1.95, 1.95, 39.2, 51.2, -.6, .75, ST, 0, false); if (lv() == 2) { flat(m, g, -4.0, 4.0, 37.4, 39.2, 3.0, TR); q4(m, g, {-3.4, 39.2, 0}, {3.4, 39.2, 0}, {4.0, 39.2, 3}, {-4.0, 39.2, 3}, {0, 1, 0}, TR); slab(m, g, -2.4, 2.4, 51.2, 54.2, 0, 3.0, TR); for (double q : {-1.12, 1.12}) k.drum.put(m, g, q, 39.2, 2.0); } else for (double q : {-1.12, 1.12}) { slab(m, g, q - .92, q + .92, 37.4, 39.2, .4, 3.0, TR); k.drum.put(m, g, q, 39.2, 2.0); }
    // the entablature steps out over each pair
    if (lv() != 2) { slab(m, g, -2.05, 2.05, 51.2, 52.9, 0, 2.75, TR); course(m, g.move(0, 2.75), -2.05, 2.05, 52.9, cornice(1.3, .6), TR, 1, 1); for (double q : {-1.0, 1.0}) { Fr e{g.at(q * 2.05, 0, 1.4)[0], g.at(q * 2.05, 0, 1.4)[2], g.dir(q, 0, 0)[0], g.dir(q, 0, 0)[2]}; course(m, e, -1.4, 1.35, 52.9, cornice(1.3, .6), TR, q > 0 ? -.4 : 1, q > 0 ? 1 : -.4); } q4(m, g, {-2.6, 54.2, 0}, {2.6, 54.2, 0}, {2.6, 54.2, 3.3}, {-2.6, 54.2, 3.3}, {0, 1, 0}, CR); }
    if (lv() == 2) { const Fr b = spoke(0, 0, a + S, 16.4); slab(m, b, -.75, .75, 54.2, 58.3, 0, 2.2, ST); continue; }
    // the attic: a scroll buttress and an urn over each pair, a garlanded panel between
    const Fr b = spoke(0, 0, a + S, 16.4), c = spoke(0, 0, a, 16.5); const double S0[6][2] = {{54.2, 3.0}, {55.0, 3.0}, {55.6, 2.1}, {57.2, 1.6}, {58.3, 1.5}, {58.3, 0}}; for (int j = 0; j < 5; j++) { q4(m, b, {-.75, S0[j][0], S0[j][1]}, {.75, S0[j][0], S0[j][1]}, {.75, S0[j + 1][0], S0[j + 1][1]}, {-.75, S0[j + 1][0], S0[j + 1][1]}, {0, S0[j][1] - S0[j + 1][1], S0[j + 1][0] - S0[j][0]}, TR); for (double q : {-1.0, 1.0}) q4(m, b, {q * .75, S0[j][0], 0}, {q * .75, S0[j][0], S0[j][1]}, {q * .75, S0[j + 1][0], S0[j + 1][1]}, {q * .75, S0[j + 1][0], 0}, {q, 0, 0}, ST); }
    { const V3 p = b.at(0, 0, 2.0); urn(m, p[0], p[2], 55.4, 3.9, .72, TR, 10); }
    slab(m, c, -1.9, 1.9, 55.1, 57.4, 0, .12, TR); for (int j = 0; j < 5; j++) { const double u = -1 + j * .5; disc(m, c, u * 1.45, 56.8 - (1 - u * u) * .8, .12, .3, TR, 7, .16); }
  }
  if (lv() == 2) turned_(m, 0, 0, {{17.9, 51.2}, {18.8, 54.2}, {16.7, 54.3}, {16.9, 58.5}}, 16, ST, 0, 0, true); else turned(m, 0, 0, {{17.9, 51.2}, {17.9, 52.9}, {18.1, 53.0}, {18.1, 53.5}, {18.8, 53.6}, {18.8, 54.2}, {16.7, 54.2}, {16.7, 57.6}, {17.0, 57.7}, {17.3, 58.0}, {17.3, 58.4}, {16.1, 58.5}}, 48, ST); if (lv() != 2) { const int n = lv() ? 16 : 48; for (int i = 0; i < n; i++) { const double a = 2 * M_PI * i / n, b = a + 2 * M_PI / n; m.quad({{{std::sin(a) * 16.4, 51.2, std::cos(a) * 16.4}, {std::sin(b) * 16.4, 51.2, std::cos(b) * 16.4}, {std::sin(b) * 17.9, 51.2, std::cos(b) * 17.9}, {std::sin(a) * 17.9, 51.2, std::cos(a) * 17.9}}}, {0, -1, 0}, UVQ, CR, 0); } }
  // the dome: lead, its seams, sixteen pairs of gilt ribs, medallions and little dormers in gilt between
  const int R = 16; Prof pr; for (int i = 0; i <= R; i += lv() ? 4 : 1) { const auto q = domeAt((double)i / R); pr.push_back({q[0], q[1] + .3}); } turned(m, 0, 0, pr, lv() ? 32 >> (lv() - 1) : 64, LD, k.lead, lv() == 2 ? M_PI + S : 0); if (lv() == 2) turned_(m, 0, 0, {{16.6, 58.2}, {16.2, 59.1}}, 16, GT, 0, 0, true); else turned(m, 0, 0, {{16.35, 58.3}, {16.35, 58.95}, {16.0, 59.1}}, 48, GT);
  auto strip = [&](double a, double off, double hw, int i0, int i1, double lift, const Rgb& c, double tag) { const int st = lv() ? 4 : 1; for (int i = i0; i < i1; i += st) { const auto p = domeAt((double)i / R), q = domeAt((double)(i + st) / R); const Fr f = spoke(0, 0, a, 0); const double ny = p[0] - q[0], nd = q[1] - p[1], l = std::hypot(ny, nd), ly = ny / l * lift, ld = nd / l * lift, w0 = std::min(1.0, p[0] / 9), w1 = std::min(1.0, q[0] / 9), o0 = off * p[0] / 16, o1 = off * q[0] / 16;
    const C A{o0 - hw * w0, p[1] + .3, p[0]}, Bb{o0 + hw * w0, p[1] + .3, p[0]}, Cc{o1 + hw * w1, q[1] + .3, q[0]}, D{o1 - hw * w1, q[1] + .3, q[0]}; auto up = [&](C v) { return C{v.t, v.y + ly, v.d + ld}; }; q4(m, f, up(A), up(Bb), up(Cc), up(D), {0, ny, nd}, c, tag); if (lv()) continue; q4(m, f, A, D, up(D), up(A), {-1, 0, 0}, c, tag); q4(m, f, Bb, Cc, up(Cc), up(Bb), {1, 0, 0}, c, tag); } };
  for (int i = 0; i < N; i++) { const double a = M_PI + 2 * S * i, b = a + S; if (lv()) { strip(b, 0, .72, 0, R, .16, Rgb{.62, .54, .30}, 0); if (lv() == 1) for (double q : {-.55, .55}) strip(b, q, .15, 0, R, .22, GT, 0); } if (!lv()) for (double q : {-.55, .55}) strip(b, q, .15, 0, R, .16, GT, 0); if (!lv()) strip(b, 0, .42, 0, R, .08, LD2, k.lead); if (!lv()) for (double q : {-1.25, 1.25}) strip(a, q, .05, 0, R - 2, .07, LD2, k.lead);
    for (int j = 0; j < 3; j++) { const double u = j == 0 ? .2 : j == 1 ? .5 : .72, rr = j == 0 ? .5 : j == 1 ? .62 : .42; const auto p = domeAt(u); const double th = u * 80.4 * M_PI / 180; const Fr f = spoke(0, 0, a, 0); auto P = [&](double c, double s, double l) { return C{c, p[1] + .3 + s * std::cos(th) + l * std::sin(th), p[0] - s * std::sin(th) + l * std::cos(th)}; }; if (lv()) { const double r = rr * .8; if (lv() == 1 || j == 1) { q4(m, f, P(-r, -r, .25), P(r, -r, .25), P(r, r, .25), P(-r, r, .25), {0, std::sin(th), std::cos(th)}, GT); } continue; } for (int e = 0; e < 10; e++) { const double x = 2 * M_PI * e / 10, y = x + 2 * M_PI / 10; q4(m, f, P(std::cos(x) * rr, std::sin(x) * rr, .02), P(std::cos(y) * rr, std::sin(y) * rr, .02), P(std::cos(y) * rr * .7, std::sin(y) * rr * .7, .28), P(std::cos(x) * rr * .7, std::sin(x) * rr * .7, .28), {std::cos((x + y) / 2) * .5, std::sin(th), std::cos(th)}, GT); q4(m, f, P(0, 0, .24), P(std::cos(x) * rr * .7, std::sin(x) * rr * .7, .28), P(std::cos(y) * rr * .7, std::sin(y) * rr * .7, .28), P(0, 0, .24), {0, std::sin(th), std::cos(th)}, j == 1 ? DR : GT); } } }
  // the lantern: a gilt gallery, columns and scrolls, the spire
  const double y = 72.79 + .3, rt = domeAt(1)[0]; turned(m, 0, 0, {{rt, y}, {rt + .6, y + .1}, {rt + .6, y + .45}, {rt - .3, y + .5}}, 32, GT); for (int i = 0; i < 16; i++) { const Fr f = spoke(0, 0, 2 * S * i, rt + .35); const double w = (rt + .35) * std::tan(S); slab(m, f, -w, w, y + 1.35, y + 1.5, -.08, .08, GT); for (double q : {-.6, 0.0, .6}) slab(m, f, q * w - .05, q * w + .05, y + .5, y + 1.35, -.05, .05, GT, 0, false); }
  if (lv() == 2) { const double l = 74.9; turned_(m, 0, 0, {{3.5, y + .45}, {3.3, l}, {2.7, l + .1}, {2.7, l + 5.5}, {3.8, l + 6.4}, {2.8, l + 7}}, 8, Rgb{.66, .54, .24}, 0, 0, true); turned_(m, 0, 0, {{2.6, l + 7}, {1.1, l + 10}, {.9, l + 11}, {.1, l + 19}}, 6, LD2, k.lead, 0, true); return; }
  const double ly = 74.9; turned(m, 0, 0, {{3.5, y + .45}, {3.5, ly}, {2.1, ly}, {2.1, ly + 5.5}}, 16, LD, k.lead);
  for (int i = 0; i < 8; i++) { const double a = S * 2 * i * 2 + M_PI / 8; for (double q : {-.32, .32}) { const V3 p = spoke(0, 0, a, 2.9).at(q, 0, 0); turned(m, p[0], p[2], {{.3, ly}, {.3, ly + .25}, {.2, ly + .35}, {.17, ly + 4.7}, {.32, ly + 5.5}}, 7, GT); } const Fr f = spoke(0, 0, a + M_PI / 8, 2.12); flat(m, f, -.5, .5, ly + .7, ly + 4.4, 0, DR); archi(m, f, 0, ly + 4.2, .5, .68, .1, GT, false, 5); const V3 u = spoke(0, 0, a, 3.35).at(0, 0, 0); urn(m, u[0], u[2], ly + 7, 1.7, .36, GT, 7); }
  turned(m, 0, 0, {{3.3, ly + 5.5}, {3.3, ly + 6.1}, {3.9, ly + 6.4}, {3.9, ly + 6.8}, {3.0, ly + 7.0}}, 24, GT); turned(m, 0, 0, {{2.6, ly + 7}, {2.5, ly + 7.6}, {1.7, ly + 8.6}, {1.1, ly + 9.4}, {1.0, ly + 10}}, 16, LD2, k.lead); for (int i = 0; i < 8; i++) { const Fr f = spoke(0, 0, i * M_PI / 4, 0); limb(m, {{f.at(0, ly + 7, 2.7), .12, .12}, {f.at(0, ly + 8.2, 2.3), .16, .16}, {f.at(0, ly + 9.2, 1.35), .12, .12}, {f.at(0, ly + 10, 1.1), .05, .05}}, 5, GT); }
  turned(m, 0, 0, {{1.1, ly + 10}, {1.25, ly + 10.4}, {1.0, ly + 11}}, 10, GT); turned(m, 0, 0, {{.9, ly + 11}, {.55, ly + 13.6}, {.16, ly + 17}}, 8, LD2, k.lead); turned(m, 0, 0, {{.16, ly + 17}, {.4, ly + 17.5}, {.42, ly + 18}, {.16, ly + 18.5}, {.3, ly + 18.8}, {.02, ly + 19.2}}, 8, GT);
}
inline void draw(MB& m) {
  Kit k; for (int i = 0; i < 4; i++) k.man[(size_t)i] = person(i, TR);
  front(m, k, Face::mz, {45.05, 46.3, 46.2, 48.9}); front(m, k, Face::pz, {41.1, 42.3, 43.15, 48.9}); for (double s : {-1.0, 1.0}) flankSide(m, k, s);
  m.quad({{{-60, AT - .9, -44}, {60, AT - .9, -44}, {60, AT - .9, 40}, {-60, AT - .9, 40}}}, {0, 1, 0}, UVQ, CR, 0); for (double s : {-1.0, 1.0}) { m.quad({{{s * 59.9, AT - .9, -41}, {s * 62.6, AT - .9, -41}, {s * 62.6, AT - .9, 37}, {s * 59.9, AT - .9, 37}}}, {0, 1, 0}, UVQ, CR, 0); const double a = s > 0 ? 24 : -57, b = s > 0 ? 57 : -24; slopes(m, a, b, -38, -26, AT - .9, AT + 2.2, 5, 5, 5, 5, CU, surfaceTag("copper")); slopes(m, a, b, 22, 34, AT - .9, AT + 2.2, 5, 5, 5, 5, CU, surfaceTag("copper")); }
  dome(m, k);
}
}  // namespace ch

// ---------------------------------------------------------------- the Palace of Fine Arts, the rotunda
namespace pf {
constexpr double P1 = 5.0, C1 = 26.6, F1 = 31.2, A1 = 40.4;   // the pedestals' top, the columns' head, the cornice's top, the attic's
constexpr Rgb ST{.785, .70, .555}, TR{.83, .75, .605}, RO{.735, .525, .462}, IN{.60, .505, .385}, CF{.40, .31, .235}, CP{.72, .64, .50}, DM{.83, .77, .66};
struct Kit { Columns out{C1 - P1, 1.02, RO, TR, true, 20}, in{16.4, .72, IN, IN, true, 14}; MB man[4], horse; };

/** one of the carved panels: men, women and horses struggling along the wall */
inline void panel(MB& m, Kit& k, const Fr& f, double hw, double y0, double y1, int seed) {
  flat(m, f, -hw, hw, y0, y1, -.35, shade(ST, .86)); for (double q : {-1.0, 1.0}) q4(m, f, {q * hw, y0, 0}, {q * hw, y1, 0}, {q * hw, y1, -.35}, {q * hw, y0, -.35}, {-q, 0, 0}, TR); q4(m, f, {-hw, y0, 0}, {hw, y0, 0}, {hw, y0, -.35}, {-hw, y0, -.35}, {0, 1, 0}, TR); q4(m, f, {-hw, y1, 0}, {hw, y1, 0}, {hw, y1, -.35}, {-hw, y1, -.35}, {0, -1, 0}, TR);
  const int n = 7; const double h = y1 - y0; for (int i = 0; i < n; i++) { const double u = -1 + 2 * (i + .5) / n, L = (rnd(seed, i) - .5) * 1.1; relief(m, f, k.man[(seed + i * 3) % 4], u * (hw - .9) - L * h * .35, y0 + .02 + .12 * rnd(i, seed), -.12, h * (.78 + .16 * rnd(seed + 5, i)), L, .8); }
  if (seed % 2) { Fr g = f; MB t; stamp(t, k.horse, 0, 0, 0, M_PI / 2, h * .33); for (size_t i = 2; i < t.positions.size(); i += 3) t.positions[i] *= .5; const V3 p = g.at(0, 0, .0); stamp(m, t, p[0], y0, p[2], g.heading()); }
}
inline void draw(MB& m, double cx, double cz, double phase, const std::vector<double>& lobes, double lobeR) {
  Kit k; for (int i = 0; i < 4; i++) k.man[(size_t)i] = person(i, TR); k.horse = rider(0, TR, 0);
  const double A = PFA_APOTHEM, T8 = std::tan(M_PI / 8), RC = A / std::cos(M_PI / 8), L = 2.6, half = A * T8 - L, CA = RC - L * std::sin(M_PI / 8), cw = L * std::cos(M_PI / 8), hw = PFA_ARCH_HALF, deep = 3.2, sp = 18.6, AI = A - deep, ih = AI * T8;
  auto at = [&](double a, double r) { return Fr{cx + std::cos(a) * r, cz + std::sin(a) * r, std::cos(a), std::sin(a)}; }; auto inward = [](const Fr& f) { return Fr{f.ox, f.oz, -f.nx, -f.nz}; }; auto side = [](const Fr& f, double t, double d, double q) { const V3 p = f.at(t, 0, d), n = f.dir(q, 0, 0); return Fr{p[0], p[2], n[0], n[2]}; };
  for (int i = 0; i < 8; i++) {
    const double a = phase + i * M_PI / 4, b = a + M_PI / 8; const Fr f = at(a, A), g = at(b, CA), h = inward(at(a, AI)); const Op o{0, hw * 2, .12, sp + hw - .12};
    // the face: an open arch, coffered under, its moulded ring, impost and keystone
    bay(m, f, -half, half, 0, C1, o, ST, nullptr, deep, 0, 0, 14); archi(m, f, 0, sp, hw, hw + .95, .2, TR, true, 16); archi(m, f, 0, sp, hw + .95, hw + 1.25, .34, TR, false, 16); if (!lv()) for (int j = 0; j < 14; j++) { const double q = M_PI * (j + .5) / 14; for (int e = 0; e < 3; e++) { const double d = -.45 - e * 1.0, w = .24, r = hw - .02, c0 = std::cos(q - .075), s0 = std::sin(q - .075), c1 = std::cos(q + .075), s1 = std::sin(q + .075); q4(m, f, {c0 * r, sp + s0 * r, d + .0}, {c1 * r, sp + s1 * r, d}, {c1 * r, sp + s1 * r, d - w * 2.6}, {c0 * r, sp + s0 * r, d - w * 2.6}, {-std::cos(q), -std::sin(q), 0}, IN); } }
    for (double q : {-1.0, 1.0}) { slab(m, f, q > 0 ? hw : -half, q > 0 ? half : -hw, sp - 1.0, sp - .1, 0, .3, TR); const Fr j = side(f, q * hw, 0, -q); const double s = q > 0 ? 1 : -1; const double t0 = s > 0 ? -deep : 0, t1 = s > 0 ? 0 : deep; (void)t0; (void)t1; course(m, Fr{j.at(0, 0, 0)[0] - f.nx * deep / 2, j.at(0, 0, 0)[2] - f.nz * deep / 2, j.nx, j.nz}, -deep / 2, deep / 2, sp - 1.0, {{0, 0}, {0, .12}, {.45, .16}, {.55, .3}, {.9, .34}, {.9, 0}}, TR); }
    slab(m, f, -.55, .55, sp + hw - .35, sp + hw + 1.7, .2, .62, TR);
    // the inside of it, and the ring the dome stands on
    bay(m, h, -ih, ih, 0, 27.4, o, IN, nullptr, .0, 0, 0, 14); if (lv() != 2) archi(m, h, 0, sp, hw, hw + .7, .14, CP, true, 12); if (lv() != 2) course(m, h, -ih, ih, 25.4, {{0, 0}, {0, .15}, {.7, .2}, {.7, .5}, {1.4, .7}, {2.0, .75}, {2.0, 0}}, CP, -T8, -T8);
    { const Fr c = inward(at(b, AI / std::cos(M_PI / 8))); slab(m, c, -1.0, 1.0, 0, 3.0, 0, 2.0, IN); k.in.put(m, c, 0, 3.0, 1.0); slab(m, c, -.9, .9, 19.4, 20.4, 0, 1.9, CP); const V3 p = c.at(0, 0, 1.0); stamp(m, k.man[i % 2], p[0], 20.4, p[2], c.heading(), 4.2); }
    // the corner pier: pedestal, the rose pair, the entablature stepping out over them
    flat(m, g, -cw, cw, 0, C1, 0, ST); const double pw = 3.7, po = 2.75, cd = 1.45; slab(m, g, -pw, pw, 0, P1 - .55, -1.6, po, ST, 0, false); for (int e = 0; e < 3; e++) { const Fr s = e == 0 ? g.move(0, po) : side(g, e == 1 ? -pw : pw, (po - 1.6) / 2, e == 1 ? -1 : 1); const double w = e == 0 ? pw : (po + 1.6) / 2; if (lv() == 2) continue; course(m, s, -w, w, 0, {{0, .3}, {.55, .3}, {.8, 0}}, ST, 1, 1); course(m, s, -w, w, P1 - .75, cornice(.75, .34), TR, 1, 1); if (e == 0) for (double q : {-1.0, 1.0}) slab(m, s, q * 1.8 - 1.4, q * 1.8 + 1.4, 1.3, P1 - 1.4, 0, .1, TR); } q4(m, g, {-pw, P1, -1.6}, {pw, P1, -1.6}, {pw, P1, po}, {-pw, P1, po}, {0, 1, 0}, ST);
    for (double q : {-2.15, 2.15}) k.out.put(m, g, q, P1, cd); { const double w = 3.45, d = 2.6; for (int e = 0; e < 3; e++) { const Fr s = e == 0 ? g.move(0, d) : side(g, e == 1 ? -w : w, (d - 1.0) / 2, e == 1 ? -1 : 1); const double u = e == 0 ? w : (d + 1.0) / 2;
        flat(m, s, -u, u, C1, F1, 0, ST); if (lv() != 2) course(m, s, -u, u, C1, {{0, 0}, {0, .06}, {.5, .06}, {.5, .13}, {1.05, .13}, {1.05, .3}, {1.3, .34}, {1.3, 0}}, TR, 1, 1); course(m, s, -u, u, F1 - 1.6, cornice(1.6, .95), TR, 1, 1); dentils(m, s, -u, u, F1 - 1.5, .42, .42, .75, TR); if (e == 0) for (int j = 0; j < 7; j++) { disc(m, s, -u + 2 * u * (j + .5) / 7, C1 + 2.2, .0, .36, TR, 8, .12); } }
      q4(m, g, {-w, C1, d}, {w, C1, d}, {w, C1, -1.0}, {-w, C1, -1.0}, {0, -1, 0}, CP); q4(m, g, {-w - .95, F1, d + .95}, {w + .95, F1, d + .95}, {w + .95, F1, -1.5}, {-w - .95, F1, -1.5}, {0, 1, 0}, ST); }
    { const double u = A * T8; if (lv() == 2) flat(m, f, -u, u, C1, C1 + 1.3, .05, TR); else course(m, f, -u, u, C1, {{0, 0}, {0, .06}, {.5, .06}, {.5, .13}, {1.05, .13}, {1.05, .3}, {1.3, .34}, {1.3, .02}, {3.0, .02}}, TR, 0, 0); flat(m, f, -u, u, C1 + 1.3, F1 - 1.5, .02, ST); course(m, f, -u, u, F1 - 1.6, cornice(1.6, .95), TR, 0, 0); dentils(m, f, -5, 5, F1 - 1.5, .42, .42, .75, TR); }
    // the attic: a carved panel over each arch, over each pair two pylons with a figure between them
    { const double aa = A - .55, u = aa * T8; const Fr w = at(a, aa); const double pn = 5.2, y0 = F1 + 1.9, y1 = A1 - 1.9; flat(m, w, -u, -pn, F1 - .2, A1, 0, ST); flat(m, w, pn, u, F1 - .2, A1, 0, ST); flat(m, w, -pn, pn, F1 - .2, y0, 0, ST); flat(m, w, -pn, pn, y1, A1, 0, ST); panel(m, k, w, pn, y0, y1, i); frame(m, w, {0, pn * 2, y0, y1 - y0, false}, .28, .16, TR); if (lv() != 2) course(m, w, -u, u, F1, {{0, 0}, {0, .4}, {.7, .4}, {.95, .12}, {.95, 0}}, TR, 0, 0); course(m, w, -u, u, A1 - 1.0, cornice(1.0, .7), TR, 0, 0); q4(m, w, {-u, A1, .1}, {u, A1, .1}, {u * .8, A1, -3.6}, {-u * .8, A1, -3.6}, {0, 1, 0}, DM); const V3 p = w.at(0, 0, -1.0); for (double q : {-3.4, 3.4}) { const V3 v = w.at(q, 0, -1.0); urn(m, v[0], v[2], A1, 1.7, .7, TR, 10); } (void)p;
      const Fr c = at(b, aa / std::cos(M_PI / 8) - .5); slab(m, c, -2.9, 2.9, F1, F1 + 1.3, -1, 2.0, TR); for (double q : {-1.0, 1.0}) { slab(m, c, q * 2.1 - .75, q * 2.1 + .75, F1 + 1.3, A1 + .4, -1.5, 1.45, ST); slab(m, c, q * 2.1 - .95, q * 2.1 + .95, A1 + .4, A1 + 1.0, -1.6, 1.7, TR); course(m, c.move(q * 2.1, 1.45), -.6, .6, A1 - 1.5, {{0, 0}, {.2, .3}, {1.2, .3}, {1.5, 0}}, TR); slab(m, c, q * 2.1 - .5, q * 2.1 + .5, F1 + 2.1, A1 - 2.1, 1.45, 1.55, TR); } flat(m, c, -1.4, 1.4, F1 + 1.3, A1, .1, shade(ST, .88)); const V3 v = c.at(0, 0, .95); stamp(m, k.man[(i * 3 + 1) % 4], v[0], F1 + 1.3, v[2], c.heading(), 6.6); }
    // urns: two at each arch's foot, on low walls
    for (double q : {-1.0, 1.0}) { const Fr w = g.move(q * 5.0, .4); slab(m, w, -1.15, 1.15, 0, 3.2, -1.4, 1.2, ST, 0, false); for (int e = 0; e < 3; e++) { const Fr s = e == 0 ? w.move(0, 1.2) : side(w, e == 1 ? -1.15 : 1.15, -.1, e == 1 ? -1 : 1); if (lv() != 2) course(m, s, -(e ? 1.3 : 1.15), e ? 1.3 : 1.15, 2.75, cornice(.45, .2), TR, 1, 1); } q4(m, w, {-1.15, 3.2, -1.4}, {1.15, 3.2, -1.4}, {1.15, 3.2, 1.2}, {-1.15, 3.2, 1.2}, {0, 1, 0}, ST); const V3 v = w.at(0, 0, 0); urn(m, v[0], v[2], 3.2, 3.5, 1.05, TR, 16); const V3 z = g.at(q * 3.0, 0, 2.05); (void)z; }
    // the floor, a sector of it
    m.quad({{{cx, .12, cz}, {cx, .12, cz}, {at(b - M_PI / 4, RC).ox, .12, at(b - M_PI / 4, RC).oz}, {at(b, RC).ox, .12, at(b, RC).oz}}}, {0, 1, 0}, UVQ, CP, 0);
  }
  // the dome: outside a low shell on three steps, with a key pattern round its foot; inside eight-sided coffers going up to a pale eye
  const double r0 = A - 3.0; turned(m, cx, cz, {{A - .1, A1 - .06}, {r0, A1 - .06}}, 48, DM); turned(m, cx, cz, {{r0 + 1.2, A1}, {r0 + 1.2, A1 + .6}, {r0 + .7, A1 + .7}, {r0 + .7, A1 + 1.3}, {r0 + .2, A1 + 1.4}, {r0 + .2, A1 + 2.2}, {r0 - .2, A1 + 2.3}}, 48, TR); if (!lv()) for (int i = 0; i < 64; i++) { const double a = 2 * M_PI * i / 64; const Fr f = spoke(cx, cz, a, r0 + .2); slab(m, f, -.42, .42, A1 + 1.55, A1 + 2.0, 0, .1, i % 2 ? TR : CP, 0, false); }
  Prof d; for (int i = 0; i <= 9; i++) { const double q = M_PI / 2 * i / 9; d.push_back({(r0 - .2) * std::cos(q), A1 + 2.3 + (48 - A1 - 2.3) * std::sin(q)}); } turned(m, cx, cz, d, 48, DM);
  { const double y0 = 26.6, y1 = 39.4, R = AI; const int rows = 5, n = 24; auto Q = [&](double u, double a, double in) { const double q = u * M_PI / 2 * .78, r = (R - in) * std::cos(q), k8 = std::fmod(a - phase + M_PI * 16.125, M_PI / 4) - M_PI / 8, oct = 1 / std::cos(k8), w = std::max(0.0, 1 - u * 2.5); return V3{cx + std::cos(a) * r * (1 + (oct - 1) * w), y0 + (y1 - y0 - in) * std::sin(q) / std::sin(M_PI / 2 * .78), cz + std::sin(a) * r * (1 + (oct - 1) * w)}; };
    if (lv()) { const int K = lv() == 1 ? 24 : 16, J = lv() == 1 ? 5 : 2; for (int j = 0; j < J; j++) for (int i = 0; i < K; i++) { const double u0 = (double)j / J, u1 = (double)(j + 1) / J, a0 = 2 * M_PI * i / K + phase, a1 = a0 + 2 * M_PI / K, am = (a0 + a1) / 2, du = (u1 - u0) * .2, da = (a1 - a0) * .2; const V3 nn{-std::cos(am) * (1.1 - u0), -.35 - u0, -std::sin(am) * (1.1 - u0)};
        m.quad({{Q(u0, a0, .1), Q(u0, a1, .1), Q(u1, a1, .1), Q(u1, a0, .1)}}, nn, UVQ, lv() == 1 ? IN : shade(CP, .8), 0); if (lv() == 1) m.quad({{Q(u0 + du, a0 + da, .3), Q(u0 + du, a1 - da, .3), Q(u1 - du, a1 - da, .3), Q(u1 - du, a0 + da, .3)}}, nn, UVQ, CP, 0); } } else
    for (int j = 0; j < rows; j++) for (int i = 0; i < n; i++) { const double u0 = (double)j / rows, u1 = (double)(j + 1) / rows, a0 = 2 * M_PI * i / n + phase, a1 = a0 + 2 * M_PI / n, am = (a0 + a1) / 2; const V3 nn{-std::cos(am) * (1.1 - u0), -.35 - u0, -std::sin(am) * (1.1 - u0)}; const double e = .19; V3 o[4] = {Q(u0, a0, .3), Q(u0, a1, .3), Q(u1, a1, .3), Q(u1, a0, .3)}, p[4]; const double ue = (u1 - u0) * e, ae = (a1 - a0) * e; p[0] = Q(u0 + ue, a0 + ae, .3); p[1] = Q(u0 + ue, a1 - ae, .3); p[2] = Q(u1 - ue, a1 - ae, .3); p[3] = Q(u1 - ue, a0 + ae, .3); const V3 b[4] = {Q(u0 + ue * 1.7, a0 + ae * 1.7, .0), Q(u0 + ue * 1.7, a1 - ae * 1.7, .0), Q(u1 - ue * 1.7, a1 - ae * 1.7, .0), Q(u1 - ue * 1.7, a0 + ae * 1.7, .0)};
        for (int s = 0; s < 4; s++) { const int t = (s + 1) % 4; m.quad({{o[s], o[t], p[t], p[s]}}, nn, UVQ, CF, 0); m.quad({{p[s], p[t], b[t], b[s]}}, nn, UVQ, IN, 0); } m.quad({{b[0], b[1], b[2], b[3]}}, nn, UVQ, CP, 0); }
    for (int i = 0; i < n; i++) { const double a0 = 2 * M_PI * i / n + phase, a1 = a0 + 2 * M_PI / n; const V3 c{cx, y1, cz}; m.quad({{Q(1, a0, .3), Q(1, a1, .3), c, c}}, {0, -1, 0}, UVQ, TR, 0); } }
  // the low round planters standing out from the corners (OSM's lobes)
  for (double a : lobes) { const Fr f = at(a, lobeR); if (lv() == 2) turned_(m, f.ox, f.oz, {{3.5, 0}, {3.4, 3.3}, {0, 3.1}}, 8, ST, 0, 0, true); else turned(m, f.ox, f.oz, {{3.5, 0}, {3.5, .6}, {3.2, .75}, {3.2, 2.7}, {3.35, 2.8}, {3.55, 3.0}, {3.55, 3.35}, {2.8, 3.35}, {2.8, 2.9}, {0, 3.0}}, 24, ST); for (int j = 0; j < 14; j++) { const double q = 2 * M_PI * j / 14; disc(m, spoke(f.ox, f.oz, q, 3.2), 0, 1.9, 0, .34, TR, 8, .08); } const double r = lobeR - 3.0, w = std::max(0.0, r - 23.5); if (w > .3) { const Fr g = at(a, 23.2); slab(m, g, -2.2, 2.2, 0, 3.0, 0, w + 1.2, ST); } }
}
}  // namespace pf

inline Beam cityHallBeam(const V3& p, const V3&, const Rgb& c) {
  const double lum = .3 * c[0] + .59 * c[1] + .11 * c[2]; const bool gilt = c[0] > .6 && c[2] < c[0] * .45, lead = c[2] > c[0] * 1.03 && lum > .3; if (!gilt && !lead && lum < .30) return {};
  const double y = p[1], s = gilt ? 1.9 : lead ? 2.6 : y < ch::B ? .75 : y < ch::E0 ? 1.15 : y < ch::AT + 1 ? .85 : y < 39 ? .8 : y < 54.5 ? 1.45 : 1.15; return {s * .85 * CH_FLOOD, .75};
}
/** the Palace's rotunda and peristyle: amber from the lagoon, brighter inside the arches, the rose columns held back (they went salmon) */
inline Beam palaceBeam(const V3& p, const V3& n, const Rgb& c) { if (c[0] < .25) return {}; const double shape = (n[1] < -.5 ? 1.15 : .80) * (.72 + .28 * std::exp(-std::max(p[1], 0.0) / 14)); const bool rose = c[1] < c[0] * .78 && c[2] > c[1] * .82, inner = !rose && c[0] < .62; return {(rose ? .55 : inner ? 1.35 : .95) * shape * PFA_FLOOD, rose ? .55 : .15}; }

inline void cityHallRich(MB& out, const Fit& fit) { if (!SF_RICH) { cityHall(out, fit); return; } if (!lv()) LM_LEVELS = 3; palaces::fitted(out, fit, ch::HX, ch::HZ, [](MB& m) { ch::draw(m); floodlights(m, cityHallBeam); }); }
inline void palaceOfFineArtsRich(MB& out, const Fit& fit) {
  if (!SF_RICH) { palaceOfFineArts_3301_lyon(out, fit); return; } if (!lv()) LM_LEVELS = 3;
  const Ring raw = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : towerRing(fit); const pfa::Plan p = pfa::readPlan(raw); double s = 0, c = 0; for (double a : p.angles) { s += std::sin(a * 8); c += std::cos(a * 8); }   // the lobes stand about the corners: between them, the faces
  pf::draw(out, p.cx, p.cz, std::atan2(s, c) / 8 + M_PI / 8, p.angles, std::clamp(p.lobeR, 25.0, 31.5)); floodlights(out, palaceBeam);
}
}  // namespace sfrich1
}  // namespace geo
