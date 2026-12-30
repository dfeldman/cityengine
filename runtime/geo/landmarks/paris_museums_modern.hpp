// landmarks/paris/museums/modern.ts — PARTIAL: wound and hull only (what minor/quarter.ts needs). ribbons/piers/etc. are not ported.
// `// modern.ts:N` tags. Names live in geo::modern_ts.
#pragma once
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "../mesh_builder.hpp"

namespace geo {
namespace modern_ts {
// modern.ts:19
inline double signedArea(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  return a;
}
// modern.ts:22 — rings wound so every wall's normal faces away from the solid
inline std::vector<Ring> wound(const std::vector<Ring>& rings) {
  std::vector<Ring> out;
  for (size_t i = 0; i < rings.size(); i++) {
    const Ring& r = rings[i];
    if ((signedArea(r) > 0) == (i == 0)) out.push_back(r);
    else out.push_back(Ring(r.rbegin(), r.rend()));
  }
  return out;
}
// modern.ts:27 — plain walls and a roof over an outline and its courts, from y0 to y1
inline void hull(MeshBuilder& out, const std::vector<Ring>& rings, double y0, double y1, const Rgb& wall, const Rgb& top) {
  static const std::array<V2, 4> UV{{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}};
  for (const Ring& r : wound(rings)) {
    for (size_t i = 0; i < r.size(); i++) {
      const EdgeAt e = edgeAt(r, (int)i);
      out.quad({{V3{e.a.x, y0, e.a.z}, V3{e.b.x, y0, e.b.z}, V3{e.b.x, y1, e.b.z}, V3{e.a.x, y1, e.a.z}}}, V3{e.nx, 0, e.nz}, UV, wall, 0);
    }
  }
  capPolygonWithHoles(out, wound(rings), y1, top, 0);
}
}  // namespace modern_ts
}  // namespace geo
