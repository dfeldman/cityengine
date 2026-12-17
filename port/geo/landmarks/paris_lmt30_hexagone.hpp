// lmT30: paris/museums/hexagone-balard.ts, with modern.ts `piers` (ribbons/wound are already ported in paris_rivegauche_common.hpp / paris_museums_modern.hpp).
// Line-by-line; `// file.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "paris_rivegauche_common.hpp"
#include "paris_palaces_common.hpp"
#include "paris_museums_modern.hpp"
#include "models.hpp"
#include "kit.hpp"
#include "../earcut.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmt30 {
namespace hexagone_ts {
using ::geo::palaces::pts;
using HV = std::array<double, 3>;
constexpr double HX = 136;  // :14
constexpr double HZ = 84.7;
inline const Ring& OUTER() { static const Ring r = pts({135.9, 84.7, -135.2, 81.1, -135.9, 38.4, -93.3, 36.7, -69.1, -7.2, -69.7, -37, -51.9, -38, -32.8, -79.6, 37.4, -81.3, 41.4, -76.1, 61, -76.4, 64.5, -82.5, 133.9, -84.7,
  134.4, -48.2, 132.1, -46.5, 132.6, -40.2, 135.4, -38.2, 135.3, -5.5, 132, -2.2, 132.1, 5.1, 135.9, 8.6}); return r; }
inline const std::vector<Ring>& COURTS() {
  static const std::vector<Ring> v = {
    pts({118.6, 63.7, 117.5, 8.6, 89.8, 9.6, 84.6, 18.6, 109.6, 64.3}),
    pts({117.7, -3.1, 117.7, -38.2, 95.5, -37.8, 105.7, -19.9, 96.2, -1.8}),
    pts({97.1, 63.9, 78.1, 30, 68.8, 46.9, 48.2, 47.4, 58.6, 65.6}),
    pts({118.4, -48.7, 118.2, -67.5, 77.6, -66.4, 89.2, -48.4}),
    pts({95, -19.6, 84.1, -38.1, 51.9, -36.6, 72.7, -1.8, 84.6, -1.7}),
    pts({72.1, 19.9, 54, -9.5, 36.4, 27.2, 42.3, 36.7, 62.8, 36.7}),
    pts({42.5, 66.3, 34.9, 49.3, -4.5, 49, -18.3, 31.3, -37.4, 69.2}),
    pts({77.1, -47.9, 65.3, -65.7, 37.3, -65, 28.5, -48}),
    pts({44.5, -20.8, 37.1, -33.8, 21.7, -33.5, 14.5, -19.6, 22.5, -6.7, 37.4, -7.1}),
    pts({32.2, 9.2, -6.5, 9, -12, 19, -0.5, 37.1, 17.8, 37.2}),
    pts({11, -2.6, -28.7, -63.9, -43.6, -34.5, -23.6, -2.5}),
    pts({24.3, -64.6, -15.4, -64.7, 5.4, -30.6}),
    pts({-25.3, 17.7, -49.8, -22.2, -81.5, 36.2, -34, 35.1}),
    pts({-39.7, 45.5, -119.2, 48.8, -119.6, 71.7, -51.9, 69.6}),
  };
  return v;
}
inline const Rgb WALL = {0.72, 0.72, 0.7};  // :37
inline const Rgb PIER = {0.78, 0.78, 0.76};
inline const Rgb RIBBON = {0.22, 0.27, 0.31};
inline const Rgb ZINC = {0.2, 0.22, 0.25};
inline const Rgb SOLAR = {0.13, 0.42, 0.42};
inline const Rgb SOLAR2 = {0.5, 0.72, 0.68};
inline const std::array<std::array<double, 4>, 5> PEAKS = {{{-2, 41, 70, 21}, {46, -32, 62, 19}, {98, 4, 46, 14}, {-70, 40, 52, 13}, {-30, -45, 42, 12}}};  // :46

// modern.ts:50 — upright strips at a pitch along every wall of `min` or more
inline void piers(MeshBuilder& out, const std::vector<Ring>& rings, double y0, double y1, double pitch, double w, const Rgb& c, double d = 0.1, double min = 4) {
  for (const Ring& r : ::geo::modern_ts::wound(rings)) {
    for (size_t i = 0; i < r.size(); i++) {
      const EdgeAt e = edgeAt(r, (int)i);
      if (e.L < min) continue;
      const double n = jsMax(1, jsRound(e.L / pitch));
      auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
      for (int j = 0; j <= n; j++) {
        const double u = (e.L * j) / n;
        out.quad({{P(jsMax(0, u - w / 2), y0), P(jsMin(e.L, u + w / 2), y0), P(jsMin(e.L, u + w / 2), y1), P(jsMax(0, u - w / 2), y1)}}, V3{e.nx, 0, e.nz}, UVQ, c, 0);
      }
    }
  }
}

// :125 One face of the folded roof, both sides drawn
inline void face(MeshBuilder& out, const HV& a, const HV& b, const HV& c) {
  const double ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2];
  const double vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
  double nx = uy * vz - uz * vy;
  double ny = uz * vx - ux * vz;
  double nz = ux * vy - uy * vx;
  const double l = jsOr1(jsHypot({nx, ny, nz}));
  nx /= l; ny /= l; nz /= l;
  if (ny < 0) { nx = -nx; ny = -ny; nz = -nz; }
  const V3 N = {nx, ny, nz};
  const double area = l / 2;
  const double lng = jsMax(jsMax(jsHypot({ux, uy, uz}), jsHypot({vx, vy, vz})), jsHypot({ux - vx, uy - vy, uz - vz}));
  const bool solar = ny < 0.985 && nz > -0.02 && area > 260 && (2 * area) / lng > 9;
  const Rgb col = solar ? SOLAR : ny < 0.985 ? ZINC : shade(ZINC, 0.9);
  out.quad({{a, b, c, c}}, N, UVQ, col, 0);
  if (!solar) return;
  // :139
  std::array<std::array<HV, 3>, 3> sides = {{{a, b, c}, {b, c, a}, {c, a, b}}};
  auto len = [](const HV& p, const HV& q) -> double { return jsHypot({p[0] - q[0], p[2] - q[2]}); };
  std::stable_sort(sides.begin(), sides.end(), [&](const std::array<HV, 3>& m, const std::array<HV, 3>& n) { return len(n[0], n[1]) - len(m[0], m[1]) < 0; });
  const HV p = sides[0][0], q = sides[0][1], t = sides[0][2];
  const double rows = jsMin(6, jsMax(2, jsRound(len(p, q) / 12)));
  auto at = [&](const HV& o, double s) -> V3 { return {o[0] + (t[0] - o[0]) * s + nx * 0.1, o[1] + (t[1] - o[1]) * s + ny * 0.1, o[2] + (t[2] - o[2]) * s + nz * 0.1}; };
  for (int k = 0; k < rows; k++) {
    const double s0 = (k + 0.2) / (rows + 0.5);
    const double s1 = (k + 0.72) / (rows + 0.5);
    out.quad({{at(p, s0), at(q, s0), at(q, s1), at(p, s1)}}, N, UVQ, k % 2 ? SOLAR2 : shade(SOLAR, 0.7), 0);
  }
}

