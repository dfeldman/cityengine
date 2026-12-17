// landmarks/sf/minor/{ggp-pedestals,sf-figure-pedestals,legion-equestrians}.ts — eight pedestals for statue GLBs. Line-by-line; `// <file>.ts:N`.
#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "kit.hpp"
#include "../models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_pedestals_ts {

struct Course { double hx, hz, top; bool dark = false; Rgb c{0, 0, 0}; bool hasC = false; };
struct Panel { int on; double d, y, hx, hy; Rgb c; };

inline double groundOf(const Fit& fit, double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : 0.0; }  // fit.groundAt?.(x, z) ?? 0

// ggp-pedestals.ts:19 + legion-equestrians.ts:17 — the stepped square pedestals (one function each in TS, same body)
struct Stepped { double bearing; Rgb stone, dark; std::vector<Course> courses; std::vector<Panel> panels; const char* surface; double bearingOff; };

// ggp-pedestals.ts:70 pedestal / legion-equestrians.ts:50 pedestal
inline void stepped(MeshBuilder& out, const Fit& fit, const Stepped& P) {
  const double g = surfaceTag(P.surface);
  const double y0 = groundOf(fit, 0, 0);
  const Course& c0 = P.courses[0];
  double lowest = INFINITY;
  const double sg[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (const auto& s : sg) lowest = jsMin(lowest, groundOf(fit, s[0] * c0.hx, s[1] * c0.hx));
  MeshBuilder part;
  double y = lowest - y0 - 0.3;
  for (const Course& c : P.courses) {
    box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, c.dark ? P.dark : P.stone, g);
    y = c.top;
  }
  for (const Panel& p : P.panels) box(part, 0, p.y, P.courses[p.on].hz + 0.015, p.hx, p.hy, 0.02, p.c, g);
  MeshBuilder m;
  rotated(m, part, ((P.bearing - P.bearingOff) * M_PI) / 180);
  for (size_t i = 1; i < m.positions.size(); i += 3) m.positions[i] += y0;
  rotated(out, m, 0);
}

inline Stepped ggp(int which) {
  Stepped s; s.surface = "granite"; s.bearingOff = 0;
  if (which == 0) {  // burns, ggp-pedestals.ts:29
    s.bearing = 180; s.stone = {0.8, 0.78, 0.73}; s.dark = {0.7, 0.68, 0.64};
    s.courses = {{2.3, 2.3, 0.22, true}, {2.0, 2.0, 0.44, true}, {1.7, 1.7, 0.66, true}, {1.35, 1.35, 1.3}, {1.15, 1.15, 3.2}, {1.3, 1.3, 3.5}, {0.95, 0.95, 4.1}};
    s.panels = {{4, 0, 2.75, 0.6, 0.16, {0.62, 0.6, 0.56}}, {4, 0, 2.1, 0.5, 0.4, {0.7, 0.68, 0.63}}};
  } else if (which == 1) {  // emmet, :43
    s.bearing = 0; s.stone = {0.78, 0.77, 0.73}; s.dark = {0.68, 0.67, 0.63};
    s.courses = {{0.95, 0.95, 0.15, true}, {0.75, 0.75, 1.55}, {0.8, 0.8, 1.65}};
    s.panels = {{1, 0, 0.95, 0.5, 0.35, {0.66, 0.65, 0.61}}};
  } else {  // mckinnon, :54
    s.bearing = 90; s.stone = {0.8, 0.79, 0.75}; s.dark = {0.7, 0.69, 0.65};
    s.courses = {{1.9, 1.9, 0.25, true}, {1.55, 1.55, 0.5, true}, {1.15, 1.15, 0.95}, {0.95, 0.95, 2.75}, {1.05, 1.05, 2.95}};
    s.panels = {{3, 0, 2.2, 0.6, 0.4, {0.68, 0.67, 0.63}}};
  }
  return s;
}

inline Stepped legion(int which) {  // legion-equestrians.ts:19
  Stepped s; s.surface = "stucco"; s.bearingOff = 90;
  if (which == 0) {  // elCid
    s.bearing = 230; s.stone = {0.86, 0.85, 0.8}; s.dark = {0.78, 0.77, 0.72};
    s.courses = {{2.55, 1.4, 0.3, true}, {2.3, 1.2, 0.62}, {2.05, 1.0, 0.8}, {1.95, 0.92, 2.55}, {2.08, 1.02, 2.75}, {2.0, 0.96, 2.9}};
  } else {  // jeanne
    s.bearing = 319; s.stone = {0.8, 0.78, 0.74}; s.dark = {0.72, 0.7, 0.66};
    s.courses = {{2.3, 1.45, 0.3, true}, {2.05, 1.2, 0.6}, {1.85, 1.0, 2.6}, {2.02, 1.15, 2.85}, {1.9, 1.05, 3.0}};
  }
  return s;
}

