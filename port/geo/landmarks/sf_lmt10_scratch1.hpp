// lmT10: sf/scratch-1.ts (sfArmory, woolfHouse, roundHouseCafe). peacePagoda (peace-pagoda.ts) is not ported here.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt10 {
namespace scratch1_ts {

// scratch-1.ts:25
inline Ring ccw(const Ring& ring) {
  double a = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 p = ring[i]; const P2 q = ring[(i + 1) % ring.size()]; a += p.x * q.z - q.x * p.z; }
  if (a >= 0) return ring;
  return Ring(ring.rbegin(), ring.rend());
}
inline Ring baseRing(const Fit& fit, size_t minN) { return ccw(fit.ring && fit.ring->size() >= minN ? *fit.ring : towerRing(fit)); }

inline const Rgb BRICK{0.45, 0.19, 0.15};
inline const Rgb BRICK_DK{0.36, 0.15, 0.12};
inline const Rgb TRIM{0.58, 0.5, 0.42};

// scratch-1.ts:39
inline void castellatedTower(MeshBuilder& out, double cx, double cz, double y0, double y1, double along, double across, double heading) {
  boxAlong(out, cx, (y0 + y1) / 2, cz, across, (y1 - y0) / 2, along, heading, BRICK_DK, surfaceTag("brick"));
  boxAlong(out, cx, y1 + 0.15, cz, across + 0.2, 0.15, along + 0.2, heading, TRIM, surfaceTag("ashlar"));
  const double s = jsSin(heading);
  const double co = jsCos(heading);
  const double merlonH = 1.1;
  const int n = 5;
  for (int side = 0; side < 2; side++) {
    const double dz0 = side == 0 ? across - 0.18 : -(across - 0.18);
    for (int i = 0; i < n; i++) {
      if (i % 2 == 1) continue;
      const double u = -along + (along * 2) * (i + 0.5) / n;
      const double wx = cx + dz0 * s + u * co;
      const double wz = cz + dz0 * co - u * s;
      box(out, wx, y1 + 0.3 + merlonH / 2, wz, 0.5, merlonH / 2, 0.5, BRICK_DK, surfaceTag("brick"));
    }
  }
}

// scratch-1.ts:74
inline void sfArmory(MeshBuilder& out, const Fit& fit) {
  const Ring ring = baseRing(fit, 10);
  const double H = fit.height > 8 && fit.height < 30 ? fit.height : 19;
  TowerFace f; f.kind = FaceKind::punched; f.wall = BRICK; f.material = "brick"; f.arched = true; f.floor = 3.4; f.pitch = 3.4; f.solid = 0.62;
  faceBand(out, ring, 0, H, f);
  capPolygon(out, ring, H, TRIM, surfaceTag("ashlar"));
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    const double merlons = jsMax(2, jsRound(e.L / 2.2));
    for (int k = 0; k < merlons; k += 2) {
      const double u = (k + 0.5) / merlons;
      const double px = e.a.x + e.tx * u * e.L;
      const double pz = e.a.z + e.tz * u * e.L;
      box(out, px + e.nx * 0.1, H + 0.6, pz + e.nz * 0.1, 0.4, 0.6, 0.4, BRICK_DK, surfaceTag("brick"));
    }
  }
  const int li = longestEdge(ring);
  const EdgeAt e = edgeAt(ring, li);
  const double towerH = H + 11;
  castellatedTower(out, e.a.x + e.nx * 1.6, e.a.z + e.nz * 1.6, 0, towerH, 2.4, 2.4, e.heading);
  castellatedTower(out, e.b.x + e.nx * 1.6, e.b.z + e.nz * 1.6, 0, towerH, 2.4, 2.4, e.heading);
}

inline const Rgb STUCCO{0.78, 0.73, 0.62};
inline const Rgb STUCCO_TRIM{0.62, 0.58, 0.48};
inline const Rgb RAIL{0.25, 0.26, 0.28};

// scratch-1.ts:123
inline void woolfHouse(MeshBuilder& out, const Fit& fit) {
  const Ring ring = baseRing(fit, 8);
  const double H = fit.height > 6 && fit.height < 60 ? fit.height : 25;
  TowerFace f; f.kind = FaceKind::punched; f.wall = STUCCO; f.material = "stucco"; f.floor = 3.1; f.pitch = 2.6; f.solid = 0.58;
  faceBand(out, ring, 0, H, f);
  capPolygon(out, ring, H, STUCCO_TRIM, surfaceTag("concrete"));
  const Ring cornice = offsetRing(ring, -0.25);
  capPolygon(out, cornice, H + 0.15, STUCCO_TRIM, surfaceTag("concrete"));
  const double bandY = H * 0.62;
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 0.5 || e.L > 2.3) continue;
    boxAlong(out, e.mid.x + e.nx * 0.18, bandY, e.mid.z + e.nz * 0.18, e.L / 2 + 0.05, 0.06, 0.35, e.heading, RAIL, surfaceTag("metal"));
  }
}

inline const Rgb ROUND_WALL{0.86, 0.82, 0.7};
inline const Rgb ROUND_TRIM{0.24, 0.22, 0.2};
inline const Rgb ROUND_GLASS{0.32, 0.4, 0.42};
inline const Rgb ROUND_ROOF{0.3, 0.27, 0.24};

// scratch-1.ts:160
inline void roundHouseCafe(MeshBuilder& out, const Fit& fit) {
  double cx = 0;
  double cz = 0;
  double r = jsMax(jsMax(fit.hx, fit.hz), 6);
  if (fit.ring && fit.ring->size() >= 8) {
    for (const P2& p : *fit.ring) { cx += p.x; cz += p.z; }
    cx /= fit.ring->size();
    cz /= fit.ring->size();
    double rs = 0;
    for (const P2& p : *fit.ring) rs += jsHypot({p.x - cx, p.z - cz});
    r = rs / fit.ring->size();
  }
  const double H = 4.2;
  const int sides = 32;
  prism(out, cx, cz, 0, H, r, sides, ROUND_WALL, surfaceTag("stucco"), r, false);
  Ring glassRing;
  for (int i = 0; i < sides; i++) {
    const double a = ((double)i / sides) * M_PI * 2;
    glassRing.push_back({cx + jsSin(a) * (r - 0.02), cz + jsCos(a) * (r - 0.02)});
  }
  TowerFace f; f.kind = FaceKind::curtain; f.wall = ROUND_TRIM; f.glass = ROUND_GLASS; f.pitch = 1.6; f.floor = H - 1.1; f.material = "metal";
  faceBand(out, glassRing, 0.6, H - 0.5, f);
  prism(out, cx, cz, H, H + 0.5, r + 0.6, sides, ROUND_ROOF, surfaceTag("metal"), r * 0.85, true);
}

}  // namespace scratch1_ts

inline bool hasScratch1(const std::string& k) { return k == "sfArmory" || k == "woolfHouse" || k == "roundHouseCafe"; }
inline bool buildScratch1(const std::string& k, MeshBuilder& out, const Fit& fit) {
  using namespace scratch1_ts;
  if (k == "sfArmory") sfArmory(out, fit);
  else if (k == "woolfHouse") woolfHouse(out, fit);
  else if (k == "roundHouseCafe") roundHouseCafe(out, fit);
  else return false;
  return true;
}

}  // namespace lmt10
}  // namespace geo
