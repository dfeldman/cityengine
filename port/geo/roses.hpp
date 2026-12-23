// roses.hpp — src/render/roses.ts (complete): rose bushes, standards, climbers, swags, pergolas, rose beds and borders. Line-by-line port, tagged
// `// roses.ts:N`; Math.sin/cos/hypot/round per js_trig.hpp / jsnum.hpp. Builders are `void name(MeshBuilder&, ...)`. `y(x, z)` the bed top's height.
// Golden: golden/roses.ts; test: tests/roses_test.cpp.
#pragma once
#include "tune.hpp"
#include <cmath>
#include <functional>
#include "landmarks/models.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "js_atrig.hpp"
#include "projection.hpp"  // JS_PI

namespace geo {
namespace rose {

using Rgb = V3;
using Point = P2;
using Levels = std::vector<std::array<double, 2>>;
struct Band { Rgb c; double tag; };

struct RoseCfg {  // roses.ts:23 ROSE
  double BUSH_STEP = 0.72, BUSH_H[2] = {0.55, 0.85}, BUSH_R = 0.5; int BUSH_SIDES = 6; double BED_MAX = 900, LEAF_SHARE = 0.42;
  double STANDARD_STEP = 2.6, STANDARD_H = 1.55, STANDARD_HEAD = 0.36, WEEPING_H = 2.3, WEEPING_R = 0.95, WEEPING_FALL = 1.5;
  double BED_MAX_W = 4.2, BORDER_MAX_AREA = 200, BORDER_IN = 0.55, EDGE_H = 0.24, EDGE_W = 0.22, CLIMBER_H = 2.5, CLIMBER_R = 0.36;
  double SWAG_SAG = 0.55, SWAG_T = 0.26, PERGOLA_STEP = 2.4, PERGOLA_W = 2.6, PERGOLA_H = 2.55, PERGOLA_BEAM = 0.8;
};
inline const RoseCfg ROSE{};
inline const std::array<Rgb, 13> ROSE_VARIETIES = {{  // roses.ts:66
  {0.42, 0.025, 0.04}, {0.3, 0.015, 0.05}, {0.58, 0.05, 0.06}, {0.62, 0.17, 0.3}, {0.72, 0.42, 0.48},
  {0.7, 0.26, 0.17}, {0.72, 0.44, 0.17}, {0.7, 0.56, 0.1}, {0.74, 0.71, 0.6}, {0.66, 0.15, 0.12},
  {0.45, 0.22, 0.42}, {0.55, 0.06, 0.26}, {0.75, 0.6, 0.45}}};
inline const Rgb ROSE_LEAF{0.035, 0.085, 0.03}, STEM{0.1, 0.085, 0.05}, TRELLIS{0.03, 0.07, 0.05};  // :71-74
inline const double FOLIAGE = surfaceTag("foliage"), BLOSSOM = surfaceTag("blossom");  // :76-77
TUNE(double, FIXED, 0);

inline double roseNoise(double a, double b) {  // :80
  const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return v - std::floor(v);
}
inline Rgb toned(const Rgb& c, double f) { return {c[0] * f, c[1] * f, c[2] * f}; }  // :84
inline Rgb varietyOf(double seed) {  // :86
  const size_t n = ROSE_VARIETIES.size();
  return ROSE_VARIETIES[(size_t)std::fmod(std::floor(roseNoise(seed, 11) * (double)n), (double)n)];
}

// :92 a round lump about (x, z): rings of [height, radius] from the bottom up, each band its own colour and surface, closed by a flat top
inline void lump(MeshBuilder& out, double x, double y, double z, const Levels& levels, const std::vector<Band>& bands, double sides, double phase, double seed) {
  auto at = [&](double k, size_t l) -> V3 {
    const double a = (k / sides) * 2 * JS_PI + phase;
    const double r = levels[l][1] * (0.84 + roseNoise(seed + std::fmod(k, sides), (double)l) * 0.32);
    return {x + jsSin(a) * r, y + levels[l][0], z + jsCos(a) * r};
  };
  for (size_t l = 0; l + 1 < levels.size(); l++) {
    const double y0 = levels[l][0], r0 = levels[l][1], y1 = levels[l + 1][0], r1 = levels[l + 1][1];
    const double up = (r0 - r1) / jsMax(0.01, y1 - y0), len = jsHypot({1, up});
    const Band& b = bands[(size_t)jsMin((double)l, (double)bands.size() - 1)];
    for (double k = 0; k < sides; k++) {
      const double a = ((k + 0.5) / sides) * 2 * JS_PI + phase;
      out.quad({{at(k, l), at(k + 1, l), at(k + 1, l + 1), at(k, l + 1)}}, {jsSin(a) / len, up / len, jsCos(a) / len}, UVQ, toned(b.c, 0.88 + roseNoise(k + seed, (double)l) * 0.24), b.tag);
    }
  }
  const size_t top = levels.size() - 1;
  const Rgb& c = bands.back().c;
  for (double k = 0; k + 2 < sides; k += 2) out.quad({{at(0, top), at(k + 1, top), at(k + 2, top), at(jsMin(k + 3, sides), top)}}, {0, 1, 0}, UVQ, c, bands.back().tag);
}

// :112 a bush rose: a leafy foot under a cap of bloom, h tall
inline void roseBush(MeshBuilder& out, double x, double y, double z, double h, const Rgb& bloom, double seed) {
  const double R = h * ROSE.BUSH_R, L = h * ROSE.LEAF_SHARE;
  lump(out, x, y, z, {{0, R * 0.45}, {L, R}, {h * 0.82, R * 0.86}, {h, R * 0.42}},
       {{ROSE_LEAF, FOLIAGE}, {bloom, BLOSSOM}, {bloom, BLOSSOM}}, ROSE.BUSH_SIDES, seed * 0.9, seed);
}

// :119 a thin upright of square section
inline void stake(MeshBuilder& out, double x, double z, double y0, double y1, double r, const Rgb& c) {
  const Point q[4] = {{x + r, z + r}, {x + r, z - r}, {x - r, z - r}, {x - r, z + r}};
  const double n[4][2] = {{1, 0}, {0, -1}, {-1, 0}, {0, 1}};
  for (int i = 0; i < 4; i++) {
    const Point a = q[(i + 1) % 4], b = q[i];
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {n[i][0], 0, n[i][1]}, UVQ, c, FIXED);
  }
}

// :129 a standard ("rosier tige"): a bare stem with a ball of roses on top at h. weeping: a pleureur on its umbrella frame
inline void standardRose(MeshBuilder& out, double x, double y, double z, const Rgb& bloom, double seed, bool weeping = false, double h = NAN) {
  if (std::isnan(h)) h = weeping ? ROSE.WEEPING_H : ROSE.STANDARD_H;
  if (weeping) {
    const double R = ROSE.WEEPING_R, F = ROSE.WEEPING_FALL;
    stake(out, x, z, y, y + h, 0.035, STEM);
    lump(out, x, y + h - F, z, {{0, R * 0.98}, {F * 0.55, R}, {F, R * 0.86}, {F + 0.25, R * 0.5}, {F + 0.38, 0.12}},
         {{bloom, BLOSSOM}, {bloom, BLOSSOM}, {ROSE_LEAF, FOLIAGE}, {bloom, BLOSSOM}}, 8, seed, seed);
    return;
  }
  const double r = ROSE.STANDARD_HEAD;
  stake(out, x, z, y, y + h - r * 0.6, 0.022, STEM);
  lump(out, x, y + h - r, z, {{0, r * 0.3}, {r * 0.5, r * 0.95}, {r * 1.25, r * 0.9}, {r * 1.7, r * 0.35}},
       {{ROSE_LEAF, FOLIAGE}, {bloom, BLOSSOM}, {bloom, BLOSSOM}}, 6, seed, seed);
}

// :145 a climber trained up a post, h tall: the green post and a column of leaf and bloom round it
inline void climber(MeshBuilder& out, double x, double y, double z, const Rgb& bloom, double seed, double h = NAN, bool post = true) {
  if (std::isnan(h)) h = ROSE.CLIMBER_H;
  if (post) stake(out, x, z, y, y + h + 0.12, 0.05, TRELLIS);
  const double R = ROSE.CLIMBER_R;
  lump(out, x, y, z, {{0, R * 0.55}, {h * 0.3, R}, {h * 0.65, R * 1.05}, {h, R * 0.7}},
       {{ROSE_LEAF, FOLIAGE}, {bloom, BLOSSOM}, {bloom, BLOSSOM}}, 6, seed, seed);
}

// :153 a square tube along a polyline: a rope of roses, a beam
inline void tube(MeshBuilder& out, const std::vector<V3>& pts, double w, double h, const Rgb& c, double tag) {
  for (size_t i = 1; i < pts.size(); i++) {
    const V3 a = pts[i - 1], b = pts[i];
    const double dx = b[0] - a[0], dz = b[2] - a[2], L = jsOr1(jsHypot({dx, dz}));
    const double nx = -dz / L, nz = dx / L;
    const double hw = w / 2, hh = h / 2;
    auto P = [&](const V3& p, double s, double t) -> V3 { return {p[0] + nx * hw * s, p[1] + hh * t, p[2] + nz * hw * s}; };
    out.quad({{P(a, 1, -1), P(b, 1, -1), P(b, 1, 1), P(a, 1, 1)}}, {nx, 0, nz}, UVQ, c, tag);
    out.quad({{P(b, -1, -1), P(a, -1, -1), P(a, -1, 1), P(b, -1, 1)}}, {-nx, 0, -nz}, UVQ, c, tag);
    out.quad({{P(a, -1, 1), P(a, 1, 1), P(b, 1, 1), P(b, -1, 1)}}, {0, 1, 0}, UVQ, toned(c, 1.1), tag);
    out.quad({{P(a, 1, -1), P(a, -1, -1), P(b, -1, -1), P(b, 1, -1)}}, {0, -1, 0}, UVQ, toned(c, 0.7), tag);
  }
}

// :168 a garland of roses hung between two posts' heads, sagging `sag` at mid-span
inline void swag(MeshBuilder& out, const V3& a, const V3& b, const Rgb& bloom, double sag = NAN) {
  if (std::isnan(sag)) sag = ROSE.SWAG_SAG;
  const double n = 7;
  std::vector<V3> pts;
  for (double i = 0; i <= n; i++) {
    const double t = i / n;
    pts.push_back({a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t - sag * 4 * t * (1 - t), a[2] + (b[2] - a[2]) * t});
  }
  tube(out, pts, ROSE.SWAG_T, ROSE.SWAG_T, bloom, BLOSSOM);
}

// :181 a rose PERGOLA from a to b; ground(x, z) the ground under a point
inline void pergola(MeshBuilder& out, const Point& a, const Point& b, const std::function<double(double, double)>& ground, double seed, double w = NAN, double h = NAN) {
  if (std::isnan(w)) w = ROSE.PERGOLA_W;
  if (std::isnan(h)) h = ROSE.PERGOLA_H;
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 1) return;
  const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L, nx = -uz, nz = ux;
  const double n = jsMax(1, jsRound(L / ROSE.PERGOLA_STEP));
  auto at = [&](double t, double s) -> Point { return {a.x + ux * L * t + nx * s * w / 2, a.z + uz * L * t + nz * s * w / 2}; };
  for (double s : {-1.0, 1.0}) {
    std::vector<V3> beam;
    for (double k = 0; k <= n; k++) {
      const Point p = at(k / n, s);
      const double y = ground(p.x, p.z);
      stake(out, p.x, p.z, y, y + h, 0.06, TRELLIS);
      climber(out, p.x - nx * s * 0.15, y, p.z - nz * s * 0.15, varietyOf(seed + k * 2 + (s > 0 ? 1 : 0)), seed + k * 7 + s, h * 0.96, false);
      beam.push_back({p.x, y + h + 0.05, p.z});
    }
    tube(out, beam, 0.1, 0.16, TRELLIS, FIXED);
  }
  const double m = jsMax(1, jsRound(L / ROSE.PERGOLA_BEAM));
  for (double k = 0; k <= m; k++) {
    const Point p = at(k / m, -1.15), q = at(k / m, 1.15);
    const double y = ground((p.x + q.x) / 2, (p.z + q.z) / 2) + h + 0.18;
    tube(out, {{p.x, y, p.z}, {q.x, y, q.z}}, 0.07, 0.1, TRELLIS, FIXED);
  }
  for (double k = 0; k < n; k++) {
    const Rgb bloom = varietyOf(seed + k * 2);
    for (double s : {-1.0, 1.0}) {
      const Point p = at((k + 0.1) / n, s * 0.82), q = at((k + 0.9) / n, s * 0.82);
      const double y = ground(p.x, p.z) + h + 0.26;
      tube(out, {{p.x, y, p.z}, {q.x, y, q.z}}, 0.7, 0.3, bloom, BLOSSOM);
    }
    if (roseNoise(seed, k) < 0.45) {
      const Point p = at((k + 0.5) / n, -0.5), q = at((k + 0.5) / n, 0.5);
      const double y = ground(p.x, p.z) + h + 0.3;
      tube(out, {{p.x, y, p.z}, {q.x, y, q.z}}, 0.9, 0.26, bloom, BLOSSOM);
    }
  }
}

