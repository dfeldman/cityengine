// garden_hedge.hpp — garden.ts boxHedge/clippedHedgeRow, copied verbatim (lmT7) from garden_plant.hpp into a header that can sit in one
// translation unit with the landmark headers (garden_plant.hpp pulls city_clutter.hpp, whose ClockOpts collides with parts.hpp's). Names live in geo::gh.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "landmarks/models.hpp"

namespace geo {
namespace gh {
using Point = P2;
inline const Rgb HEDGE{0.035, 0.085, 0.03}, HEDGE_FOOT{0.02, 0.045, 0.018}, HEDGE_TOP{0.06, 0.13, 0.042};
inline double noise(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }
inline Rgb toned(const Rgb& c, double f) { return {c[0] * f, c[1] * f, c[2] * f}; }
inline const double CLIPPED_T = surfaceTag("clipped");
TUNE(double, HEDGE_SINK, 0.06); TUNE(double, HEDGE_MITRE_MAX, 2.4);
struct HedgeLook { std::vector<V2> profile; double step, cell, wobbleW, wobbleH, tone, sky, lift, bump, bumpCell; };
inline const HedgeLook& BOX_LOOK() {
  static const HedgeLook l{{{0.8, 0}, {1, 0.45}, {0.93, 0.84}, {0.6, 0.97}, {0, 1}}, 2.2, 1.7, 0.07, 0.06, 0.1, 0.7, 0, 0, 1};
  return l;
}
inline HedgeLook crownLook(double lift) {
  return HedgeLook{{{0, 0}, {0.7, 0.01}, {0.95, 0.12}, {1, 0.4}, {0.97, 0.75}, {0.82, 0.95}, {0.4, 1}, {0, 1}}, 1.2, 2.6, 0.1, 0.07, 0.16, 0.6, lift, 0.22, 0.8};
}
inline double smooth(double x, double z, double cell, double salt) {  // :135
  const double gx = x / cell, gz = z / cell, ix = std::floor(gx), iz = std::floor(gz), fx = gx - ix, fz = gz - iz;
  const double sx = fx * fx * (3 - 2 * fx), sz = fz * fz * (3 - 2 * fz);
  auto n = [&](double i, double j) { return noise(i + salt * 17.3, j - salt * 5.1); };
  const double top = n(ix, iz) + (n(ix + 1, iz) - n(ix, iz)) * sx, bot = n(ix, iz + 1) + (n(ix + 1, iz + 1) - n(ix, iz + 1)) * sx;
  return top + (bot - top) * sz;
}
inline void smoothQuad(MeshBuilder& out, const V3 p[4], const V3 n[4], const Rgb c[4], double kind) {  // :145
  const size_t base = out.positions.size() / 3;
  for (int i = 0; i < 4; i++) {
    out.positions.insert(out.positions.end(), {p[i][0], p[i][1], p[i][2]});
    out.normals.insert(out.normals.end(), {n[i][0], n[i][1], n[i][2]});
    out.uvs.insert(out.uvs.end(), {UVQ[i][0], UVQ[i][1]});
    out.colors.insert(out.colors.end(), {c[i][0], c[i][1], c[i][2], kind});
  }
  const double mx = n[0][0] + n[1][0] + n[2][0] + n[3][0], my = n[0][1] + n[1][1] + n[2][1] + n[3][1], mz = n[0][2] + n[1][2] + n[2][2] + n[3][2];
  const double ax = p[1][0] - p[0][0], ay = p[1][1] - p[0][1], az = p[1][2] - p[0][2];
  const double bx = p[2][0] - p[0][0], by = p[2][1] - p[0][1], bz = p[2][2] - p[0][2];
  const double facing = (ay * bz - az * by) * mx + (az * bx - ax * bz) * my + (ax * by - ay * bx) * mz;
  const uint32_t b = (uint32_t)base;
  if (facing > 0) out.indices.insert(out.indices.end(), {b, b + 2, b + 1, b, b + 3, b + 2});
  else out.indices.insert(out.indices.end(), {b, b + 1, b + 2, b, b + 2, b + 3});
}
struct HRing { std::vector<V3> p, n; std::vector<Rgb> c; };
inline void hedgeCap(MeshBuilder& out, const HRing& r, double ux, double uz, double sky = 0.7) {  // :221
  const double m = jsHypot({1, sky});
  const V3 n = {ux / m, sky / m, uz / m};
  const int N = (int)r.p.size();
  const double half = (N - 1) / 2.0;
  for (int k = 0; k < half; k++) {
    const int l0 = k, l1 = k + 1, r0 = N - 1 - k, r1 = N - 2 - k;
    const V3 P[4] = {r.p[l0], r.p[r0], r.p[r1], r.p[l1]}; const V3 Nn[4] = {n, n, n, n}; const Rgb C[4] = {r.c[l0], r.c[r0], r.c[r1], r.c[l1]};
    smoothQuad(out, P, Nn, C, CLIPPED_T);
  }
}
// :129 boxHedge
inline void boxHedge(MeshBuilder& out, const Point& a, const Point& b, double h, double w, const Rgb& foot, const Rgb& side, const Rgb& top,
                     const std::optional<Point>& prev, const std::optional<Point>& next, const HedgeLook& o = BOX_LOOK()) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.05) return;
  const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
  const double nx = -uz, nz = ux;
  const double hw = w / 2;
  struct End { double x, z; bool cap; };
  auto end = [&](const std::optional<Point>& d) -> End {
    if (!d) return {nx, nz, true};
    double mx = -d->z + nx, mz = d->x + nz;
    const double m = jsHypot({mx, mz});
    if (m < 1e-6) return {nx, nz, true};
    mx /= m; mz /= m;
    const double s = 1 / (mx * nx + mz * nz);
    return s > HEDGE_MITRE_MAX || s < 0 ? End{nx, nz, true} : End{mx * s, mz * s, false};
  };
  const End A = end(prev), B = end(next);
  const double ax = A.x, az = A.z, bx = B.x, bz = B.z;
  const bool capA = A.cap, capB = B.cap;
  const auto& P = o.profile;
  const int K = (int)P.size();
  std::vector<V2> pn;
  for (int i = 0; i < K; i++) {
    const V2 p0 = P[std::max(0, i - 1)], p1 = P[std::min(K - 1, i + 1)];
    double s = (p1[1] - p0[1]) * h, y = -(p1[0] - p0[0]) * hw;
    if (i == K - 1) { s = 0; y = 1; }
    const double m = jsOr1(jsHypot({s, y}));
    pn.push_back({s / m, y / m + (o.lift > 0 ? o.sky * jsMax(0.15, jsMin(1, 0.5 + y / m)) : o.sky)});
  }
  std::vector<Rgb> shade;
  for (int i = 0; i < K; i++) {
    const double t = o.lift > 0 ? P[i][1] : (double)i / (K - 1);
    const Rgb& from = t < 0.34 ? foot : side; const Rgb& to = t < 0.34 ? side : top;
    const double f = t < 0.34 ? t / 0.34 : (t - 0.34) / 0.66;
    shade.push_back({from[0] + (to[0] - from[0]) * f, from[1] + (to[1] - from[1]) * f, from[2] + (to[2] - from[2]) * f});
  }
  const double steps = jsMax(1, jsRound(L / o.step));
  auto ring = [&](double t) -> HRing {
    const double x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
    const double sx = ax + (bx - ax) * t, sz = az + (bz - az) * t;
    const double ww = hw * (1 + (smooth(x, z, o.cell, 1) - 0.5) * 2 * o.wobbleW);
    const double hh = h * (1 + (smooth(x, z, o.cell, 2) - 0.5) * 2 * o.wobbleH);
    const double tone = 1 + (smooth(x, z, o.cell * 1.3, 3) - 0.5) * 2 * o.tone;
    HRing r;
    for (int j = -(K - 1); j <= K - 1; j++) {
      const int i = K - 1 - std::abs(j);
      const double sg = j < 0 ? 1 : -1;
      const double q = P[i][0], y = P[i][1];
      const double off = q * ww * sg;
      const double ns = pn[i][0], ny = pn[i][1];
      const double m = jsHypot({ns, ny});
      const V3 nv = {(nx * ns * sg) / m, ny / m, (nz * ns * sg) / m};
      V3 pv = {x + sx * off, o.lift + (y == 0 && o.lift == 0 ? -HEDGE_SINK : y * hh), z + sz * off};
      if (o.bump > 0 && !(q == 0 && y == 0 && o.lift == 0)) {
        const double d = (smooth(pv[0] + pv[1] * 0.7, pv[2] - pv[1] * 0.4, o.bumpCell, 4) - 0.5) * 2 * o.bump;
        pv[0] += nv[0] * d; pv[1] += nv[1] * d * 0.6; pv[2] += nv[2] * d;
      }
      r.p.push_back(pv); r.n.push_back(nv); r.c.push_back(toned(shade[i], tone));
    }
    return r;
  };
  HRing r0 = ring(0);
  const HRing first = r0;
  for (double s = 1; s <= steps; s++) {
    HRing r1 = ring(s / steps);
    for (size_t j = 0; j + 1 < r0.p.size(); j++) {
      const V3 P4[4] = {r0.p[j], r1.p[j], r1.p[j + 1], r0.p[j + 1]}; const V3 N4[4] = {r0.n[j], r1.n[j], r1.n[j + 1], r0.n[j + 1]}; const Rgb C4[4] = {r0.c[j], r1.c[j], r1.c[j + 1], r0.c[j + 1]};
      smoothQuad(out, P4, N4, C4, CLIPPED_T);
    }
    if (s == steps && capB) hedgeCap(out, r1, ux, uz, o.sky);
    r0 = std::move(r1);
  }
  if (capA) hedgeCap(out, first, -ux, -uz, o.sky);
}
// :218 clippedHedgeRow (lmT7): a row along `line` (closed: a ring, every corner mitred), h tall and w wide, each vertex lifted by ground(x, z)
inline void clippedHedgeRow(MeshBuilder& out, const std::vector<Point>& line, double h, double w, bool closed, const std::function<double(double, double)>& ground = nullptr, double minEdge = 0.3) {
  std::vector<Point> pts;
  for (const Point& p : line) if (pts.empty() || jsHypot({p.x - pts.back().x, p.z - pts.back().z}) >= minEdge) pts.push_back(p);
  if (closed && pts.size() > 2 && jsHypot({pts[0].x - pts.back().x, pts[0].z - pts.back().z}) < minEdge) pts.pop_back();
  const int N = (int)pts.size(), E = closed ? N : N - 1;
  if (N < 2) return;
  auto dir = [&](int i) -> Point { const Point a = pts[i % N], b = pts[(i + 1) % N]; const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z})); return {(b.x - a.x) / L, (b.z - a.z) / L}; };
  const size_t v0 = out.positions.size();
  for (int i = 0; i < E; i++) {
    const std::optional<Point> prev = (closed || i > 0) ? std::optional<Point>(dir((i + N - 1) % N)) : std::nullopt;
    const std::optional<Point> next = (closed || i < E - 1) ? std::optional<Point>(dir((i + 1) % N)) : std::nullopt;
    boxHedge(out, pts[i], pts[(i + 1) % N], h, w, HEDGE_FOOT, HEDGE, HEDGE_TOP, prev, next);
  }
  if (ground) for (size_t i = v0; i < out.positions.size(); i += 3) out.positions[i + 1] += ground(out.positions[i], out.positions[i + 2]);
}

}  // namespace gh
}  // namespace geo
