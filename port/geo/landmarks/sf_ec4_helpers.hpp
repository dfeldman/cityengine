// landmarks/sf/ec4-podium.ts — the small shared helpers other SF builders import: norm, outward, walls, onEdge, orientedBox.
// (The rest of ec4-podium.ts is not ported here.) File-local names in geo::sf_ec4_ts. `// ec4-podium.ts:N` tags.
#pragma once
#include <cmath>
#include "kit.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_ec4_ts {

// ec4-podium.ts:55 norm
inline P2 norm(double x, double z) { const double L = jsOr1(jsHypot({x, z})); return {x / L, z / L}; }
// ec4-podium.ts:57 outward — the outward normal of edge i
inline P2 outward(const Ring& ring, int i) {
  const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
  return norm(b.z - a.z, -(b.x - a.x));
}

// ec4-podium.ts:88 orientedBox — a box whose local x runs along (ux, uz)
inline void orientedBox(MeshBuilder& out, double cx, double cy, double cz, double hx, double hy, double hz, double ux, double uz, const Rgb& c, double tag) {
  const double vx = -uz, vz = ux;
  auto P3 = [&](double sx, double sy, double sz) -> V3 { return {cx + ux * hx * sx + vx * hz * sz, cy + hy * sy, cz + uz * hx * sx + vz * hz * sz}; };
  struct F { double ax, ay, az; V3 n; };
  const F faces[6] = {{1, 0, 0, {ux, 0, uz}}, {-1, 0, 0, {-ux, 0, -uz}}, {0, 0, 1, {vx, 0, vz}}, {0, 0, -1, {-vx, 0, -vz}}, {0, 1, 0, {0, 1, 0}}, {0, -1, 0, {0, -1, 0}}};
  for (const F& f : faces) {
    std::array<V3, 4> q;
    if (f.ax != 0) q = {{P3(f.ax, -1, -1), P3(f.ax, -1, 1), P3(f.ax, 1, 1), P3(f.ax, 1, -1)}};
    else if (f.az != 0) q = {{P3(-1, -1, f.az), P3(1, -1, f.az), P3(1, 1, f.az), P3(-1, 1, f.az)}};
    else q = {{P3(-1, f.ay, -1), P3(1, f.ay, -1), P3(1, f.ay, 1), P3(-1, f.ay, 1)}};
    out.quad(q, f.n, UVQ, c, tag);
  }
}

// ec4-podium.ts:72 walls — every edge of `ring` walled from y0 to y1
inline void walls(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, double tag) {
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = outward(ring, (int)i);
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {o.x, 0, o.z}, UVQ, c, tag);
  }
}

}  // namespace sf_ec4_ts
}  // namespace geo