inline bool insideRing(const std::vector<Point>& r, double x, double z) {  // :219
  bool c = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) c = !c;
  }
  return c;
}
inline double areaOf(const std::vector<Point>& r) {  // :226
  double a = 0;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) a += r[j].x * r[i].z - r[i].x * r[j].z;
  return std::fabs(a / 2);
}

enum class Role { Roses, Border, Lawn };
struct RoseBedShape { Role role; double width; Point spine[2]; double area; };  // :233
inline RoseBedShape roseBedShape(const std::vector<Point>& ring) {  // :234
  double width = INFINITY;
  Point spine[2] = {ring[0], ring[0]};
  for (size_t i = 0; i < ring.size(); i++) {
    const Point p = ring[i], q = ring[(i + 1) % ring.size()];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.4) continue;
    const double ux = (q.x - p.x) / L, uz = (q.z - p.z) / L;
    double v0 = INFINITY, v1 = -INFINITY, u0 = INFINITY, u1 = -INFINITY;
    for (const Point& r : ring) {
      const double v = -(r.x - p.x) * uz + (r.z - p.z) * ux, u = (r.x - p.x) * ux + (r.z - p.z) * uz;
      v0 = jsMin(v0, v); v1 = jsMax(v1, v); u0 = jsMin(u0, u); u1 = jsMax(u1, u);
    }
    if (v1 - v0 < width) {
      width = v1 - v0;
      const double vm = (v0 + v1) / 2, m = jsMin(1.2, (u1 - u0) / 4);
      auto P = [&](double u) -> Point { return {p.x + ux * u - uz * vm, p.z + uz * u + ux * vm}; };
      spine[0] = P(u0 + m); spine[1] = P(u1 - m);
    }
  }
  const double area = areaOf(ring);
  const Role role = width <= ROSE.BED_MAX_W ? Role::Roses : area <= ROSE.BORDER_MAX_AREA ? Role::Border : Role::Lawn;
  return {role, width, {spine[0], spine[1]}, area};
}

