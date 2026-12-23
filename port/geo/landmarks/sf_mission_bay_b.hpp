// landmarks/sf/mission-bay.ts:228-325 — SPARK Social (sparkTent, sparkUmbrella, sparkTruck, sparkSocial) and stagecoachGreens. Line-by-line. (agent sfB7)
#pragma once
#include "../furniture_marks.hpp"
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_mission_bay_b_ts {

const Rgb UMBRELLA{0.78, 0.66, 0.48}, TENT{0.72, 0.58, 0.42}, SAIL{0.86, 0.42, 0.22}, TABLE{0.55, 0.36, 0.22};  // :228-231
inline const std::array<V2, 4> UVR = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};

inline void umbrella(MeshBuilder& out, double x, double z, double r) {  // :234
  if (fine::mark(out, fine::PARASOL, x, 0, z, 0, UMBRELLA, {UMBRELLA[0] * .93, UMBRELLA[1] * .93, UMBRELLA[2] * .93}, 1.3, r / 1.22)) return;   // (port)
  prism(out, x, z, 0, 2.6, 0.06, 6, Rgb{0.3, 0.28, 0.26});
  prism(out, x, z, 2.4, 3.2, r, 8, UMBRELLA, 0, 0.15);
}
inline void picnicTable(MeshBuilder& out, double x, double z) {  // :238
  if (fine::mark(out, fine::PICNIC, x, 0, z, 0, TABLE)) return;   // (port)
  box(out, x, 0.75, z, 0.9, 0.04, 0.4, TABLE, 0);
  for (double s : {-1.0, 1.0}) box(out, x, 0.45, z + s * 0.65, 0.9, 0.03, 0.15, TABLE, 0);
  for (double s : {-1.0, 1.0}) box(out, x + s * 0.7, 0.37, z, 0.05, 0.37, 0.6, TABLE, 0);
}
inline void shadeSail(MeshBuilder& out, const std::array<V3, 3>& pts, const Rgb& c) {  // :243
  for (const V3& p : pts) prism(out, p[0], p[2], 0, p[1], 0.07, 6, Rgb{0.4, 0.4, 0.42});
  out.quad({pts[0], pts[1], pts[2], pts[2]}, V3{0, 1, 0}, UVR, c, 0);
  out.quad({pts[2], pts[1], pts[0], pts[0]}, V3{0, -1, 0}, UVR, c, 0);
}
inline void roundTent(MeshBuilder& out, double x, double z, double r) {  // :248
  prism(out, x, z, 0, 2.4, r, 16, Rgb{0.82, 0.75, 0.62}, surfaceTag("stucco"));
  prism(out, x, z, 2.4, 6.5, r + 0.6, 16, TENT, 0, 0.4);
  prism(out, x, z, 6.5, 7.4, 0.06, 6, Rgb{0.4, 0.4, 0.4});
}
inline void sparkTent(MeshBuilder& out, const Fit& fit) { roundTent(out, 0, 0, jsMax(3, jsMin(fit.hx, fit.hz) - 0.3)); }  // :255
inline void sparkUmbrella(MeshBuilder& out, const Fit& fit) {  // :257
  const double r = jsMax(2, jsMin(fit.hx, fit.hz));
  umbrella(out, 0, 0, r);
  const double d[4][2] = {{-0.45, -0.35}, {0.45, -0.35}, {-0.45, 0.35}, {0.45, 0.35}};
  for (const auto& q : d) picnicTable(out, q[0] * r, q[1] * r);
}
inline void sparkTruck(MeshBuilder& out, const Fit& fit) {  // :263
  static const Rgb cs[5] = {Rgb{0.92, 0.92, 0.9}, Rgb{0.85, 0.3, 0.2}, Rgb{0.25, 0.45, 0.7}, Rgb{0.95, 0.8, 0.2}, Rgb{0.3, 0.6, 0.35}};
  const Rgb c = cs[(long)std::floor(std::fabs(fit.hx * 7.3 + fit.hz * 3.1)) % 5];
  const double metal = surfaceTag("metal");
  const double L = jsMax(1.6, jsMin(3.6, fit.hx)), W = jsMax(1, jsMin(1.3, fit.hz));
  box(out, 0, 1.7, 0, L, 1.2, W, c, metal);
  box(out, 0, 1.9, W + 0.01, L * 0.5, 0.45, 0.02, Rgb{0.15, 0.15, 0.17}, 0);
  box(out, 0, 2.5, W + 0.5, L * 0.55, 0.04, 0.5, c, metal);
  for (double a : {-L * 0.6, L * 0.6}) prism(out, a, W * 0.7, 0, 0.5, 0.35, 8, Rgb{0.1, 0.1, 0.1});
}
inline void sparkSocial(MeshBuilder& out) {  // :278
  const double Cx = 1838, Cz = -2472;
  const double pts[9][2] = {{1776, -2470}, {1784, -2470}, {1776, -2480}, {1784, -2483}, {1850, -2468}, {1862, -2466}, {1886, -2466}, {1894, -2478}, {1864, -2486}};
  for (const auto& q : pts) picnicTable(out, q[0] - Cx, q[1] - Cz);
  const double tris[4][3][2] = {{{1792, -2466}, {1802, -2462}, {1804, -2474}}, {{1800, -2478}, {1812, -2470}, {1812, -2484}}, {{1846, -2470}, {1856, -2464}, {1858, -2474}}, {{1876, -2472}, {1888, -2462}, {1890, -2474}}};
  for (const auto& tri : tris) {
    std::array<V3, 3> p;
    for (int k = 0; k < 3; k++) p[k] = V3{tri[k][0] - Cx, k == 1 ? 4.4 : 3.2, tri[k][1] - Cz};
    shadeSail(out, p, SAIL);
  }
}
inline void stagecoachGreens(MeshBuilder& out) {  // :291
  const double Cx = 1932, Cz = -2465;
  auto L = [&](double x, double z) { return std::array<double, 2>{x - Cx, z - Cz}; };
  const Rgb GREEN{0.3, 0.6, 0.28}, PATH{0.78, 0.74, 0.66};
  const auto p0 = L(1900, -2483), p1 = L(1961, -2448);
  box(out, (p0[0] + p1[0]) / 2, 0.03, (p0[1] + p1[1]) / 2, (p1[0] - p0[0]) / 2, 0.03, (p1[1] - p0[1]) / 2, PATH, surfaceTag("concrete"));
  const double holes[11][5] = {
    {1906, -2478, 6, 1.6, 0.3}, {1914, -2470, 5, 1.8, -0.6}, {1924, -2478, 7, 1.5, 0.1}, {1934, -2471, 5, 1.6, 0.8},
    {1944, -2478, 6, 1.7, -0.2}, {1954, -2470, 5, 1.6, 0.5}, {1910, -2455, 6, 1.6, -0.4}, {1922, -2452, 6, 1.5, 0.2},
    {1936, -2456, 5, 1.8, -0.7}, {1948, -2453, 6, 1.6, 0.3}, {1956, -2460, 4, 1.5, 1.2}};
  for (int i = 0; i < 11; i++) {
    const double len = holes[i][2], w = holes[i][3], a = holes[i][4];
    const auto xz = L(holes[i][0], holes[i][1]);
    const double x = xz[0], z = xz[1];
    auto piece = [&](double u, double v) { return std::array<double, 2>{x + jsCos(a) * u - jsSin(a) * v, z + jsSin(a) * u + jsCos(a) * v}; };
    const std::array<double, 2> qq[4] = {piece(-len / 2, -w / 2), piece(len / 2, -w / 2), piece(len / 2, w / 2), piece(-len / 2, w / 2)};
    V3 q[4];
    for (int k = 0; k < 4; k++) q[k] = V3{qq[k][0], 0.12, qq[k][1]};
    out.quad({q[3], q[2], q[1], q[0]}, V3{0, 1, 0}, UVR, GREEN, 0);
    for (int k = 0; k < 4; k++) strut(out, V3{q[k][0], 0.1, q[k][2]}, V3{q[(k + 1) % 4][0], 0.1, q[(k + 1) % 4][2]}, 0.1, 0.12, Rgb{0.55, 0.42, 0.3});
    const auto f = piece(len / 2 - 0.6, 0);
    prism(out, f[0], f[1], 0.1, 1.3, 0.02, 4, Rgb{0.9, 0.9, 0.9});
    box(out, f[0] + 0.15, 1.15, f[1], 0.15, 0.1, 0.01, (i % 2) ? Rgb{0.85, 0.15, 0.12} : Rgb{0.95, 0.8, 0.15}, 0);
    if (i % 3 == 0) { const auto s = piece(-len / 2 - 1, w); box(out, s[0], 0.9, s[1], 0.8, 0.9, 0.7, Rgb{0.58, 0.42, 0.28}, surfaceTag("clapboard")); }
    if (i % 3 == 1) {
      const auto s = piece(0, w + 0.6);
      strut(out, V3{s[0] - 0.8, 0, s[1]}, V3{s[0], 2.2, s[1]}, 0.1, 0.1, Rgb{0.4, 0.3, 0.2});
      strut(out, V3{s[0] + 0.8, 0, s[1]}, V3{s[0], 2.2, s[1]}, 0.1, 0.1, Rgb{0.4, 0.3, 0.2});
    }
  }
  const auto wxz = L(1943, -2482);
  box(out, wxz[0], 0.08, wxz[1], 4, 0.08, 1.2, Rgb{0.2, 0.4, 0.75}, 0);
  struct S { double ux, uz; Rgb c; };
  const S sails[4] = {{1916, -2462, Rgb{0.9, 0.5, 0.6}}, {1930, -2462, Rgb{0.2, 0.6, 0.6}}, {1946, -2464, Rgb{0.8, 0.7, 0.5}}, {1958, -2478, Rgb{0.9, 0.5, 0.6}}};
  for (const S& s : sails) {
    const auto xz = L(s.ux, s.uz);
    const double x = xz[0], z = xz[1];
    shadeSail(out, std::array<V3, 3>{V3{x - 2, 2.8, z - 1.6}, V3{x + 2, 3.4, z - 1.2}, V3{x, 2.6, z + 2}}, s.c);
  }
}

inline bool has(const std::string& key) {
  return key == "sparkTent" || key == "sparkUmbrella" || key == "sparkTruck" || key == "sparkSocial" || key == "stagecoachGreens";
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "sparkTent") { sparkTent(out, fit); return true; }
  if (key == "sparkUmbrella") { sparkUmbrella(out, fit); return true; }
  if (key == "sparkTruck") { sparkTruck(out, fit); return true; }
  if (key == "sparkSocial") { sparkSocial(out); return true; }
  if (key == "stagecoachGreens") { stagecoachGreens(out); return true; }
  return false;
}

}  // namespace sf_mission_bay_b_ts
}  // namespace geo
