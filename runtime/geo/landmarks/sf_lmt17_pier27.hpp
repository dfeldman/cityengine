// lmT17: sf/pier27.ts (pier27Plaza). Line-by-line; `// pier27.ts:N`. `sign()` is a documented no-op; the `out.plants` pushes fill MeshBuilder.plants. File-local names in geo::sf_lmt17_pier27_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "../earcut.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_lmt17_pier27_ts {

using Q2 = std::array<double, 2>;
inline const std::vector<Q2> LAWN = {{-39.2, 22.6}, {-26.3, 36.1}, {-21.3, 35.5}, {-21.7, 32.7}, {32.1, 24.2}, {31.3, 18.3}, {37.3, 17.6}, {28.7, -57.0},
  {27.0, -58.0}, {17.7, -42.8}, {7.9, -29.3}, {-1.1, -17.9}, {-10.2, -7.2}, {-24.3, 8.0}};  // :14
inline const std::vector<Q2> EDGE = {{27.0, -58.0}, {17.7, -42.8}, {7.9, -29.3}, {-1.1, -17.9}, {-10.2, -7.2}, {-24.3, 8.0}, {-39.2, 22.6}};
inline const std::vector<std::vector<Q2>> PLANTERS = {
  {{36.4, -33.5}, {35.5, -41.2}, {34.0, -41.0}, {34.9, -33.3}},
  {{41.1, 8.0}, {40.4, 0.3}, {38.6, 0.4}, {39.3, 8.1}},
  {{24.4, 30.3}, {43.8, 28.0}, {41.4, 10.5}, {38.0, 11.0}, {39.5, 24.6}, {24.1, 26.7}},
  {{14.3, 31.5}, {22.1, 30.5}, {21.8, 28.9}, {14.1, 29.9}},
  {{-18.6, 35.5}, {-10.8, 34.5}, {-11.0, 32.8}, {-18.8, 33.8}},
};
constexpr double RISE = 1.25, FALL = 34, BAND = 2.6;
const Rgb STEEL_P27{0.3, 0.31, 0.32};  // pier27.ts:48 STEEL
const Rgb GRASS{0.19, 0.3, 0.12}, SOIL{0.42, 0.36, 0.2}, CONCRETE{0.7, 0.69, 0.66}, CAP{0.76, 0.75, 0.72};

inline double hash(double x, double z, double k) {  // :41
  const double s = jsSin(x * 127.1 + z * 311.7 + k * 74.7) * 43758.5453;
  return s - std::floor(s);
}

struct EdgeD { double d, nx, nz; };
inline EdgeD fromEdge(double x, double z) {  // :43
  EdgeD best = {INFINITY, 0, 0};
  for (size_t i = 0; i + 1 < EDGE.size(); i++) {
    const double ax = EDGE[i][0], az = EDGE[i][1], bx = EDGE[i + 1][0], bz = EDGE[i + 1][1], dx = bx - ax, dz = bz - az, L = jsHypot({dx, dz});
    const double t = jsMax(0, jsMin(1, ((x - ax) * dx + (z - az) * dz) / (L * L)));
    const double d = jsHypot({ax + dx * t - x, az + dz * t - z});
    if (d < best.d) best = {d, -dz / L, dx / L};
  }
  return best;
}
inline double lift(double x, double z) {  // :55
  const double t = jsMin(1, fromEdge(x, z).d / FALL);
  return 0.1 + (RISE - 0.1) * (1 - t * t * (3 - 2 * t)) + 0.05 * jsSin(x * 0.31) * jsSin(z * 0.27) - 0.05;
}

using YFn = std::function<double(double, double)>;
using CFn = std::function<Rgb(double, double)>;

// :60
inline void surfaceFn(MeshBuilder& out, const std::vector<Q2>& ring, const YFn& y, double max, const CFn& c, double tag) {
  std::vector<double> flat;
  for (const auto& p : ring) { flat.push_back(p[0]); flat.push_back(p[1]); }
  const auto idx = earcut(flat, {});
  std::function<void(const Q2&, const Q2&, const Q2&, int)> tri = [&](const Q2& a, const Q2& b, const Q2& d, int depth) {
    const double ab = jsHypot({a[0] - b[0], a[1] - b[1]}), bd = jsHypot({b[0] - d[0], b[1] - d[1]}), da = jsHypot({d[0] - a[0], d[1] - a[1]});
    const double m = jsMax(jsMax(ab, bd), da);
    if (m > max && depth < 10) {
      if (m == ab) { const Q2 p = {(a[0] + b[0]) / 2, (a[1] + b[1]) / 2}; tri(a, p, d, depth + 1); tri(p, b, d, depth + 1); }
      else if (m == bd) { const Q2 p = {(b[0] + d[0]) / 2, (b[1] + d[1]) / 2}; tri(a, b, p, depth + 1); tri(a, p, d, depth + 1); }
      else { const Q2 p = {(d[0] + a[0]) / 2, (d[1] + a[1]) / 2}; tri(a, b, p, depth + 1); tri(p, b, d, depth + 1); }
      return;
    }
    const double cx = (a[0] + b[0] + d[0]) / 3, cz = (a[1] + b[1] + d[1]) / 3;
    auto P = [&](const Q2& p) -> V3 { return {p[0], y(p[0], p[1]), p[1]}; };
    out.quad({{P(a), P(d), P(b), P(b)}}, {0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {1, 1}}}, c(cx, cz), tag);
  };
  for (size_t i = 0; i < idx.size(); i += 3) tri(ring[idx[i]], ring[idx[i + 1]], ring[idx[i + 2]], 0);
}

