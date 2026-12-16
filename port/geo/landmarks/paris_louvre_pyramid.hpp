// landmarks/paris/louvre-pyramid.ts — the Louvre Pyramid and its three small ones. Line-by-line; `// louvre-pyramid.ts:N`.
#pragma once
#include "kit.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace louvre_pyramid {
// louvre-pyramid.ts:18-29 tunables
constexpr Rgb GLASS{0.4, 0.48, 0.54}, STEEL{0.28, 0.3, 0.32}, GRANITE{0.3, 0.31, 0.32};
constexpr double DIAMOND = 1.15, APRON = 2.6, APRON_SMALL = 3.2, APRON_TOP = 0.08;

// :48 A square pyramid of glass, its four faces with the lattice of diamonds drawn in steel over them.
inline void pyramid(MeshBuilder& out, double cx, double cz, double h, double height, const Rgb& glass, const Rgb& steel, double r) {
  const V3 apex{cx, height, cz};
  const V3 c[4] = {{cx - h, 0, cz - h}, {cx + h, 0, cz - h}, {cx + h, 0, cz + h}, {cx - h, 0, cz + h}};
  for (int i = 0; i < 4; i++) {
    const V3 a = c[i];
    const V3 b = c[(i + 1) % 4];
    const double mx = (a[0] + b[0]) / 2 - cx;
    const double mz = (a[2] + b[2]) / 2 - cz;
    const double len = jsOr1(jsHypot({mx, mz}));
    const V3 nrm{mx / len * 0.84, h / jsHypot({h, height}) * 0.54 + 0.3, mz / len * 0.84};
    out.quad({{a, b, apex, apex}}, nrm, {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, glass, FIXED);
    const double lines = std::max(3.0, jsRound((2 * h) / DIAMOND / 2));
    auto lift = [&](const V3& p) -> V3 { return {p[0] + (mx / len) * 0.06, p[1] + 0.03, p[2] + (mz / len) * 0.06}; };
    auto along = [&](double t) -> V3 { return {a[0] + (b[0] - a[0]) * t, 0, a[2] + (b[2] - a[2]) * t}; };
    auto plus = [&](const V3& p, const V3& d, double k) -> V3 { return {p[0] + d[0] * k, p[1] + d[1] * k, p[2] + d[2] * k}; };
    const V3 upA{apex[0] - a[0], apex[1] - a[1], apex[2] - a[2]};
    const V3 upB{apex[0] - b[0], apex[1] - b[1], apex[2] - b[2]};
    for (int k = 1; k < lines; k++) {
      const double t = k / lines;
      const V3 p = along(t);
      beam(out, lift(p), lift(plus(p, upA, 1 - t)), r, steel);
      beam(out, lift(p), lift(plus(p, upB, t)), r, steel);
    }
    beam(out, a, apex, r * 2, steel);
  }
}
}  // namespace louvre_pyramid

// :32
inline void louvrePyramid(MeshBuilder& out) {
  using namespace louvre_pyramid;
  pyramid(out, 0, 0, 17.7, 21.6, GLASS, STEEL, 0.1);
  for (const auto& xz : {std::array<double, 2>{46, 0}, {0, 46}, {-46, 0}}) pyramid(out, xz[0], xz[1], 4.1, 5, GLASS, STEEL, 0.05);
  const double ap[4][3] = {{0, 0, 17.7}, {46, 0, 4.1}, {0, 46, 4.1}, {-46, 0, 4.1}};
  for (const auto& q : ap) {
    const double x = q[0], z = q[1], h = q[2];
    const double o = h + (h > 10 ? APRON : APRON_SMALL);
    block(out, x - o, x + o, z - o, z - h, -0.1, APRON_TOP, GRANITE);
    block(out, x - o, x + o, z + h, z + o, -0.1, APRON_TOP, GRANITE);
    block(out, x - o, x - h, z - h, z + h, -0.1, APRON_TOP, GRANITE);
    block(out, x + h, x + o, z - h, z + h, -0.1, APRON_TOP, GRANITE);
  }
}

}  // namespace geo
