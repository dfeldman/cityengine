// Port of src/render/clip-mesh.ts clipMeshToRect (whole file): each triangle of a builder (from index `from` on) clipped to a rectangle in plan
// (Sutherland-Hodgman, every attribute interpolated). A bound of +-infinity is an open side.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "mesh_builder.hpp"

namespace geo {

// clip-mesh.ts:51 (the TS `isFinite(x0)` guards are `std::isfinite`)
inline int clipMeshToRect(MeshBuilder& out, double x0, double z0, double x1, double z1, size_t from = 0) {
  std::vector<double>& P = out.positions; std::vector<double>& N = out.normals; std::vector<double>& U = out.uvs; std::vector<double>& C = out.colors;
  const bool hasN = N.size() == P.size(), hasU = U.size() * 3 == P.size() * 2, hasC = C.size() * 3 == P.size() * 4;
  const std::vector<uint32_t> tris(out.indices.begin() + std::min(from, out.indices.size()), out.indices.end());
  out.indices.resize(std::min(from, out.indices.size()));
  int cut = 0;
  auto lerpVert = [&](uint32_t a, uint32_t b, double t) -> uint32_t {
    const uint32_t v = (uint32_t)(P.size() / 3);
    for (int k = 0; k < 3; k++) P.push_back(P[3 * a + k] + (P[3 * b + k] - P[3 * a + k]) * t);
    if (hasN) for (int k = 0; k < 3; k++) N.push_back(N[3 * a + k] + (N[3 * b + k] - N[3 * a + k]) * t);
    if (hasU) for (int k = 0; k < 2; k++) U.push_back(U[2 * a + k] + (U[2 * b + k] - U[2 * a + k]) * t);
    if (hasC) for (int k = 0; k < 4; k++) C.push_back(C[4 * a + k] + (C[4 * b + k] - C[4 * a + k]) * t);
    return v;
  };
  auto clipPoly = [&](const std::vector<uint32_t>& poly, int axis, double at, int sign) {
    std::vector<uint32_t> res;
    for (size_t i = 0; i < poly.size(); i++) {
      const uint32_t a = poly[i], b = poly[(i + 1) % poly.size()];
      const double da = sign * (P[3 * a + axis] - at), db = sign * (P[3 * b + axis] - at);
      if (da <= 0) res.push_back(a);
      if ((da <= 0) != (db <= 0)) res.push_back(lerpVert(a, b, da / (da - db)));
    }
    return res;
  };
  for (size_t t = 0; t < tris.size(); t += 3) {
    const uint32_t a = tris[t], b = tris[t + 1], c = tris[t + 2];
    const double xs[3] = {P[3 * a], P[3 * b], P[3 * c]}, zs[3] = {P[3 * a + 2], P[3 * b + 2], P[3 * c + 2]};
    if (std::min({xs[0], xs[1], xs[2]}) >= x0 && std::max({xs[0], xs[1], xs[2]}) <= x1 && std::min({zs[0], zs[1], zs[2]}) >= z0 && std::max({zs[0], zs[1], zs[2]}) <= z1) {
      out.indices.insert(out.indices.end(), {a, b, c});
      continue;
    }
    cut++;
    std::vector<uint32_t> poly{a, b, c};
    if (std::isfinite(x0)) { poly = clipPoly(poly, 0, x0, -1); if (poly.size() < 3) continue; }
    if (std::isfinite(x1)) { poly = clipPoly(poly, 0, x1, 1); if (poly.size() < 3) continue; }
    if (std::isfinite(z0)) { poly = clipPoly(poly, 2, z0, -1); if (poly.size() < 3) continue; }
    if (std::isfinite(z1)) { poly = clipPoly(poly, 2, z1, 1); if (poly.size() < 3) continue; }
    for (size_t i = 1; i + 1 < poly.size(); i++) out.indices.insert(out.indices.end(), {poly[0], poly[i], poly[i + 1]});
  }
  return cut;
}

}  // namespace geo