// :80
inline void skirt(MeshBuilder& out, const std::vector<Q2>& ring, const YFn& top, double y0, const Rgb& c, double tag, const std::function<bool(int)>& skip = nullptr, bool inward = false) {
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const Q2& a = ring[i]; const Q2& b = ring[(i + 1) % ring.size()]; area += a[0] * b[1] - b[0] * a[1]; }
  const double s = (area > 0 ? 1 : -1) * (inward ? -1 : 1);
  for (size_t i = 0; i < ring.size(); i++) {
    if (skip && skip((int)i)) continue;
    const Q2& a = ring[i]; const Q2& b = ring[(i + 1) % ring.size()];
    const double nx = s * (b[1] - a[1]), nz = -s * (b[0] - a[0]);
    out.quad({{{a[0], y0, a[1]}, {b[0], y0, b[1]}, {b[0], top(b[0], b[1]), b[1]}, {a[0], top(a[0], a[1]), a[1]}}}, {nx, 0, nz}, UVQ, c, tag);
  }
}

// :92
inline void wallRun(MeshBuilder& out, const Q2& a, const Q2& b, double w, double y0, double y1, const Rgb& c, const Rgb& top, double tag) {
  const double dx = b[0] - a[0], dz = b[1] - a[1], L = jsOr1(jsHypot({dx, dz}));
  const double ox = (-dz / L) * w / 2, oz = (dx / L) * w / 2;
  auto q = [&](const Q2& u, double s, double y) -> V3 { return {u[0] + ox * s, y, u[1] + oz * s}; };
  out.quad({{q(a, 1, y0), q(b, 1, y0), q(b, 1, y1), q(a, 1, y1)}}, {ox, 0, oz}, UVQ, c, tag);
  out.quad({{q(b, -1, y0), q(a, -1, y0), q(a, -1, y1), q(b, -1, y1)}}, {-ox, 0, -oz}, UVQ, c, tag);
  out.quad({{q(a, 1, y1), q(b, 1, y1), q(b, -1, y1), q(a, -1, y1)}}, {0, 1, 0}, UVQ, top, tag);
  out.quad({{q(a, -1, y0), q(a, 1, y0), q(a, 1, y1), q(a, -1, y1)}}, {-dx, 0, -dz}, UVQ, c, tag);
  out.quad({{q(b, 1, y0), q(b, -1, y0), q(b, -1, y1), q(b, 1, y1)}}, {dx, 0, dz}, UVQ, c, tag);
}

// :194
inline bool inside(const std::vector<Q2>& r, double x, double z) {
  bool o = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    if ((r[i][1] > z) != (r[j][1] > z) && x < ((r[j][0] - r[i][0]) * (z - r[i][1])) / (r[j][1] - r[i][1]) + r[i][0]) o = !o;
  }
  return o;
}

