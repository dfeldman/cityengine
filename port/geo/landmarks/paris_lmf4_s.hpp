// lmF4 (s): paris/monuments/sacre-coeur-terraces.ts. Line-by-line; `// sacre-coeur-terraces.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"

namespace geo {
namespace lmf4 {
namespace sctr_ts {
constexpr double OX = -6.5;  // :22
constexpr double OZ = 52;
using G = std::function<double(double, double)>;

// sacre-coeur-terraces.ts:110
inline void candelabrum(MeshBuilder& out, double x, double z, double y, const Rgb& iron, const Rgb& lamp, double s) {
  prism(out, x, z, y, y + 0.6 * s, 0.22 * s, 8, iron, 0, 0.15 * s);
  prism(out, x, z, y + 0.6 * s, y + 3.8 * s, 0.08 * s, 6, iron, 0, 0.06 * s);
  for (const double d : {-1.0, 1.0}) {
    beam(out, {x, y + 3.5 * s, z}, {x + d * 0.55 * s, y + 3.75 * s, z}, 0.04 * s, iron);
    box(out, x + d * 0.55 * s, y + 3.95 * s, z, 0.14 * s, 0.2 * s, 0.14 * s, lamp, 0.5);
  }
  box(out, x, y + 4.05 * s, z, 0.14 * s, 0.22 * s, 0.14 * s, lamp, 0.5);
}
// sacre-coeur-terraces.ts:83
inline void boxAt(MeshBuilder& out, double x, double z, double a, double hx, double hz, double y0, double y1, const Rgb& c) {
  const double s = jsSin(a);
  const double co = jsCos(a);
  auto P = [&](double u, double v, double y) -> V3 { return {x + co * u + s * v, y, z - s * u + co * v}; };
  struct Fc { double p0, p1, q0, q1; V3 n; };
  const Fc faces[4] = {{-hx, hz, hx, hz, {s, 0, co}}, {hx, -hz, -hx, -hz, {-s, 0, -co}}, {hx, hz, hx, -hz, {co, 0, -s}}, {-hx, -hz, -hx, hz, {-co, 0, s}}};
  for (const Fc& f : faces) {
    out.quad({{P(f.p0, f.p1, y0), P(f.q0, f.q1, y0), P(f.q0, f.q1, y1), P(f.p0, f.p1, y1)}}, f.n, UVQ, c, 0);
  }
  out.quad({{P(-hx, -hz, y1), P(hx, -hz, y1), P(hx, hz, y1), P(-hx, hz, y1)}}, {0, 1, 0}, UVQ, c, 0);
}
// sacre-coeur-terraces.ts:97
inline void balustradeRun(MeshBuilder& out, const G& g, double a, double b, double zp, const Rgb& stone, const Rgb& trim) {
  const double n = std::max(1.0, jsRound((b - a) / 4));
  const double step = (b - a) / n;
  for (int i = 0; i < (int)n; i++) {
    const double x0 = a + step * i;
    const double x1 = x0 + step;
    const double y = g((x0 + x1) / 2, zp);
    block(out, x0, x1, zp - 0.35, zp + 0.35, y - 1.2, y + 0.25, stone);
    block(out, x0, x1, zp - 0.3, zp + 0.3, y + 1.0, y + 1.18, trim);
    block(out, x0, x0 + 0.5, zp - 0.3, zp + 0.3, y + 0.25, y + 1.0, trim);
    for (int k = 1; k < 7; k++) box(out, x0 + 0.25 + (step - 0.25) * k / 7, y + 0.62, zp, 0.08, 0.37, 0.08, trim, 0);
  }
}
// sacre-coeur-terraces.ts:24
inline void draw(MeshBuilder& out, const G& g) {
  const Rgb stone = {0.9, 0.88, 0.83};
  const Rgb trim = {0.95, 0.94, 0.9};
  const Rgb iron = {0.13, 0.17, 0.15};
  const Rgb lamp = {0.95, 0.9, 0.7};
  const double zp = 92;
  const double runs[2][2] = {{-43, -12.5}, {-2.5, 30}};
  for (const auto& ab : runs) balustradeRun(out, g, ab[0], ab[1], zp, stone, trim);
  for (const double x : {-12.5, -2.5}) {
    const double y = g(x, zp);
    block(out, x - 0.6, x + 0.6, zp - 0.6, zp + 0.6, y - 0.6, y + 1.6, trim);
    candelabrum(out, x, zp, y + 1.6, iron, lamp, 0.7);
  }
  const double fx = -2.3;
  const double fz = 18.6;
  const double y0 = g(fx, fz);
  const double wz = fz - 4;
  const double R = 19;
  const double span = 0.96;
  const int n = 12;
  for (int i = 0; i < n; i++) {
    const double a0 = -span + (2 * span * i) / n;
    const double a1 = -span + (2 * span * (i + 1)) / n;
    const double am = (a0 + a1) / 2;
    const double x = fx + jsSin(am) * R;
    const double z = wz + jsCos(am) * R;
    const double len = 2 * R * jsSin((a1 - a0) / 2);
    boxAt(out, x, z, am, len / 2 + 0.05, 0.6, y0 - 1.4, y0 + 4.5, stone);
    boxAt(out, x, z, am, len / 2 + 0.1, 0.8, y0 + 4.5, y0 + 5.0, trim);
  }
  const double nz = wz + R - 0.7;
  block(out, fx - 2.6, fx + 2.6, nz - 0.5, nz + 0.3, y0 - 0.5, y0 + 6.2, trim);
  block(out, fx - 1.7, fx + 1.7, nz - 0.62, nz - 0.5, y0 + 0.6, y0 + 4.6, {0.32, 0.36, 0.38});
  block(out, fx - 1.2, fx + 1.2, nz - 0.75, nz - 0.62, y0 + 0.2, y0 + 4.2, {0.78, 0.86, 0.9});
  for (const double s : {-1.0, 1.0}) {
    const double x = fx + jsSin(s * span) * R;
    const double z = wz + jsCos(s * span) * R;
    prism(out, x, z, g(x, z) + 4.5, g(x, z) + 6.0, 0.55, 8, trim, 0, 0.3);
  }
  const Rgb water = {0.36, 0.5, 0.56};
  for (double x = -19; x < 14.5; x += 3) {
    for (double z = 12.6; z < 24.6; z += 3) {
      const double x1 = std::min(14.5, x + 3);
      const double z1 = std::min(24.6, z + 3);
      out.quad({{{x, g(x, z) + 0.12, z}, {x, g(x, z1) + 0.12, z1}, {x1, g(x1, z1) + 0.12, z1}, {x1, g(x1, z) + 0.12, z}}}, {0, 1, 0}, UVQ, water, 0);
    }
  }
  for (double x = -19; x < 14.5; x += 3) {
    const double x1 = std::min(14.5, x + 3);
    for (const double z : {12.3, 24.9}) block(out, x, x1, z - 0.3, z + 0.3, g((x + x1) / 2, z) - 0.3, g((x + x1) / 2, z) + 0.45, trim);
  }
  for (double z = 12.0; z < 25.2; z += 3) {
    const double z1 = std::min(25.2, z + 3);
    for (const double x : {-19.3, 14.8}) block(out, x - 0.3, x + 0.3, z, z1, g(x, (z + z1) / 2) - 0.3, g(x, (z + z1) / 2) + 0.45, trim);
  }
  for (double z = 84; z > 36; z -= 12) {
    const double axis = -3.7 - ((z - 30) / 62) * 3.7;
    for (const double d : {-7.0, 7.0}) candelabrum(out, axis + d, z, g(axis + d, z), iron, lamp, 1);
  }
}
// sacre-coeur-terraces.ts:7
inline void sacreCoeurTerraces(MeshBuilder& out, const Fit& fit) {
  MeshBuilder q;
  draw(q, [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x - OX, z - OZ) : 0.0; });
  const size_t base = out.positions.size() / 3;
  for (size_t i = 0; i < q.positions.size(); i += 3) {
    out.positions.push_back(q.positions[i] - OX);
    out.positions.push_back(q.positions[i + 1]);
    out.positions.push_back(q.positions[i + 2] - OZ);
  }
  for (double v : q.normals) out.normals.push_back(v);
  for (double u : q.uvs) out.uvs.push_back(u);
  for (double c : q.colors) out.colors.push_back(c);
  for (uint32_t i : q.indices) out.indices.push_back((uint32_t)base + i);
}
}  // namespace sctr_ts
}  // namespace lmf4
}  // namespace geo
