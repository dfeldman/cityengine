// lmT17: landmarks/sf/minor/*.ts leftovers (admission-day, bolivar, california-volunteers, di-suvero-sea-change, eliasson-seeing-spheres,
// goethe-schiller, halleck, holocaust-memorial, huntington-park, pioneer-monument, prayerbook-cross, rickey, serra-ballast, sf-gap-pieces,
// sf-figure-pedestals (doughboyRock), sugimoto-point-of-infinity). Line-by-line; `// <file>.ts:N` tags. File-local names in geo::sf_lmt17_minor_ts.
#pragma once
#include "../rocks.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "paris_lmt4_kit.hpp"
#include "../models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_lmt17_minor_ts {

inline double gAt(const Fit& fit, double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : 0.0; }  // fit.groundAt?.(x, z) ?? 0
inline double min4(double a, double b, double c, double d) { return jsMin(jsMin(jsMin(a, b), c), d); }

// admission-day.ts:25 tunables
namespace ad {
constexpr double bearing = 50, d = 2.2;
struct C { double h, top; bool dark; };
inline const std::vector<C> courses = {{1.6, 0.35, true}, {1.25, 0.9, true}, {0.8, 2.55, false}, {0.92, 2.8, false}, {0.66, 3.05, false}};
constexpr double shaft_r0 = 0.46, shaft_r1 = 0.4, shaft_top = 8.5;
constexpr double capital_r = 0.62, capital_h = 0.6;
inline const std::vector<std::pair<double, double>> head = {{0.78, 9.35}, {0.7, 9.85}, {0.84, 10.0}, {0.76, 10.25}};
constexpr double panel_y = 1.75, panel_hx = 0.5, panel_hy = 0.45;
}  // namespace ad

// admission-day.ts:66
inline void admissionDayColumn(MeshBuilder& out, const Fit& fit) {
  const Rgb GRANITE{0.7, 0.68, 0.63}, GRANITE_DARK{0.6, 0.58, 0.54};
  const double b = (ad::bearing * M_PI) / 180;
  const double cx = ad::d * jsSin(b), cz = ad::d * jsCos(b);
  const double y0 = fit.groundAt ? fit.groundAt(cx, cz) : 0.0;
  const double g = surfaceTag("granite");
  MeshBuilder part;
  double y = -0.3;
  for (const auto& c : ad::courses) {
    box(part, 0, (y + c.top) / 2, 0, c.h, (c.top - y) / 2, c.h, c.dark ? GRANITE_DARK : GRANITE, g);
    y = c.top;
  }
  box(part, 0, ad::panel_y, 0.8 + 0.01, ad::panel_hx, ad::panel_hy, 0.02, GRANITE_DARK, g);
  LatheOpts lo; lo.capTop = true;
  lathe(part, 0, 0, {{ad::shaft_r0 + 0.08, y}, {ad::shaft_r0 + 0.08, y + 0.12}, {ad::shaft_r0, y + 0.22}, {ad::shaft_r1, ad::shaft_top}, {ad::shaft_r1 + 0.04, ad::shaft_top},
    {ad::shaft_r1 + 0.04, ad::shaft_top + 0.06}, {ad::capital_r, ad::shaft_top + ad::capital_h}}, 16, GRANITE, g, lo);
  y = ad::shaft_top + ad::capital_h;
  for (const auto& hd : ad::head) {
    box(part, 0, (y + hd.second) / 2, 0, hd.first, (hd.second - y) / 2, hd.first, GRANITE, g);
    y = hd.second;
  }
  MeshBuilder m;
  rotated(m, part, (ad::bearing * M_PI) / 180);
  for (size_t i = 0; i < m.positions.size(); i += 3) {
    m.positions[i] += cx;
    m.positions[i + 1] += y0;
    m.positions[i + 2] += cz;
  }
  rotated(out, m, 0);
}

// bolivar.ts:31
inline void bolivarPedestal(MeshBuilder& out, const Fit& fit) {
  const Rgb GRANITE{0.64, 0.63, 0.6}, GRANITE_DARK{0.56, 0.55, 0.52}, BRONZE{0.24, 0.22, 0.18};
  struct C { double hx, hz, top; bool dark; };
  const std::vector<C> courses = {{3.5, 2.7, 0.22, true}, {3.1, 2.3, 0.44, true}, {2.7, 1.9, 0.66, true}, {2.2, 1.45, 1.0, false}, {2.0, 1.25, 2.85, false}, {2.15, 1.4, 3.1, false}, {2.05, 1.3, 3.25, false}};
  const double bearing = 90, plaque_y = 1.95, plaque_hx = 0.42, plaque_hy = 0.6, plaque_x = 0.9, arms_y = 2.0, arms_r = 0.35;
  const double g = surfaceTag("granite");
  const double y0 = gAt(fit, 0, 0);
  const C& c0 = courses[0];
  const double sg[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  const double lowest = min4(gAt(fit, sg[0][0] * c0.hx, sg[0][1] * c0.hx), gAt(fit, sg[1][0] * c0.hx, sg[1][1] * c0.hx), gAt(fit, sg[2][0] * c0.hx, sg[2][1] * c0.hx), gAt(fit, sg[3][0] * c0.hx, sg[3][1] * c0.hx));
  MeshBuilder part;
  double y = lowest - y0 - 0.3;
  for (const auto& c : courses) {
    box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, c.dark ? GRANITE_DARK : GRANITE, g);
    y = c.top;
  }
  const C& die = courses[4];
  const double metal = surfaceTag("metal");
  for (double sz : {-1.0, 1.0}) for (double sx : {-1.0, 1.0}) box(part, sx * plaque_x, plaque_y, sz * (die.hz + 0.02), plaque_hx, plaque_hy, 0.025, BRONZE, metal);
  box(part, die.hx + 0.03, arms_y, 0, 0.03, arms_r * 1.2, arms_r, BRONZE, metal);
  MeshBuilder m;
  rotated(m, part, ((bearing - 90) * M_PI) / 180);
  for (size_t i = 1; i < m.positions.size(); i += 3) m.positions[i] += y0;
  rotated(out, m, 0);
}

