// wires.hpp — PORT-ONLY: power, telephone and tram wires as flat strips that turn to the eye (shaders/wires.gdshaderinc): one mesh a tile, two triangles a piece, never thinner than a dot, paler instead, gone in the distance.
// A corner: position = a point of the wire's middle; normal = the way the wire runs; uv = which edge (-1, 1), the wire's radius in m; colour = the wire's. Only while WIRES_ON (the goldens: the TS's own boxes).
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include "mesh_builder.hpp"
#include "tune.hpp"
namespace geo { namespace wires {
inline bool WIRES_ON = false;                       // the game sets it before it builds
inline thread_local MeshBuilder STREET;             // of the tile being built: filled by city_clutter.hpp, taken by its end
TUNE(double, WIRE_SAG, 0.016);                      // of the span: how far the middle hangs
TUNE(double, WIRE_POWER, 0.009); TUNE(double, WIRE_BUNDLE, 0.022); TUNE(double, WIRE_DROP, 0.008); TUNE(double, WIRE_TRAM, 0.009);   // radii, m: a line on the cross arm, the telephone bundle under it, the line to a house, the tram's
TUNE(double, DROP_FAR, 15); TUNE(double, DROP_SHARE, 0.75);   // m to a house at most; of the houses in reach: have one
using P3 = std::array<double, 3>;
/** a wire from a to b hanging `sag` m in the middle, in n pieces */
inline void hang(MeshBuilder& o, const P3& a, const P3& b, double sag, double r, int n, const std::array<double, 3>& c) {
  const uint32_t at = (uint32_t)(o.positions.size() / 3); const double dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2]; if (std::hypot(dx, dz) < 0.2) return;
  for (int i = 0; i <= n; i++) { const double u = (double)i / n, ty = dy - 4 * sag * (1 - 2 * u), l = std::sqrt(dx * dx + ty * ty + dz * dz);
    for (double s : {-1.0, 1.0}) { o.positions.insert(o.positions.end(), {a[0] + dx * u, a[1] + dy * u - 4 * sag * u * (1 - u), a[2] + dz * u}); o.normals.insert(o.normals.end(), {dx / l, ty / l, dz / l}); o.uvs.insert(o.uvs.end(), {s, r}); o.colors.insert(o.colors.end(), {c[0], c[1], c[2], 1.0}); } }
  for (int i = 0; i < n; i++) { const uint32_t q = at + 2 * i; o.indices.insert(o.indices.end(), {q, q + 1, q + 2, q + 1, q + 3, q + 2}); }
}
inline const std::array<double, 3> RUBBER{0.035, 0.035, 0.038}, COPPER{0.07, 0.06, 0.05};
/** between two poles (feet at ya, yb; o: across the street, a unit): three lines on the cross arm, the bundle and a thinner one below */
inline void span(MeshBuilder& o, double ax, double ya, double az, double bx, double yb, double bz, double ox, double oz, double seed) {
  const double L = std::hypot(bx - ax, bz - az); int j = 0; for (double k : {-1.05, 0.4, 1.05}) { const double s = L * WIRE_SAG * (0.9 + 0.25 * std::fmod(std::fabs(seed) * 0.37 + 0.31 * j++, 1.0)); hang(o, {ax + ox * k, ya + 10.44, az + oz * k}, {bx + ox * k, yb + 10.44, bz + oz * k}, s, WIRE_POWER, 8, RUBBER); }
  hang(o, {ax + ox * 0.14, ya + 7.35, az + oz * 0.14}, {bx + ox * 0.14, yb + 7.35, bz + oz * 0.14}, L * WIRE_SAG * 0.8, WIRE_BUNDLE, 8, RUBBER); hang(o, {ax - ox * 0.14, ya + 6.9, az - oz * 0.14}, {bx - ox * 0.14, yb + 6.9, bz - oz * 0.14}, L * WIRE_SAG * 1.15, WIRE_BUNDLE * 0.55, 8, RUBBER);
}
/** the lines from a pole to the houses about it: one to each of the nearest fronts, at most three */
template <class Buildings> inline void drops(MeshBuilder& o, double x, double y, double z, double seed, const Buildings& near, const std::function<double(double, double)>& ground) {
  struct D { double d, x, z, h; }; std::vector<D> all;
  for (const auto* b : near) { const size_t n = b->ring.size() / 2; if (n < 3 || b->minHeight.value_or(0) > 0.5) continue; D q{DROP_FAR, 0, 0, 0}; for (size_t i = 0, j = n - 1; i < n; j = i++) { const double ax = b->ring[2 * j], az = b->ring[2 * j + 1], ex = b->ring[2 * i] - ax, ez = b->ring[2 * i + 1] - az, l2 = ex * ex + ez * ez; if (l2 < 4) continue; const double u = std::clamp(((x - ax) * ex + (z - az) * ez) / l2, 0.12, 0.88), px = ax + ex * u, pz = az + ez * u, d = std::hypot(px - x, pz - z); if (d < q.d) q = {d, px, pz, 0}; } if (q.d >= DROP_FAR) continue; q.h = b->height ? *b->height : b->levels ? *b->levels * 3.1 : 6.5; all.push_back(q); }
  std::sort(all.begin(), all.end(), [](const D& a, const D& b) { return a.d < b.d; }); int k = 0;
  for (const D& q : all) { if (k >= 3) break; if (std::fmod(std::fabs(q.x * 7.31 + q.z * 3.17), 1.0) > DROP_SHARE) continue; hang(o, {x, y + 9.25, z}, {q.x, ground(q.x, q.z) + std::clamp(q.h - 0.5, 3.4, 8.0), q.z}, q.d * 0.03, WIRE_DROP, 6, RUBBER); k++; }
}
} }
