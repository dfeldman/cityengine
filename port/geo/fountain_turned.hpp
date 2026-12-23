// fountain_turned.hpp — PORT-ONLY: turned and cast pieces for fountains (smooth profiles, draped figures, rods, dolphins) and the cast-iron Wallace fountain of the Paris pavements.
// The profiles are (radius, height) pairs from the foot up; every piece lands in the caller's builder with its colour and surface tag. Used by landmarks/fountain_kit.hpp and city_clutter.hpp.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "mesh_builder.hpp"
#include "tune.hpp"
namespace geo {
namespace turned {
using V = std::array<double, 3>;
using Prof = std::vector<std::array<double, 2>>;
constexpr double TAU = 6.283185307179586;
inline void vert(MeshBuilder& o, const V& p, V n, double u, double v, const V& c, double tag) {
  const double l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (l > 1e-9) for (double& q : n) q /= l; else n = {0, 1, 0};
  o.positions.insert(o.positions.end(), {p[0], p[1], p[2]}); o.normals.insert(o.normals.end(), {n[0], n[1], n[2]}); o.uvs.insert(o.uvs.end(), {u, v}); o.colors.insert(o.colors.end(), {c[0], c[1], c[2], tag});
}
/** a triangle turned so that it is seen from the side its corners' normals look to (the winding of MeshBuilder::quad) */
inline void face(MeshBuilder& o, uint32_t a, uint32_t b, uint32_t c) {
  const auto P = [&](uint32_t i, int k) { return o.positions[i * 3 + k]; }; const auto N = [&](int k) { return o.normals[a * 3 + k] + o.normals[b * 3 + k] + o.normals[c * 3 + k]; };
  const double ax = P(b, 0) - P(a, 0), ay = P(b, 1) - P(a, 1), az = P(b, 2) - P(a, 2), bx = P(c, 0) - P(a, 0), by = P(c, 1) - P(a, 1), bz = P(c, 2) - P(a, 2);
  const double d = (ay * bz - az * by) * N(0) + (az * bx - ax * bz) * N(1) + (ax * by - ay * bx) * N(2);
  if (d > 0) std::swap(b, c); o.indices.insert(o.indices.end(), {a, b, c});
}
/** a turned body round (cx, cz): sharp where the profile bends by more than SHARP, smooth elsewhere; lobes > 0: its rim waves in and out (a shell, a gadrooned bowl), deep = how far, of the radius */
TUNE(double, SHARP, 0.62);   // cosine of the bend that stays an edge
inline void lathe(MeshBuilder& o, double cx, double cz, const Prof& p, int n, const V& c, double tag = 0, int lobes = 0, double deep = 0.05, double squash = 1, double turn = 0) {
  const auto nor = [&](size_t k) { const double dr = p[k + 1][0] - p[k][0], dy = p[k + 1][1] - p[k][1], l = std::max(1e-9, std::hypot(dr, dy)); return std::array<double, 2>{dy / l, -dr / l}; };
  const size_t m = p.size() - 1; double run = 0;
  for (size_t k = 0; k < m; k++) {
    const auto q = nor(k); auto lo = q, hi = q; const double len = std::hypot(p[k + 1][0] - p[k][0], p[k + 1][1] - p[k][1]); if (len < 1e-6) continue;
    if (k > 0) { const auto a = nor(k - 1); if (a[0] * q[0] + a[1] * q[1] > SHARP) lo = {a[0] + q[0], a[1] + q[1]}; }
    if (k + 1 < m) { const auto a = nor(k + 1); if (a[0] * q[0] + a[1] * q[1] > SHARP) hi = {a[0] + q[0], a[1] + q[1]}; }
    const uint32_t b = (uint32_t)o.vertexCount(); const double R = std::max(p[k][0], p[k + 1][0]);
    for (int i = 0; i <= n; i++) {
      const double a = turn + TAU * i / n, s = std::sin(a), t = std::cos(a), w = lobes ? 1 - deep * (0.5 + 0.5 * std::cos(lobes * (a - turn))) : 1, dw = lobes ? deep * 0.5 * lobes * std::sin(lobes * (a - turn)) : 0;
      for (int e = 0; e < 2; e++) { const double r = p[k + e][0] * w, y = p[k + e][1]; const auto& g = e ? hi : lo;
        vert(o, {cx + s * r, y, cz + t * r * squash}, {s * g[0] - t * dw * g[0], g[1], (t * g[0] + s * dw * g[0]) / squash}, a * R, run + e * len, c, tag); }
    }
    for (int i = 0; i < n; i++) { const uint32_t v = b + (uint32_t)i * 2; if (p[k][0] > 1e-5) face(o, v, v + 2, v + 3); if (p[k + 1][0] > 1e-5) face(o, v, v + 3, v + 1); }
    run += len;
  }
}
/** a round rod along a path, its radius from r0 to r1 with a belly of `fat` in the middle */
inline void rod(MeshBuilder& o, const std::vector<V>& q, double r0, double r1, int n, const V& c, double tag = 0, double fat = 0) {
  const uint32_t b = (uint32_t)o.vertexCount(); const size_t m = q.size(); V s{1, 0, 0};
  for (size_t i = 0; i < m; i++) {
    const V &a = q[i ? i - 1 : 0], &e = q[std::min(m - 1, i + 1)]; V t{e[0] - a[0], e[1] - a[1], e[2] - a[2]}; const double tl = std::max(1e-9, std::sqrt(t[0] * t[0] + t[1] * t[1] + t[2] * t[2])); for (double& k : t) k /= tl;
    if (i == 0 && std::abs(t[0]) > 0.8) s = {0, 0, 1}; const double d = s[0] * t[0] + s[1] * t[1] + s[2] * t[2]; for (int k = 0; k < 3; k++) s[k] -= d * t[k]; const double sl = std::max(1e-9, std::sqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2])); for (double& k : s) k /= sl;
    const V u{t[1] * s[2] - t[2] * s[1], t[2] * s[0] - t[0] * s[2], t[0] * s[1] - t[1] * s[0]}; const double f = (double)i / (m - 1), r = r0 + (r1 - r0) * f + fat * std::sin(f * M_PI);
    for (int k = 0; k <= n; k++) { const double g = TAU * k / n, x = std::cos(g), y = std::sin(g); const V w{s[0] * x + u[0] * y, s[1] * x + u[1] * y, s[2] * x + u[2] * y}; vert(o, {q[i][0] + w[0] * r, q[i][1] + w[1] * r, q[i][2] + w[2] * r}, w, g * r, f * m * 0.2, c, tag); }
  }
  for (size_t i = 0; i + 1 < m; i++) for (int k = 0; k < n; k++) { const uint32_t v = b + (uint32_t)(i * (n + 1) + k), w = v + n + 1; face(o, v, v + 1, w + 1); face(o, v, w + 1, w); }
}
inline void ball(MeshBuilder& o, double x, double y, double z, double rx, double ry, double rz, const V& c, double tag = 0, int n = 10) {
  Prof p; const int m = std::max(4, n / 2 + 1); for (int i = 0; i <= m; i++) { const double a = M_PI * i / m; p.push_back({std::max(1e-6, std::sin(a) * rx), y - std::cos(a) * ry}); } turned::lathe(o, x, z, p, n, c, tag, 0, 0, rz / rx);
}
/** a draped woman h tall at (x, y, z) facing `yaw`, folds in her dress; arms: 0 by her sides, 1 both raised to carry, 2 one raised */
inline void draped(MeshBuilder& o, double x, double y, double z, double h, double yaw, const V& c, double tag = 0, int arms = 1, int n = 16) {
  const double k = h / 1.7, s = std::sin(yaw), t = std::cos(yaw); const auto at = [&](double a, double b, double f) { return V{x + (a * t + f * s) * k, y + b * k, z + (-a * s + f * t) * k}; };
  turned::lathe(o, x, z, {{0.25 * k, y}, {0.235 * k, y + 0.05 * k}, {0.185 * k, y + 0.45 * k}, {0.19 * k, y + 0.78 * k}, {0.185 * k, y + 0.88 * k}}, n, c, tag, n / 2, 0.16, 0.86, yaw);
  turned::lathe(o, x, z, {{0.2 * k, y + 0.86 * k}, {0.145 * k, y + 1.04 * k}, {0.17 * k, y + 1.24 * k}, {0.185 * k, y + 1.35 * k}, {0.13 * k, y + 1.44 * k}, {0.055 * k, y + 1.48 * k}, {0.052 * k, y + 1.54 * k}}, 12, c, tag, 0, 0, 0.78, yaw);
  const V hd = at(0, 1.62, 0.015); turned::ball(o, hd[0], hd[1], hd[2], 0.082 * k, 0.115 * k, 0.094 * k, c, tag); const V bun = at(0, 1.66, -0.085); turned::ball(o, bun[0], bun[1], bun[2], 0.06 * k, 0.055 * k, 0.06 * k, c, tag, 8);
  for (double d : {-1.0, 1.0}) { const V br = at(d * 0.075, 1.29, 0.12); turned::ball(o, br[0], br[1], br[2], 0.06 * k, 0.06 * k, 0.055 * k, c, tag, 8);
    if (arms == 1 || (arms == 2 && d > 0)) turned::rod(o, {at(d * 0.17, 1.38, 0), at(d * 0.29, 1.5, 0.03), at(d * 0.27, 1.68, 0.04), at(d * 0.16, 1.86, 0.02)}, 0.055 * k, 0.033 * k, 7, c, tag);
    else turned::rod(o, {at(d * 0.18, 1.38, 0), at(d * 0.25, 1.16, -0.01), at(d * 0.24, 0.96, 0.06), at(d * 0.17, 0.84, 0.15)}, 0.055 * k, 0.033 * k, 7, c, tag); }
}
/** a dolphin diving with its tail up, at (x, y, z), looking out along yaw */
inline void dolphin(MeshBuilder& o, double x, double y, double z, double h, double yaw, const V& c, double tag = 0) {
  const double s = std::sin(yaw), t = std::cos(yaw); const auto at = [&](double f, double b) { return V{x + f * s * h, y + b * h, z + f * t * h}; };
  turned::rod(o, {at(0.34, 0.1), at(0.2, 0.13), at(0.05, 0.26), at(-0.02, 0.5), at(0.05, 0.75), at(0.12, 0.93)}, 0.07 * h, 0.03 * h, 8, c, tag, 0.09 * h); const V f = at(0.13, 0.98); turned::ball(o, f[0], f[1], f[2], 0.17 * h, 0.05 * h, 0.09 * h, c, tag, 8);
}
/** the Wallace fountain (Lebourg's large model, 1872; 2.71 m of painted cast iron): foot at y 0 */
TUNE(double, WALLACE_SHEEN, 0.0);
inline void wallace(MeshBuilder& o, const V& c) {
  const double T = WALLACE_SHEEN; const V dark{c[0] * 0.8, c[1] * 0.8, c[2] * 0.8};
  turned::lathe(o, 0, 0, {{0.5, 0}, {0.5, 0.09}, {0.44, 0.12}, {0.44, 0.2}, {0.4, 0.24}, {0.33, 0.27}, {0.3, 0.34}, {0.285, 0.7}, {0.3, 0.76}, {0.35, 0.79}, {0.35, 0.84}, {0.31, 0.86}}, 8, c, T, 0, 0, 1, M_PI / 8);
  for (int i = 0; i < 4; i++) {
    const double a = i * M_PI / 2, s = std::sin(a), t = std::cos(a); turned::rod(o, {{s * 0.42, 0.24, t * 0.42}, {s * 0.4, 0.4, t * 0.4}, {s * 0.3, 0.55, t * 0.3}, {s * 0.34, 0.74, t * 0.34}}, 0.06, 0.05, 7, c, T);   // the consoles between the panels
    const double b = a + M_PI / 4, u = std::sin(b), v = std::cos(b); turned::ball(o, u * 0.295, 0.53, v * 0.295, 0.085, 0.12, 0.085, dark, T, 10);          // a shell in each panel
    turned::draped(o, u * 0.25, 0.9, v * 0.25, 0.94, b, c, T, 1, 14);                                                                                // the four sisters: Kindness, Simplicity, Charity, Sobriety
    turned::dolphin(o, u * 0.1, 2.16, v * 0.1, 0.33, b, c, T);
  }
  turned::lathe(o, 0, 0, {{0.31, 0.86}, {0.36, 0.88}, {0.36, 0.92}, {0.3, 0.92}, {0.2, 0.885}, {0.03, 0.88}, {0.03, 0.86}}, 24, c, T);            // the basin she stands round
  turned::lathe(o, 0, 0, {{0.26, 1.9}, {0.36, 1.93}, {0.385, 1.97}, {0.385, 2.02}, {0.345, 2.05}, {0.33, 2.13}, {0.27, 2.24}, {0.17, 2.33}, {0.07, 2.39}, {0.045, 2.45}, {0.065, 2.49}, {0.045, 2.53}, {0.012, 2.71}, {0.0, 2.71}}, 24, c, T, 12, 0.07);   // the dome, in scales
  turned::lathe(o, 0, 0, {{0.02, 1.86}, {0.05, 1.88}, {0.26, 1.9}}, 24, dark, T);
}
}  // namespace turned
}  // namespace geo
