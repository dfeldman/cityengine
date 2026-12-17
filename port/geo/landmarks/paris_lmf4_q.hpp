// lmF4 (q): paris/monuments/fers.ts. Line-by-line; `// fers.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_plaza_common.hpp"

namespace geo {
namespace lmf4 {
namespace fers_ts {
inline const Rgb RUST = hex("#7a4026");  // :11
inline const Rgb SHINE = hex("#94532f");
inline const Rgb BED = hex("#5f7a3a");
inline const Rgb PLAQUE = hex("#c9c4b6");
constexpr double RING_X = -2.6, RING_R = 1.85, RING_T = 0.11;
constexpr double CUFF_X = 2.4, CUFF_R = 1.6, CUFF_W = 1.5, CUFF_T = 0.07;
constexpr double LINK_LEN = 0.65, LINK_W = 0.34, LINK_T = 0.1;
constexpr double BROKEN_GAP = 1.1;
constexpr int SEG = 28;
constexpr int SIDES = 10;
constexpr double FERS_HX = 4.5;
constexpr double FERS_HZ = 2.2;

inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline V3 norm(const V3& a) { const double l = jsOr1(jsHypot({a[0], a[1], a[2]})); return {a[0] / l, a[1] / l, a[2] / l}; }

// fers.ts:30
inline void tube(MeshBuilder& q, const std::function<V3(double)>& path, const V3& axis, double r, double t0, double t1, const Rgb& c) {
  struct PN { V3 p, n; };
  const int n = (int)std::max(2.0, std::ceil(SEG * (t1 - t0)));
  std::vector<std::vector<PN>> rings;
  for (int i = 0; i <= n; i++) {
    const double t = t0 + ((t1 - t0) * i) / n;
    const V3 p = path(t);
    const V3 tan = norm(sub(path(t + 1e-3), path(t - 1e-3)));
    const V3 u = norm(cross(tan, axis));
    const V3 v = norm(cross(u, tan));
    std::vector<PN> ring;
    for (int k = 0; k < SIDES; k++) {
      const double a = ((double)k / SIDES) * M_PI * 2;
      const V3 d = {u[0] * jsCos(a) + v[0] * jsSin(a), u[1] * jsCos(a) + v[1] * jsSin(a), u[2] * jsCos(a) + v[2] * jsSin(a)};
      ring.push_back({{p[0] + d[0] * r, p[1] + d[1] * r, p[2] + d[2] * r}, d});
    }
    rings.push_back(ring);
  }
  for (int i = 0; i < n; i++) for (int k = 0; k < SIDES; k++) {
    const PN& a = rings[i][k];
    const PN& b = rings[i][(k + 1) % SIDES];
    const PN& cc = rings[i + 1][(k + 1) % SIDES];
    const PN& d = rings[i + 1][k];
    const V3 m = norm({a.n[0] + b.n[0] + cc.n[0] + d.n[0], a.n[1] + b.n[1] + cc.n[1] + d.n[1], a.n[2] + b.n[2] + cc.n[2] + d.n[2]});
    q.quad({{a.p, b.p, cc.p, d.p}}, m, UVQ, k % 4 == 0 ? SHINE : c, 0);
  }
}

// fers.ts:56
inline void link(MeshBuilder& q, double cx, double cy, double cz, const V3& dir, const V3& axis, double gapFrom = 1, const Rgb& c = RUST) {
  const V3 side = {axis[1] * dir[2] - axis[2] * dir[1], axis[2] * dir[0] - axis[0] * dir[2], axis[0] * dir[1] - axis[1] * dir[0]};
  const double straight = 2 * (LINK_LEN - LINK_W), arc = M_PI * LINK_W, per = 2 * straight + 2 * arc;
  auto path = [&](double t) -> V3 {
    double s = (std::fmod(std::fmod(t, 1.0) + 1, 1.0)) * per;
    double a, b;
    if (s < straight) { a = -(LINK_LEN - LINK_W) + s; b = LINK_W; }
    else if ((s -= straight) < arc) { const double th = s / LINK_W; a = LINK_LEN - LINK_W + jsSin(th) * LINK_W; b = jsCos(th) * LINK_W; }
    else if ((s -= arc) < straight) { a = LINK_LEN - LINK_W - s; b = -LINK_W; }
    else { s -= straight; const double th = s / LINK_W; a = -(LINK_LEN - LINK_W) - jsSin(th) * LINK_W; b = -jsCos(th) * LINK_W; }
    return {cx + dir[0] * a + side[0] * b, cy + dir[1] * a + side[1] * b, cz + dir[2] * a + side[2] * b};
  };
  tube(q, path, axis, LINK_T, 0, gapFrom, c);
}

// fers.ts:71
inline void band(MeshBuilder& q, double cx, double cy, double r, double w, const Rgb& c) {
  const int n = 32;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2, a1 = ((double)(i + 1) / n) * M_PI * 2, am = (a0 + a1) / 2;
    const double rrs[2] = {r + CUFF_T, r - CUFF_T};
    const double sgs[2] = {1, -1};
    for (int k = 0; k < 2; k++) {
      const double rr = rrs[k], sg = sgs[k];
      auto P = [&](double a, double x) -> V3 { return {x, cy + jsSin(a) * rr, jsCos(a) * rr}; };
      const V3 nn = {0, jsSin(am) * sg, jsCos(am) * sg};
      std::array<V3, 4> quad = {P(a0, cx - w / 2), P(a1, cx - w / 2), P(a1, cx + w / 2), P(a0, cx + w / 2)};
      if (!(sg > 0)) std::reverse(quad.begin(), quad.end());
      q.quad(quad, nn, UVQ, i % 5 == 0 ? SHINE : c, 0);
    }
    for (const double sx : {-1.0, 1.0}) {
      const double x = cx + (sx * w) / 2;
      auto R = [&](double a, double rr) -> V3 { return {x, cy + jsSin(a) * rr, jsCos(a) * rr}; };
      std::array<V3, 4> quad = {R(a0, r - CUFF_T), R(a1, r - CUFF_T), R(a1, r + CUFF_T), R(a0, r + CUFF_T)};
      if (!(sx > 0)) std::reverse(quad.begin(), quad.end());
      q.quad(quad, {sx, 0, 0}, UVQ, c, 0);
    }
  }
}

// fers.ts:98
inline void fers(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, FERS_HX, FERS_HZ, [](MeshBuilder& q) {
    const double g0 = plaza_common_ts::G + 0.05;
    block(q, -FERS_HX, FERS_HX, -FERS_HZ, FERS_HZ, 0, g0, BED);
    block(q, -0.5, 0.5, -FERS_HZ + 0.3, -FERS_HZ + 0.9, g0, g0 + 0.55, PLAQUE);
    const double ry = g0 + RING_R + RING_T;
    tube(q, [=](double t) -> V3 { return {RING_X + jsSin(t * M_PI * 2) * RING_R, ry + jsCos(t * M_PI * 2) * RING_R, 0}; }, {0, 0, 1}, RING_T, 0, 1, RUST);
    const double top = ry + RING_R;
    link(q, RING_X, top + LINK_LEN - 0.15, 0, {0, 1, 0}, {1, 0, 0});
    const V3 lean = {jsSin(0.7), jsCos(0.7), 0};
    link(q, RING_X + lean[0] * (LINK_LEN * 1.6), top + 2 * LINK_LEN - 0.3 + lean[1] * LINK_LEN * 0.9, 0, lean, {0, 0, 1}, 1 - BROKEN_GAP / (M_PI * 2));
    const double cy = g0 + CUFF_R + CUFF_T;
    band(q, CUFF_X, cy, CUFF_R, CUFF_W, RUST);
    const double fx = CUFF_X + CUFF_W * 0.3, fz = -(CUFF_R + CUFF_T + LINK_T);
    double y = cy + CUFF_R * 0.75;
    for (int i = 0; i < 4; i++) {
      y -= 2 * LINK_LEN - 2 * LINK_T - 0.1;
      link(q, fx + 0.1 * i, y, fz, {0, 1, 0}, i % 2 ? V3{1, 0, 0} : V3{0, 0, 1});
    }
    link(q, fx + LINK_LEN + 0.3, g0 + LINK_T, fz, {1, 0, 0}, {0, 1, 0});
  });
}
}  // namespace fers_ts
}  // namespace lmf4
}  // namespace geo
