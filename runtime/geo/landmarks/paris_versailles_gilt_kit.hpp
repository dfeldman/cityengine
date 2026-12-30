// landmarks/paris/versailles/minor/gilt-kit.ts — small sculpture helpers for the Versailles basins: tagged ellipsoids along an axis, gilded
// creatures, rock piles. Complete line-by-line port; `// gilt-kit.ts:N` tags. Names live in geo::gilt_kit_ts.
#pragma once
#include <cmath>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"

namespace geo {
namespace gilt_kit_ts {

inline const Rgb GILT = hex("#d4a82e");   // gilt-kit.ts:7
inline const double giltTag = surfaceTag("metal");   // gilt-kit.ts:8

// gilt-kit.ts:12 an ellipsoid from a to b (the long axis), radius r across (rv vertical-ish squash), n slices round, 4 rings along
inline void ell(MeshBuilder& out, const V3& a, const V3& b, double r, const Rgb& c, double rv, double tag = giltTag, int n = 6) {
  const V3 d{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  const double len = jsOr1(jsHypot({d[0], d[1], d[2]}));
  const V3 t{d[0] / len, d[1] / len, d[2] / len};
  V3 u{t[2], 0, -t[0]};
  const double ul = jsHypot({u[0], u[2]});
  if (ul < 1e-3) u = {1, 0, 0};
  else u = {u[0] / ul, 0, u[2] / ul};
  const V3 v{t[1] * u[2] - t[2] * u[1], t[2] * u[0] - t[0] * u[2], t[0] * u[1] - t[1] * u[0]};
  const int K = 4;
  auto ring = [&](int k, int j) -> V3 {
    const double s = ((double)k / K) * 2 - 1, rad = std::sqrt(jsMax(0, 1 - s * s)), th = ((double)j / n) * M_PI * 2;
    const double m[3] = {a[0] + d[0] * (0.5 + 0.5 * s), a[1] + d[1] * (0.5 + 0.5 * s), a[2] + d[2] * (0.5 + 0.5 * s)};
    const double cu = jsCos(th) * r * rad, cv = jsSin(th) * rv * rad;
    return {m[0] + u[0] * cu + v[0] * cv, m[1] + u[1] * cu + v[1] * cv, m[2] + u[2] * cu + v[2] * cv};
  };
  for (int k = 0; k < K; k++) {
    for (int j = 0; j < n; j++) {
      const V3 p0 = ring(k, j), p1 = ring(k, j + 1), p2 = ring(k + 1, j + 1), p3 = ring(k + 1, j);
      const V3 mid{(p0[0] + p1[0] + p2[0] + p3[0]) / 4, (p0[1] + p1[1] + p2[1] + p3[1]) / 4, (p0[2] + p1[2] + p2[2] + p3[2]) / 4};
      const V3 cen{(a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2};
      const V3 nn{mid[0] - cen[0], mid[1] - cen[1], mid[2] - cen[2]};
      const double l = jsOr1(jsHypot({nn[0], nn[1], nn[2]}));
      out.quad({{p0, p1, p2, p3}}, {nn[0] / l, nn[1] / l, nn[2] / l}, UVQ, shade(c, 0.9 + 0.2 * (j % 2)), tag);
    }
  }
}

// gilt-kit.ts:42 a gilded lizard at (x,y,z) heading yaw, body length L
inline void lizard(MeshBuilder& out, double x, double y, double z, double yaw, double L, const Rgb& c = GILT) {
  const double fx = jsSin(yaw), fz = jsCos(yaw), sx = fz, sz = -fx;
  auto P = [&](double f, double s, double h) -> V3 { return {x + fx * f * L + sx * s * L, y + h * L, z + fz * f * L + sz * s * L}; };
  ell(out, P(-0.25, 0, 0.1), P(0.3, 0, 0.12), 0.19 * L, c, 0.14 * L);
  ell(out, P(0.28, 0, 0.12), P(0.5, 0, 0.14), 0.13 * L, c, 0.1 * L);
  ell(out, P(-0.25, 0, 0.1), P(-0.65, 0.05, 0.07), 0.1 * L, c, 0.07 * L);
  ell(out, P(-0.65, 0.05, 0.07), P(-1.0, 0.2, 0.04), 0.06 * L, c, 0.045 * L);
  for (const double f : {0.15, -0.12}) for (const double s : {-1.0, 1.0}) {
    ell(out, P(f, s * 0.08, 0.1), P(f + 0.05, s * 0.3, 0.02), 0.06 * L, c, 0.05 * L, giltTag, 4);
  }
}

// gilt-kit.ts:57 a gilded frog: squat body, big head with bulging eyes, folded hind legs
inline void frog(MeshBuilder& out, double x, double y, double z, double yaw, double L, const Rgb& c = GILT) {
  const double fx = jsSin(yaw), fz = jsCos(yaw), sx = fz, sz = -fx;
  auto P = [&](double f, double s, double h) -> V3 { return {x + fx * f * L + sx * s * L, y + h * L, z + fz * f * L + sz * s * L}; };
  ell(out, P(-0.35, 0, 0.2), P(0.25, 0, 0.3), 0.36 * L, c, 0.28 * L);
  ell(out, P(0.2, 0, 0.3), P(0.55, 0, 0.3), 0.26 * L, c, 0.18 * L);
  for (const double s : {-1.0, 1.0}) {
    ell(out, P(0.42, s * 0.12, 0.42), P(0.46, s * 0.12, 0.5), 0.07 * L, c, 0.07 * L, giltTag, 4);
    ell(out, P(-0.3, s * 0.28, 0.2), P(-0.55, s * 0.4, 0.05), 0.13 * L, c, 0.1 * L, giltTag, 5);
    ell(out, P(0.25, s * 0.2, 0.15), P(0.4, s * 0.3, 0.02), 0.05 * L, c, 0.04 * L, giltTag, 4);
  }
}

inline const double rockTag = surfaceTag("rock");   // gilt-kit.ts:68
// gilt-kit.ts:69 a rough rock pile: n half-buried stubby boulders heaped round (x,z), footprint radius R, top ~H
inline void rockPile(MeshBuilder& out, double x, double y, double z, double R, double H, const Rgb& c, double seed, int n = 9) {
  auto h = [&](double a, double b) -> double { const double v = jsSin(a * 12.9898 + b * 78.233 + seed) * 43758.5453; return v - std::floor(v); };
  for (int i = 0; i < n; i++) {
    const bool centre = i == 0;
    const double a = h(i, 1) * M_PI * 2, d = centre ? 0 : R * (0.35 + 0.45 * h(i, 2));
    const double bh = centre ? H : H * (0.45 + 0.35 * (1 - d / R) + 0.2 * h(i, 3)), br = centre ? R * 0.5 : R * (0.28 + 0.14 * h(i, 4));
    const double bx = x + jsSin(a) * d, bz = z + jsCos(a) * d;
    ell(out, {bx, y - 0.3, bz}, {bx + (h(i, 5) - 0.5) * 0.3, y + bh, bz + (h(i, 6) - 0.5) * 0.3}, br, shade(c, 0.8 + 0.4 * h(i, 7)), br * 0.9, rockTag, 7);
  }
}

// gilt-kit.ts:81 the half-transformed peasant: an upright gilded figure h high
inline void upright(MeshBuilder& out, double x, double y, double z, double h, const Rgb& c = GILT) {
  ell(out, {x, y, z}, {x, y + h * 0.5, z}, h * 0.16, c, h * 0.14, giltTag, 7);
  ell(out, {x, y + h * 0.45, z}, {x, y + h * 0.8, z}, h * 0.17, c, h * 0.13, giltTag, 7);
  ell(out, {x, y + h * 0.78, z}, {x + h * 0.08, y + h * 0.98, z}, h * 0.14, c, h * 0.11, giltTag, 7);
  for (const double s : {-1.0, 1.0}) {
    ell(out, {x + s * h * 0.12, y + h * 0.7, z}, {x + s * h * 0.42, y + h * 0.9, z + h * 0.1}, h * 0.06, c, h * 0.06, giltTag, 5);
    ell(out, {x + s * h * 0.1, y + h * 0.9, z + h * 0.08}, {x + s * h * 0.1, y + h * 1.0, z + h * 0.1}, h * 0.06, c, h * 0.06, giltTag, 5);
  }
}

}  // namespace gilt_kit_ts
}  // namespace geo
