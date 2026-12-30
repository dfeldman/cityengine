// lmF4 (c): paris/monuments/hautes-herbes.ts and paris/rivegauche/duo.ts. Line-by-line; `// file.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "paris_rivegauche_common.hpp"

namespace geo {
namespace lmf4 {
namespace hh_ts {
inline const Rgb STEEL = hex("#a7acb2");
inline const Rgb STEEL_DARK = hex("#8a8f95");
inline const Rgb GILT = hex("#c9a24a");
constexpr double W0 = 0.17;  // :20
constexpr double THICK = 0.025;
constexpr double GILT_SHARE = 0.22;
constexpr int SEGS = 14;
constexpr double SAND_R = 3.4;  // :28
struct Blade { double x, z, h, toward, bend, face; bool gilt; };
inline const std::array<Blade, 8> BLADES = {{  // :36
  {-0.95, 0.10, 4.0, 75, 0.75, 20, true}, {-0.70, -0.35, 3.3, 60, 0.40, 80, false}, {-0.25, 0.45, 3.9, 25, 0.30, 120, false},
  {-0.05, -0.15, 4.7, 40, 0.85, 60, true}, {0.20, 0.30, 4.1, 330, 0.20, 10, true}, {0.40, -0.40, 4.9, 80, 0.65, 150, false},
  {0.75, 0.05, 4.3, 115, 1.05, 40, false}, {1.05, -0.25, 3.0, 200, 0.30, 100, true}}};
inline V3 add(const V3& a, const V3& b, double s = 1) { return {a[0] + b[0] * s, a[1] + b[1] * s, a[2] + b[2] * s}; }  // :56
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline V3 norm(const V3& a) { const double l = jsOr1(jsHypot({a[0], a[1], a[2]})); return {a[0] / l, a[1] / l, a[2] / l}; }

// hautes-herbes.ts:87 One ribbon: its centreline rises and sweeps over, the width tapering to a point.
inline void blade(MeshBuilder& q, const Blade& b, double tag) {
  const double G = plaza_common_ts::G;
  const double ta = (b.toward * M_PI) / 180, fa = (b.face * M_PI) / 180;
  const V3 sweep = {jsSin(ta), 0, jsCos(ta)};
  const V3 across = {jsSin(fa), 0, jsCos(fa)};
  const double y0 = G - 0.1;
  auto centre = [&](double t) -> V3 { return add({b.x, y0 + t * (b.h - 0.1), b.z}, sweep, b.bend * t * t); };
  auto width = [&](double t) { return W0 * std::pow(1 - t, 0.7) + 0.004; };
  const double split = b.gilt ? 0.5 - GILT_SHARE : 0.5;
  for (int i = 0; i < SEGS; i++) {
    const double t0 = (double)i / SEGS, t1 = (double)(i + 1) / SEGS;
    const V3 c0 = centre(t0), c1 = centre(t1);
    const double w0 = width(t0), w1 = width(t1);
    const V3 up = norm({c1[0] - c0[0], c1[1] - c0[1], c1[2] - c0[2]});
    const V3 n = norm(cross(across, up));
    auto at = [&](const V3& c, double w, double s, double f) -> V3 { return add(add(c, across, w * s), n, THICK / 2 * f); };
    for (const double f : {1.0, -1.0}) {
      const V3 nn = {n[0] * f, n[1] * f, n[2] * f};
      q.quad({{at(c0, w0, -0.5, f), at(c0, w0, split, f), at(c1, w1, split, f), at(c1, w1, -0.5, f)}}, nn, UVQ, STEEL, tag);
      if (b.gilt) q.quad({{at(c0, w0, split, f), at(c0, w0, 0.5, f), at(c1, w1, 0.5, f), at(c1, w1, split, f)}}, nn, UVQ, GILT, tag);
    }
    for (const double s : {0.5, -0.5}) {
      const V3 en = {across[0] * jsSign(s), 0, across[2] * jsSign(s)};
      q.quad({{at(c0, w0, s, -1), at(c0, w0, s, 1), at(c1, w1, s, 1), at(c1, w1, s, -1)}}, en, UVQ, (s > 0 && b.gilt) ? GILT : STEEL_DARK, tag);
    }
  }
}
// hautes-herbes.ts:73
inline void draw(MeshBuilder& q) {
  const double metal = surfaceTag("metal");
  for (const Blade& b : BLADES) blade(q, b, metal);
}
// hautes-herbes.ts:52
inline void hautesHerbes(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, SAND_R, SAND_R, [](MeshBuilder& q) { draw(q); }); }
}  // namespace hh_ts

namespace duo_ts {
using rivegauche_ts::centroid;
using rivegauche_ts::noise;
using rivegauche_ts::panel;
constexpr double HX = 68.7;  // :5
constexpr double HZ = 58.2;
inline Ring DUO1() { return palaces::pts({68.7, -26.4, 43.3, -5.6, 14.7, 6.8, -19.1, -7.2, 31.4, -58.2}); }  // :8
inline Ring DUO2() { return palaces::pts({6.7, 21.5, -21.1, 41.5, -49.5, 58.2, -68.7, 48.7, -28.9, 8.6, -21.1, 0.9}); }
constexpr double H1 = 180;
constexpr double H2 = 122;

// duo.ts:14 Panes of a mirrored wall on one lofted face.
inline void facets(MeshBuilder& out, const P2& a0, const P2& b0, double y0, const P2& a1, const P2& b1, double y1, const V3& inner, double seed, double pitch, int rows) {
  const double L = jsHypot({b0.x - a0.x, b0.z - a0.z});
  const int n = (int)std::max(1.0, jsRound(L / pitch));
  for (int j = 0; j < rows; j++) {
    const double v0 = (double)j / rows, v1 = (double)(j + 1) / rows;
    auto P = [&](double u, double v) -> V3 {
      const double ax = a0.x + (a1.x - a0.x) * v, az = a0.z + (a1.z - a0.z) * v;
      const double bx = b0.x + (b1.x - b0.x) * v, bz = b0.z + (b1.z - b0.z) * v;
      return {ax + (bx - ax) * u, y0 + (y1 - y0) * v, az + (bz - az) * u};
    };
    for (int i = 0; i < n; i++) {
      const double u0 = (double)i / n, u1 = (double)(i + 1) / n;
      const double k = noise(seed + i * 3.1, j * 1.7);
      const Rgb c = k > 0.95 ? hex("#3d5266") : k > 0.82 ? hex("#7f9db4") : k > 0.2 ? hex("#a3bfd2") : hex("#bcd2e0");
      panel(out, {{P(u0, v0), P(u1, v0), P(u1, v1), P(u0, v1)}}, inner, shade(c, 0.97 + noise(i, seed + j) * 0.06));
    }
  }
}
// duo.ts:34
inline Ring about(const Ring& r, double k, double dx, double dz) {
  const P2 m = centroid(r);
  Ring o;
  for (const P2& p : r) o.push_back({m.x + (p.x - m.x) * k + dx, m.z + (p.z - m.z) * k + dz});
  return o;
}
// duo.ts:40 A lofted stage of a tower, its faces in panes.
inline void stage(MeshBuilder& out, const Ring& a, double ya, const Ring& b, double yb, double seed, double floor) {
  const P2 m = centroid(a);
  const V3 inner = {m.x, (ya + yb) / 2, m.z};
  const int rows = (int)std::max(1.0, jsRound((yb - ya) / floor));
  for (size_t i = 0; i < a.size(); i++) {
    const size_t j = (i + 1) % a.size();
    facets(out, a[i], a[j], ya, b[i], b[j], yb, inner, seed + i * 13, 6.4, rows);
  }
}
// duo.ts:51 The dark recessed storey between two stages, and the sliced roof.
inline void slicedTop(MeshBuilder& out, const Ring& ring, double y, double dirX, double dirZ, double rise) {
  const P2 m = centroid(ring);
  std::vector<double> ds;
  for (const P2& p : ring) ds.push_back((p.x - m.x) * dirX + (p.z - m.z) * dirZ);
  const double d0 = *std::min_element(ds.begin(), ds.end()), d1 = *std::max_element(ds.begin(), ds.end());
  auto top = [&](size_t i) -> V3 { return {ring[i].x, y + (rise * (ds[i] - d0)) / jsOr1(d1 - d0), ring[i].z}; };
  const V3 inner = {m.x, y, m.z};
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    panel(out, {{{ring[i].x, y, ring[i].z}, {ring[j].x, y, ring[j].z}, top(j), top(i)}}, inner, hex("#9fb4c3"));
    const V3 c = {m.x, y + rise / 2, m.z};
    panel(out, {{top(i), top(j), c, c}}, {m.x, y - 10, m.z}, hex("#5f6a70"));
  }
}
// duo.ts:92
inline void tower(MeshBuilder& out, const Ring& plan, double H, double waist, double shoulder, double /*_id*/, double leanX, double leanZ, double seed) {
  const double y1 = H * waist;
  const double y2 = y1 + 7;
  const double y3 = H * shoulder;
  const Ring shaftTop = about(plan, 1.14, leanX * waist, leanZ * waist);
  stage(out, plan, 0, shaftTop, y1, seed, 8.4);
  const Ring inRing = about(plan, 1.03, leanX * waist, leanZ * waist);
  const Rgb dark = hex("#1d2429");
  const P2 m = centroid(shaftTop);
  for (size_t i = 0; i < plan.size(); i++) {
    const size_t j = (i + 1) % plan.size();
    panel(out, {{{shaftTop[i].x, y1, shaftTop[i].z}, {shaftTop[j].x, y1, shaftTop[j].z}, {inRing[j].x, y1, inRing[j].z}, {inRing[i].x, y1, inRing[i].z}}}, {m.x, y1 + 5, m.z}, shade(dark, 1.3));
    panel(out, {{{inRing[i].x, y1, inRing[i].z}, {inRing[j].x, y1, inRing[j].z}, {inRing[j].x, y2, inRing[j].z}, {inRing[i].x, y2, inRing[i].z}}}, {m.x, y1, m.z}, dark);
  }
  const Ring headFoot = about(plan, 1.2, leanX * (waist + 0.05), leanZ * (waist + 0.05));
  for (size_t i = 0; i < plan.size(); i++) {
    const size_t j = (i + 1) % plan.size();
    panel(out, {{{inRing[i].x, y2, inRing[i].z}, {inRing[j].x, y2, inRing[j].z}, {headFoot[j].x, y2, headFoot[j].z}, {headFoot[i].x, y2, headFoot[i].z}}}, {m.x, y2 + 5, m.z}, hex("#58646c"));
  }
  const Ring headTop = about(plan, 1.26, leanX, leanZ);
  stage(out, headFoot, y2, headTop, y3, seed + 5, 8.4);
  slicedTop(out, headTop, y3, leanX == 0 ? 1 : jsSign(leanX), 0.4 * jsSign(leanZ), H - y3);
  stage(out, about(plan, 1.002, 0, 0), 0, about(plan, 1.012, leanX * 0.04, leanZ * 0.04), 8, seed + 9, 8);
}
// duo.ts:81
inline void toursDuo(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) {
    tower(q, rivegauche_ts::wound({DUO1()})[0], H1, 0.72, 0.9, 1, 7.5, -7, 11);
    tower(q, rivegauche_ts::wound({DUO2()})[0], H2, 0.68, 0.9, 2, -6, 6, 37);
  });
}
}  // namespace duo_ts
}  // namespace lmf4
}  // namespace geo
