// lmT9 shared helpers: market-west.ts simplifyRing (Douglas-Peucker on a closed ring) plus the TowerFace shorthands the civic ports use.
#pragma once
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "sf_lmt2_common.hpp"

namespace geo {
namespace lmt9 {

// market-west.ts:52 — Douglas-Peucker on a closed ring: OSM's long notchy outlines drawn as walls.
inline Ring simplifyRing(const Ring& ring, double tol) {
  if (ring.size() <= 4) return ring;
  // start from the two points furthest apart, and simplify each half as an open line
  size_t i0 = 0, i1 = 0;
  double best = -1;
  for (size_t i = 0; i < ring.size(); i++) {
    for (size_t j = i + 1; j < ring.size(); j++) {
      const double d = jsHypot({ring[i].x - ring[j].x, ring[i].z - ring[j].z});
      if (d > best) { best = d; i0 = i; i1 = j; }
    }
  }
  auto line = [&](size_t from, size_t to) -> Ring {
    Ring pts;
    for (size_t k = from;; k = (k + 1) % ring.size()) { pts.push_back(ring[k]); if (k == to) break; }
    return pts;
  };
  std::function<Ring(const Ring&)> dp = [&](const Ring& pts) -> Ring {
    if (pts.size() <= 2) return pts;
    const P2 a = pts[0];
    const P2 b = pts[pts.size() - 1];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    double far = 0;
    size_t at = 0;
    for (size_t k = 1; k + 1 < pts.size(); k++) {
      const double d = std::fabs((b.x - a.x) * (a.z - pts[k].z) - (a.x - pts[k].x) * (b.z - a.z)) / L;
      if (d > far) { far = d; at = k; }
    }
    if (far <= tol) return Ring{a, b};
    Ring left = dp(Ring(pts.begin(), pts.begin() + at + 1));
    Ring right = dp(Ring(pts.begin() + at, pts.end()));
    left.pop_back();
    left.insert(left.end(), right.begin(), right.end());
    return left;
  };
  Ring h1 = dp(line(i0, i1));
  Ring h2 = dp(line(i1, i0));
  h1.pop_back();
  h2.pop_back();
  h1.insert(h1.end(), h2.begin(), h2.end());
  return h1;
}

inline TowerFace tface(FaceKind k, const Rgb& wall, const std::string& material) { TowerFace f; f.kind = k; f.wall = wall; f.material = material; return f; }
inline TowerFace pface(const Rgb& wall, const Rgb& glass, double pitch, double floor, double solid, const std::string& material) {
  TowerFace f; f.kind = FaceKind::punched; f.wall = wall; f.glass = glass; f.pitch = pitch; f.floor = floor; f.solid = solid; f.material = material; return f;
}
inline TowerFace cface(const Rgb& wall, const Rgb& glass, double pitch, double floor, const std::string& material) {
  TowerFace f; f.kind = FaceKind::curtain; f.wall = wall; f.glass = glass; f.pitch = pitch; f.floor = floor; f.material = material; return f;
}

// parts.ts:554
inline void stripRoof(MeshBuilder& out, const Ring& ring, double y, double rise, const Rgb& colour, const char* material = "tile") {
  const Ring inner = insetRing(ring, jsMax(0.5, jsMin(6, rise)));
  const double tag = surfaceTag(material);
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    out.quad({V3{ring[i].x, y, ring[i].z}, V3{ring[j].x, y, ring[j].z}, V3{inner[j].x, y + rise, inner[j].z}, V3{inner[i].x, y + rise, inner[i].z}}, V3{0, 0.8, 0}, UVQ, colour, tag);
  }
  for (size_t i = 1; i + 1 < inner.size(); i++) {
    out.quad({V3{inner[0].x, y + rise, inner[0].z}, V3{inner[i].x, y + rise, inner[i].z}, V3{inner[i + 1].x, y + rise, inner[i + 1].z}, V3{inner[0].x, y + rise, inner[0].z}}, V3{0, 1, 0}, UVQ, colour, tag);
  }
}

}  // namespace lmt9
}  // namespace geo