// california-volunteers.ts:34
inline void volunteersPedestal(MeshBuilder& out, const Fit& fit) {
  const Rgb GRANITE{0.68, 0.67, 0.63}, GRANITE_DARK{0.58, 0.57, 0.53};
  struct C { double hx, hz, top; bool dark; };
  const std::vector<C> courses = {{2.1, 1.8, 0.25, true}, {1.85, 1.55, 0.7, false}, {1.7, 1.4, 0.9, false}, {1.5, 1.2, 2.6, false}, {1.62, 1.32, 2.8, false}, {1.75, 1.45, 3.05, false}, {1.6, 1.3, 3.3, false}};
  const double bearing = 45, panel_y = 1.8, panel_hx = 0.85, panel_hy = 0.6, scroll_r = 0.2, scroll_y0 = 1.1, scroll_y1 = 2.55;
  const double g = surfaceTag("granite");
  const double y0 = gAt(fit, 0, 0);
  const C& c0 = courses[0];
  const double sg[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  const double lowest = min4(gAt(fit, sg[0][0] * c0.hx, sg[0][1] * c0.hz), gAt(fit, sg[1][0] * c0.hx, sg[1][1] * c0.hz), gAt(fit, sg[2][0] * c0.hx, sg[2][1] * c0.hz), gAt(fit, sg[3][0] * c0.hx, sg[3][1] * c0.hz));
  MeshBuilder part;
  double y = lowest - y0 - 0.3;
  for (const auto& c : courses) {
    box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, c.dark ? GRANITE_DARK : GRANITE, g);
    y = c.top;
  }
  const C& die = courses[3];
  box(part, 0, panel_y, die.hz + 0.01, panel_hx, panel_hy, 0.02, GRANITE_DARK, g);
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) {
    box(part, sx * (die.hx + scroll_r * 0.4), (scroll_y0 + scroll_y1) / 2, sz * (die.hz + scroll_r * 0.4), scroll_r, (scroll_y1 - scroll_y0) / 2, scroll_r, GRANITE, g);
  }
  MeshBuilder m;
  rotated(m, part, (bearing * M_PI) / 180);
  for (size_t i = 1; i < m.positions.size(); i += 3) m.positions[i] += y0;
  rotated(out, m, 0);
}

// di-suvero-sea-change.ts:19
namespace ds {
const Rgb ORANGE{0.86, 0.23, 0.07};
constexpr double TALL = 18.3, DEPTH = 0.75, FLANGE = 0.5, TF = 0.07, TW = 0.05;
inline V3 cr(const V3& p, const V3& q) { return {p[1] * q[2] - p[2] * q[1], p[2] * q[0] - p[0] * q[2], p[0] * q[1] - p[1] * q[0]}; }
inline V3 nm(const V3& p) { const double l = jsHypot({p[0], p[1], p[2]}); return {p[0] / l, p[1] / l, p[2] / l}; }
// :21
inline void obox(MeshBuilder& out, const V3& a, const V3& b, double ha, double hb, double off, const Rgb& c, double roll = 0) {
  const double tag = surfaceTag("metal");
  V3 d = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  const double L = jsHypot({d[0], d[1], d[2]});
  d = {d[0] / L, d[1] / L, d[2] / L};
  const V3 ref = std::fabs(d[2]) > 0.9 ? V3{1, 0, 0} : V3{0, 0, 1};
  V3 u = nm(cr(ref, d));
  V3 v = cr(d, u);
  if (roll != 0) {
    const double cs = jsCos(roll), sn = jsSin(roll);
    const V3 u2 = {u[0] * cs + v[0] * sn, u[1] * cs + v[1] * sn, u[2] * cs + v[2] * sn};
    v = cr(d, u2);
    u = u2;
  }
  const V3 o = {v[0] * off, v[1] * off, v[2] * off};
  auto P = [&](double sx, double sy, double sz) -> V3 {
    const V3& base = sz > 0 ? b : a;
    return {base[0] + o[0] + sx * ha * u[0] + sy * hb * v[0], base[1] + o[1] + sx * ha * u[1] + sy * hb * v[1], base[2] + o[2] + sx * ha * u[2] + sy * hb * v[2]};
  };
  auto N = [&](double sx, double sy, double sz) -> V3 {
    return {sx * u[0] + sy * v[0] + sz * d[0], sx * u[1] + sy * v[1] + sz * d[1], sx * u[2] + sy * v[2] + sz * d[2]};
  };
  struct F { double c[4][3]; double n[3]; };
  static const F faces[6] = {
    {{{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}}, {0, 0, 1}},
    {{{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}}, {0, 0, -1}},
    {{{1, -1, 1}, {1, -1, -1}, {1, 1, -1}, {1, 1, 1}}, {1, 0, 0}},
    {{{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}}, {-1, 0, 0}},
    {{{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}}, {0, 1, 0}},
    {{{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}}, {0, -1, 0}},
  };
  for (const F& f : faces) {
    std::array<V3, 4> q;
    for (int i = 0; i < 4; i++) q[i] = P(f.c[i][0], f.c[i][1], f.c[i][2]);
    out.quad(q, N(f.n[0], f.n[1], f.n[2]), UVQ, c, tag);
  }
}
// :44
inline void ibeam(MeshBuilder& out, const V3& a, const V3& b, double scale = 1, double roll = 0) {
  const double d = DEPTH * scale, f = FLANGE * scale;
  obox(out, a, b, TW / 2 * scale, d / 2 - TF * scale, 0, ORANGE, roll);
  for (double s : {-1.0, 1.0}) obox(out, a, b, f / 2, TF * scale / 2, s * (d / 2 - TF * scale / 2), ORANGE, roll);
}
}  // namespace ds

