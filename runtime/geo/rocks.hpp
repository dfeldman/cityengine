#pragma once
// rocks.hpp — (port) ROCKS, owner's list G9: few triangles, all of them on the outline; smooth normals; cracks, layers, moss and grain are the shader's
// (rock-material, and surface 12 ROCK of cartoon-material). Nothing underneath: a rock is open at its bedded foot.
// rock(): one stone, its outline inside the box (hx, hz) it replaces, foot at y0, top at y1. Triangles = sides * (2 * rings - 1), see tris().
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "tune.hpp"
#include "js_trig.hpp"
#include "mesh_builder.hpp"
namespace geo {
namespace rocks {
TUNE(double, FOOT_DARK, 0.62); TUNE(double, ROUGH, 0.3); TUNE(double, ROUND, 2.15); TUNE(double, CROWN, 1.9); TUNE(double, SHOULDER, 0.62);  // the soil's tone on the foot; how far a corner strays inward, share of the radius; ROUND 2 = an oval plan, 4 = a block; CROWN, SHOULDER: how early and how softly the sides turn over (2.6, 0.55 = the old upright sides)
struct Level { int sides, rings; };
constexpr Level NEAR{12, 7}, MIDDLE{9, 5}, LOW{8, 3}, FAR_{6, 2}, PEBBLE{8, 4};  // 156, 81, 40, 18, 56 triangles
constexpr int tris(Level l) { return l.sides * (2 * l.rings - 1); }
inline double h(double a, double b) { const double v = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return v - std::floor(v); }

/** Smooth normals (by area) for the vertices from `v0` on, their triangles from `i0` on; `towards`: away from this point */
inline void smooth(MeshBuilder& out, size_t v0, size_t i0) {
  std::vector<double>& P = out.positions; std::vector<double>& N = out.normals;
  for (size_t i = v0 * 3; i < N.size(); i++) N[i] = 0;
  for (size_t i = i0; i + 2 < out.indices.size(); i += 3) {
    const size_t a = out.indices[i] * 3, b = out.indices[i + 1] * 3, c = out.indices[i + 2] * 3;
    const double u[3] = {P[b] - P[a], P[b + 1] - P[a + 1], P[b + 2] - P[a + 2]}, w[3] = {P[c] - P[a], P[c + 1] - P[a + 1], P[c + 2] - P[a + 2]};
    const double n[3] = {u[2] * w[1] - u[1] * w[2], u[0] * w[2] - u[2] * w[0], u[1] * w[0] - u[0] * w[1]};  // (the drawn winding is the mirror of the right hand's: MeshBuilder::quad)
    for (const size_t v : {a, b, c}) for (int k = 0; k < 3; k++) N[v + k] += n[k];
  }
  for (size_t i = v0 * 3; i + 2 < N.size(); i += 3) { const double L = std::sqrt(N[i] * N[i] + N[i + 1] * N[i + 1] + N[i + 2] * N[i + 2]); if (L > 1e-12) for (int k = 0; k < 3; k++) N[i + k] /= L; else N[i + 1] = 1; }
}
inline uint32_t vertex(MeshBuilder& out, double x, double y, double z, const V3& c, double tag) {
  const uint32_t at = (uint32_t)out.vertexCount();
  out.positions.insert(out.positions.end(), {x, y, z}); out.normals.insert(out.normals.end(), {0, 1, 0}); out.uvs.insert(out.uvs.end(), {x, z}); out.colors.insert(out.colors.end(), {c[0], c[1], c[2], tag}); return at;
}

/** One stone. A rounded, uneven block: two joint planes cut its sides flat here and there, the crown leans. Turned by yaw as cliffs::block is. */
inline void rock(MeshBuilder& out, double cx, double cz, double y0, double y1, double hx, double hz, double yaw, const V3& tint, double tag, double seed, Level lv = LOW) {
  const size_t v0 = out.vertexCount(), i0 = out.indices.size(); const double c = jsCos(yaw), s = jsSin(yaw), H = y1 - y0, lean = h(seed, 1) - 0.5, leanZ = h(seed, 2) - 0.5;
  const double cut = h(seed, 3) * 6.283, cut2 = cut + 1.7 + h(seed, 4), flat = 0.8 + 0.2 * h(seed, 5), wide = 1 + 0.12 * h(seed, 8);
  for (int r = 0; r < lv.rings; r++) {
    const double t = (double)r / lv.rings, y = y0 + H * (1 - (1 - t) * (1 - t) * 0.25 - (1 - t) * 0.75), grow = std::pow(1 - std::pow(t, CROWN), SHOULDER) * wide;  // sides that lean in from the foot, a rounded shoulder
    for (int k = 0; k < lv.sides; k++) {
      const double a = (k + 0.35 * (h(seed + k, 6) - 0.5) + (r & 1) * 0.5) / lv.sides * 6.283185307179586;
      double m = 1 - ROUGH * h(seed + k * 3.1, r + 7); for (const double q : {cut, cut2}) { const double d = jsCos(a - q); if (d > 0) m = std::min(m, flat / d); }
      const double ca = jsCos(a), sa = jsSin(a), sq = 1 / std::pow(std::pow(std::fabs(ca), ROUND) + std::pow(std::fabs(sa), ROUND), 1 / ROUND);  // between round and square
      const double lx = hx * ca * std::min(sq, 1.12) * m * grow + lean * hx * 0.35 * t, lz = hz * sa * std::min(sq, 1.12) * m * grow + leanZ * hz * 0.35 * t;
      const double yy = r == 0 ? y : y + H * 0.16 * (h(seed + k, r + 20) - 0.5) + H * 0.34 * t * (lean * ca + leanZ * sa), shade = r == 0 ? FOOT_DARK : 0.9 + 0.14 * t;
      vertex(out, cx + lx * c + lz * s, std::min(yy, y1), cz - lx * s + lz * c, {tint[0] * shade, tint[1] * shade, tint[2] * shade}, tag);
    }
  }
  const double tx = lean * hx * 0.4, tz = leanZ * hz * 0.4; const uint32_t top = vertex(out, cx + tx * c + tz * s, y1, cz - tx * s + tz * c, {tint[0] * 1.06, tint[1] * 1.06, tint[2] * 1.05}, tag);
  const auto at = [&](int r, int k) { return (uint32_t)(v0 + (size_t)r * lv.sides + (size_t)(k % lv.sides)); };
  for (int r = 0; r < lv.rings; r++) for (int k = 0; k < lv.sides; k++) {
    if (r + 1 == lv.rings) { out.indices.insert(out.indices.end(), {at(r, k), at(r, k + 1), top}); continue; }
    if (r & 1) out.indices.insert(out.indices.end(), {at(r, k), at(r, k + 1), at(r + 1, k + 1), at(r, k), at(r + 1, k + 1), at(r + 1, k)});
    else out.indices.insert(out.indices.end(), {at(r, k), at(r, k + 1), at(r + 1, k), at(r, k + 1), at(r + 1, k + 1), at(r + 1, k)});
  }
  smooth(out, v0, i0);
}

/** A sculpted face or bed: nu x nv cells over (u, v) in 0..1, `at` gives the point and the tint. 2 * nu * nv triangles; `flip` turns it over. */
template <class F> inline void sheet(MeshBuilder& out, int nu, int nv, double tag, bool flip, const F& at) {
  const size_t v0 = out.vertexCount(), i0 = out.indices.size();
  for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) { V3 p, c; at((double)i / nu, (double)j / nv, p, c); vertex(out, p[0], p[1], p[2], c, tag); }
  for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { const uint32_t a = (uint32_t)(v0 + (size_t)j * (nu + 1) + i), b = a + 1, d = a + nu + 1, e = d + 1;
    if (flip) out.indices.insert(out.indices.end(), {a, d, b, b, d, e}); else out.indices.insert(out.indices.end(), {a, b, d, b, e, d}); }
  smooth(out, v0, i0);
}
}  // namespace rocks
}  // namespace geo