// :104
inline void pier27Plaza(MeshBuilder& out, const Fit&) {
  const double AS = surfaceTag("concrete"), LAWNTAG = 0;
  const CFn shade = [&](double x, double z) -> Rgb {
    if (fromEdge(x, z).d < BAND) return SOIL;
    const double k = 0.94 + 0.08 * hash(jsRound(x / 3), jsRound(z / 3), 1);
    return {GRASS[0] * k, GRASS[1] * k, GRASS[2] * k};
  };
  surfaceFn(out, LAWN, lift, 3, shade, LAWNTAG);
  skirt(out, LAWN, [](double x, double z) { return lift(x, z) + 0.02; }, -0.3, CONCRETE, AS, [](int i) { return i >= 7; });
  std::vector<Q2> pts;
  for (size_t i = 0; i < EDGE.size(); i++) {
    const Q2& a = EDGE[i == 0 ? 0 : i - 1];
    const Q2& b = EDGE[std::min(EDGE.size() - 1, i + 1)];
    const double dx = b[0] - a[0], dz = b[1] - a[1], L = jsHypot({dx, dz});
    pts.push_back({EDGE[i][0] - (dz / L) * 0.35, EDGE[i][1] + (dx / L) * 0.35});
  }
  for (size_t i = 0; i + 1 < pts.size(); i++) {
    const Q2& a = pts[i]; const Q2& b = pts[i + 1];
    const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
    const int n = (int)jsMax(1, jsRound(L / 6));
    for (int k = 0; k < n; k++) {
      const double u0 = (double)k / n, u1 = (double)(k + 1) / n;
      const Q2 p0 = {a[0] + (b[0] - a[0]) * u0, a[1] + (b[1] - a[1]) * u0}, p1 = {a[0] + (b[0] - a[0]) * u1, a[1] + (b[1] - a[1]) * u1};
      const double tone = 0.96 + 0.06 * hash(p0[0], p0[1], 2);
      wallRun(out, p0, p1, 0.5, -0.3, RISE + 0.3, {CONCRETE[0] * tone, CONCRETE[1] * tone, CONCRETE[2] * tone}, CAP, AS);
    }
  }
  wallRun(out, pts.back(), {-30.6, 31.6}, 0.5, -0.3, 0.9, CONCRETE, CAP, AS);
  {  // pier27.ts:153
    const Q2 a = pts[3], b = pts[4];
    const double mx = (a[0] + b[0]) / 2, mz = (a[1] + b[1]) / 2;
    const double dx = b[0] - a[0], dz = b[1] - a[1], L = jsHypot({dx, dz});
    const double nx = -dz / L, nz = dx / L;
    SignSpec s1; s1.type = "flat"; s1.text = "CRUISE TERMINAL PLAZA"; s1.h = 0.32; s1.face = "grotesque"; s1.weight = "bold"; s1.colour = STEEL_P27; s1.lit = "none";
    sign(out, s1, signPoint(mx + nx * 0.27, RISE * 0.62, mz + nz * 0.27, jsAtan2(nx, nz)));
    const Q2 c = pts[1], d = pts[2];
    SignSpec s2; s2.type = "flat"; s2.text = "PORT OF SAN FRANCISCO"; s2.h = 0.2; s2.face = "grotesque"; s2.colour = STEEL_P27; s2.lit = "none";
    sign(out, s2, signPoint((c[0] + d[0]) / 2 + nx * 0.27, RISE * 0.6, (c[1] + d[1]) / 2 + nz * 0.27, jsAtan2(nx, nz)));
  }
  // pier27.ts:167 the band behind the wall: golden grasses in drifts, yucca, heather; standing on the lifted ground (dy)
  for (size_t i = 0; i + 1 < EDGE.size(); i++) {
    const double ax = EDGE[i][0], az = EDGE[i][1], bx = EDGE[i + 1][0], bz = EDGE[i + 1][1], L = jsHypot({bx - ax, bz - az});
    const double ix = -(bz - az) / L, iz = (bx - ax) / L;
    for (double s = 0; s < L; s += 0.7) {
      for (const double off : {0.4, 1.0, 1.6, 2.2}) {
        const double h = hash(ax + s, az + off, 3);
        if (h < 0.06) continue;
        const double x = ax + ((bx - ax) / L) * s - ix * off + (hash(s, off, 4) - 0.5) * 0.4;
        const double z = az + ((bz - az) / L) * s - iz * off + (hash(off, s, 5) - 0.5) * 0.4;
        const std::string species = h > 0.93 ? "yucca" : off < 0.5 && h > 0.6 ? "heather" : h > 0.5 ? "dry_grass" : "prairie_grass";
        const double hh = species == "yucca" ? 1.3 + h * 0.6 : species == "heather" ? 0.55 : 0.95 + h * 0.45;
        PlantReq q; q.x = x; q.z = z; q.species = species; q.h = hh; q.spin = hash(x, z, 6) * M_PI * 2; q.hasDy = true; q.dy = lift(x, z);
        out.plants.push_back(q);
      }
    }
  }
  for (const auto& ring : PLANTERS) {
    skirt(out, ring, [](double, double) { return 0.55; }, -0.2, CONCRETE, AS);
    surfaceFn(out, ring, [](double, double) { return 0.52; }, 4, [](double, double) { return SOIL; }, AS);
    double xs = INFINITY, xe = -INFINITY, zs = INFINITY, ze = -INFINITY;
    for (const auto& q : ring) { xs = jsMin(xs, q[0]); xe = jsMax(xe, q[0]); zs = jsMin(zs, q[1]); ze = jsMax(ze, q[1]); }
    for (double x = xs + 0.5; x < xe; x += 0.9) for (double z = zs + 0.5; z < ze; z += 0.9) {
      if (!inside(ring, x, z)) continue;
      const double h = hash(x, z, 7);
      PlantReq q; q.x = x; q.z = z; q.species = h > 0.5 ? "dry_grass" : "prairie_grass"; q.h = 0.6 + h * 0.3; q.spin = h * 6.28; q.hasDy = true; q.dy = 0.52;
      out.plants.push_back(q);
    }
  }
}

}  // namespace sf_lmt17_pier27_ts
}  // namespace geo
