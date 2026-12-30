// landmarks/sf/civic-center.ts — MISSION DOLORES BASILICA only (row 46 of docs/archive/runtime/LANDMARKS-50.md). Line-by-line port; `// civic-center.ts:N` tags.
// saintNicholasCathedral (same file) is not ported: it needs edgeFacing/edgeAt, which are not in parts.hpp yet.
#pragma once
#include <algorithm>
#include <limits>
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"

namespace geo {

namespace civic_center_ts {
// civic-center.ts:13 (inside missionDoloresBasilica; file-local so no collisions)
inline const Rgb WHITE{0.93, 0.91, 0.86};
inline const Rgb TILE{0.44, 0.21, 0.15};
inline const Rgb GREEN{0.45, 0.66, 0.6};
}  // namespace civic_center_ts

// civic-center.ts:12 — export function missionDoloresBasilica(out, fit)
inline void missionDoloresBasilica(MeshBuilder& out, const Fit& fit) {
  using namespace civic_center_ts;
  const double H = 14;
  TowerSpec spec;
  spec.height = H;
  Tier tier;
  tier.to = H;
  tier.face.kind = FaceKind::punched;
  tier.face.wall = WHITE;
  tier.face.glass = Rgb{0.2, 0.2, 0.22};
  tier.face.pitch = 6;
  tier.face.floor = H;
  tier.face.solid = 0.8;
  tier.face.arched = true;
  tier.face.material = "stucco";
  spec.tiers.push_back(tier);
  spec.roof = TILE;
  Crown crown;
  crown.kind = "hip";
  crown.height = 5;
  crown.inset = 0.2;
  crown.colour = TILE;
  crown.material = "tile";
  spec.crown = crown;
  tower(out, fit, spec);
  const Ring ring = towerRing(fit);
  const double INF = std::numeric_limits<double>::infinity();
  double x0 = INF, x1 = -INF, z0 = INF, z1 = -INF;
  for (const P2& q : ring) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); }
  const double st = surfaceTag("stucco");
  // the crossing dome, a third of the way back from the front
  const double cx = x1 - (x1 - x0) * 0.62, cz = (z0 + z1) / 2;
  CupolaOpts cu;
  cu.drum = 4;
  cu.dome = 4.5;
  cu.colour = WHITE;
  cu.domeColour = TILE;
  cu.material = "stucco";
  cu.domeMaterial = "tile";
  cu.lantern = true;
  cupola(out, P2{cx, cz}, H + 3, 5.5, cu);
  // the two bell towers at the Dolores Street corners
  for (const double tz : {z0 + 3.2, z1 - 3.2}) {
    const double tx = x1 - 3.2;
    box(out, tx, 12, tz, 3, 12, 3, WHITE, st);
    box(out, tx, 24.4, tz, 3.3, 0.4, 3.3, Rgb{0.88, 0.85, 0.78}, st);
    // the belfry: four piers round an open arch on each face, corner finials
    const int corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (const auto& c : corners) box(out, tx + c[0] * 2.3, 28, tz + c[1] * 2.3, 0.7, 3.6, 0.7, WHITE, st);
    box(out, tx, 26.4, tz, 1.6, 2, 1.6, Rgb{0.25, 0.22, 0.2}, 0);
    box(out, tx, 31.9, tz, 3.1, 0.35, 3.1, Rgb{0.88, 0.85, 0.78}, st);
    for (const auto& c : corners) prism(out, tx + c[0] * 2.6, tz + c[1] * 2.6, 32.2, 34, 0.35, 8, WHITE, st, 0.05);
    prism(out, tx, tz, 32.2, 33.8, 2.2, 12, WHITE, st, 2);
    prism(out, tx, tz, 33.8, 36.2, 2.0, 12, GREEN, surfaceTag("tile"), 0.3);
    box(out, tx, 37, tz, 0.08, 0.8, 0.08, Rgb{0.75, 0.62, 0.3}, 0);
    box(out, tx, 37.2, tz, 0.35, 0.07, 0.08, Rgb{0.75, 0.62, 0.3}, 0);
  }
}

}  // namespace geo