// di-suvero-sea-change.ts:50
inline void diSuveroSeaChange(MeshBuilder& out, const Fit&) {
  using namespace ds;
  auto g = [](double y) { return y; };
  ibeam(out, {-0.5, 0, -2.0}, {2.6, TALL, 1.0});
  ibeam(out, {1.2, 0, 2.2}, {0.1, 12.5, 0.6});
  ibeam(out, {-1.8, 0, 0.0}, {-3.4, 9.0, 0.9});
  ibeam(out, {2.6, 0, 0.1}, {1.4, 7.0, 0.6});
  ibeam(out, {3.9, g(TALL - 0.6), 1.2}, {-3.6, g(TALL - 2.4), -0.4}, 1.1);
  const double tag = surfaceTag("metal");
  obox(out, {-3.0, 11.0, -0.2}, {-3.0, TALL - 2.3, -0.2}, 0.03, 0.03, 0, ORANGE);
  const V3 T[3] = {{-3.0, 11.0, -0.2}, {-4.2, 8.4, -0.2}, {-1.8, 8.4, -0.2}};
  out.quad({{T[0], T[1], T[2], T[2]}}, {0, 0, 1}, UVQ, ORANGE, tag);
  out.quad({{T[0], T[2], T[1], T[1]}}, {0, 0, -1}, UVQ, ORANGE, tag);
}

// eliasson-seeing-spheres.ts:19
inline void eliassonSeeingSpheres(MeshBuilder& out, const Fit&) {
  const int COUNT = 5, LAT_STEPS = 14, SIDES = 28;
  const double SPHERE_R = 2.4, RING_R = 8.6, RING_PHASE = 0.3, FOOT_R = 0.9, FOOT_H = 0.15;
  const Rgb STEEL{0.88, 0.9, 0.93}, FOOT{0.3, 0.3, 0.32};
  const double a0 = std::asin(-0.95);
  LatheProfile prof;
  for (int i = 0; i <= LAT_STEPS; i++) {
    const double a = a0 + ((M_PI / 2 - a0) * i) / LAT_STEPS;
    prof.push_back({jsMax(0.02, SPHERE_R * jsCos(a)), SPHERE_R * jsSin(a)});
  }
  const double cy = SPHERE_R * 0.95 + FOOT_H;
  for (int k = 0; k < COUNT; k++) {
    const double a = RING_PHASE + ((double)k / COUNT) * M_PI * 2;
    const double x = jsCos(a) * RING_R, z = jsSin(a) * RING_R;
    prism(out, x, z, 0, FOOT_H, FOOT_R, 12, FOOT, surfaceTag("metal"));
    LatheProfile pr;
    for (const auto& p : prof) pr.push_back({p.first, p.second + cy});
    LatheOpts lo; lo.capBottom = true;
    lathe(out, x, z, pr, SIDES, STEEL, surfaceTag("metal"), lo);
  }
}

// goethe-schiller.ts:33
inline void goetheSchillerPedestal(MeshBuilder& out, const Fit&) {
  const Rgb RED_GRANITE{0.56, 0.34, 0.3}, RED_DARK{0.48, 0.29, 0.26}, PAVING{0.62, 0.6, 0.56}, BRONZE{0.22, 0.24, 0.2};
  struct C { double hx, hz, top; };
  const C step{2.7, 2.1, 0.2}, foot{1.95, 1.4, 0.55}, footMould{1.85, 1.3, 0.7}, die{1.65, 1.1, 2.95}, bed{1.78, 1.23, 3.1}, cornice{1.95, 1.4, 3.4}, plate{1.35, 0.85, 3.5};
  const double bearing = 235, letters_y = 2.45, letters_hx = 1.1, letters_hy = 0.09;
  const double g = surfaceTag("granite"), m = surfaceTag("metal");
  MeshBuilder part;
  double y = -0.3;
  auto course = [&](const C& c, const Rgb& col, double tag) {
    box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, col, tag);
    y = c.top;
  };
  course(step, PAVING, g);
  course(foot, RED_DARK, g);
  course(footMould, RED_GRANITE, g);
  course(die, RED_GRANITE, g);
  course(bed, RED_GRANITE, g);
  course(cornice, RED_DARK, g);
  course(plate, BRONZE, m);
  box(part, 0, letters_y, die.hz + 0.005, letters_hx, letters_hy, 0.01, RED_DARK, g);
  rotated(out, part, (bearing * M_PI) / 180);
}

// halleck.ts:25
inline void halleckPedestal(MeshBuilder& out, const Fit&) {
  const Rgb GRANITE{0.76, 0.75, 0.7}, GRANITE_DARK{0.68, 0.67, 0.62};
  struct C { double h, top; bool dark; };
  const std::vector<C> courses = {{1.05, 0.3, true}, {0.85, 0.55, true}, {0.72, 0.95, false}, {0.64, 1.1, false}, {0.55, 2.5, false}, {0.6, 2.72, false}, {0.68, 2.98, false}};
  const double bearing = 10, panel_y = 2.1, panel_hx = 0.38, panel_hy = 0.22;
  const double g = surfaceTag("granite");
  MeshBuilder part;
  double y = -0.3;
  for (const auto& c : courses) {
    box(part, 0, (y + c.top) / 2, 0, c.h, (c.top - y) / 2, c.h, c.dark ? GRANITE_DARK : GRANITE, g);
    y = c.top;
  }
  box(part, 0, panel_y, 0.55 + 0.01, panel_hx, panel_hy, 0.02, GRANITE_DARK, g);
  rotated(out, part, (bearing * M_PI) / 180);
}

