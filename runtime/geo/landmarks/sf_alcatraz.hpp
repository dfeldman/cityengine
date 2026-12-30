// landmarks/sf/alcatraz.ts — ALCATRAZ cellhouse only (row 47 of docs/archive/runtime/LANDMARKS-50.md). Line-by-line port; `// alcatraz.ts:N` tags.
// The lighthouse and water tower are not ported (water tower needs the signs side channel).
#pragma once
#include <algorithm>
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace alcatraz_ts {
// alcatraz.ts:20-24
inline const Rgb CONCRETE{0.85, 0.8, 0.74};
inline const Rgb WINDOWS{0.18, 0.19, 0.20};
}  // namespace alcatraz_ts

// alcatraz.ts:27 — export function alcatrazCellhouse(out, fit)
inline void alcatrazCellhouse(MeshBuilder& out, const Fit& fit) {
  using namespace alcatraz_ts;
  const double H = 14;
  Fit f = fit;
  f.height = H;
  TowerSpec spec;
  spec.height = H;
  // alcatraz.ts:31 base
  BaseSpec base;
  base.height = 3.5;
  base.face.kind = FaceKind::punched;
  base.face.wall = CONCRETE;
  base.face.glass = WINDOWS;
  base.face.pitch = 4.2;
  base.face.floor = 3.5;
  base.face.solid = 0.7;
  base.face.material = "concrete";
  spec.base = base;
  // alcatraz.ts:34 the cellhouse's own windows: one tall barred opening per bay, the full height of the cell blocks inside
  Tier tier;
  tier.to = 1;
  tier.face.kind = FaceKind::punched;
  tier.face.wall = CONCRETE;
  tier.face.glass = WINDOWS;
  tier.face.pitch = 3.4;
  tier.face.floor = 9.5;
  tier.face.solid = 0.5;
  tier.face.material = "concrete";
  spec.tiers.push_back(tier);
  // alcatraz.ts:38
  spec.roof = Rgb{0.46, 0.45, 0.42};
  Crown crown;
  crown.kind = "parapet";
  crown.height = 0.9;
  crown.colour = CONCRETE;
  crown.material = "concrete";
  spec.crown = crown;
  tower(out, f, spec);
  // alcatraz.ts:43 the skylight monitor along the roof
  box(out, 0, H + 1.2, 0, std::max(4.0, fit.hx * 0.7), 1.2, std::max(1.5, std::min(fit.hz * 0.18, 4.0)), CONCRETE, surfaceTag("concrete"));
}

}  // namespace geo
