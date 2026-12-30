// lmF4 (b): paris/museums/val-de-grace-hopital.ts. Line-by-line; `// val-de-grace-hopital.ts:N`.
#pragma once
#include <array>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_lmf4_modern.hpp"

namespace geo {
namespace lmf4 {
namespace vdgh_ts {
using lmf4::modern_ts::wound;
using lmf4::modern_ts::hull;
using lmf4::modern_ts::ribbons;
using lmf4::modern_ts::piers;
constexpr double HX = 48.3;  // :11
constexpr double HZ = 70;
inline Ring OUTER() {  // :14
  return palaces::pts({-47.9, -58.9, -30.2, -70, -19.1, -52, -9.6, -36.6, -2.7, -42.6, 6.2, -33.7, 2.7, -27.5, 15.6, -19, 34.1, -53.6, 45.6, -47.5,
                       35, -28.1, 32.6, -18.8, 32.4, -10.5, 32.8, 4.5, 34.6, 12.6, 48.3, 35.8, 37.5, 42.6, 16.3, 8.6, 1.8, 17.8, -5.6, 25.6, -29.9, 70, -48.3, 60.4, -28.8, 24.4, -24.7, 7.1, -25.8, -15.7, -32.1, -30.4});
}
inline Ring COURT() { return palaces::pts({-10.4, -12.9, -9.7, 3.9, -4.7, 6.6, 9.6, -2.2, 9.7, -8.3, -5.4, -16}); }  // :17
inline const Rgb WHITE = {0.87, 0.86, 0.82};
inline const Rgb RIBBON = {0.21, 0.24, 0.27};
inline const Rgb SPANDREL = {0.74, 0.73, 0.69};

// val-de-grace-hopital.ts:39
inline void draw(MeshBuilder& out) {
  const palaces::Pal p = palaces::palette("#dad8d0", "#4f565b");
  const double E = 23;
  const double T = 26.6;
  const Ring outer = OUTER(), court = COURT();
  const std::vector<Ring> rings = {outer, court};
  hull(out, rings, 0, E, WHITE, shade(p.slate, 0.9));
  modern_ts::YS glass, band;
  for (double y = 4; y < E - 1; y += 3.8) {
    glass.push_back({y + 1, y + 3.1});
    band.push_back({y + 3.1, y + 3.8});
  }
  ribbons(out, rings, glass, RIBBON, 0.06, 0.5, 2.5);
  ribbons(out, rings, band, SPANDREL, 0.1, 0, 2.5);
  piers(out, {outer}, 5, E - 0.6, 3.6, 0.32, WHITE, 0.14, 6);
  ribbons(out, rings, {{E - 0.7, E}}, WHITE, 0.24, 0, 2.5);
  ribbons(out, {outer}, {{0, 3.8}}, shade(RIBBON, 1.3), 0.04, 0.6, 8);

  const Ring r0 = wound({outer})[0];
  const Ring skirt = offsetRing(r0, -2);
  for (size_t i = 0; i < r0.size(); i++) {
    const EdgeAt e = edgeAt(r0, (int)i);
    const P2 ia = skirt[i];
    const P2 ib = skirt[(i + 1) % r0.size()];
    out.quad({{{e.a.x, E, e.a.z}, {e.b.x, E, e.b.z}, {ib.x, T, ib.z}, {ia.x, T, ia.z}}}, {e.nx * 0.7, 0.7, e.nz * 0.7}, UVQ, p.slate, 0);
  }
  capPolygonWithHoles(out, wound({skirt, court}), T, shade(p.slate, 0.85), 0);

  const double boxes[2][4] = {{-19, -5.5, -63, -49.5}, {32.5, 42.9, -18.8, -8.6}};
  for (const auto& b : boxes) {
    const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
    block(out, x0, x1, z0, z1, 0, 4.2, WHITE);
    block(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, 4.2, 4.6, shade(WHITE, 1.03));
    palaces::rectOn(out, Face::mz, z0, x0 + 0.8, x1 - 0.8, 1, 3.4, RIBBON, 0.04);
    palaces::rectOn(out, Face::px, x1, z0 + 0.8, z1 - 0.8, 1, 3.4, RIBBON, 0.04);
  }
}
// val-de-grace-hopital.ts:36
inline void valDeGraceHopital(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); }); }
}  // namespace vdgh_ts
}  // namespace lmf4
}  // namespace geo