// holocaust-memorial.ts:30
inline void holocaustMemorial(MeshBuilder& out, const Fit& fit) {
  const Rgb PAVING{0.6, 0.59, 0.56}, WALL{0.88, 0.88, 0.86}, POST{0.86, 0.85, 0.82}, WIRE{0.3, 0.28, 0.26};
  const double bearing = 200, hx = 6, hz = 5, floor = 0.1, wallH = 2.4, wallT = 0.3;
  const double fz = -4.2, fx0 = -5.5, fx1 = 0.5, fstep = 2, fh = 3.1, fr = 0.07, wireY0 = 0.5, wireY1 = 2.7;
  const int strands = 6;
  const double y0 = gAt(fit, 0, 0);
  const double sg[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  const double lowest = min4(gAt(fit, sg[0][0] * hx, sg[0][1] * hx), gAt(fit, sg[1][0] * hx, sg[1][1] * hx), gAt(fit, sg[2][0] * hx, sg[2][1] * hx), gAt(fit, sg[3][0] * hx, sg[3][1] * hx));
  const double yb = lowest - y0 - 0.3;
  const double conc = surfaceTag("concrete");
  MeshBuilder p;
  box(p, 0, (yb + floor) / 2, 0, hx, (floor - yb) / 2, hz, PAVING, conc);
  const double wt = wallT / 2;
  const double top = floor + wallH;
  box(p, 0, (yb + top) / 2, hz - wt, hx, (top - yb) / 2, wt, WALL, conc);
  box(p, hx - wt, (yb + top) / 2, 0, wt, (top - yb) / 2, hz, WALL, conc);
  for (double x = fx0; x <= fx1 + 1e-6; x += fstep) box(p, x, (floor + fh) / 2, fz, fr, (fh - floor) / 2, fr, POST, conc);
  for (int k = 0; k < strands; k++) {
    const double y = wireY0 + ((wireY1 - wireY0) * k) / (strands - 1);
    box(p, (fx0 + fx1) / 2, y, fz - fr - 0.01, (fx1 - fx0) / 2, 0.012, 0.012, WIRE, surfaceTag("metal"));
  }
  MeshBuilder m;
  rotated(m, p, ((bearing + 180) * M_PI) / 180);
  for (size_t i = 1; i < m.positions.size(); i += 3) m.positions[i] += y0;
  rotated(out, m, 0);
}

// huntington-park.ts:46 tartarugheFountain
inline void tartarugheFountain(MeshBuilder& out, const Fit& fit) {
  const Rgb STONE{0.84, 0.82, 0.77}, MARBLE{0.8, 0.68, 0.62}, WATER{0.24, 0.38, 0.42};
  const double r = 4.2, depth = 0.55, rim = 0.4, shellAt = 3.6, shellR = 0.75, shellY = 0.15, drumR = 1.7, drumTop = 0.6, coreR = 0.55, coreTop = 2.15, bowlR = 1.55, bowlD = 0.6;
  const double y0 = fit.groundAt ? fit.groundAt(0, 0) : 0.0;
  MeshBuilder p;
  { mk_ts::RoundBasinO o; o.rim = rim; o.depth = depth + 0.3; o.lip = 0.08; o.stone = STONE; o.water = WATER; o.sides = 40; mk_ts::roundBasin(p, 0, 0, -0.3, r, o); }
  for (int k = 0; k < 4; k++) {
    const double a = (k * M_PI) / 2;
    mk_ts::FountainBowlO o; o.depth = 0.5; o.stem = 0.25; o.body = STONE; o.water = WATER; o.sides = 18;
    mk_ts::fountainBowl(p, jsSin(a) * shellAt, jsCos(a) * shellAt, shellY, shellR, o);
  }
  prism(p, 0, 0, -0.1, drumTop, drumR, 32, STONE);
  double top;
  { mk_ts::DrumPedestalO o; o.r = coreR; o.h = coreTop - drumTop - 0.2; o.drum = STONE; o.trim = STONE; top = mk_ts::drumPedestal(p, 0, 0, drumTop, o); }
  { mk_ts::FountainBowlO o; o.depth = bowlD; o.stem = coreR * 0.9; o.body = MARBLE; o.water = WATER; o.sides = 36; mk_ts::fountainBowl(p, 0, 0, top, bowlR, o); }
  rotated(out, p, 0);
  for (size_t i = out.positions.size() - p.positions.size() + 1; i < out.positions.size(); i += 3) out.positions[i] += y0;
}

// huntington-park.ts:65 dancingSpritesFountain
inline void dancingSpritesFountain(MeshBuilder& out, const Fit& fit) {
  const Rgb GRANITE{0.62, 0.6, 0.57}, WATER{0.24, 0.38, 0.42};
  const double r = 1.9, depth = 0.45, rim = 0.3, drumR = 0.6, top = 0.65;
  const double y0 = fit.groundAt ? fit.groundAt(0, 0) : 0.0;
  MeshBuilder p;
  { mk_ts::RoundBasinO o; o.rim = rim; o.depth = depth + 0.3; o.lip = 0.06; o.stone = GRANITE; o.water = WATER; o.sides = 28; mk_ts::roundBasin(p, 0, 0, -0.3, r, o); }
  prism(p, 0, 0, -0.1, top, drumR, 24, GRANITE);
  rotated(out, p, 0);
  for (size_t i = out.positions.size() - p.positions.size() + 1; i < out.positions.size(); i += 3) out.positions[i] += y0;
}

// pioneer-monument.ts:35
inline void pioneerMonumentPedestal(MeshBuilder& out, const Fit& fit) {
  const Rgb GRANITE{0.7, 0.69, 0.65}, GRANITE_DARK{0.6, 0.59, 0.56}, BRONZE{0.22, 0.28, 0.23};
  const double platformHalf = 5.9, stepRise = 0.25, stepIn = 0.35;
  const int steps = 2;
  const double bFoot = 3.35, bFootH = 0.25, bDie = 3.2, bTop = 2.05, bCornice = 3.4, bCorniceH = 0.25;
  const LatheProfile profile = {
    {3.0, 2.3}, {3.0, 2.45}, {2.7, 2.65}, {2.35, 3.0}, {2.2, 3.4}, {2.2, 4.05}, {2.45, 4.15}, {2.45, 4.4},
    {1.8, 4.4}, {1.8, 9.4}, {2.0, 9.55}, {2.35, 9.85}, {2.35, 10.1}, {1.6, 10.1}, {1.6, 11.2}, {1.75, 11.3},
    {1.75, 11.55}, {1.45, 11.55}, {1.45, 11.95}, {1.5, 11.95}, {1.5, 12.05}};
  const double med_y = 3.72, med_r = 0.4, med_at = 2.2;
  const double pn_y0 = 6.1, pn_y1 = 8.2, pn_half = 0.75, pn_depth = 0.1, pn_r = 1.72;
  const double gar_y = 10.85, gar_r = 1.64, gar_h = 0.3;
  const double pl_off = 4.25, pl_halfW = 1.1, pl_halfD = 1.1, pl_top = 2.15;
  const double plinths[4] = {0, 90, 180, 270};
  (void)fit;
  const double g = surfaceTag("granite"), m = surfaceTag("metal");
  const double half = jsMin(platformHalf, jsMax(4.5, jsMin(fit.hx, fit.hz)));
  for (int k = 0; k < steps; k++) {
    const double h = half - k * stepIn;
    box(out, 0, stepRise * (k + 0.5), 0, h, stepRise / 2, h, GRANITE_DARK, g);
  }
  const double y0 = stepRise * steps;
  auto oct = [&](double a, double ya, double yb, const Rgb& c) {
    LatheOpts lo; lo.phase = M_PI / 8; lo.capTop = true; lo.hard = true;
    lathe(out, 0, 0, {{a / jsCos(M_PI / 8), ya}, {a / jsCos(M_PI / 8), yb}}, 8, c, g, lo);
  };
  oct(bFoot, y0, y0 + bFootH, GRANITE_DARK);
  oct(bDie, y0 + bFootH, bTop, GRANITE);
  oct(bCornice, bTop, bTop + bCorniceH, GRANITE);
  { LatheOpts lo; lo.capTop = true; lathe(out, 0, 0, profile, 32, GRANITE, g, lo); }
  MeshBuilder panel, medal;
  box(panel, 0, (pn_y0 + pn_y1) / 2, pn_r + pn_depth / 2, pn_half, (pn_y1 - pn_y0) / 2, pn_depth / 2, BRONZE, m);
  const double R = med_r;
  for (int i = -2; i <= 2; i++) {
    const double dy = (i / 2.5) * R;
    box(medal, 0, med_y + dy, med_at + 0.04, std::sqrt(R * R - dy * dy), R / 5, 0.06, BRONZE, m);
  }
  for (int k = 0; k < 4; k++) {
    rotated(out, panel, (k * M_PI) / 2);
    rotated(out, medal, (k * M_PI) / 2 + M_PI / 4);
  }
  prism(out, 0, 0, gar_y - gar_h / 2, gar_y + gar_h / 2, gar_r, 24, BRONZE, m);
  MeshBuilder plinth;
  box(plinth, 0, y0 + 0.12, pl_off, pl_halfW + 0.12, 0.12, pl_halfD + 0.12, GRANITE_DARK, g);
  box(plinth, 0, (y0 + 0.24 + pl_top - 0.16) / 2, pl_off, pl_halfW, (pl_top - 0.16 - y0 - 0.24) / 2, pl_halfD, GRANITE, g);
  box(plinth, 0, pl_top - 0.08, pl_off, pl_halfW + 0.08, 0.08, pl_halfD + 0.08, GRANITE, g);
  for (double b : plinths) rotated(out, plinth, (b * M_PI) / 180);
}

// prayerbook-cross.ts:27
inline void prayerbookCross(MeshBuilder& out, const Fit& fit) {
  const double bearing = 90;
  const Rgb stone{0.55, 0.54, 0.5}, panelC{0.47, 0.46, 0.42};
  const std::vector<std::pair<double, double>> steps = {{3.2, 0.55}, {2.5, 1.1}, {1.6, 2.1}};
  const double S_y0 = 2.1, S_y1 = 12.2, S_w0 = 2.0, S_w1 = 1.5, S_depth = 0.62;
  const double A_y = 13.0, A_span = 6.6, A_h = 1.4, A_d = 1.0, A_endH = 1.9, A_endW = 0.45;
  const double U_y1 = 16.4, U_w = 1.4, U_d = 0.95, U_capW = 1.65, U_capH = 0.6;
  const double R_r = 2.35, R_t = 0.34;
  const std::vector<std::pair<double, double>> panels = {{3.4, 0.9}, {5.5, 0.9}, {7.6, 0.9}, {9.6, 0.8}, {11.4, 0.6}};
  const double g = surfaceTag("ashlar");
  const double y0 = gAt(fit, 0, 0);
  const double h0 = steps[0].first;
  const double sg[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  const double lowest = jsMin(jsMin(y0, gAt(fit, sg[0][0] * h0, sg[0][1] * h0)), gAt(fit, sg[1][0] * h0, sg[1][1] * h0));
  const double lowest2 = jsMin(jsMin(lowest, gAt(fit, sg[2][0] * h0, sg[2][1] * h0)), gAt(fit, sg[3][0] * h0, sg[3][1] * h0));
  MeshBuilder part;
  double y = lowest2 - y0 - 0.3;
  for (const auto& st : steps) {
    box(part, 0, (y + st.second) / 2, 0, st.first, (st.second - y) / 2, st.first, stone, g);
    y = st.second;
  }
  MeshBuilder sh;
  const double k = M_SQRT1_2;
  { LatheOpts lo; lo.phase = M_PI / 4; lo.hard = true; lathe(sh, 0, 0, {{S_w0 * k, S_y0}, {S_w1 * k, S_y1 + 0.2}}, 4, stone, g, lo); }
  for (size_t i = 2; i < sh.positions.size(); i += 3) sh.positions[i] *= S_depth;
  rotated(part, sh, 0);
  auto halfW = [&](double yy) { return (S_w0 + (S_w1 - S_w0) * ((yy - S_y0) / (S_y1 - S_y0))) / 2; };
  for (const auto& pp : panels) {
    const double py = pp.first, ph = pp.second;
    const double hw = halfW(py), hd = hw * S_depth;
    for (double s : {1.0, -1.0}) box(part, 0, py, s * (hd + 0.01), hw * 0.72, ph, 0.03, panelC, g);
  }
  box(part, 0, A_y, 0, A_span / 2 - A_endW, A_h / 2, A_d / 2, stone, g);
  for (double s : {1.0, -1.0}) box(part, s * (A_span / 2 - A_endW / 2), A_y, 0, A_endW / 2, A_endH / 2, A_d / 2 + 0.03, stone, g);
  box(part, 0, (S_y1 + A_y) / 2, 0, S_w1 / 2, (A_y - S_y1) / 2 + 0.1, (S_w1 * S_depth) / 2, stone, g);
  box(part, 0, (A_y + U_y1) / 2, 0, U_w / 2, (U_y1 - A_y) / 2, U_d / 2, stone, g);
  box(part, 0, U_y1 + U_capH / 2, 0, U_capW / 2, U_capH / 2, U_d / 2 + 0.04, stone, g);
  for (double s : {1.0, -1.0}) box(part, 0, A_y, s * (A_d / 2 + 0.06), 0.35, 0.35, 0.08, panelC, g);
  const int n = 32;
  std::vector<V3> loop;
  for (int i = 0; i < n + 2; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    loop.push_back({R_r * jsCos(a), A_y + R_r * jsSin(a), 0});
  }
  tube(part, loop, {R_t}, 6, stone, g);
  MeshBuilder m;
  rotated(m, part, (bearing * M_PI) / 180);
  for (size_t i = 1; i < m.positions.size(); i += 3) m.positions[i] += y0;
  rotated(out, m, 0);
}

// rickey.ts:7
namespace rk {
const Rgb STEEL{0.74, 0.75, 0.76}, GRANITE{0.6, 0.59, 0.57};
inline double pedestal(MeshBuilder& out, double half, double h) {
  box(out, 0, h / 2, 0, half, h / 2, half, GRANITE, surfaceTag("granite"));
  return h;
}
}  // namespace rk

// rickey.ts:21
inline void rickeyDoubleL(MeshBuilder& out, const Fit&) {
  using namespace rk;
  const double plinth = 0.35, mast = 8.4, pivot = 4.3, blade = 4.3, bladeW = 0.5, bladeT = 0.07, arm = 1.7, gap = 0.2;
  const double m = surfaceTag("metal");
  const double y0 = pedestal(out, 0.9, plinth);
  strut(out, {0, y0, 0}, {0, y0 + mast, 0}, 0.12, 0.12, STEEL, m);
  const double yp = y0 + pivot;
  for (double s : {-1.0, 1.0}) {
    const double x = s * gap;
    strut(out, {x, yp - 0.1, 0.0}, {x, yp + blade, 0.0}, bladeT, bladeW, STEEL, m);
    strut(out, {x, yp, 0}, {x + s * arm, yp, 0}, bladeW, bladeT, STEEL, m);
  }
}

// rickey.ts:35
inline void rickeyTwoOpenRectangles(MeshBuilder& out, const Fit&) {
  using namespace rk;
  const double plinth = 0.3, pivot = 4.0, w = 1.6, h = 3.0, tube_ = 0.09, off = 0.22;
  const double yaw[2] = {0, 0.9}, tilt[2] = {0.25, -0.35};
  const double m = surfaceTag("metal");
  const double y0 = pedestal(out, 0.8, plinth);
  const double yp = y0 + pivot;
  strut(out, {0, y0, 0}, {0, yp, 0}, 0.14, 0.14, STEEL, m);
  for (int k = 0; k < 2; k++) {
    const double ya = yaw[k], ti = tilt[k];
    const double ux = jsCos(ya), uz = jsSin(ya);
    auto corner = [&](double a, double b) -> V3 {
      const double aa = a * jsCos(ti) - b * jsSin(ti), bb = a * jsSin(ti) + b * jsCos(ti);
      return {ux * aa + uz * off * (k ? -1 : 1), yp + bb, uz * aa - ux * off * (k ? -1 : 1) * 0};
    };
    const double W = w / 2, H = h / 2, cb = k ? -H * 0.35 : H * 0.35;
    const V3 P[4] = {corner(-W, cb - H), corner(W, cb - H), corner(W, cb + H), corner(-W, cb + H)};
    for (int i = 0; i < 4; i++) strut(out, P[i], P[(i + 1) % 4], tube_, tube_, STEEL, m);
  }
  prism(out, 0, 0, yp - 0.1, yp + 0.1, 0.12, 8, STEEL, m, 0.12);
}

// serra-ballast.ts:14
inline void serraBallast(MeshBuilder& out, const Fit&) {
  const double PLATE_H = 15.0, PLATE_W = 4.5, PLATE_T = 0.14, LEAN = 0.457, PLATE_DX = 21.8, PLATE_DZ = 1.5;
  const int BANDS = 5;
  const Rgb RUST[5] = {{0.40, 0.20, 0.11}, {0.45, 0.23, 0.12}, {0.36, 0.18, 0.10}, {0.43, 0.22, 0.13}, {0.38, 0.19, 0.11}};
  auto leaning = [&](double cx, double cz, double y0, double y1, double lean, const Rgb& c) {
    const double tag = surfaceTag("metal");
    const double hw = PLATE_W / 2, ht = PLATE_T / 2;
    auto X = [&](double y) { return cx + lean * (y / PLATE_H); };
    auto P = [&](double sx, double y, double sz) -> V3 { return {X(y) + sx * ht, y, cz + sz * hw}; };
    const double h = y1 - y0;
    auto nx = [&](double s) -> V3 { const double l = jsHypot({h, lean * h / PLATE_H}); return {s * h / l, -s * (lean * h / PLATE_H) / l, 0}; };
    out.quad({{P(1, y0, 1), P(1, y0, -1), P(1, y1, -1), P(1, y1, 1)}}, nx(1), UVQ, c, tag);
    out.quad({{P(-1, y0, -1), P(-1, y0, 1), P(-1, y1, 1), P(-1, y1, -1)}}, nx(-1), UVQ, c, tag);
    out.quad({{P(-1, y0, 1), P(1, y0, 1), P(1, y1, 1), P(-1, y1, 1)}}, {0, 0, 1}, UVQ, c, tag);
    out.quad({{P(1, y0, -1), P(-1, y0, -1), P(-1, y1, -1), P(1, y1, -1)}}, {0, 0, -1}, UVQ, c, tag);
    out.quad({{P(-1, y1, 1), P(1, y1, 1), P(1, y1, -1), P(-1, y1, -1)}}, {0, 1, 0}, UVQ, c, tag);
    out.quad({{P(-1, y0, -1), P(1, y0, -1), P(1, y0, 1), P(-1, y0, 1)}}, {0, -1, 0}, UVQ, c, tag);
  };
  for (double s : {-1.0, 1.0}) {
    for (int k = 0; k < BANDS; k++) {
      leaning(s * PLATE_DX, -s * PLATE_DZ / 2, PLATE_H * k / BANDS, PLATE_H * (k + 1) / BANDS, -s * LEAN, RUST[k % 5]);
    }
  }
}

// sf-figure-pedestals.ts:105 doughboyRock
inline void doughboyRock(MeshBuilder& out, const Fit& fit) {
  const double bearing = 90, depth = 0.75, jitter = 0.18, top = 2.7;
  const LatheProfile rockP = {{1.85, -0.5}, {1.95, 0.5}, {1.7, 1.6}, {1.2, 2.35}, {0.7, 2.7}, {0, 2.78}};
  const Rgb colour{0.5, 0.45, 0.4};
  const double plY = 1.1, plHx = 0.42, plHy = 0.32;
  const Rgb plC{0.22, 0.2, 0.15};
  const double y0 = gAt(fit, 0, 0);
  const double sink = jsMin(jsMin(jsMin(jsMin(y0, gAt(fit, -2, 0)), gAt(fit, 2, 0)), gAt(fit, 0, -2)), gAt(fit, 0, 2)) - y0 - 0.3;
  MeshBuilder part, rock;
  LatheProfile rp;
  for (size_t i = 0; i < rockP.size(); i++) rp.push_back({rockP[i].first, i == 0 ? jsMin(rockP[i].second, sink) : rockP[i].second});
  { LatheOpts lo; lo.hard = false; lathe(rock, 0, 0, rp, 11, colour, surfaceTag("rock"), lo); }
  for (size_t i = 0; i < rock.positions.size(); i += 3) {
    const double x = rock.positions[i], y = rock.positions[i + 1], z = rock.positions[i + 2];
    const double r = jsHypot({x, z});
    if (r < 1e-3) continue;
    const double n = jsSin(jsAtan2(x, z) * 3.7 + y * 2.3) * jsCos(y * 1.7 - jsAtan2(x, z) * 2.1);
    const double k = (r + jitter * n) / r;
    rock.positions[i] = x * k;
    rock.positions[i + 2] = z * k * depth;
    if (y > top) rock.positions[i + 1] = top + (y - top) * 0.3;
  }
  rocks::smooth(rock, 0, 0);  // (port) G9: a boulder, not a cut gem
  rotated(part, rock, 0);
  box(part, 0, plY, 1.82 * depth, plHx, plHy, 0.16, plC, surfaceTag("metal"));
  MeshBuilder m;
  rotated(m, part, (bearing * M_PI) / 180);
  for (size_t i = 1; i < m.positions.size(); i += 3) m.positions[i] += y0;
  rotated(out, m, 0);
}

// sf-gap-pieces.ts:20 hearstFountain
inline void hearstFountain(MeshBuilder& out, const Fit& fit) {
  const Rgb stone{0.8, 0.74, 0.64}, water{0.32, 0.42, 0.45};
  const double pr = 2.3, rim = 0.55, wall = 0.25, pwater = 0.4;
  const LatheProfile body = {{0.75, 0}, {0.75, 0.25}, {0.55, 0.4}, {0.42, 0.6}, {0.38, 1.3}, {0.5, 1.45}, {0.9, 1.55}, {1.45, 1.75}, {1.5, 1.95},
    {1.35, 1.98}, {0.3, 1.9}, {0.22, 2.05}, {0.2, 2.85}, {0.28, 2.95}, {0.62, 3.05}, {0.64, 3.2}, {0.5, 3.2}, {0.14, 3.15},
    {0.12, 3.6}, {0.22, 3.75}, {0.1, 4.05}, {0.04, 4.3}, {0, 4.35}};
  const double g = surfaceTag("ashlar");
  const double y0 = gAt(fit, 0, 0);
  const double sink = jsMin(jsMin(jsMin(jsMin(y0, gAt(fit, pr, 0)), gAt(fit, -pr, 0)), gAt(fit, 0, pr)), gAt(fit, 0, -pr)) - y0 - 0.3;
  MeshBuilder part;
  LatheOpts lo; lo.phase = M_PI / 8; lo.hard = true;
  lathe(part, 0, 0, {{pr, sink}, {pr, rim}, {pr - wall, rim}, {pr - wall, 0.05}}, 8, stone, g, lo);
  { LatheOpts l2; l2.phase = M_PI / 8; lathe(part, 0, 0, {{pr - wall, pwater}, {0.01, pwater}}, 8, water, surfaceTag("glass"), l2); }
  { LatheOpts l2; l2.phase = M_PI / 8; lathe(part, 0, 0, {{pr - wall, sink}, {pr - wall, 0.05}, {0.01, 0.05}}, 8, stone, g, l2); }
  lathe(part, 0, 0, body, 20, stone, g);
  MeshBuilder m;
  rotated(m, part, 0);
  for (size_t i = 1; i < m.positions.size(); i += 3) m.positions[i] += y0;
  rotated(out, m, 0);
}

// sf-gap-pieces.ts:56 pinkTriangleMemorial
inline void pinkTriangleMemorial(MeshBuilder& out, const Fit& fit) {
  const double bearing = 0;
  const Rgb granite{0.55, 0.55, 0.56}, pink{0.86, 0.42, 0.6}, gravel{0.85, 0.62, 0.68};
  const double Yhx = 0.16, Yhz = 0.12, Yh = 1.5, Ytri = 0.12, YtriH = 0.2, YtriY = 0.25;
  const double rows[2][4] = {{-3.5, -8, 8, 8}, {3.5, -7, 7, 7}};
  const double TRhb = 3.2, TRh = 4.2;
  const double b = (bearing * M_PI) / 180;
  auto ground = [&](double x, double z) -> double {
    const double wx = x * jsCos(b) + z * jsSin(b), wz = -x * jsSin(b) + z * jsCos(b);
    return gAt(fit, wx, wz);
  };
  const double g = surfaceTag("granite");
  MeshBuilder part;
  for (const auto& row : rows) {
    const double z = row[0], x0 = row[1], x1 = row[2], n = row[3];
    for (int k = 0; k < (int)n; k++) {
      const double x = x0 + ((x1 - x0) * k) / (n - 1);
      const double y = ground(x, z);
      box(part, x, y + (Yh - 0.3) / 2, z, Yhx, (Yh + 0.3) / 2, Yhz, granite, g);
      const double s = z < 0 ? 1 : -1;
      const double fz = z + s * (Yhz + 0.01), ty = y + Yh - YtriY;
      MeshBuilder tri;
      box(tri, 0, 0, 0, Ytri, YtriH / 4, 0.01, pink, g);
      box(tri, 0, -YtriH / 2, 0, Ytri / 2, YtriH / 4, 0.01, pink, g);
      for (size_t i = 0; i < tri.positions.size(); i += 3) {
        tri.positions[i] += x; tri.positions[i + 1] += ty; tri.positions[i + 2] += fz;
      }
      rotated(part, tri, 0);
    }
  }
  const int steps = 6;
  const double yc = ground(0, 0);
  for (int k = 0; k < steps; k++) {
    const double z0 = -TRh / 2 + (TRh * k) / steps, z1 = z0 + TRh / steps;
    const double hw = TRhb * (1 - (k + 0.5) / steps);
    box(part, 0, yc + 0.03, (z0 + z1) / 2, hw, 0.08, (z1 - z0) / 2, gravel, surfaceTag("setts"));
  }
  rotated(out, part, b);
}

// sugimoto-point-of-infinity.ts:17
inline void sugimotoPointOfInfinity(MeshBuilder& out, const Fit&) {
  const double HEIGHT = 21, BASE_R = 1.2, TAPER = 2.6, TIP_R = 0.03, CONCRETE_H = 5.6, PAD_R = 3.2;
  const int STEPS = 28, SIDES = 20;
  const Rgb CONCRETE{0.72, 0.71, 0.68}, STEEL{0.86, 0.88, 0.9}, PAD{0.6, 0.6, 0.58};
  auto rAt = [&](double y) { return jsMax(TIP_R, BASE_R * std::pow(1 - y / HEIGHT, TAPER)); };
  prism(out, 0, 0, 0, 0.12, PAD_R, 24, PAD, surfaceTag("concrete"));
  LatheProfile lower, upper;
  for (int i = 0; i <= STEPS; i++) {
    const double y = 0.12 + (CONCRETE_H * i) / STEPS;
    lower.push_back({rAt(y - 0.12), y});
  }
  { LatheOpts lo; lo.capBottom = false; lo.capTop = false; lathe(out, 0, 0, lower, SIDES, CONCRETE, surfaceTag("concrete"), lo); }
  const int n = STEPS * 2;
  for (int i = 0; i <= n; i++) {
    const double t = (double)i / n;
    const double y = 0.12 + CONCRETE_H + (HEIGHT - CONCRETE_H) * (1 - std::pow(1 - t, 1.5));
    upper.push_back({rAt(y - 0.12 > HEIGHT ? HEIGHT : y - 0.12), y});
  }
  { LatheOpts lo; lo.capBottom = false; lathe(out, 0, 0, upper, SIDES, STEEL, surfaceTag("metal"), lo); }
}

}  // namespace sf_lmt17_minor_ts
}  // namespace geo
