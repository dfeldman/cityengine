// landmarks/paris/rivegauche/common.ts — the part rive-gauche.ts and zoo.ts use: centroid, noise, normalOf, panel, hipFan, arc, stripWall, stripSlope,
// plus museums/modern.ts `ribbons` (:38). Line-by-line; `// common.ts:N`. Namespace geo::rivegauche_ts. (loft, ringAt, cap, bed are not ported:
// no placed lmR21 builder uses them. `sign` from ../../signage.ts is a documented no-op side channel: the callers omit it.)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_wall.hpp"
#include "paris_museums_modern.hpp"

namespace geo {
namespace rivegauche_ts {
using palaces::wallOn;
using modern_ts::wound;
using modern_ts::hull;
// common.ts:23
inline P2 centroid(const Ring& r) {
  double sx = 0, sz = 0;
  for (const P2& p : r) sx = sx + p.x;
  for (const P2& p : r) sz = sz + p.z;
  return {sx / r.size(), sz / r.size()};
}
// common.ts:32 — a seeded 0..1
inline double noise(double a, double b) { const double v = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return v - std::floor(v); }
// common.ts:35 — the normal of a quad a, b, c, d, turned away from `inner`
inline V3 normalOf(const V3& a, const V3& b, const V3& c, const V3& d, const V3& inner) {
  const double ux = c[0] - a[0], uy = c[1] - a[1], uz = c[2] - a[2];
  const double vx = d[0] - b[0], vy = d[1] - b[1], vz = d[2] - b[2];
  V3 n = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  n = {n[0] / l, n[1] / l, n[2] / l};
  const double mx = (a[0] + b[0] + c[0] + d[0]) / 4, my = (a[1] + b[1] + c[1] + d[1]) / 4, mz = (a[2] + b[2] + c[2] + d[2]) / 4;
  return n[0] * (mx - inner[0]) + n[1] * (my - inner[1]) + n[2] * (mz - inner[2]) < 0 ? V3{-n[0], -n[1], -n[2]} : n;
}
// common.ts:46 — one four-cornered panel with its normal turned away from `inner`
inline void panel(MeshBuilder& out, const std::array<V3, 4>& q, const V3& inner, const Rgb& c, double tag = 0) {
  out.quad(q, normalOf(q[0], q[1], q[2], q[3], inner), UVQ, c, tag);
}
// common.ts:71 — a hipped roof over any plan (top = a smaller ring, or null)
inline void hipFan(MeshBuilder& out, const Ring& ring, double y, double rise, const Rgb& c, double over = 0.5, const Ring* top = nullptr) {
  const Ring r = wound({ring})[0];
  const Ring e = over != 0 ? offsetRing(r, over) : r;
  const P2 m = centroid(r);
  const V3 inner = {m.x, y - 1, m.z};
  for (size_t i = 0; i < e.size(); i++) {
    const size_t j = (i + 1) % e.size();
    const P2 pa = e[i], pb = e[j];
    if (top) {
      const P2 qa = (*top)[i], qb = (*top)[j];
      panel(out, {{V3{pa.x, y, pa.z}, V3{pb.x, y, pb.z}, V3{qb.x, y + rise, qb.z}, V3{qa.x, y + rise, qa.z}}}, inner, c);
    } else {
      panel(out, {{V3{pa.x, y, pa.z}, V3{pb.x, y, pb.z}, V3{m.x, y + rise, m.z}, V3{m.x, y + rise, m.z}}}, inner, c);
    }
  }
}
// common.ts:99 — a ring's points in a run of arcs about (cx, cz)
inline Ring arc(double cx, double cz, double r, double a0, double a1, int n) {
  Ring o;
  for (int i = 0; i <= n; i++) {
    const double a = a0 + ((a1 - a0) * i) / n;
    o.push_back({cx + jsCos(a) * r, cz + jsSin(a) * r});
  }
  return o;
}
// common.ts:107 — an open strip of wall along a polyline, y0..y1, its normals turned away from `inner`
inline void stripWall(MeshBuilder& out, const Ring& line, double y0, double y1, const P2& inner, const Rgb& c, double tag = 0) {
  for (size_t i = 0; i + 1 < line.size(); i++) {
    const P2 a = line[i], b = line[i + 1];
    panel(out, {{V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}}, V3{inner.x, (y0 + y1) / 2, inner.z}, c, tag);
  }
}
// common.ts:115 — a sloped band between two polylines of the same length
inline void stripSlope(MeshBuilder& out, const Ring& a, double ya, const Ring& b, double yb, const V3& inner, const Rgb& c, double tag = 0) {
  for (size_t i = 0; i + 1 < a.size(); i++) {
    panel(out, {{V3{a[i].x, ya, a[i].z}, V3{a[i + 1].x, ya, a[i + 1].z}, V3{b[i + 1].x, yb, b[i + 1].z}, V3{b[i].x, yb, b[i].z}}}, inner, c, tag);
  }
}
// modern.ts:38 — a strip y0..y1 along every wall of `min` or more, `d` proud, stopping `end` short of each corner
inline void ribbons(MeshBuilder& out, const std::vector<Ring>& rings, const std::vector<std::array<double, 2>>& ys, const Rgb& c, double d = 0.06, double end = 0.3, double min = 2) {
  for (const Ring& r : wound(rings)) {
    for (size_t i = 0; i < r.size(); i++) {
      const EdgeAt e = edgeAt(r, (int)i);
      if (e.L < min) continue;
      auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
      for (const auto& yy : ys) out.quad({{P(end, yy[0]), P(e.L - end, yy[0]), P(e.L - end, yy[1]), P(end, yy[1])}}, V3{e.nx, 0, e.nz}, UVQ, c, 0);
    }
  }
}
}  // namespace rivegauche_ts
}  // namespace geo
