// tile_rays.h — rays straight down through a tile's own drawn parts (worker thread): is the ground clear where somebody would stand? (entertainers_port.cpp, people_port.cpp)
#pragma once
#include "ground_port.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace gp {
// :861 the clear-ground rays' meshes: the tile's own drawn parts (CPU packed arrays, city frame), the nearest hit of a downward ray at (x, z) being the topmost triangle over it.
// Two-sided, a small barycentric slack (RAY_EPS :226), a triangle edge-on to the ray a miss. Not in the TS's scene: the neighbours' meshes, thin-instanced meshes (the TS skips those too;
// here the furniture is still merged at this point), the other layers' main-thread additions.
struct TileRays {
  struct Piece { const PackedMesh* d; double x0, z0, x1, z1, y0, y1; std::vector<int32_t> tris; };
  std::vector<Piece> pieces;
  TileRays(const std::vector<Part>& parts, double, double, double, double) {
    for (const Part& p : parts) {
      if (p.special == 2 || p.mm.is_valid() || !p.rotor.empty() || p.name.compare(0, 7, "pathmap") == 0 || p.d.I.size() < 3) continue;
      Piece c; c.d = &p.d;
      c.x0 = c.z0 = c.y0 = 1e30; c.x1 = c.z1 = c.y1 = -1e30;
      const Vector3* v = p.d.P.ptr();
      for (int64_t i = 0, n = p.d.P.size(); i < n; i++) { c.x0 = std::min(c.x0, (double)v[i].x); c.x1 = std::max(c.x1, (double)v[i].x); c.z0 = std::min(c.z0, (double)v[i].z); c.z1 = std::max(c.z1, (double)v[i].z); c.y0 = std::min(c.y0, (double)v[i].y); c.y1 = std::max(c.y1, (double)v[i].y); }
      pieces.push_back(std::move(c));
    }
  }
  // the triangles of each piece whose box meets the act's disc (once per act, not per ray)
  void prepare(double x, double z, double reach) {
    const double pad = 0.01;
    for (Piece& c : pieces) {
      c.tris.clear();
      if (c.x1 < x - reach - pad || c.x0 > x + reach + pad || c.z1 < z - reach - pad || c.z0 > z + reach + pad) continue;
      const Vector3* v = c.d->P.ptr(); const int32_t* ix = c.d->I.ptr();
      for (int64_t t = 0, n = c.d->I.size() - 2; t < n; t += 3) {
        const Vector3 &a = v[ix[t]], &b = v[ix[t + 1]], &d = v[ix[t + 2]];
        if (std::max({a.x, b.x, d.x}) < x - reach - pad || std::min({a.x, b.x, d.x}) > x + reach + pad || std::max({a.z, b.z, d.z}) < z - reach - pad || std::min({a.z, b.z, d.z}) > z + reach + pad) continue;
        c.tris.push_back((int32_t)t);
      }
    }
  }
  double top(double x, double z, double lo, double hi) const {
    constexpr double EPS = 0.001;
    double best = -INFINITY;
    for (const Piece& c : pieces) {
      if (c.tris.empty() || x < c.x0 - 1e-4 || x > c.x1 + 1e-4 || z < c.z0 - 1e-4 || z > c.z1 + 1e-4 || c.y1 <= lo || c.y0 > hi) continue;
      const Vector3* v = c.d->P.ptr(); const int32_t* ix = c.d->I.ptr();
      for (int32_t t : c.tris) {
        const Vector3 &a = v[ix[t]], &b = v[ix[t + 1]], &d = v[ix[t + 2]];
        const double det = (double)(b.x - a.x) * (d.z - a.z) - (double)(d.x - a.x) * (b.z - a.z);   // edge-on to the vertical ray: a miss
        if (std::fabs(det) < 1e-9) continue;
        const double u = ((x - a.x) * (d.z - a.z) - (d.x - a.x) * (z - a.z)) / det, w = ((b.x - a.x) * (z - a.z) - (x - a.x) * (b.z - a.z)) / det;
        if (u < -EPS || w < -EPS || u + w > 1 + EPS) continue;
        const double y = a.y + u * (b.y - a.y) + w * (d.y - a.y);
        if (y <= hi && y >= lo && y > best) best = y;
      }
    }
    return best > -INFINITY ? best : NAN;
  }
};
}  // namespace gp
