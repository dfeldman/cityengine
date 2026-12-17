// landmarks/sf/sheds.ts — hangar640, fieldStation, konkoChurch. `// sheds.ts:N`.
#pragma once
#include <cmath>
#include <limits>
#include <string>
#include "kit.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_lmt5_sheds_ts {

struct ShedOpts { double eaves, rise; Rgb wall, roof; double b0, b1; };

// sheds.ts:19
inline void shed(MeshBuilder& out, const Fit& fit, const ShedOpts& o) {
  const Ring ring = towerRing(fit);
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const double b0 = o.b0, b1 = o.b1;
  { TowerFace f; f.kind = FaceKind::blank; f.wall = o.wall; f.material = "metal"; faceBand(out, ring, 0, b0, f); }
  { TowerFace f; f.kind = FaceKind::punched; f.wall = o.wall; f.glass = Rgb{0.2, 0.24, 0.28}; f.pitch = 2.4; f.floor = b1 - b0; f.solid = 0.35; f.material = "metal"; faceBand(out, ring, b0, b1, f); }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = o.wall; f.material = "metal"; faceBand(out, ring, b1, o.eaves, f); }
  capPolygon(out, ring, o.eaves, o.roof, 0);
  const bool along = x1 - x0 >= z1 - z0;
  if (along) roof(out, x0, x1, z0, z1, o.eaves, o.rise, 0, (z1 - z0) / 2, o.roof);
  else roof(out, x0, x1, z0, z1, o.eaves, o.rise, (x1 - x0) / 2, 0, o.roof);
}

// sheds.ts:36
inline void hangar640(MeshBuilder& out, const Fit& fit) { shed(out, fit, {6.5, 2.6, {0.9, 0.9, 0.88}, {0.55, 0.56, 0.57}, 2.2, 3.6}); }
// sheds.ts:40
inline void fieldStation(MeshBuilder& out, const Fit& fit) { shed(out, fit, {7, 3.4, {0.8, 0.75, 0.62}, {0.66, 0.62, 0.52}, 1.0, 3.4}); }

// sheds.ts:51
inline void konkoChurch(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const Rgb WOOD{0.62, 0.48, 0.34}, ROOF{0.3, 0.29, 0.28}, GLASS{0.2, 0.25, 0.3};
  const double eaves = 1.6, rise = 9;
  { TowerFace f; f.kind = FaceKind::blank; f.wall = WOOD; f.material = "clapboard"; faceBand(out, ring, 0, eaves, f); }
  capPolygon(out, ring, eaves, ROOF, 0);
  roof(out, x0, x1, z0, z1, eaves, rise, 0, (z1 - z0) / 2, ROOF);
  const double zm = (z0 + z1) / 2;
  const double xs[2] = {x0 - 0.05, x1 + 0.05}, ss[2] = {-1, 1};
  for (int i = 0; i < 2; i++) {
    const double x = xs[i], s = ss[i];
    out.quad({{{x, eaves, z0}, {x, eaves, z1}, {x, eaves + rise, zm}, {x, eaves + rise, zm}}}, {s, 0, 0}, UVQ, WOOD, 0);
    const double g = 0.9;
    out.quad({{{x + s * 0.1, eaves, zm - (zm - z0) * g}, {x + s * 0.1, eaves, zm + (z1 - zm) * g}, {x + s * 0.1, eaves + rise * g, zm}, {x + s * 0.1, eaves + rise * g, zm}}}, {s, 0, 0}, UVQ, GLASS, 0);
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "hangar640") hangar640(out, f);
  else if (k == "fieldStation") fieldStation(out, f);
  else if (k == "konkoChurch") konkoChurch(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "hangar640" || k == "fieldStation" || k == "konkoChurch"; }

}  // namespace sf_lmt5_sheds_ts
}  // namespace geo
