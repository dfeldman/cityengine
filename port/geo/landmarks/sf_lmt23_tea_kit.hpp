// lmT23: sf/tea-garden-kit.ts. Line-by-line; `// tea-garden-kit.ts:N`. Names in geo::lmt23_tea_kit_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt23_tea_kit_ts {

using P3 = V3;  // :9

// :12 a box from its FOOT
inline void B(MeshBuilder& out, double cx, double y0, double cz, double sx, double sz, double h, const Rgb& c, double tag = 0) {
  box(out, cx, y0 + h / 2, cz, sx / 2, h / 2, sz / 2, c, tag);
}

// :21 a quad whose normal is taken from its own diagonals and turned to face away from the vertical axis
inline void Q(MeshBuilder& out, const std::array<P3, 4>& p, const Rgb& c, double tag = 0, const std::optional<P3>& nIn = std::nullopt) {
  P3 n{};
  if (!nIn) {
    const double d1[3] = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
    const double d2[3] = {p[3][0] - p[1][0], p[3][1] - p[1][1], p[3][2] - p[1][2]};
    n = {d1[1] * d2[2] - d1[2] * d2[1], d1[2] * d2[0] - d1[0] * d2[2], d1[0] * d2[1] - d1[1] * d2[0]};
    const double cx = (p[0][0] + p[1][0] + p[2][0] + p[3][0]) / 4, cz = (p[0][2] + p[1][2] + p[2][2] + p[3][2]) / 4;
    if (n[0] * cx + n[2] * cz < 0) n = {-n[0], -n[1], -n[2]};
  } else n = *nIn;
  double l = jsHypot({n[0], n[1], n[2]});
  if (l == 0) l = 1;
  out.quad(p, {n[0] / l, n[1] / l, n[2] / l}, UVQ, c, tag);
}

inline bool same(const P3& a, const P3& b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; }  // :36

// :39 quads between two rings of the same length
inline void loft(MeshBuilder& out, const std::vector<P3>& r0, const std::vector<P3>& r1, const Rgb& c, double tag = 0) {
  const size_t n = r0.size();
  for (size_t i = 0; i < n; i++) {
    const size_t j = (i + 1) % n;
    if (same(r0[i], r0[j]) && same(r1[i], r1[j])) continue;
    Q(out, {r0[i], r0[j], r1[j], r1[i]}, c, tag);
  }
}

// :48 a polygon as a fan of quads from its first point
inline void fan(MeshBuilder& out, const std::vector<P3>& pts, const Rgb& c, double tag = 0, const std::optional<P3>& n = std::nullopt) {
  for (size_t i = 1; i + 1 < pts.size(); i += 2) Q(out, {pts[0], pts[i], pts[i + 1], (i + 2 < pts.size()) ? pts[i + 2] : pts[0]}, c, tag, n);
}

// :54 a square frustum with axis-aligned faces
inline void squareFrustum(MeshBuilder& out, double y0, double y1, double r0, double r1, const Rgb& c, double tag = 0) {
  auto lo = [&](double sx, double sz) -> P3 { return {sx * r0, y0, sz * r0}; };
  auto hi = [&](double sx, double sz) -> P3 { return {sx * r1, y1, sz * r1}; };
  const double cs[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
  for (int i = 0; i < 4; i++) {
    const double ax = cs[i][0], az = cs[i][1], bx = cs[(i + 1) % 4][0], bz = cs[(i + 1) % 4][1];
    Q(out, {lo(ax, az), lo(bx, bz), hi(bx, bz), hi(ax, az)}, c, tag);
  }
  Q(out, {hi(1, 1), hi(-1, 1), hi(-1, -1), hi(1, -1)}, c, tag, P3{0, 1, 0});
  Q(out, {lo(1, -1), lo(-1, -1), lo(-1, 1), lo(1, 1)}, c, tag, P3{0, -1, 0});
}

// :67 the eave's corner curl
inline double curl(double u) { return std::pow(jsMax(0, (u - 0.55) / 0.45), 2); }
// :69 the karahafu
inline double wave(double u, double w) { return std::pow((std::fabs(u) >= w ? 0 : 0.5 + 0.5 * jsCos(M_PI * u / w)), 1.6); }

// :76 a ring round hx x hz at y
inline std::vector<P3> ring(double hx, double hz, double y, double lift, int nx, int nz, double bump = 0, double bw = 0.4) {
  std::vector<P3> pts;
  const double cs[4][2] = {{hx, hz}, {-hx, hz}, {-hx, -hz}, {hx, -hz}};
  for (int i = 0; i < 4; i++) {
    const double* a = cs[i];
    const double* b = cs[(i + 1) % 4];
    const int n = i % 2 == 0 ? nx : nz;
    for (int j = 0; j < n; j++) {
      const double t = (double)j / n, u = 2 * t - 1;
      const double dy = lift * curl(std::fabs(u)) + (i % 2 == 0 ? bump * wave(u, bw) : 0);
      pts.push_back({a[0] + (b[0] - a[0]) * t, y + dy, a[1] + (b[1] - a[1]) * t});
    }
  }
  return pts;
}

}  // namespace lmt23_tea_kit_ts
}  // namespace geo
