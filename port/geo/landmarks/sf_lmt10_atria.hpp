// lmT10: sf/districts/atria.ts (glassAtrium_1340831358). Line-by-line; `// atria.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmt10 {
namespace atria_ts {

// atria.ts:19
inline void glassAtrium(MeshBuilder& out, const Fit& fit, double eave) {
  const Rgb GLASS{0.55, 0.68, 0.74}, FRAME{0.82, 0.83, 0.84};
  const double GL = surfaceTag("glass"), MT = surfaceTag("metal");
  Ring ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  if (ring.size() > 3 && jsHypot({ring[0].x - ring.back().x, ring[0].z - ring.back().z}) < 0.3) ring.pop_back();
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(ring.begin(), ring.end());
  const double ridge = fit.height;
  const bool alongX = fit.hx >= fit.hz;
  const double half = jsMax(fit.hx, fit.hz);
  auto yAt = [&](const P2& p) -> double { return eave + (ridge - eave) * ((alongX ? p.x : p.z) + half) / (2 * half); };
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.3) continue;
    const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    out.quad({{{a.x, 0, a.z}, {b.x, 0, b.z}, {b.x, yAt(b), b.z}, {a.x, yAt(a), a.z}}}, {nx, 0, nz}, UVQ, GLASS, GL);
    const double n = jsMax(1, jsRound(L / 2.5));
    for (int k = 0; k <= n; k++) {
      const double t = k / n, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t, y = yAt({x, z});
      boxAlong(out, x + nx * 0.05, y / 2, z + nz * 0.05, 0.06, y / 2, 0.06, 0, FRAME, MT);
    }
  }
  P2 c{0, 0};
  for (const P2& p : ring) c = {c.x + p.x / ring.size(), c.z + p.z / ring.size()};
  const V3 up = alongX ? V3{-(ridge - eave) / (2 * half), 1, 0} : V3{0, 1, -(ridge - eave) / (2 * half)};
  const double ul = jsHypot({up[0], up[1], up[2]});
  const V3 nrm{up[0] / ul, up[1] / ul, up[2] / ul};
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    out.quad({{{c.x, yAt(c), c.z}, {a.x, yAt(a), a.z}, {b.x, yAt(b), b.z}, {b.x, yAt(b), b.z}}}, nrm, UVQ, GLASS, GL);
  }
  for (double s = -half + 2.5; s < half; s += 2.5) {
    const P2 p = alongX ? P2{s, 0} : P2{0, s};
    boxAlong(out, p.x, yAt(p) + 0.08, p.z, alongX ? 0.06 : jsMin(fit.hx, fit.hz) * 1.6, 0.06, alongX ? jsMin(fit.hx, fit.hz) * 1.6 : 0.06, 0, FRAME, MT);
  }
}

}  // namespace atria_ts

inline bool hasAtria(const std::string& k) { return k == "glassAtrium_1340831358"; }
inline bool buildAtria(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "glassAtrium_1340831358") { atria_ts::glassAtrium(out, fit, 9); return true; }
  return false;
}

}  // namespace lmt10
}  // namespace geo