inline double bushStep(double area) { return jsMax(ROSE.BUSH_STEP, std::sqrt(area / ROSE.BED_MAX)); }  // :259

using HeightFn = std::function<double(double, double)>;
inline const HeightFn ZERO_Y = [](double, double) { return 0.0; };

// :265 a bed's roses in the part of it inside x0..x1, z0..z1: bushes on a staggered grid, the bed's one variety, standards down a narrow bed's spine
inline void roseBed(MeshBuilder& out, const std::vector<Point>& ring, const RoseBedShape& shape, double seed, double x0, double z0, double x1, double z1, const HeightFn& y = ZERO_Y) {
  const Rgb bloom = varietyOf(seed);
  const double step = bushStep(shape.area);
  const double h0 = ROSE.BUSH_H[0], h1 = ROSE.BUSH_H[1];
  for (double zi = std::ceil(z0 / step); zi * step < z1; zi++) {
    const double z = zi * step;
    const double odd = (double)(toInt32(zi) & 1);
    for (double x = (std::ceil(x0 / step - odd * 0.5) + odd * 0.5) * step; x < x1; x += step) {
      const double px = x + (roseNoise(x, z + 3) - 0.5) * step * 0.3, pz = z + (roseNoise(x + 3, z) - 0.5) * step * 0.3;
      if (!rose::insideRing(ring, px, pz)) continue;
      roseBush(out, px, y(px, pz), pz, h0 + roseNoise(z, x) * (h1 - h0), toned(bloom, 0.9 + roseNoise(x, z + 9) * 0.2), std::floor(px * 7 + pz * 13));
    }
  }
  if (ROSE.STANDARD_STEP <= 0) return;
  const Point a = shape.spine[0], b = shape.spine[1];
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  const double n = jsMax(1, jsRound(L / ROSE.STANDARD_STEP));
  for (double k = 0; k <= n; k++) {
    const double px = a.x + ((b.x - a.x) * k) / n, pz = a.z + ((b.z - a.z) * k) / n;
    if (px < x0 || px >= x1 || pz < z0 || pz >= z1) continue;
    standardRose(out, px, y(px, pz), pz, toned(bloom, 1.05), seed * 31 + k);
  }
}

