// lmT12b c: paris/defense3/cluster3.ts d3GlassCrest (the canopyOf keys d3s1W68850953/d3s1W573378903 are unplaced, not ported) (a d3 look whose lobby depends on fit.height,
// so the rows of runtime/data/landmarks/la-defense.json could not hold it).
#pragma once
#include <algorithm>
#include <cmath>
#include "kit.hpp"
#include "fit.hpp"
#include "tower.hpp"
#include "paris_d3.hpp"
#include "../jsnum.hpp"

namespace geo {
inline void d3GlassCrest(MeshBuilder& out, const Fit& fit) {  // cluster3.ts:47 + kit.ts:40 d3Building
  const double H = fit.height > 0 ? fit.height : 30;
  const Rgb SKY_MULL = hex("#aeb7be");
  TowerSpec s;
  s.height = H;
  s.roof = hex("#87898b");
  if (H > 9 * 2.5) {
    BaseSpec b; b.height = 9;
    b.face.kind = FaceKind::curtain; b.face.wall = hex("#9a9c9a"); b.face.glass = hex("#7a7e80"); b.face.floor = 9; b.face.pitch = 2.4;
    s.base = b;
  }
  { Tier t; t.to = 1; t.face.kind = FaceKind::curtain; t.face.wall = SKY_MULL; t.face.glass = hex("#88a6c0"); t.face.floor = 3.4; t.face.pitch = 1.8; s.tiers.push_back(t); }
  { Crown c0; c0.kind = "parapet"; c0.height = 0.6; c0.colour = SKY_MULL; s.crown = c0; }
  tower(out, fit, s);
  paris_d3::cutDeckWays(out, fit);
}
}  // namespace geo