// sf-figure-pedestals.ts:30
struct Figure {
  double bearing; Rgb stone;
  LatheProfile profile;
  std::vector<Course> courses;
  std::vector<Panel> panels;
  bool planter = false; double pr0 = 0, pr1 = 0, ptop = 0; Rgb soil{0, 0, 0};
  double foot;
};

inline Figure figure(int which) {
  Figure f;
  if (which == 0) {  // mcallister, :37
    f.bearing = 0; f.stone = {0.74, 0.73, 0.7};
    f.profile = {{1.6, -0.4}, {1.6, 0.28}, {0.95, 0.28}, {0.95, 0.48}, {0.62, 0.82}, {0.5, 0.95}, {0.5, 2.8}, {0.56, 2.84}, {0.56, 2.98}};
    f.panels = {{0, 0.5, 2.2, 0.32, 0.32, {0.62, 0.61, 0.58}}};
    f.foot = 1.6;
  } else if (which == 1) {  // marini, :46
    f.bearing = 90; f.stone = {0.52, 0.52, 0.53};
    Course a{0.48, 0.42, 0.12}; a.c = {0.6, 0.6, 0.6}; a.hasC = true;
    f.courses = {a, {0.36, 0.3, 1.25}, {0.38, 0.32, 1.3}};
    f.panels = {{0, 0.3, 0.75, 0.24, 0.28, {0.26, 0.22, 0.16}}};
    f.foot = 0.5;
  } else {  // columbus, :54
    f.bearing = 327; f.stone = {0.7, 0.69, 0.66};
    f.profile = {{1.95, -0.4}, {1.95, 0.25}, {1.75, 0.35}, {1.6, 0.45}, {1.6, 1.25}, {1.72, 1.3}, {1.72, 1.42}};
    f.panels = {{0, 1.6, 0.85, 0.45, 0.32, {0.3, 0.3, 0.28}}};
    f.planter = true; f.pr0 = 4.4; f.pr1 = 4.8; f.ptop = 0.6; f.soil = {0.25, 0.33, 0.18};
    f.foot = 4.8;
  }
  return f;
}

// sf-figure-pedestals.ts:65 pedestal
inline void figurePedestal(MeshBuilder& out, const Fit& fit, const Figure& P) {
  const double g = surfaceTag("granite");
  const double y0 = groundOf(fit, 0, 0);
  double lowest = y0;
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2;
    lowest = jsMin(lowest, groundOf(fit, P.foot * jsSin(a), P.foot * jsCos(a)));
  }
  const double sink = lowest - y0 - 0.2;
  MeshBuilder part;
  if (!P.profile.empty()) {
    LatheProfile pr = P.profile;
    pr[0].second = jsMin(pr[0].second, sink);
    LatheOpts o; o.capTop = true;
    lathe(part, 0, 0, pr, 24, P.stone, g, o);
  }
  if (!P.courses.empty()) {
    double y = sink;
    for (const Course& c : P.courses) {
      box(part, 0, (y + c.top) / 2, 0, c.hx, (c.top - y) / 2, c.hz, c.hasC ? c.c : P.stone, g);
      y = c.top;
    }
  }
  for (const Panel& p : P.panels) box(part, 0, p.y, p.d + 0.015, p.hx, p.hy, 0.02, p.c, g);
  if (P.planter) {
    lathe(part, 0, 0, {{P.pr1, sink}, {P.pr1, P.ptop}, {P.pr0, P.ptop}, {P.pr0, sink}}, 40, P.stone, g);
    lathe(part, 0, 0, {{P.pr0, P.ptop - 0.15}, {0.01, P.ptop - 0.15}}, 40, P.soil, surfaceTag("foliage"));
  }
  MeshBuilder m;
  rotated(m, part, (P.bearing * M_PI) / 180);
  for (size_t i = 1; i < m.positions.size(); i += 3) m.positions[i] += y0;
  rotated(out, m, 0);
}

inline bool has(const std::string& key) {
  static const char* const K[] = {"burnsPedestal", "emmetPedestal", "mckinnonPedestal", "mcallisterPedestal", "mariniPedestal", "columbusPedestal", "elCidPedestal", "jeanneDarcPedestal"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "burnsPedestal") { stepped(out, fit, ggp(0)); return true; }
  if (key == "emmetPedestal") { stepped(out, fit, ggp(1)); return true; }
  if (key == "mckinnonPedestal") { stepped(out, fit, ggp(2)); return true; }
  if (key == "mcallisterPedestal") { figurePedestal(out, fit, figure(0)); return true; }
  if (key == "mariniPedestal") { figurePedestal(out, fit, figure(1)); return true; }
  if (key == "columbusPedestal") { figurePedestal(out, fit, figure(2)); return true; }
  if (key == "elCidPedestal") { stepped(out, fit, legion(0)); return true; }
  if (key == "jeanneDarcPedestal") { stepped(out, fit, legion(1)); return true; }
  return false;
}

}  // namespace sf_pedestals_ts
}  // namespace geo