// :289 a row of bushes just inside a lawn's edge, its part in x0..x1, z0..z1
inline void roseBorder(MeshBuilder& out, const std::vector<Point>& ring, double seed, double x0, double z0, double x1, double z1, const HeightFn& y = ZERO_Y) {
  const Rgb bloom = varietyOf(seed);
  const size_t N = ring.size();
  double cx = 0, cz = 0;
  for (const Point& p : ring) { cx += p.x; cz += p.z; }
  cx /= (double)N; cz /= (double)N;
  std::vector<Point> inner;
  for (const Point& p : ring) { const double d = jsOr1(jsHypot({p.x - cx, p.z - cz})), k = jsMax(0, d - ROSE.BORDER_IN) / d; inner.push_back({cx + (p.x - cx) * k, cz + (p.z - cz) * k}); }
  const double h0 = ROSE.BUSH_H[0], h1 = ROSE.BUSH_H[1];
  for (size_t i = 0; i < N; i++) {
    const Point p = inner[i], q = inner[(i + 1) % N];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    const double n = std::floor(L / ROSE.BUSH_STEP);
    for (double k = 0; k < n; k++) {
      const double t = (k + 0.5) / n, px = p.x + (q.x - p.x) * t, pz = p.z + (q.z - p.z) * t;
      if (px < x0 || px >= x1 || pz < z0 || pz >= z1 || !rose::insideRing(ring, px, pz)) continue;
      roseBush(out, px, y(px, pz), pz, h0 + roseNoise(pz, px) * (h1 - h0), toned(bloom, 0.9 + roseNoise(px, pz) * 0.2), (double)i * 37 + k);
    }
  }
}

}  // namespace rose
}  // namespace geo
