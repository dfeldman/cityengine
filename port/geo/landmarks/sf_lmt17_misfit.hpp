// lmT17: sf/misfit-toys.ts (loveBlocks, wheresTheBall). Line-by-line; `// misfit-toys.ts:N`. File-local names in geo::sf_lmt17_misfit_ts.
#pragma once
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt17_misfit_ts {

using M3 = std::array<V3, 3>;
const Rgb WOOD{0.74, 0.69, 0.60}, FRAME{0.82, 0.79, 0.72}, RED{0.68, 0.17, 0.13}, SLATE{0.36, 0.43, 0.53}, GREEN{0.24, 0.45, 0.30}, GREY{0.55, 0.55, 0.52}, STEEL{0.70, 0.72, 0.74};  // :11
constexpr double BLOCKS_AT[2] = {-4137.9, -2380.4}, JACKS_AT[2] = {-4133.8, -2434.6};

using Stroke = std::array<double, 4>;
inline const std::map<std::string, std::vector<Stroke>>& GLYPHS() {  // :23
  static const std::map<std::string, std::vector<Stroke>> G = {
    {"L", {{-0.4, 0.6, -0.4, -0.6}, {-0.4, -0.6, 0.45, -0.6}}},
    {"O", {{-0.45, -0.6, 0.45, -0.6}, {0.45, -0.6, 0.45, 0.6}, {0.45, 0.6, -0.45, 0.6}, {-0.45, 0.6, -0.45, -0.6}}},
    {"V", {{-0.5, 0.6, 0, -0.6}, {0, -0.6, 0.5, 0.6}}},
    {"E", {{-0.4, 0.6, -0.4, -0.6}, {-0.4, 0.6, 0.45, 0.6}, {-0.4, 0, 0.3, 0}, {-0.4, -0.6, 0.45, -0.6}}},
    {"F", {{-0.4, 0.6, -0.4, -0.6}, {-0.4, 0.6, 0.45, 0.6}, {-0.4, 0, 0.3, 0}}},
    {"4", {{0.2, 0.6, 0.2, -0.6}, {0.2, 0.6, -0.45, -0.15}, {-0.45, -0.15, 0.5, -0.15}}},
    {"A", {{-0.5, -0.6, 0, 0.6}, {0, 0.6, 0.5, -0.6}, {-0.27, -0.1, 0.27, -0.1}}},
    {"C", {{0.45, 0.6, -0.45, 0.6}, {-0.45, 0.6, -0.45, -0.6}, {-0.45, -0.6, 0.45, -0.6}}},
    {"7", {{-0.45, 0.6, 0.45, 0.6}, {0.45, 0.6, -0.1, -0.6}}},
    {"2", {{-0.45, 0.6, 0.45, 0.6}, {0.45, 0.6, 0.45, 0}, {0.45, 0, -0.45, 0}, {-0.45, 0, -0.45, -0.6}, {-0.45, -0.6, 0.45, -0.6}}},
  };
  return G;
}

struct Block { double at[2]; double edge, yaw, tipX, tipZ; std::array<std::pair<const char*, Rgb>, 6> faces; };  // :35
inline const std::array<Block, 4>& BLOCKS() {
  static const std::array<Block, 4> B = {{
    {{-4144.6, -2381.8}, 1.8, 30, 28, -12, {{{"L", RED}, {"A", SLATE}, {"7", GREEN}, {"C", RED}, {"2", SLATE}, {"F", GREY}}}},
    {{-4140.0, -2380.9}, 1.6, 12, -18, 30, {{{"O", SLATE}, {"2", RED}, {"C", GREEN}, {"A", RED}, {"4", GREY}, {"E", SLATE}}}},
    {{-4135.6, -2379.9}, 1.6, 25, 16, 8, {{{"V", GREEN}, {"A", RED}, {"2", SLATE}, {"L", GREEN}, {"7", RED}, {"C", SLATE}}}},
    {{-4129.0, -2378.8}, 1.6, 42, 10, 20, {{{"E", RED}, {"4", RED}, {"F", GREY}, {"O", GREEN}, {"A", SLATE}, {"7", RED}}}},
  }};
  return B;
}

// :141 the small rotation kit
inline double rad(double d) { return (d * M_PI) / 180; }
inline M3 rotY(double deg) { const double c = jsCos(rad(deg)), s = jsSin(rad(deg)); return {{{c, 0, s}, {0, 1, 0}, {-s, 0, c}}}; }
inline M3 rotX(double deg) { const double c = jsCos(rad(deg)), s = jsSin(rad(deg)); return {{{1, 0, 0}, {0, c, -s}, {0, s, c}}}; }
inline M3 rotZ(double deg) { const double c = jsCos(rad(deg)), s = jsSin(rad(deg)); return {{{c, -s, 0}, {s, c, 0}, {0, 0, 1}}}; }
inline M3 mul(const M3& A, const M3& B) {
  M3 r;
  for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r[i][j] = A[i][0] * B[0][j] + A[i][1] * B[1][j] + A[i][2] * B[2][j];
  return r;
}
inline V3 apply(const M3& A, const V3& v) { return {A[0][0] * v[0] + A[0][1] * v[1] + A[0][2] * v[2], A[1][0] * v[0] + A[1][1] * v[1] + A[1][2] * v[2], A[2][0] * v[0] + A[2][1] * v[1] + A[2][2] * v[2]}; }
inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline V3 norm(const V3& a) { const double l = jsOr1(jsHypot({a[0], a[1], a[2]})); return {a[0] / l, a[1] / l, a[2] / l}; }
inline M3 alignTo(const V3& a, const V3& b) {
  const V3 k = cross(a, b);
  const double s = jsHypot({k[0], k[1], k[2]}), c = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
  if (s < 1e-9) return {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
  const double x = k[0] / s, y = k[1] / s, z = k[2] / s, t = 1 - c;
  return {{{c + x * x * t, x * y * t - z * s, x * z * t + y * s}, {y * x * t + z * s, c + y * y * t, y * z * t - x * s}, {z * x * t - y * s, z * y * t + x * s, c + z * z * t}}};
}

// :47
inline void loveBlocks(MeshBuilder& out, const Fit& fit) {
  const double wood = surfaceTag("planks");
  for (const Block& b : BLOCKS()) {
    const double x = b.at[0] - BLOCKS_AT[0], z = b.at[1] - BLOCKS_AT[1];
    const M3 R = mul(rotY(b.yaw), mul(rotX(b.tipX), rotZ(b.tipZ)));
    const double h = b.edge / 2;
    double low = INFINITY;
    for (double sx : {-1.0, 1.0}) for (double sy : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) low = jsMin(low, apply(R, {sx * h, sy * h, sz * h})[1]);
    const double g = fit.groundAt ? fit.groundAt(x, z) : 0.5;
    const V3 c = {x, g - low - 0.5, z};
    auto P = [&](const V3& p) -> V3 { const V3 q = apply(R, p); return {q[0] + c[0], q[1] + c[1], q[2] + c[2]}; };
    auto N = [&](const V3& n) -> V3 { return apply(R, n); };
    const V3 FACES[6][3] = {
      {{0, 0, -1}, {1, 0, 0}, {0, 1, 0}}, {{1, 0, 0}, {0, 0, 1}, {0, 1, 0}}, {{0, 1, 0}, {1, 0, 0}, {0, 0, 1}},
      {{-1, 0, 0}, {0, 0, -1}, {0, 1, 0}}, {{0, 0, 1}, {-1, 0, 0}, {0, 1, 0}}, {{0, -1, 0}, {-1, 0, 0}, {0, 0, 1}},
    };
    for (int k = 0; k < 6; k++) {
      const V3& n = FACES[k][0];
      const V3& u = FACES[k][1];
      const V3& v = FACES[k][2];
      auto F = [&](double a, double bb, double d) -> V3 {
        return P({n[0] * (h + d) + u[0] * a + v[0] * bb, n[1] * (h + d) + u[1] * a + v[1] * bb, n[2] * (h + d) + u[2] * a + v[2] * bb});
      };
      out.quad({{F(-h, -h, 0), F(h, -h, 0), F(h, h, 0), F(-h, h, 0)}}, N(n), UVQ, WOOD, wood);
      auto bar = [&](double a0, double b0, double a1, double b1, double w, double d, const Rgb& col, double tag) {
        const double L = jsOr1(jsHypot({a1 - a0, b1 - b0}));
        const double ta = (a1 - a0) / L, tb = (b1 - b0) / L, na = -tb * w / 2, nb = ta * w / 2;
        const double e0a = a0 - ta * w / 2, e0b = b0 - tb * w / 2, e1a = a1 + ta * w / 2, e1b = b1 + tb * w / 2;
        const double q[4][2] = {{e0a + na, e0b + nb}, {e0a - na, e0b - nb}, {e1a - na, e1b - nb}, {e1a + na, e1b + nb}};
        out.quad({{F(q[0][0], q[0][1], d), F(q[1][0], q[1][1], d), F(q[2][0], q[2][1], d), F(q[3][0], q[3][1], d)}}, N(n), UVQ, col, tag);
        for (int i = 0; i < 4; i++) {
          const double pa = q[i][0], pb = q[i][1], qa = q[(i + 1) % 4][0], qb = q[(i + 1) % 4][1];
          const double sa = (pa + qa) / 2 - (e0a + e1a) / 2, sb = (pb + qb) / 2 - (e0b + e1b) / 2, sl = jsOr1(jsHypot({sa, sb}));
          const V3 side = {u[0] * sa / sl + v[0] * sb / sl, u[1] * sa / sl + v[1] * sb / sl, u[2] * sa / sl + v[2] * sb / sl};
          out.quad({{F(pa, pb, 0), F(qa, qb, 0), F(qa, qb, d), F(pa, pb, d)}}, N(side), UVQ, col, tag);
        }
      };
      const double f = h - 0.07;
      bar(-f, -f, f, -f, 0.12, 0.04, FRAME, wood); bar(f, -f, f, f, 0.12, 0.04, FRAME, wood);
      bar(f, f, -f, f, 0.12, 0.04, FRAME, wood); bar(-f, f, -f, -f, 0.12, 0.04, FRAME, wood);
      const std::string ch = b.faces[k].first;
      const Rgb& col = b.faces[k].second;
      const double s = h * 1.1;
      auto it = GLYPHS().find(ch);
      if (it != GLYPHS().end()) for (const Stroke& st : it->second) bar(st[0] * s, st[1] * s, st[2] * s, st[3] * s, h * 0.24, 0.06, col, 0);
    }
  }
}

// :107
inline void rod(MeshBuilder& out, const V3& a, const V3& b, double w, const Rgb& c, double tag) {
  const V3 d = norm(sub(b, a));
  const V3 ref = std::fabs(d[1]) < 0.9 ? V3{0, 1, 0} : V3{1, 0, 0};
  const V3 p = norm(cross(d, ref)), q = cross(d, p);
  const double hw = w / 2;
  auto corner = [&](const V3& o, double s, double t) -> V3 { return {o[0] + p[0] * s * hw + q[0] * t * hw, o[1] + p[1] * s * hw + q[1] * t * hw, o[2] + p[2] * s * hw + q[2] * t * hw}; };
  struct Sd { double s0, t0, s1, t1; V3 n; };
  const Sd sides[4] = {{1, -1, 1, 1, p}, {1, 1, -1, 1, q}, {-1, 1, -1, -1, {-p[0], -p[1], -p[2]}}, {-1, -1, 1, -1, {-q[0], -q[1], -q[2]}}};
  for (const Sd& sd : sides) out.quad({{corner(a, sd.s0, sd.t0), corner(a, sd.s1, sd.t1), corner(b, sd.s1, sd.t1), corner(b, sd.s0, sd.t0)}}, sd.n, UVQ, c, tag);
}

// :119
inline void ball(MeshBuilder& out, const V3& o, double r, const Rgb& c, double tag) {
  const int LAT = 6, LON = 10;
  auto dir = [&](int i, int j) -> V3 {
    const double th = ((double)i / LAT) * M_PI, ph = ((double)j / LON) * M_PI * 2;
    return {jsSin(th) * jsSin(ph), jsCos(th), jsSin(th) * jsCos(ph)};
  };
  for (int i = 0; i < LAT; i++) for (int j = 0; j < LON; j++) {
    const V3 ds[4] = {dir(i, j), dir(i, j + 1), dir(i + 1, j + 1), dir(i + 1, j)};
    V3 sum = {0, 0, 0};
    for (const V3& d : ds) sum = {sum[0] + d[0], sum[1] + d[1], sum[2] + d[2]};
    const V3 m = norm(sum);
    out.quad({{{o[0] + ds[0][0] * r, o[1] + ds[0][1] * r, o[2] + ds[0][2] * r}, {o[0] + ds[1][0] * r, o[1] + ds[1][1] * r, o[2] + ds[1][2] * r},
               {o[0] + ds[2][0] * r, o[1] + ds[2][1] * r, o[2] + ds[2][2] * r}, {o[0] + ds[3][0] * r, o[1] + ds[3][1] * r, o[2] + ds[3][2] * r}}}, m, UVQ, c, tag);
    const size_t v0 = out.normals.size() - 12;
    for (int k = 0; k < 4; k++) { out.normals[v0 + k * 3] = ds[k][0]; out.normals[v0 + k * 3 + 1] = ds[k][1]; out.normals[v0 + k * 3 + 2] = ds[k][2]; }
  }
}

// :96
inline void wheresTheBall(MeshBuilder& out, const Fit& fit) {
  const double ARM = 0.82, BALL = 0.21, BAR = 0.13;
  const double JACKS[10][3] = {
    {-4142.4, -2433.9, 15}, {-4146.2, -2429.7, 80}, {-4147.9, -2437.7, 140}, {-4116.0, -2431.3, 200}, {-4124.1, -2430.0, 260},
    {-4111.3, -2434.4, 320}, {-4137.6, -2440.9, 35}, {-4143.1, -2440.9, 110}, {-4129.5, -2429.7, 170}, {-4140.3, -2437.4, 235}};
  const double metal = surfaceTag("metal");
  const M3 lie = alignTo(norm({1, 1, 1}), {0, -1, 0});
  for (const auto& J : JACKS) {
    const double x = J[0] - JACKS_AT[0], z = J[1] - JACKS_AT[1];
    const M3 R = mul(rotY(J[2]), lie);
    const double g = fit.groundAt ? fit.groundAt(x, z) : 0.5;
    const V3 c = {x, g + ARM / std::sqrt(3.0) + BALL - 0.04, z};
    const V3 axes[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    for (const V3& axis : axes) {
      const V3 d = apply(R, axis);
      const V3 a = {c[0] - d[0] * ARM, c[1] - d[1] * ARM, c[2] - d[2] * ARM};
      const V3 b = {c[0] + d[0] * ARM, c[1] + d[1] * ARM, c[2] + d[2] * ARM};
      rod(out, a, b, BAR, STEEL, metal);
      ball(out, a, BALL, STEEL, metal);
      ball(out, b, BALL, STEEL, metal);
    }
  }
}

}  // namespace sf_lmt17_misfit_ts
}  // namespace geo