// :65
inline void draw(MeshBuilder& out) {
  const double E = 24;
  std::vector<Ring> all = {OUTER()};
  for (const auto& c : COURTS()) all.push_back(c);
  const std::vector<Ring> rings = ::geo::modern_ts::wound(all);
  std::vector<std::array<double, 2>> floors;
  for (double y = 4.4; y < E - 1; y += 3.8) floors.push_back({y, y + 2.1});
  ::geo::rivegauche_ts::ribbons(out, rings, floors, RIBBON, 0.05, 0.4, 3);
  piers(out, {rings[0]}, 3.6, E, 2.7, 1.1, PIER, 0.1, 6);
  ::geo::rivegauche_ts::ribbons(out, {rings[0]}, {{0, 3.6}}, shade(RIBBON, 1.25), 0.05, 0.5, 6);
  ::geo::rivegauche_ts::ribbons(out, {rings[0]}, {{E - 0.5, E}}, PIER, 0.22, 0);

  auto peak = [&](const P2& p) -> double {
    double m = 0;
    for (const auto& pk : PEAKS) m = jsMax(m, pk[3] * jsMax(0, 1 - std::hypot(p.x - pk[0], p.z - pk[1]) / pk[2]));
    return m;
  };
  auto up = [&](const P2& p, int k) -> double {
    if (k == 0) return E + 0.6 + 0.12 * peak(p);
    return E + 4 + peak(p);
  };
  // :80
  for (size_t k = 0; k < rings.size(); k++) {
    const Ring& r = rings[k];
    for (size_t i = 0; i < r.size(); i++) {
      const EdgeAt e = edgeAt(r, (int)i);
      const double ya = up(e.a, (int)k);
      const double yb = up(e.b, (int)k);
      const V3 n = {e.nx, 0, e.nz};
      out.quad({{{e.a.x, 0, e.a.z}, {e.b.x, 0, e.b.z}, {e.b.x, E, e.b.z}, {e.a.x, E, e.a.z}}}, n, UVQ, WALL, 0);
      out.quad({{{e.a.x, E, e.a.z}, {e.b.x, E, e.b.z}, {e.b.x, yb, e.b.z}, {e.a.x, ya, e.a.z}}}, n, UVQ, k == 0 ? ZINC : shade(SOLAR2, 0.72), 0);
    }
  }

  // :92 the roof
  std::vector<double> flat;
  std::vector<uint32_t> holes;
  std::vector<double> ys;
  for (size_t k = 0; k < rings.size(); k++) {
    if (k > 0) holes.push_back((uint32_t)(flat.size() / 2));
    for (const P2& p : rings[k]) {
      flat.push_back(p.x);
      flat.push_back(p.z);
      ys.push_back(up(p, (int)k));
    }
  }
  const auto tri = ::geo::earcut(flat, holes);
  for (size_t i = 0; i < tri.size(); i += 3) {
    HV v[3];
    for (int m = 0; m < 3; m++) { const uint32_t j = tri[i + m]; v[m] = {flat[2 * j], ys[j], flat[2 * j + 1]}; }
    face(out, v[0], v[1], v[2]);
  }
}
}  // namespace hexagone_ts

// :56
inline void hexagoneBalard(MeshBuilder& out, const Fit& fit) {
  ::geo::palaces::fitted(out, fit, hexagone_ts::HX, hexagone_ts::HZ, [](MeshBuilder& q) { hexagone_ts::draw(q); });
}

}  // namespace lmt30
}  // namespace geo
