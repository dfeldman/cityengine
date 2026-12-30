// stand_in_statue.hpp — PORT-ONLY: what stands where OpenStreetMap has a statue or a bust and no model of it exists yet (street_extras.hpp ps::statue, ps::bust): a rounded man in a long coat, a robed
// figure or a seated one, and a bust, in weathered bronze or grey stone on a moulded pedestal. The TS's are white and grey blocks. Front +x, the shoulders along z, the foot at the origin.
// Drawn only where the C++ game builds its tiles (fine::collecting); the golden tests keep the TS's.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "mesh_builder.hpp"

namespace geo {
namespace stand_in {
struct Knot { double x, y, z, r; };
inline const std::array<double, 3> OLD_BRONZE{0.17, 0.2, 0.16}, GREEN_BRONZE{0.22, 0.31, 0.26}, BROWN_BRONZE{0.2, 0.155, 0.11}, GREY_STONE{0.5, 0.47, 0.41}, BASE{0.52, 0.49, 0.43}, BASE_DARK{0.4, 0.38, 0.34};
using V = std::array<double, 3>;
inline V unit(V a) { const double l = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); return l > 0 ? V{a[0] / l, a[1] / l, a[2] / l} : V{0, 1, 0}; }
inline V cross(const V& a, const V& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
/** rings joined with smooth normals, closed at both ends */
inline void skin(MeshBuilder& out, std::vector<std::vector<V>> R, const V& c) {
  const int n = (int)R[0].size(), m = (int)R.size(); const auto mid = [&](const std::vector<V>& r) { V q{0, 0, 0}; for (const V& p : r) for (int k = 0; k < 3; k++) q[k] += p[k] / n; return q; }; std::vector<std::vector<V>> N((size_t)m, std::vector<V>((size_t)n));
  for (int j = 0; j < m; j++) { const V q = mid(R[j]); for (int i = 0; i < n; i++) { const V &a = R[j][(i + 1) % n], &b = R[j][(i + n - 1) % n], &u = R[std::min(m - 1, j + 1)][i], &d = R[std::max(0, j - 1)][i]; V w = unit(cross({a[0] - b[0], a[1] - b[1], a[2] - b[2]}, {u[0] - d[0], u[1] - d[1], u[2] - d[2]})); const V& p = R[j][i]; if (w[0] * (p[0] - q[0]) + w[1] * (p[1] - q[1]) + w[2] * (p[2] - q[2]) < 0) for (double& e : w) e = -e; N[j][i] = w; } }
  for (int j = 0; j + 1 < m; j++) for (int i = 0; i < n; i++) { const int k = (i + 1) % n; const size_t b = out.normals.size(); const V& w = N[j][i]; out.quad({{{R[j][i][0], R[j][i][1], R[j][i][2]}, {R[j][k][0], R[j][k][1], R[j][k][2]}, {R[j + 1][k][0], R[j + 1][k][1], R[j + 1][k][2]}, {R[j + 1][i][0], R[j + 1][i][1], R[j + 1][i][2]}}}, {w[0], w[1], w[2]}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, {c[0], c[1], c[2]}, FIXED); const V* q[4] = {&N[j][i], &N[j][k], &N[j + 1][k], &N[j + 1][i]}; for (int e = 0; e < 4; e++) for (int a = 0; a < 3; a++) out.normals[b + e * 3 + a] = (*q[e])[a]; }
}
/** a round limb through its knots */
inline void limb(MeshBuilder& out, const std::vector<Knot>& k, const V& c, int sides = 7) {
  std::vector<std::vector<V>> R; const int m = (int)k.size(); const auto ring = [&](int j, double r) { const Knot &a = k[std::max(0, j - 1)], &b = k[std::min(m - 1, j + 1)]; const V d = unit({b.x - a.x, b.y - a.y, b.z - a.z}), u = unit(cross(std::fabs(d[1]) > 0.9 ? V{1, 0, 0} : V{0, 1, 0}, d)), w = cross(d, u); std::vector<V> o; for (int i = 0; i < sides; i++) { const double g = i * 2 * M_PI / sides; o.push_back({k[j].x + (u[0] * std::cos(g) + w[0] * std::sin(g)) * r, k[j].y + (u[1] * std::cos(g) + w[1] * std::sin(g)) * r, k[j].z + (u[2] * std::cos(g) + w[2] * std::sin(g)) * r}); } return o; };
  R.push_back(ring(0, k[0].r * 0.05)); for (int j = 0; j < m; j++) R.push_back(ring(j, k[j].r)); R.push_back(ring(m - 1, k[m - 1].r * 0.05)); skin(out, R, c);
}
struct Slice { double y, deep, wide, x, fold; };   // half depth along x, half width along z, how far forward its middle is, how deep its folds
inline void body(MeshBuilder& out, double y, double h, const std::vector<Slice>& s, const V& c, int sides, double folds) { std::vector<std::vector<V>> R; for (const Slice& q : s) { std::vector<V> r; for (int i = 0; i < sides; i++) { const double a = i * 2 * M_PI / sides, k = 1 + q.fold * std::cos(a * folds + q.y * 3); r.push_back({(q.x + std::cos(a) * q.deep * k) * h, y + q.y * h, std::sin(a) * q.wide * k * h}); } R.push_back(r); } skin(out, R, c); }
inline void head(MeshBuilder& out, double x, double y, double h, const V& c, bool beard) {   // y: the chin's height; h: the whole figure's
  body(out, y, h, {{-0.035, 0.03, 0.032, 0, 0}, {0.0, 0.038, 0.034, 0.004, 0}, {0.03, 0.05, 0.041, 0.006, 0}, {0.065, 0.056, 0.046, 0.002, 0}, {0.095, 0.05, 0.043, -0.003, 0}, {0.118, 0.028, 0.026, -0.005, 0}, {0.124, 0.002, 0.002, -0.005, 0}}, c, 10, 0); (void)x;
  limb(out, {{0.05 * h, y + 0.066 * h, 0, 0.008 * h}, {0.066 * h, y + 0.046 * h, 0, 0.011 * h}}, c, 5); if (beard) limb(out, {{0.035 * h, y + 0.024 * h, 0, 0.03 * h}, {0.042 * h, y - 0.012 * h, 0, 0.02 * h}}, c, 6);
  for (double s : {-1.0, 1.0}) limb(out, {{-0.012 * h, y + 0.095 * h, s * 0.03 * h, 0.022 * h}, {-0.022 * h, y + 0.05 * h, s * 0.04 * h, 0.018 * h}, {-0.03 * h, y + 0.015 * h, s * 0.03 * h, 0.012 * h}}, c, 6);
}
inline void pedestal(MeshBuilder& out, double w, double h, const V& c, const V& d) { std::vector<std::vector<V>> R; const auto sq = [&](double y, double q) { std::vector<V> r; for (int i = 0; i < 4; i++) r.push_back({(i == 0 || i == 3 ? 1 : -1) * q, y, (i < 2 ? 1 : -1) * q}); return r; };
  const auto part = [&](double y0, double y1, double a, double b, const V& t) { const auto p = sq(y0, a), q = sq(y1, b); for (int i = 0; i < 4; i++) { const int k = (i + 1) % 4; const V n = unit({p[i][0] + p[k][0], 0, p[i][2] + p[k][2]}); out.quad({{{p[i][0], y0, p[i][2]}, {p[k][0], y0, p[k][2]}, {q[k][0], y1, q[k][2]}, {q[i][0], y1, q[i][2]}}}, {n[0], 0, n[2]}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, {t[0], t[1], t[2]}, FIXED); } out.quad({{{q[0][0], y1, q[0][2]}, {q[1][0], y1, q[1][2]}, {q[2][0], y1, q[2][2]}, {q[3][0], y1, q[3][2]}}}, {0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, {t[0], t[1], t[2]}, FIXED); };
  part(0, 0.22, w * 1.5, w * 1.5, d); part(0.22, 0.34, w * 1.32, w * 1.16, c); part(0.34, h - 0.24, w, w * 0.97, c); part(h - 0.24, h - 0.14, w * 0.99, w * 1.14, c); part(h - 0.14, h, w * 1.18, w * 1.18, d); }
/** a number from 0 to 1 of a seed, the k-th */
inline double dice(double seed, int k) { uint32_t h = (uint32_t)(int64_t)std::floor(seed) * 2654435761u + (uint32_t)k * 0x9e3779b9u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; return h / 4294967296.0; }
inline V metal(double seed) { const double q = dice(seed, 1); return q < 0.45 ? OLD_BRONZE : q < 0.65 ? GREEN_BRONZE : q < 0.8 ? BROWN_BRONZE : GREY_STONE; }
inline void statue(MeshBuilder& out, double seed) {
  const V c = metal(seed); const double h = 2.0 + dice(seed, 2) * 0.5, py = 1.2 + dice(seed, 3) * 1.1, w = 0.42 + dice(seed, 4) * 0.08, y = py + 0.08; const bool robed = dice(seed, 5) < 0.3, seated = !robed && dice(seed, 6) < 0.3; pedestal(out, seated ? w * 1.25 : w, py, BASE, BASE_DARK);
  const auto K = [&](double a, double b, double z, double r) { return Knot{a * h, y + b * h, z * h, r * h}; }; const double s = dice(seed, 7) < 0.5 ? 1 : -1, pose = dice(seed, 8), drop = seated ? 0.24 : 0;
  { std::vector<std::vector<V>> R; for (const auto& q : std::vector<std::array<double, 2>>{{py - 0.01, 0.17}, {y, 0.165}, {y, 0.002}}) { std::vector<V> r; for (int i = 0; i < 12; i++) r.push_back({std::cos(i * M_PI / 6) * q[1] * h * (seated ? 1.3 : 1), q[0], std::sin(i * M_PI / 6) * q[1] * h}); R.push_back(r); } skin(out, R, c); }
  if (robed) body(out, y, h, {{0, 0.13, 0.15, 0, 0.1}, {0.12, 0.115, 0.135, 0, 0.11}, {0.35, 0.095, 0.115, 0.01, 0.09}, {0.52, 0.085, 0.105, 0.005, 0.05}, {0.62, 0.075, 0.095, 0, 0.02}, {0.74, 0.085, 0.12, 0, 0}, {0.81, 0.07, 0.125, -0.005, 0}, {0.845, 0.045, 0.07, -0.005, 0}, {0.87, 0.03, 0.033, 0, 0}}, c, 22, 7);
  else {
    body(out, y - drop * h, h, {{seated ? 0.4 : 0.27, 0.1, 0.13, -0.02, 0.05}, {0.42, 0.092, 0.118, -0.012, 0.04}, {0.54, 0.078, 0.1, 0, 0.01}, {0.62, 0.078, 0.1, 0, 0}, {0.72, 0.085, 0.122, 0, 0}, {0.79, 0.072, 0.13, -0.005, 0}, {0.832, 0.048, 0.08, -0.008, 0}, {0.868, 0.031, 0.034, 0, 0}}, c, 16, 5);
    for (double q : {-1.0, 1.0}) { const double f = q == s ? 0.035 : -0.02;
      if (seated) { limb(out, {K(0, 0.25, q * 0.065, 0.066), K(0.2, 0.255, q * 0.075, 0.056), K(0.235, 0.22, q * 0.075, 0.05), K(0.22 + f, 0.08, q * 0.07, 0.036), K(0.22 + f, 0.025, q * 0.07, 0.03)}, c); limb(out, {K(0.2 + f, 0.018, q * 0.07, 0.024), K(0.3 + f, 0.014, q * 0.08, 0.02)}, c, 6); }
      else { limb(out, {K(0, 0.46, q * 0.052, 0.06), K(f, 0.27, q * 0.055, 0.046), K(f * 0.8, 0.13, q * 0.058, 0.039), K(f, 0.03, q * 0.06, 0.028)}, c); limb(out, {K(f - 0.02, 0.018, q * 0.06, 0.024), K(f + 0.09, 0.014, q * 0.075, 0.02)}, c, 6); } }
    limb(out, {K(0.07, 0.8 - drop, 0.03, 0.012), K(0.088, 0.68 - drop, 0.022, 0.014), K(0.09, 0.5 - drop, 0.03, 0.012), K(0.1, seated ? 0.24 : 0.3, 0.05, 0.012)}, c, 5); limb(out, {K(0.045, 0.835 - drop, 0.045, 0.018), K(0.075, 0.76 - drop, 0.03, 0.02), K(0.045, 0.835 - drop, -0.045, 0.018)}, c, 5);   // the coat's edge and its collar
  }
  if (seated) { const double t = 0.135 * h; std::vector<std::vector<V>> R; for (const auto& q : std::vector<std::array<double, 2>>{{y, 1.0}, {y + 0.2 * h, 1.0}, {y + 0.2 * h, 0.01}}) R.push_back({{(-0.06 * h) + t * q[1], q[0], t * q[1]}, {(-0.06 * h) - t * q[1], q[0], t * q[1]}, {(-0.06 * h) - t * q[1], q[0], -t * q[1]}, {(-0.06 * h) + t * q[1], q[0], -t * q[1]}}); skin(out, R, c); }
  const auto arm = [&](double q, const std::array<double, 3>& e, const std::array<double, 3>& d) { limb(out, {K(-0.004, 0.785 - drop, q * 0.085, 0.034), K(-0.002, 0.772 - drop, q * 0.112, 0.042), K(e[0] * 0.5, 0.77 - drop + (e[1] - 0.77) * 0.5, q * (0.113 + e[2] * 0.6), 0.039), K(e[0], e[1] - drop, q * (0.11 + e[2]), 0.034), K((e[0] + d[0]) / 2, (e[1] + d[1]) / 2 - drop, q * (0.11 + (e[2] + d[2]) / 2), 0.03), K(d[0], d[1] - drop, q * (0.11 + d[2]), 0.021), K(d[0] + (d[0] - e[0]) * 0.2, d[1] - drop + (d[1] - e[1]) * 0.2, q * (0.11 + d[2]), 0.02)}, c); };
  if (seated) { arm(s, {0.03, 0.6, 0.05}, {0.17, 0.55, 0.0}); arm(-s, {0.04, 0.6, 0.04}, {0.16, 0.7, -0.05}); }
  else { arm(-s, {-0.03, 0.62, 0.035}, {0.02, 0.47, 0.03}); if (pose < 0.35) { arm(s, {0.02, 0.62, 0.05}, {0.12, 0.66, -0.06}); limb(out, {K(0.13, 0.62, s * 0.05, 0.02), K(0.14, 0.71, s * 0.04, 0.02)}, c, 5); } else if (pose < 0.6) arm(s, {0.06, 0.66, 0.05}, {0.19, 0.76, 0.05}); else arm(s, {-0.05, 0.63, 0.07}, {0.04, 0.53, 0.0}); }
  head(out, 0, y + (0.875 - drop) * h, h, c, dice(seed, 9) < 0.4);
}
inline void bust(MeshBuilder& out, double seed) {
  const V c = metal(seed + 3); const double h = 2.7, y = 1.42; pedestal(out, 0.24, y, BASE, BASE_DARK); body(out, y - 0.0, h, {{0, 0.045, 0.05, 0, 0}, {0.02, 0.036, 0.04, 0, 0}, {0.035, 0.05, 0.06, 0, 0}, {0.07, 0.078, 0.11, 0, 0}, {0.12, 0.075, 0.128, -0.003, 0}, {0.155, 0.055, 0.09, -0.006, 0}, {0.178, 0.033, 0.036, -0.002, 0}, {0.2, 0.031, 0.034, 0, 0}}, c, 14, 0); head(out, 0, y + 0.205 * h, h, c, dice(seed, 9) < 0.5);
}
}  // namespace stand_in
}  // namespace geo
