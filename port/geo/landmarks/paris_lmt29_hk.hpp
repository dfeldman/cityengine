// lmT29: the plan-face helpers the paris/hotel-*.ts builders each carry a copy of (sub, normalOf, sheet, at, nrm, rect, tri, arch, ledge).
// `// hotel-behague.ts:N` tags (the copies differ only in name style). Names in geo::lmt29::hk.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "paris_louvre_palace.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt29 {
namespace hk {
using P = std::array<double, 2>;
using V3 = geo::V3;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};  // hotel-behague.ts:6
constexpr double FIXED = 0;

inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }  // :54
inline V3 normalOf(const V3& a, const V3& b, const V3& c) {  // :55
  const V3 u = sub(b, a), v = sub(c, a);
  const V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  double l = jsHypot({n[0], n[1], n[2]});
  if (l == 0) l = 1;
  return {n[0] / l, n[1] / l, n[2] / l};
}
// :61 A sheet whose normal is taken from its corners and flipped to point up.
inline void sheet(MeshBuilder& q, const std::array<V3, 4>& p, const Rgb& col) {
  V3 n = normalOf(p[0], p[1], p[2]);
  if (n[1] < 0) n = {-n[0], -n[1], -n[2]};
  q.quad(p, n, UV, col, FIXED);
}
// :68 A face: its origin, tangent and outward normal on the plan; `at` gives a point s along, y up, d out.
struct Face { P o; P t; P n; };
inline V3 at(const Face& f, double s, double y, double d) { return {f.o[0] + f.t[0] * s + f.n[0] * d, y, f.o[1] + f.t[1] * s + f.n[1] * d}; }
inline V3 nrm(const Face& f) { return {f.n[0], 0, f.n[1]}; }
inline void rect(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double d, const Rgb& col) {
  q.quad({{at(f, s0, y0, d), at(f, s1, y0, d), at(f, s1, y1, d), at(f, s0, y1, d)}}, nrm(f), UV, col, FIXED);
}
// :73 A triangle (a quad with a repeated corner).
inline void tri(MeshBuilder& q, const Face& f, const P& a, const P& b, const P& c, double d, const Rgb& col) {
  q.quad({{at(f, a[0], a[1], d), at(f, b[0], b[1], d), at(f, c[0], c[1], d), at(f, c[0], c[1], d)}}, nrm(f), UV, col, FIXED);
}
// :77 A fan-filled arch-headed opening: the rectangle to `spring`, a semicircle over it, in 6 slices.
inline void arch(MeshBuilder& q, const Face& f, double sc, double w, double y0, double spring, double top, double d, const Rgb& col) {
  rect(q, f, sc - w / 2, sc + w / 2, y0, spring, d, col);
  const double r = w / 2, h = top - spring;
  const int N = 6;
  for (int i = 0; i < N; i++) {
    const double a0 = M_PI * i / N, a1 = M_PI * (i + 1) / N;
    tri(q, f, {sc, spring}, {sc - jsCos(a0) * r, spring + jsSin(a0) * h}, {sc - jsCos(a1) * r, spring + jsSin(a1) * h}, d, col);
  }
}
// hotel-brienne.ts ledge: a face strip with its top sheet
inline void ledge(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double out, const Rgb& col) {
  rect(q, f, s0, s1, y0, y1, out, col);
  sheet(q, {{at(f, s0, y1, 0), at(f, s1, y1, 0), at(f, s1, y1, out), at(f, s0, y1, out)}}, shade(col, 0.92));
}
}  // namespace hk
}  // namespace lmt29
}  // namespace geo
