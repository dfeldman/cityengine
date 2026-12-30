// lmT19: paris/defense2/archipel.ts archipel (archipelLow is in runtime/data/landmarks/paris-towers.json). Line-by-line; names in geo::lmt19::archipel_ts.
#pragma once
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "tower.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {
namespace lmt19 {
namespace archipel_ts {
using enframe::EN;
// archipel.ts:15
constexpr double HEIGHT = 105.7, LOBBY_H = 8, FLOOR = 4.0, SOLID = 0.24, DEPTH = 0.45, PARAPET_H = 3.5, TOP_INSET = 1.5, TOP_FROM = 0.88;
constexpr double SPLIT_E = 11, B2_HEIGHT = 42.7;
constexpr bool TOWER_WEST = true;
inline const std::vector<EN>& RING_EN() { static const std::vector<EN> v = {{-38, -15}, {-35, 9}, {-42, 9}, {-40, 28}, {-32, 27}, {7, 22}, {5, 10}, {17, 8}, {19, 21}, {77, 13}, {71, -29}, {17, -22}, {17, -20}, {4, -18}, {3, -20}, {2, -20}}; return v; }
// archipel.ts:26 keep the part of ring with sign*(e - at) <= 0
inline std::vector<EN> clipE(const std::vector<EN>& ring, double at, double sign) {
  std::vector<EN> out;
  auto f = [&](const EN& p) -> double { return sign * (p[0] - at); };
  for (size_t i = 0; i < ring.size(); i++) {
    const EN a = ring[i], b = ring[(i + 1) % ring.size()];
    const double fa = f(a), fb = f(b);
    if (fa <= 0) out.push_back(a);
    if ((fa < 0 && fb > 0) || (fa > 0 && fb < 0)) { const double t = fa / (fa - fb); out.push_back({a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t}); }
  }
  return out;
}
}  // namespace archipel_ts

// archipel.ts:39
inline void archipel(MeshBuilder& out, const Fit& fit) {
  using namespace archipel_ts;
  const enframe::Frame fr = enframe::registerRing(RING_EN(), fit);
  auto local = [&](const std::vector<EN>& r) -> Ring { Ring o; for (const EN& en : r) o.push_back(fr.xz(en[0], en[1])); return o; };
  const double s = TOWER_WEST ? 1 : -1;
  Fit towerFit = fit; towerFit.ring = local(clipE(RING_EN(), SPLIT_E, s)); towerFit.height = HEIGHT;
  Fit lowFit = fit; lowFit.ring = local(clipE(RING_EN(), SPLIT_E, -s)); lowFit.height = B2_HEIGHT;
  TowerSpec spec;
  spec.height = HEIGHT; spec.roof = hex("#a4a6a4");
  { BaseSpec b; b.height = LOBBY_H; b.face.kind = FaceKind::xbrace; b.face.wall = hex("#d9dcdc"); b.face.glass = hex("#7d93a1"); b.face.floor = LOBBY_H; b.face.pitch = 6; b.face.brace = 1; spec.base = b; }
  { Tier t; t.to = TOP_FROM; t.face.kind = FaceKind::bands; t.face.wall = hex("#dfe3e4"); t.face.glass = hex("#a9b9c4"); t.face.floor = FLOOR; t.face.solid = SOLID; t.face.depth = DEPTH; t.face.material = "metal"; spec.tiers.push_back(t); }
  { Tier t; t.to = 1; t.inset = TOP_INSET; t.face.kind = FaceKind::curtain; t.face.wall = hex("#7f8a92"); t.face.glass = hex("#7f8a92"); t.face.floor = FLOOR; t.face.pitch = 1.5; spec.tiers.push_back(t); }
  { Crown c; c.kind = "parapet"; c.height = PARAPET_H; c.colour = hex("#e6e8e6"); c.material = "metal"; spec.crown = c; }
  tower(out, towerFit, spec);
  // archipelLow (archipel.ts:65), the same banded skin on the low block
  TowerSpec lo;
  lo.height = 42.7; lo.roof = hex("#a4a6a4");
  { BaseSpec b; b.height = 6; b.face.kind = FaceKind::curtain; b.face.wall = hex("#dfe3e4"); b.face.glass = hex("#7d93a1"); b.face.floor = 6; b.face.pitch = 3; lo.base = b; }
  { Tier t; t.to = 1; t.face.kind = FaceKind::bands; t.face.wall = hex("#dfe3e4"); t.face.glass = hex("#a9b9c4"); t.face.floor = FLOOR; t.face.solid = SOLID; t.face.depth = DEPTH; t.face.material = "metal"; lo.tiers.push_back(t); }
  { Crown c; c.kind = "parapet"; c.height = 1.5; c.colour = hex("#e6e8e6"); c.material = "metal"; lo.crown = c; }
  tower(out, lowFit, lo);
}
}  // namespace lmt19
}  // namespace geo
